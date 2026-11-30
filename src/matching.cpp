#include "matching.hpp"
#include <Eigen/Dense>
#include <algorithm>
#include <cmath>
#include <limits>
#include <stdexcept>

// every query descriptor is matched with its nearest descriptor of the image if the ratio test holds
// d1 < rho^2 * d2 on squared distances is the same as d1 / d2 < rho
std::vector<Correspondence> matchSift(const ImageFeatures& query, const ImageFeatures& image, double rho) {
    if (!std::isfinite(rho) || rho <= 0 || rho >= 1) {
        throw std::invalid_argument("Error: rho must be between 0 and 1");
    }
    if (query.points.size() != query.descriptors.size() || image.points.size() != image.descriptors.size()) {
        throw std::invalid_argument("Error: every descriptor must have one keypoint");
    }
    std::vector<Correspondence> matches;
    if (image.descriptors.size() < 2 || query.descriptors.empty()) {
        return matches;
    }
    // descriptors as matrices, squared distance = |q|^2 + |i|^2 - 2 q.i
    Eigen::MatrixXd Q(query.descriptors.size(), 128), I(128, image.descriptors.size());
    for (std::size_t i = 0; i < query.descriptors.size(); ++i) {
        for (int k = 0; k < 128; ++k) {
            Q(i, k) = query.descriptors[i][k];
        }
    }
    for (std::size_t i = 0; i < image.descriptors.size(); ++i) {
        for (int k = 0; k < 128; ++k) {
            I(k, i) = image.descriptors[i][k];
        }
    }
    Eigen::VectorXd query_norms = Q.rowwise().squaredNorm();
    Eigen::RowVectorXd image_norms = I.colwise().squaredNorm();
    std::vector<double> first(query.descriptors.size(), std::numeric_limits<double>::infinity()), second = first;
    std::vector<std::size_t> nearest(query.descriptors.size(), 0);
    // basic matrix multiplication computes dot products; 2-NN and Lowe are our own loops
    // blocking avoids allocating an entire quadratic descriptor distance matrix
    constexpr Eigen::Index block = 128;
    for (Eigen::Index offset = 0; offset < I.cols(); offset += block) {
        Eigen::Index count = std::min(block, I.cols() - offset);
        Eigen::MatrixXd dots = Q * I.middleCols(offset, count);
        for (Eigen::Index j = 0; j < count; ++j) {
            for (Eigen::Index q = 0; q < Q.rows(); ++q) {
                // the original SIFT float values are promoted to double before all arithmetic
                double distance = std::max(0.0, query_norms(q) + image_norms(offset + j) - 2 * dots(q, j));
                if (distance < first[q]) {
                    second[q] = first[q];
                    first[q] = distance;
                    nearest[q] = offset + j;
                }
                else if (distance < second[q]) {
                    second[q] = distance;
                }
            }
        }
    }
    for (std::size_t q = 0; q < query.descriptors.size(); ++q) {
        if (std::isfinite(first[q]) && std::isfinite(second[q]) && first[q] < rho * rho * second[q]) {
            matches.push_back({query.points[q], image.points[nearest[q]]});
        }
    }
    return matches;
}
