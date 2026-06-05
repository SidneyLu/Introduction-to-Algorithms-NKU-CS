#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <iosfwd>
#include <string>
#include <string_view>
#include <vector>

namespace muscle {

constexpr std::size_t kFingerprintWords = 32;
constexpr std::size_t kAlphabetSize = 5;

struct Sequence {
    std::string name;
    std::string bases;
    std::size_t original_index = 0;
};

struct Scoring {
    int match = 2;
    int mismatch = -1;
    int gap_open = -5;
    int gap_extend = -1;
};

struct Options {
    std::string input_path;
    std::string output_path;
    int kmer = 5;
    int iterations = 3;
    int device = 0;
    bool use_gpu = false;
    bool help = false;
    Scoring scoring{};
};

struct Alignment {
    std::vector<Sequence> rows;
};

struct ProfileColumns {
    std::vector<std::array<int, kAlphabetSize>> counts;
    std::size_t sequence_count = 0;
};

struct TreeNode {
    int left = -1;
    int right = -1;
    double height = 0.0;
    std::vector<int> leaves;
};

struct GuideTree {
    std::vector<TreeNode> nodes;
    int root = -1;
};

Options parse_options(int argc, char** argv, bool default_gpu);
std::vector<Sequence> read_fasta(std::istream& input);
void write_fasta(const Alignment& alignment, std::ostream& output);
std::string normalize_sequence(std::string_view text);

std::vector<std::uint64_t> build_fingerprint_words(const std::string& sequence, int kmer);
std::vector<double> build_distance_matrix_cpu(const std::vector<Sequence>& sequences, int kmer);
GuideTree build_upgma_tree(const std::vector<double>& distances, std::size_t n);

ProfileColumns build_profile_columns(const Alignment& alignment);
std::vector<long long> build_profile_score_matrix_cpu(
    const ProfileColumns& left,
    const ProfileColumns& right,
    const Scoring& scoring);

Alignment align_profiles(
    const Alignment& left,
    const Alignment& right,
    const Scoring& scoring,
    bool use_gpu,
    int device);

Alignment progressive_align(
    const std::vector<Sequence>& sequences,
    const GuideTree& tree,
    const Scoring& scoring,
    bool use_gpu,
    int device);

Alignment refine_alignment(
    const Alignment& initial,
    const GuideTree& tree,
    const Scoring& scoring,
    int iterations,
    bool use_gpu,
    int device);

Alignment run_pipeline(
    const std::vector<Sequence>& sequences,
    const Options& options);

long long sp_score(const Alignment& alignment, const Scoring& scoring);

#ifdef MUSCLE_ENABLE_CUDA
bool cuda_backend_available(int device);
std::vector<double> build_distance_matrix_gpu(
    const std::vector<Sequence>& sequences,
    int kmer,
    int device);
std::vector<long long> build_profile_score_matrix_gpu(
    const ProfileColumns& left,
    const ProfileColumns& right,
    const Scoring& scoring,
    int device);
#endif

}  // namespace muscle

