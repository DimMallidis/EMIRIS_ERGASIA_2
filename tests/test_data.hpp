#pragma once

#include "distance.hpp"
#include <random>

// random vectors with non negative coordinates that sum to 1, like the bag of visual words vectors
inline Matrix randomHistograms(int n, int dim, unsigned seed) {
    std::mt19937 rng(seed);
    std::uniform_real_distribution<float> uniform(0.0f, 1.0f);
    Matrix data(n, std::vector<float>(dim));
    for (auto& row : data) {
        float sum = 0.0f;
        for (float& x : row) {
            x = uniform(rng);
            sum += x;
        }
        for (float& x : row) {
            x /= sum;
        }
    }
    return data;
}

// fraction of the exact top k indices that also appear in the approximate result
inline double overlapWithExact(const std::vector<Neighbor>& approx, const std::vector<Neighbor>& exact) {
    if (exact.empty()) {
        return 1.0;
    }
    int common = 0;
    for (const Neighbor& e : exact) {
        for (const Neighbor& a : approx) {
            if (a.index == e.index) {
                ++common;
                break;
            }
        }
    }
    return static_cast<double>(common) / exact.size();
}
