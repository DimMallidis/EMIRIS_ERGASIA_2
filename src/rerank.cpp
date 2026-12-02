#include "rerank.hpp"
#include <algorithm>
#include <numeric>

// a list of positions 0, 1, ..., n - 1, which is the original order of the candidates
static std::vector<std::size_t> originalOrder(std::size_t n) {
    std::vector<std::size_t> order(n);
    std::iota(order.begin(), order.end(), 0);
    return order;
}

// ranks the candidates by RANSAC inliers, more inliers first
std::vector<std::size_t> rerankByInliers(const std::vector<RansacResult>& results) {
    std::vector<std::size_t> order = originalOrder(results.size());

    // stable_sort keeps the original order of candidates that are equal for the comparison, which is our last tie breaker
    // we compare only valid results, a failed one has 0 inliers and its median error would be meaningless
    std::stable_sort(order.begin(), order.end(), [&results](std::size_t a, std::size_t b) {
        std::size_t inliers_a = results[a].valid ? results[a].inliers.size() : 0;
        std::size_t inliers_b = results[b].valid ? results[b].inliers.size() : 0;

        // more inliers first
        if (inliers_a != inliers_b) {
            return inliers_a > inliers_b;
        }

        // same inliers, if both failed they are equal, if both are valid the lower median error first
        // a valid result always has at least 4 inliers, so a valid and a failed result never get here together
        if (results[a].valid && results[b].valid) {
            return results[a].median_error < results[b].median_error;
        }
        return false;
    });
    return order;
}

// ranks the candidates by the number of accepted SIFT matches, more matches first
std::vector<std::size_t> rerankByMatches(const std::vector<std::size_t>& counts) {
    std::vector<std::size_t> order = originalOrder(counts.size());

    // equal counts keep their original order since the sort is stable
    std::stable_sort(order.begin(), order.end(), [&counts](std::size_t a, std::size_t b) {
        return counts[a] > counts[b];
    });
    return order;
}
