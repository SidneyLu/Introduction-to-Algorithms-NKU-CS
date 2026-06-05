#include "muscle.hpp"

#include <algorithm>
#include <array>
#include <bit>
#include <cctype>
#include <cmath>
#include <functional>
#include <iomanip>
#include <iostream>
#include <limits>
#include <numeric>
#include <sstream>
#include <stdexcept>

namespace muscle {
namespace {

constexpr long long kNegInf = std::numeric_limits<long long>::min() / 4;

enum class State : unsigned char {
    Match = 0,
    GapInRight = 1,
    GapInLeft = 2,
};

int base_index(char c) {
    switch (c) {
        case 'A':
            return 0;
        case 'C':
            return 1;
        case 'G':
            return 2;
        case 'T':
            return 3;
        case 'N':
            return 4;
        default:
            return -1;
    }
}

char normalize_base(char c) {
    unsigned char uc = static_cast<unsigned char>(c);
    if (c == '-') {
        return '-';
    }
    if (std::isspace(uc)) {
        return '\0';
    }
    if (std::isalpha(uc)) {
        char upper = static_cast<char>(std::toupper(uc));
        switch (upper) {
            case 'A':
            case 'C':
            case 'G':
            case 'T':
            case 'N':
                return upper;
            default:
                return 'N';
        }
    }
    return 'N';
}

long long score_pair(char a, char b, const Scoring& scoring) {
    if (a == '-' && b == '-') {
        return 0;
    }
    if (a == '-' || b == '-') {
        return 0;
    }
    if (a == 'N' || b == 'N') {
        return 0;
    }
    return a == b ? scoring.match : scoring.mismatch;
}

std::size_t fingerprint_bit_count() {
    return kFingerprintWords * 64;
}

std::uint64_t mix64(std::uint64_t x) {
    x += 0x9e3779b97f4a7c15ull;
    x = (x ^ (x >> 30)) * 0xbf58476d1ce4e5b9ull;
    x = (x ^ (x >> 27)) * 0x94d049bb133111ebull;
    return x ^ (x >> 31);
}

std::string trim_name(std::string line) {
    if (!line.empty() && line.front() == '>') {
        line.erase(line.begin());
    }
    std::size_t start = 0;
    while (start < line.size() && std::isspace(static_cast<unsigned char>(line[start]))) {
        ++start;
    }
    std::size_t end = line.size();
    while (end > start && std::isspace(static_cast<unsigned char>(line[end - 1]))) {
        --end;
    }
    return line.substr(start, end - start);
}

Alignment compact_alignment(const Alignment& alignment) {
    if (alignment.rows.empty()) {
        return alignment;
    }

    const std::size_t columns = alignment.rows.front().bases.size();
    std::vector<bool> keep(columns, false);
    for (std::size_t col = 0; col < columns; ++col) {
        for (const auto& row : alignment.rows) {
            if (row.bases[col] != '-') {
                keep[col] = true;
                break;
            }
        }
    }

    Alignment compacted;
    compacted.rows = alignment.rows;
    for (auto& row : compacted.rows) {
        std::string rebuilt;
        rebuilt.reserve(columns);
        for (std::size_t col = 0; col < columns; ++col) {
            if (keep[col]) {
                rebuilt.push_back(row.bases[col]);
            }
        }
        row.bases = std::move(rebuilt);
    }
    return compacted;
}

Alignment make_singleton_alignment(const Sequence& sequence) {
    Alignment alignment;
    alignment.rows.push_back(sequence);
    return alignment;
}

Alignment sorted_alignment(Alignment alignment) {
    std::sort(alignment.rows.begin(), alignment.rows.end(), [](const Sequence& lhs, const Sequence& rhs) {
        return lhs.original_index < rhs.original_index;
    });
    return alignment;
}

Alignment extract_subset_alignment(const Alignment& alignment, const std::vector<int>& subset) {
    std::vector<bool> selected(alignment.rows.size(), false);
    for (int index : subset) {
        if (index >= 0 && static_cast<std::size_t>(index) < selected.size()) {
            selected[static_cast<std::size_t>(index)] = true;
        }
    }

    Alignment extracted;
    for (const auto& row : alignment.rows) {
        if (selected[row.original_index]) {
            extracted.rows.push_back(row);
        }
    }
    return compact_alignment(sorted_alignment(std::move(extracted)));
}

Alignment extract_complement_alignment(const Alignment& alignment, const std::vector<int>& subset) {
    std::vector<bool> selected(alignment.rows.size(), false);
    for (int index : subset) {
        if (index >= 0 && static_cast<std::size_t>(index) < selected.size()) {
            selected[static_cast<std::size_t>(index)] = true;
        }
    }

    Alignment extracted;
    for (const auto& row : alignment.rows) {
        if (!selected[row.original_index]) {
            extracted.rows.push_back(row);
        }
    }
    return compact_alignment(sorted_alignment(std::move(extracted)));
}

std::vector<int> column_sizes(const Alignment& alignment) {
    if (alignment.rows.empty()) {
        return {};
    }
    const std::size_t columns = alignment.rows.front().bases.size();
    std::vector<int> sizes(columns, 0);
    for (std::size_t col = 0; col < columns; ++col) {
        int count = 0;
        for (const auto& row : alignment.rows) {
            if (row.bases[col] != '-') {
                ++count;
            }
        }
        sizes[col] = count;
    }
    return sizes;
}

long long open_cost(long long weight, const Scoring& scoring) {
    return static_cast<long long>(scoring.gap_open) * weight;
}

long long extend_cost(long long weight, const Scoring& scoring) {
    return static_cast<long long>(scoring.gap_extend) * weight;
}

template <typename T>
std::pair<T, State> best_state(const std::array<T, 3>& values) {
    std::size_t best_index = 0;
    T best_value = values[0];
    for (std::size_t i = 1; i < values.size(); ++i) {
        if (values[i] > best_value) {
            best_value = values[i];
            best_index = i;
        }
    }
    return {best_value, static_cast<State>(best_index)};
}

}  // namespace

std::string normalize_sequence(std::string_view text) {
    std::string output;
    output.reserve(text.size());
    for (char c : text) {
        char normalized = normalize_base(c);
        if (normalized != '\0') {
            output.push_back(normalized);
        }
    }
    return output;
}

Options parse_options(int argc, char** argv, bool default_gpu) {
    Options options;
    options.use_gpu = default_gpu;

    auto require_value = [&](int& index) -> std::string {
        if (index + 1 >= argc) {
            throw std::runtime_error("Missing value for option: " + std::string(argv[index]));
        }
        return argv[++index];
    };

    for (int i = 1; i < argc; ++i) {
        std::string arg = argv[i];
        auto starts_with = [&](std::string_view prefix) {
            return arg.rfind(prefix.data(), 0) == 0;
        };

        if (arg == "-h" || arg == "--help") {
            options.help = true;
        } else if (arg == "--gpu") {
            options.use_gpu = true;
        } else if (arg == "--cpu") {
            options.use_gpu = false;
        } else if (arg == "--device") {
            options.device = std::stoi(require_value(i));
        } else if (starts_with("--device=")) {
            options.device = std::stoi(arg.substr(9));
        } else if (arg == "--kmer" || arg == "-k") {
            options.kmer = std::stoi(require_value(i));
        } else if (starts_with("--kmer=")) {
            options.kmer = std::stoi(arg.substr(7));
        } else if (arg == "--iterations" || arg == "-r") {
            options.iterations = std::stoi(require_value(i));
        } else if (starts_with("--iterations=")) {
            options.iterations = std::stoi(arg.substr(13));
        } else if (arg == "--match") {
            options.scoring.match = std::stoi(require_value(i));
        } else if (starts_with("--match=")) {
            options.scoring.match = std::stoi(arg.substr(8));
        } else if (arg == "--mismatch") {
            options.scoring.mismatch = std::stoi(require_value(i));
        } else if (starts_with("--mismatch=")) {
            options.scoring.mismatch = std::stoi(arg.substr(11));
        } else if (arg == "--gap-open") {
            options.scoring.gap_open = std::stoi(require_value(i));
        } else if (starts_with("--gap-open=")) {
            options.scoring.gap_open = std::stoi(arg.substr(11));
        } else if (arg == "--gap-extend") {
            options.scoring.gap_extend = std::stoi(require_value(i));
        } else if (starts_with("--gap-extend=")) {
            options.scoring.gap_extend = std::stoi(arg.substr(13));
        } else if (arg == "--input" || arg == "-i") {
            options.input_path = require_value(i);
        } else if (starts_with("--input=")) {
            options.input_path = arg.substr(8);
        } else if (arg == "--output" || arg == "-o") {
            options.output_path = require_value(i);
        } else if (starts_with("--output=")) {
            options.output_path = arg.substr(9);
        } else if (!arg.empty() && arg[0] != '-' && options.input_path.empty()) {
            options.input_path = arg;
        } else {
            throw std::runtime_error("Unknown option: " + arg);
        }
    }

    options.kmer = std::clamp(options.kmer, 1, 15);
    options.iterations = std::max(0, options.iterations);
    options.device = std::max(0, options.device);
    return options;
}

std::vector<Sequence> read_fasta(std::istream& input) {
    std::vector<Sequence> sequences;
    std::string line;
    std::string current_name;
    std::ostringstream current_sequence;
    std::size_t index = 0;

    auto flush_current = [&]() {
        if (!current_name.empty()) {
            Sequence sequence;
            sequence.name = current_name;
            sequence.bases = normalize_sequence(current_sequence.str());
            sequence.original_index = index++;
            sequences.push_back(std::move(sequence));
        }
        current_name.clear();
        current_sequence.str(std::string{});
        current_sequence.clear();
    };

    while (std::getline(input, line)) {
        if (line.empty()) {
            continue;
        }
        if (line.front() == '>') {
            flush_current();
            current_name = trim_name(line);
        } else {
            current_sequence << line;
        }
    }
    flush_current();
    return sequences;
}

void write_fasta(const Alignment& alignment, std::ostream& output) {
    constexpr std::size_t kLineWidth = 60;
    for (const auto& row : alignment.rows) {
        output << '>' << row.name << '\n';
        for (std::size_t start = 0; start < row.bases.size(); start += kLineWidth) {
            output << row.bases.substr(start, kLineWidth) << '\n';
        }
        if (row.bases.empty()) {
            output << '\n';
        }
    }
}

std::vector<std::uint64_t> build_fingerprint_words(const std::string& sequence, int kmer) {
    std::vector<std::uint64_t> words(kFingerprintWords, 0);
    if (sequence.empty()) {
        return words;
    }

    std::uint64_t rolling = 0;
    std::uint64_t mask = (kmer >= 31) ? std::numeric_limits<std::uint64_t>::max()
                                      : ((1ull << (2 * kmer)) - 1ull);
    int valid = 0;
    std::uint64_t digest = 1469598103934665603ull;

    auto encode = [](char c) -> int {
        switch (c) {
            case 'A':
                return 0;
            case 'C':
                return 1;
            case 'G':
                return 2;
            case 'T':
                return 3;
            default:
                return -1;
        }
    };

    for (char raw : sequence) {
        char c = normalize_base(raw);
        if (c == '-') {
            valid = 0;
            rolling = 0;
            continue;
        }
        int code = encode(c);
        if (code < 0) {
            valid = 0;
            rolling = 0;
            continue;
        }
        digest ^= static_cast<std::uint64_t>(c);
        digest *= 1099511628211ull;
        rolling = ((rolling << 2) | static_cast<std::uint64_t>(code)) & mask;
        ++valid;
        if (valid >= kmer) {
            std::uint64_t mixed = mix64(rolling ^ (static_cast<std::uint64_t>(valid) * 0x9e3779b97f4a7c15ull));
            std::size_t bit = static_cast<std::size_t>(mixed % fingerprint_bit_count());
            words[bit / 64] |= 1ull << (bit % 64);
        }
    }

    if (std::all_of(words.begin(), words.end(), [](std::uint64_t value) { return value == 0; })) {
        std::size_t bit = static_cast<std::size_t>(mix64(digest) % fingerprint_bit_count());
        words[bit / 64] |= 1ull << (bit % 64);
    }
    return words;
}

std::vector<double> build_distance_matrix_cpu(const std::vector<Sequence>& sequences, int kmer) {
    const std::size_t n = sequences.size();
    std::vector<double> distances(n * n, 0.0);
    if (n == 0) {
        return distances;
    }

    std::vector<std::vector<std::uint64_t>> fingerprints;
    fingerprints.reserve(n);
    for (const auto& sequence : sequences) {
        fingerprints.push_back(build_fingerprint_words(sequence.bases, kmer));
    }

    for (std::size_t i = 0; i < n; ++i) {
        distances[i * n + i] = 0.0;
        for (std::size_t j = i + 1; j < n; ++j) {
            std::size_t intersection = 0;
            std::size_t uni = 0;
            for (std::size_t word = 0; word < kFingerprintWords; ++word) {
                intersection += static_cast<std::size_t>(
                    std::popcount(fingerprints[i][word] & fingerprints[j][word]));
                uni += static_cast<std::size_t>(std::popcount(fingerprints[i][word] | fingerprints[j][word]));
            }
            double distance = 0.0;
            if (uni != 0) {
                distance = 1.0 - static_cast<double>(intersection) / static_cast<double>(uni);
            }
            distances[i * n + j] = distance;
            distances[j * n + i] = distance;
        }
    }
    return distances;
}

GuideTree build_upgma_tree(const std::vector<double>& distances, std::size_t n) {
    GuideTree tree;
    if (n == 0) {
        return tree;
    }
    if (n == 1) {
        tree.nodes.resize(1);
        tree.nodes[0].leaves = {0};
        tree.root = 0;
        return tree;
    }

    tree.nodes.resize(2 * n - 1);
    std::vector<int> sizes(2 * n - 1, 1);
    std::vector<std::vector<double>> dist(2 * n - 1, std::vector<double>(2 * n - 1, 0.0));
    for (std::size_t i = 0; i < n; ++i) {
        tree.nodes[i].leaves = {static_cast<int>(i)};
        for (std::size_t j = 0; j < n; ++j) {
            dist[i][j] = distances[i * n + j];
        }
    }

    std::vector<int> active;
    active.reserve(n);
    for (std::size_t i = 0; i < n; ++i) {
        active.push_back(static_cast<int>(i));
    }

    int next_node = static_cast<int>(n);
    while (active.size() > 1) {
        double best_distance = std::numeric_limits<double>::infinity();
        std::size_t best_i = 0;
        std::size_t best_j = 1;
        for (std::size_t i = 0; i < active.size(); ++i) {
            for (std::size_t j = i + 1; j < active.size(); ++j) {
                double candidate = dist[active[i]][active[j]];
                if (candidate < best_distance) {
                    best_distance = candidate;
                    best_i = i;
                    best_j = j;
                }
            }
        }

        int left = active[best_i];
        int right = active[best_j];
        tree.nodes[next_node].left = left;
        tree.nodes[next_node].right = right;
        tree.nodes[next_node].height = best_distance * 0.5;
        tree.nodes[next_node].leaves.reserve(tree.nodes[left].leaves.size() + tree.nodes[right].leaves.size());
        std::merge(
            tree.nodes[left].leaves.begin(),
            tree.nodes[left].leaves.end(),
            tree.nodes[right].leaves.begin(),
            tree.nodes[right].leaves.end(),
            std::back_inserter(tree.nodes[next_node].leaves));

        sizes[next_node] = sizes[left] + sizes[right];
        for (int node : active) {
            if (node == left || node == right) {
                continue;
            }
            double merged = (dist[left][node] * sizes[left] + dist[right][node] * sizes[right]) /
                            static_cast<double>(sizes[next_node]);
            dist[next_node][node] = merged;
            dist[node][next_node] = merged;
        }

        if (best_i > best_j) {
            std::swap(best_i, best_j);
        }
        active.erase(active.begin() + static_cast<std::ptrdiff_t>(best_j));
        active.erase(active.begin() + static_cast<std::ptrdiff_t>(best_i));
        active.push_back(next_node);
        ++next_node;
    }

    tree.root = active.front();
    return tree;
}

ProfileColumns build_profile_columns(const Alignment& alignment) {
    ProfileColumns columns;
    columns.sequence_count = alignment.rows.size();
    if (alignment.rows.empty()) {
        return columns;
    }

    const std::size_t width = alignment.rows.front().bases.size();
    columns.counts.resize(width);
    for (std::size_t col = 0; col < width; ++col) {
        columns.counts[col].fill(0);
    }

    for (const auto& row : alignment.rows) {
        if (row.bases.size() != width) {
            throw std::runtime_error("Alignment rows must have equal length");
        }
        for (std::size_t col = 0; col < width; ++col) {
            int idx = base_index(row.bases[col]);
            if (idx >= 0) {
                ++columns.counts[col][static_cast<std::size_t>(idx)];
            }
        }
    }
    return columns;
}

std::vector<long long> build_profile_score_matrix_cpu(
    const ProfileColumns& left,
    const ProfileColumns& right,
    const Scoring& scoring) {
    const std::size_t rows = left.counts.size();
    const std::size_t cols = right.counts.size();
    std::vector<long long> scores(rows * cols, 0);
    if (rows == 0 || cols == 0) {
        return scores;
    }

    auto substitution = [&](std::size_t a, std::size_t b) -> long long {
        if (a == 4 || b == 4) {
            return 0;
        }
        return a == b ? scoring.match : scoring.mismatch;
    };

    for (std::size_t i = 0; i < rows; ++i) {
        for (std::size_t j = 0; j < cols; ++j) {
            long long score = 0;
            for (std::size_t a = 0; a < kAlphabetSize; ++a) {
                for (std::size_t b = 0; b < kAlphabetSize; ++b) {
                    score += static_cast<long long>(left.counts[i][a]) *
                             static_cast<long long>(right.counts[j][b]) * substitution(a, b);
                }
            }
            scores[i * cols + j] = score;
        }
    }
    return scores;
}

Alignment align_profiles(
    const Alignment& left,
    const Alignment& right,
    const Scoring& scoring,
    bool use_gpu,
    int device) {
#ifndef MUSCLE_ENABLE_CUDA
    (void)use_gpu;
    (void)device;
#endif
    if (left.rows.empty()) {
        return right;
    }
    if (right.rows.empty()) {
        return left;
    }

    const Alignment compact_left = compact_alignment(sorted_alignment(left));
    const Alignment compact_right = compact_alignment(sorted_alignment(right));
    const ProfileColumns left_columns = build_profile_columns(compact_left);
    const ProfileColumns right_columns = build_profile_columns(compact_right);
    const std::vector<int> left_sizes = column_sizes(compact_left);
    const std::vector<int> right_sizes = column_sizes(compact_right);

    std::vector<long long> scores;
#ifdef MUSCLE_ENABLE_CUDA
    if (use_gpu) {
        try {
            scores = build_profile_score_matrix_gpu(left_columns, right_columns, scoring, device);
        } catch (const std::exception& error) {
            std::cerr << "[muscle] CUDA profile scoring failed, falling back to CPU: " << error.what() << '\n';
        }
    }
#endif
    if (scores.empty()) {
        scores = build_profile_score_matrix_cpu(left_columns, right_columns, scoring);
    }

    const std::size_t m = left_columns.counts.size();
    const std::size_t n = right_columns.counts.size();
    const std::size_t rows_left = compact_left.rows.size();
    const std::size_t rows_right = compact_right.rows.size();

    std::vector<std::vector<long long>> M(m + 1, std::vector<long long>(n + 1, kNegInf));
    std::vector<std::vector<long long>> X(m + 1, std::vector<long long>(n + 1, kNegInf));
    std::vector<std::vector<long long>> Y(m + 1, std::vector<long long>(n + 1, kNegInf));
    std::vector<std::vector<unsigned char>> traceM(m + 1, std::vector<unsigned char>(n + 1, static_cast<unsigned char>(State::Match)));
    std::vector<std::vector<unsigned char>> traceX(m + 1, std::vector<unsigned char>(n + 1, static_cast<unsigned char>(State::GapInRight)));
    std::vector<std::vector<unsigned char>> traceY(m + 1, std::vector<unsigned char>(n + 1, static_cast<unsigned char>(State::GapInLeft)));

    M[0][0] = 0;

    for (std::size_t i = 1; i <= m; ++i) {
        long long weight = static_cast<long long>(left_sizes[i - 1]) *
                           static_cast<long long>(rows_right);
        long long candidate = (i == 1 ? open_cost(weight, scoring) : X[i - 1][0] + extend_cost(weight, scoring));
        X[i][0] = candidate;
        traceX[i][0] = static_cast<unsigned char>(State::GapInRight);
    }

    for (std::size_t j = 1; j <= n; ++j) {
        long long weight = static_cast<long long>(right_sizes[j - 1]) *
                           static_cast<long long>(rows_left);
        long long candidate = (j == 1 ? open_cost(weight, scoring) : Y[0][j - 1] + extend_cost(weight, scoring));
        Y[0][j] = candidate;
        traceY[0][j] = static_cast<unsigned char>(State::GapInLeft);
    }

    auto cell_score = [&](std::size_t i, std::size_t j) -> long long {
        return scores[(i - 1) * n + (j - 1)];
    };

    for (std::size_t i = 1; i <= m; ++i) {
        for (std::size_t j = 1; j <= n; ++j) {
            std::array<long long, 3> previous = {M[i - 1][j - 1], X[i - 1][j - 1], Y[i - 1][j - 1]};
            auto [best_prev, best_state_prev] = best_state(previous);
            M[i][j] = best_prev + cell_score(i, j);
            traceM[i][j] = static_cast<unsigned char>(best_state_prev);

            long long weight_left = static_cast<long long>(left_sizes[i - 1]) * static_cast<long long>(rows_right);
            std::array<long long, 3> up_candidates = {
                M[i - 1][j] + open_cost(weight_left, scoring),
                X[i - 1][j] + extend_cost(weight_left, scoring),
                Y[i - 1][j] + open_cost(weight_left, scoring),
            };
            auto [best_up, best_up_state] = best_state(up_candidates);
            X[i][j] = best_up;
            traceX[i][j] = static_cast<unsigned char>(best_up_state);

            long long weight_right = static_cast<long long>(right_sizes[j - 1]) * static_cast<long long>(rows_left);
            std::array<long long, 3> left_candidates = {
                M[i][j - 1] + open_cost(weight_right, scoring),
                X[i][j - 1] + open_cost(weight_right, scoring),
                Y[i][j - 1] + extend_cost(weight_right, scoring),
            };
            auto [best_left, best_left_state] = best_state(left_candidates);
            Y[i][j] = best_left;
            traceY[i][j] = static_cast<unsigned char>(best_left_state);
        }
    }

    State state = State::Match;
    std::array<long long, 3> final_values = {M[m][n], X[m][n], Y[m][n]};
    auto [final_best, final_state] = best_state(final_values);
    (void)final_best;
    state = final_state;

    Alignment merged;
    merged.rows.reserve(rows_left + rows_right);
    for (const auto& row : compact_left.rows) {
        Sequence sequence = row;
        sequence.bases.clear();
        merged.rows.push_back(std::move(sequence));
    }
    for (const auto& row : compact_right.rows) {
        Sequence sequence = row;
        sequence.bases.clear();
        merged.rows.push_back(std::move(sequence));
    }

    std::vector<std::string> rebuilt(merged.rows.size());
    std::size_t i = m;
    std::size_t j = n;
    while (i > 0 || j > 0) {
        switch (state) {
            case State::Match: {
                unsigned char prev = traceM[i][j];
                for (std::size_t row = 0; row < rows_left; ++row) {
                    rebuilt[row].push_back(compact_left.rows[row].bases[i - 1]);
                }
                for (std::size_t row = 0; row < rows_right; ++row) {
                    rebuilt[rows_left + row].push_back(compact_right.rows[row].bases[j - 1]);
                }
                --i;
                --j;
                state = static_cast<State>(prev);
                break;
            }
            case State::GapInRight: {
                unsigned char prev = traceX[i][j];
                for (std::size_t row = 0; row < rows_left; ++row) {
                    rebuilt[row].push_back(compact_left.rows[row].bases[i - 1]);
                }
                for (std::size_t row = 0; row < rows_right; ++row) {
                    rebuilt[rows_left + row].push_back('-');
                }
                --i;
                state = static_cast<State>(prev);
                break;
            }
            case State::GapInLeft: {
                unsigned char prev = traceY[i][j];
                for (std::size_t row = 0; row < rows_left; ++row) {
                    rebuilt[row].push_back('-');
                }
                for (std::size_t row = 0; row < rows_right; ++row) {
                    rebuilt[rows_left + row].push_back(compact_right.rows[row].bases[j - 1]);
                }
                --j;
                state = static_cast<State>(prev);
                break;
            }
        }
    }

    for (std::size_t row = 0; row < merged.rows.size(); ++row) {
        std::reverse(rebuilt[row].begin(), rebuilt[row].end());
        merged.rows[row].bases = std::move(rebuilt[row]);
    }

    return compact_alignment(sorted_alignment(std::move(merged)));
}

Alignment progressive_align(
    const std::vector<Sequence>& sequences,
    const GuideTree& tree,
    const Scoring& scoring,
    bool use_gpu,
    int device) {
    if (sequences.empty()) {
        return {};
    }
    if (sequences.size() == 1 || tree.root < 0) {
        return make_singleton_alignment(sequences.front());
    }

    std::function<Alignment(int)> build = [&](int node_id) -> Alignment {
        const TreeNode& node = tree.nodes[static_cast<std::size_t>(node_id)];
        if (node.left < 0 || node.right < 0) {
            return make_singleton_alignment(sequences[static_cast<std::size_t>(node_id)]);
        }
        Alignment left = build(node.left);
        Alignment right = build(node.right);
        return align_profiles(left, right, scoring, use_gpu, device);
    };

    return build(tree.root);
}

long long sp_score(const Alignment& alignment, const Scoring& scoring) {
    if (alignment.rows.empty()) {
        return 0;
    }
    const std::size_t width = alignment.rows.front().bases.size();
    long long total = 0;
    for (std::size_t col = 0; col < width; ++col) {
        for (std::size_t i = 0; i < alignment.rows.size(); ++i) {
            for (std::size_t j = i + 1; j < alignment.rows.size(); ++j) {
                total += score_pair(alignment.rows[i].bases[col], alignment.rows[j].bases[col], scoring);
            }
        }
    }
    return total;
}

Alignment refine_alignment(
    const Alignment& initial,
    const GuideTree& tree,
    const Scoring& scoring,
    int iterations,
    bool use_gpu,
    int device) {
    Alignment current = initial;
    if (current.rows.size() <= 1 || iterations <= 0 || tree.nodes.empty()) {
        return current;
    }

    std::vector<int> node_order;
    for (std::size_t node = 0; node < tree.nodes.size(); ++node) {
        if (!tree.nodes[node].leaves.empty() && static_cast<int>(node) != tree.root) {
            if (tree.nodes[node].leaves.size() < current.rows.size()) {
                node_order.push_back(static_cast<int>(node));
            }
        }
    }

    std::sort(node_order.begin(), node_order.end(), [&](int lhs, int rhs) {
        const auto& left_node = tree.nodes[static_cast<std::size_t>(lhs)];
        const auto& right_node = tree.nodes[static_cast<std::size_t>(rhs)];
        if (left_node.leaves.size() != right_node.leaves.size()) {
            return left_node.leaves.size() < right_node.leaves.size();
        }
        return lhs < rhs;
    });

    for (int pass = 0; pass < iterations; ++pass) {
        bool changed = false;
        for (int node_id : node_order) {
            const auto& subset = tree.nodes[static_cast<std::size_t>(node_id)].leaves;
            Alignment left = extract_subset_alignment(current, subset);
            Alignment right = extract_complement_alignment(current, subset);
            if (left.rows.empty() || right.rows.empty()) {
                continue;
            }
            Alignment candidate = align_profiles(left, right, scoring, use_gpu, device);
            if (sp_score(candidate, scoring) > sp_score(current, scoring)) {
                current = std::move(candidate);
                changed = true;
            }
        }
        if (!changed) {
            break;
        }
    }

    return current;
}

Alignment run_pipeline(
    const std::vector<Sequence>& sequences,
    const Options& options) {
    if (sequences.empty()) {
        return {};
    }
    if (sequences.size() == 1) {
        return make_singleton_alignment(sequences.front());
    }

    bool use_gpu = options.use_gpu;
#ifdef MUSCLE_ENABLE_CUDA
    if (use_gpu && !cuda_backend_available(options.device)) {
        std::cerr << "[muscle] CUDA device " << options.device << " is unavailable, using CPU fallback\n";
        use_gpu = false;
    }
#else
    use_gpu = false;
#endif

    std::vector<double> raw_distances;
#ifdef MUSCLE_ENABLE_CUDA
    if (use_gpu) {
        try {
            raw_distances = build_distance_matrix_gpu(sequences, options.kmer, options.device);
        } catch (const std::exception& error) {
            std::cerr << "[muscle] CUDA distance matrix failed, falling back to CPU: " << error.what() << '\n';
            use_gpu = false;
        }
    }
#endif
    if (raw_distances.empty()) {
        raw_distances = build_distance_matrix_cpu(sequences, options.kmer);
    }

    GuideTree first_tree = build_upgma_tree(raw_distances, sequences.size());
    Alignment draft = progressive_align(sequences, first_tree, options.scoring, use_gpu, options.device);

    std::vector<Sequence> aligned_sequences = draft.rows;
    std::vector<double> refined_distances;
#ifdef MUSCLE_ENABLE_CUDA
    if (use_gpu) {
        try {
            refined_distances = build_distance_matrix_gpu(aligned_sequences, options.kmer, options.device);
        } catch (const std::exception& error) {
            std::cerr << "[muscle] CUDA refinement tree failed, falling back to CPU: " << error.what() << '\n';
            use_gpu = false;
        }
    }
#endif
    if (refined_distances.empty()) {
        refined_distances = build_distance_matrix_cpu(aligned_sequences, options.kmer);
    }

    GuideTree second_tree = build_upgma_tree(refined_distances, aligned_sequences.size());
    Alignment improved = progressive_align(sequences, second_tree, options.scoring, use_gpu, options.device);
    return refine_alignment(improved, second_tree, options.scoring, options.iterations, use_gpu, options.device);
}

}  // namespace muscle
