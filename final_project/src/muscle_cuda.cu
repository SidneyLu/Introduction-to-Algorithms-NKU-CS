#include "muscle.hpp"

#ifdef MUSCLE_ENABLE_CUDA

#include <cuda_runtime.h>

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <stdexcept>
#include <vector>

namespace muscle {
namespace {

constexpr std::size_t kAlphabet = kAlphabetSize;

[[noreturn]] void throw_cuda_error(const char* call, cudaError_t error) {
    throw std::runtime_error(std::string(call) + ": " + cudaGetErrorString(error));
}

void check(cudaError_t error, const char* call) {
    if (error != cudaSuccess) {
        throw_cuda_error(call, error);
    }
}

__global__ void distance_kernel(
    const std::uint64_t* fingerprints,
    double* distances,
    std::size_t n,
    std::size_t words_per_fingerprint) {
    const std::size_t i = static_cast<std::size_t>(blockIdx.y) * blockDim.y + threadIdx.y;
    const std::size_t j = static_cast<std::size_t>(blockIdx.x) * blockDim.x + threadIdx.x;
    if (i >= n || j >= n) {
        return;
    }
    if (j < i) {
        return;
    }
    if (i == j) {
        distances[i * n + j] = 0.0;
        return;
    }

    std::size_t intersection = 0;
    std::size_t uni = 0;
    for (std::size_t word = 0; word < words_per_fingerprint; ++word) {
        const std::uint64_t lhs = fingerprints[i * words_per_fingerprint + word];
        const std::uint64_t rhs = fingerprints[j * words_per_fingerprint + word];
        intersection += static_cast<std::size_t>(__popcll(lhs & rhs));
        uni += static_cast<std::size_t>(__popcll(lhs | rhs));
    }

    double distance = 0.0;
    if (uni != 0) {
        distance = 1.0 - static_cast<double>(intersection) / static_cast<double>(uni);
    }
    distances[i * n + j] = distance;
    distances[j * n + i] = distance;
}

__global__ void profile_score_kernel(
    const int* left_counts,
    const int* right_counts,
    long long* scores,
    std::size_t left_columns,
    std::size_t right_columns,
    int match_score,
    int mismatch_score) {
    const std::size_t i = static_cast<std::size_t>(blockIdx.y) * blockDim.y + threadIdx.y;
    const std::size_t j = static_cast<std::size_t>(blockIdx.x) * blockDim.x + threadIdx.x;
    if (i >= left_columns || j >= right_columns) {
        return;
    }

    long long score = 0;
    for (std::size_t a = 0; a < kAlphabet; ++a) {
        for (std::size_t b = 0; b < kAlphabet; ++b) {
            const int lhs = left_counts[i * kAlphabet + a];
            const int rhs = right_counts[j * kAlphabet + b];
            int sub = 0;
            if (a < 4 && b < 4) {
                sub = (a == b) ? match_score : mismatch_score;
            }
            score += static_cast<long long>(lhs) * static_cast<long long>(rhs) * static_cast<long long>(sub);
        }
    }
    scores[i * right_columns + j] = score;
}

std::vector<std::uint64_t> fingerprints_to_host(const std::vector<Sequence>& sequences, int kmer) {
    std::vector<std::uint64_t> packed;
    packed.reserve(sequences.size() * kFingerprintWords);
    for (const auto& sequence : sequences) {
        const auto words = build_fingerprint_words(sequence.bases, kmer);
        packed.insert(packed.end(), words.begin(), words.end());
    }
    return packed;
}

std::vector<int> counts_to_host(const ProfileColumns& columns) {
    std::vector<int> packed;
    packed.reserve(columns.counts.size() * kAlphabet);
    for (const auto& column : columns.counts) {
        for (int value : column) {
            packed.push_back(value);
        }
    }
    return packed;
}

}  // namespace

bool cuda_backend_available(int device) {
    int device_count = 0;
    if (cudaGetDeviceCount(&device_count) != cudaSuccess) {
        return false;
    }
    if (device < 0 || device >= device_count) {
        return false;
    }
    cudaDeviceProp prop{};
    return cudaGetDeviceProperties(&prop, device) == cudaSuccess;
}

std::vector<double> build_distance_matrix_gpu(
    const std::vector<Sequence>& sequences,
    int kmer,
    int device) {
    if (sequences.empty()) {
        return {};
    }

    check(cudaSetDevice(device), "cudaSetDevice");

    const std::size_t n = sequences.size();
    const std::vector<std::uint64_t> host_fingerprints = fingerprints_to_host(sequences, kmer);
    std::vector<std::uint64_t> fingerprints = host_fingerprints;
    std::vector<double> distances(n * n, 0.0);

    std::uint64_t* device_fingerprints = nullptr;
    double* device_distances = nullptr;
    const std::size_t bytes_fp = fingerprints.size() * sizeof(std::uint64_t);
    const std::size_t bytes_dist = distances.size() * sizeof(double);
    check(cudaMalloc(reinterpret_cast<void**>(&device_fingerprints), bytes_fp), "cudaMalloc fingerprints");
    check(cudaMalloc(reinterpret_cast<void**>(&device_distances), bytes_dist), "cudaMalloc distances");
    check(cudaMemcpy(device_fingerprints, fingerprints.data(), bytes_fp, cudaMemcpyHostToDevice), "cudaMemcpy fp h2d");

    dim3 block(16, 16);
    dim3 grid(static_cast<unsigned int>((n + block.x - 1) / block.x),
              static_cast<unsigned int>((n + block.y - 1) / block.y));
    distance_kernel<<<grid, block>>>(device_fingerprints, device_distances, n, kFingerprintWords);
    check(cudaGetLastError(), "distance_kernel");
    check(cudaMemcpy(distances.data(), device_distances, bytes_dist, cudaMemcpyDeviceToHost), "cudaMemcpy dist d2h");

    cudaFree(device_fingerprints);
    cudaFree(device_distances);
    return distances;
}

std::vector<long long> build_profile_score_matrix_gpu(
    const ProfileColumns& left,
    const ProfileColumns& right,
    const Scoring& scoring,
    int device) {
    if (left.counts.empty() || right.counts.empty()) {
        return {};
    }

    check(cudaSetDevice(device), "cudaSetDevice");

    const std::size_t left_columns = left.counts.size();
    const std::size_t right_columns = right.counts.size();
    const std::vector<int> left_host = counts_to_host(left);
    const std::vector<int> right_host = counts_to_host(right);
    std::vector<long long> scores(left_columns * right_columns, 0);

    int* device_left = nullptr;
    int* device_right = nullptr;
    long long* device_scores = nullptr;
    check(cudaMalloc(reinterpret_cast<void**>(&device_left), left_host.size() * sizeof(int)), "cudaMalloc left counts");
    check(cudaMalloc(reinterpret_cast<void**>(&device_right), right_host.size() * sizeof(int)), "cudaMalloc right counts");
    check(cudaMalloc(reinterpret_cast<void**>(&device_scores), scores.size() * sizeof(long long)), "cudaMalloc profile scores");
    check(cudaMemcpy(device_left, left_host.data(), left_host.size() * sizeof(int), cudaMemcpyHostToDevice), "cudaMemcpy left h2d");
    check(cudaMemcpy(device_right, right_host.data(), right_host.size() * sizeof(int), cudaMemcpyHostToDevice), "cudaMemcpy right h2d");

    dim3 block(16, 16);
    dim3 grid(static_cast<unsigned int>((right_columns + block.x - 1) / block.x),
              static_cast<unsigned int>((left_columns + block.y - 1) / block.y));
    profile_score_kernel<<<grid, block>>>(
        device_left,
        device_right,
        device_scores,
        left_columns,
        right_columns,
        scoring.match,
        scoring.mismatch);
    check(cudaGetLastError(), "profile_score_kernel");
    check(cudaMemcpy(scores.data(), device_scores, scores.size() * sizeof(long long), cudaMemcpyDeviceToHost), "cudaMemcpy profile d2h");

    cudaFree(device_left);
    cudaFree(device_right);
    cudaFree(device_scores);
    return scores;
}

}  // namespace muscle

#endif  // MUSCLE_ENABLE_CUDA
