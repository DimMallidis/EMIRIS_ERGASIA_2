#include "sift_matching.hpp"
#include <limits>

// the distance is checked against the limit after every block of this many values
constexpr int BLOCK = 16;
static_assert(SIFT_DIMENSION % BLOCK == 0, "SIFT_DIMENSION must be a multiple of BLOCK");

// squared euclidean distance between two descriptors, the sum of the squared differences of their 128 values
// we skip sqrt, since the smaller distance is still smaller after squaring
// the sum only grows, so once it reaches limit the descriptor cannot be one of the two nearest and we stop early,
// the returned value is then only a part of the distance, but it is already >= limit, which is all the caller needs
static double squaredSiftDistance(const float* a, const float* b, double limit) {
    double distance = 0.0;
    for (int start = 0; start < SIFT_DIMENSION; start += BLOCK) {
        for (int i = start; i < start + BLOCK; ++i) {
            double diff = static_cast<double>(a[i]) - b[i];
            distance += diff * diff;
        }
        if (distance >= limit) {
            return distance;
        }
    }
    return distance;
}

// for each query keypoint, find the closest candidate keypoint by descriptor distance
// keep the pair only if the closest is clearly closer than the second closest (Lowe's ratio test)
std::vector<Correspondence> matchSift(const SiftFeatures& query, const SiftFeatures& candidate,
                                      double rho) {

    // if there are fewer than 2 candidate descriptors, we can't do Lowe's ratio test
    std::vector<Correspondence> matches;
    if (candidate.size() < 2) {
        return matches;
    }

    // at most one match per query keypoint
    // the distances are squared, so the test uses rho squared
    matches.reserve(query.size());
    double rho_squared = rho * rho;

    for (size_t q = 0; q < query.size(); ++q) {
        const float* query_descriptor = query.descriptor(q);

        // init the two smallest distances so far, and the position of the smallest
        double nearest = std::numeric_limits<double>::infinity();
        double second = std::numeric_limits<double>::infinity();
        size_t nearest_index = 0;

        // loop through all candidate descriptors, keeping the two smallest distances
        // a distance >= second changes neither of them, so second is the limit for stopping early
        for (size_t c = 0; c < candidate.size(); ++c) {
            double distance = squaredSiftDistance(query_descriptor, candidate.descriptor(c), second);
            if (distance < nearest) {
                second = nearest;
                nearest = distance;
                nearest_index = c;
            }
            else if (distance < second) {
                second = distance;
            }
        }

        // d1 < rho * d2 is equivalent to d1^2 < rho^2 * d2^2, which is what we compare since the distances are squared
        // the strict inequality also rejects a tie, including two identical descriptors
        if (nearest < rho_squared * second) {
            matches.push_back({query.points[q], candidate.points[nearest_index]});
        }
    }
    return matches;
}
