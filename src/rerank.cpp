#include "rerank.hpp"
#include <algorithm>
#include <numeric>
#include <limits>

// stable sort, so equal candidates keep their original rank order
// invalid geometry counts as 0 inliers and infinite error
std::vector<std::size_t> rerankCandidates(const std::vector<CandidateVerification>& candidates, bool by_matches) {
    std::vector<std::size_t> order(candidates.size());
    std::iota(order.begin(), order.end(), 0);
    std::stable_sort(order.begin(), order.end(), [&](std::size_t a, std::size_t b) {
        const auto& x = candidates[a];
        const auto& y = candidates[b];
        if (by_matches) {
            if (x.match_count != y.match_count) {
                return x.match_count > y.match_count;
            }
        }
        else {
            std::size_t nx = x.geometry.valid ? x.geometry.inliers.size() : 0,
                        ny = y.geometry.valid ? y.geometry.inliers.size() : 0;
            if (nx != ny) {
                return nx > ny;
            }
            double ex = x.geometry.valid ? x.geometry.median_error
                                         : std::numeric_limits<double>::infinity();
            double ey = y.geometry.valid ? y.geometry.median_error
                                         : std::numeric_limits<double>::infinity();
            if (ex != ey) {
                return ex < ey;
            }
        }
        return x.original_rank < y.original_rank;
    });
    return order;
}
