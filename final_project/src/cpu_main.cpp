#include "muscle.hpp"

#include <fstream>
#include <iostream>
#include <stdexcept>

namespace {

void print_help() {
    std::cout
        << "Usage: muscle_cpu [options] [input.fasta]\n"
        << "\n"
        << "Options:\n"
        << "  -i, --input PATH       Read sequences from PATH\n"
        << "  -o, --output PATH      Write aligned FASTA to PATH\n"
        << "      --kmer N          K-mer size used for guide tree distances\n"
        << "      --iterations N    Refinement iterations\n"
        << "      --match N         Match score (default 2)\n"
        << "      --mismatch N      Mismatch score (default -1)\n"
        << "      --gap-open N      Gap open penalty (default -5)\n"
        << "      --gap-extend N    Gap extend penalty (default -1)\n"
        << "      --cpu             Force CPU execution\n"
        << "      --gpu             Accepted for CLI compatibility; ignored by CPU build\n"
        << "      --device N        CUDA device index (ignored by CPU build)\n"
        << "  -h, --help            Show this help message\n";
}

}  // namespace

int main(int argc, char** argv) {
    try {
        std::ios::sync_with_stdio(false);
        std::cin.tie(nullptr);

        muscle::Options options = muscle::parse_options(argc, argv, false);
        if (options.help) {
            print_help();
            return 0;
        }
        if (options.use_gpu) {
            std::cerr << "[muscle] CPU binary ignores --gpu and will run on CPU.\n";
        }

        std::ifstream input_file;
        std::istream* input = &std::cin;
        if (!options.input_path.empty()) {
            input_file.open(options.input_path);
            if (!input_file) {
                throw std::runtime_error("Failed to open input file: " + options.input_path);
            }
            input = &input_file;
        }

        const std::vector<muscle::Sequence> sequences = muscle::read_fasta(*input);
        if (sequences.empty()) {
            throw std::runtime_error("No FASTA sequences found in input");
        }

        const muscle::Alignment alignment = muscle::run_pipeline(sequences, options);

        std::ofstream output_file;
        std::ostream* output = &std::cout;
        if (!options.output_path.empty()) {
            output_file.open(options.output_path);
            if (!output_file) {
                throw std::runtime_error("Failed to open output file: " + options.output_path);
            }
            output = &output_file;
        }

        muscle::write_fasta(alignment, *output);
        return 0;
    } catch (const std::exception& error) {
        std::cerr << "[muscle] " << error.what() << '\n';
        return 1;
    }
}

