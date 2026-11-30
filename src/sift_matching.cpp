#include "sift_matching.hpp"
#include <limits>

// compare the original 128 values of the two descriptors
// accumulate in double and keep the squared distance to avoid a sqrt for each pair
static double squaredSiftDistance(const std::vector<float>& a, const std::vector<float>& b) {
    double distance = 0.0;
    for (int i = 0; i < SIFT_DIMENSION; ++i) {
        double diff = static_cast<double>(a[i]) - b[i];
        distance += diff * diff;
    }
    return distance;
}

std::vector<Correspondence> matchSift(const SiftFeatures& query, const SiftFeatures& candidate,
                                      double rho) {
    std::vector<Correspondence> matches;
    if (candidate.descriptors.size() < 2) {
        return matches; // Lowe's test needs two candidate descriptors
    }
    matches.reserve(query.descriptors.size());
    double rho_squared = rho * rho;

    for (size_t q = 0; q < query.descriptors.size(); ++q) {
        double nearest = std::numeric_limits<double>::infinity();
        double second = std::numeric_limits<double>::infinity();
        size_t nearest_index = 0;

        // scan all the descriptors of this candidate image, keeping the two smallest distances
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

        // d1 < rho * d2 is equivalent to D1 < rho^2 * D2 for squared distances
        // the strict inequality also rejects a tie, including two identical descriptors
        if (nearest < rho_squared * second) {
            matches.push_back({query.points[q], candidate.points[nearest_index]});
        }
    }
    return matches;
}
