#include "sift_matching.hpp"
#include <limits>

// squared euclidean distance between two descriptors, the sum of the squared differences of their 128 values
// we skip sqrt, since the smaller distance is still smaller after squaring
static double squaredSiftDistance(const std::vector<float>& a, const std::vector<float>& b) {
    double distance = 0.0;
    for (int i = 0; i < SIFT_DIMENSION; ++i) {
        double diff = static_cast<double>(a[i]) - b[i];
        distance += diff * diff;
    }
    return distance;
}

// for each query keypoint, find the closest candidate keypoint by descriptor distance
// keep the pair only if the closest is clearly closer than the second closest (Lowe's ratio test)
std::vector<Correspondence> matchSift(const SiftFeatures& query, const SiftFeatures& candidate,
                                      double rho) {

    // if there are fewer than 2 candidate descriptors, we can't do Lowe's ratio test
    std::vector<Correspondence> matches;
    if (candidate.descriptors.size() < 2) {
        return matches;
    }

    // at most one match per query keypoint
    // the distances are squared, so the test uses rho squared
    matches.reserve(query.descriptors.size());
    double rho_squared = rho * rho;

    for (size_t q = 0; q < query.descriptors.size(); ++q) {

        // init the two smallest distances so far, and the position of the smallest
        double nearest = std::numeric_limits<double>::infinity();
        double second = std::numeric_limits<double>::infinity();
        size_t nearest_index = 0;

        // loop through all candidate descriptors, keeping the two smallest distances
        for (size_t c = 0; c < candidate.descriptors.size(); ++c) {
            double distance = squaredSiftDistance(query.descriptors[q], candidate.descriptors[c]);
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
