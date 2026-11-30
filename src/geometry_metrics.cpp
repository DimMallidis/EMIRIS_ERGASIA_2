#include "geometry_metrics.hpp"
#include "homography.hpp"
#include <cmath>
#include <fstream>
#include <stdexcept>

Eigen::Matrix3d readGroundTruth(const std::filesystem::path& file) {
    std::ifstream in(file);
    Eigen::Matrix3d H;
    for (int i = 0; i < 3; ++i) {
        for (int j = 0; j < 3; ++j) {
            if (!(in >> H(i, j))) {
                throw std::runtime_error("Error: invalid ground truth " + file.string());
            }
        }
    }
    if (!isValidHomography(H)) {
        throw std::runtime_error("Error: invalid ground truth matrix " + file.string());
    }
    return H;
}

// corners of the image in pixel coordinates
static std::array<Point, 4> corners(int width, int height) {
    return {{{0, 0}, {double(width - 1), 0}, {double(width - 1), double(height - 1)}, {0, double(height - 1)}}};
}

bool finiteImageCorners(const Eigen::Matrix3d& H, int width, int height) {
    if (width <= 0 || height <= 0) {
        return false;
    }
    for (Point p : corners(width, height)) {
        Point projected;
        if (!projectPoint(H, p, projected)) {
            return false;
        }
    }
    return true;
}

// mean of the four corner distances
std::optional<double> cornerError(const Eigen::Matrix3d& H, const Eigen::Matrix3d& truth, int width, int height) {
    if (width <= 0 || height <= 0) {
        return {};
    }
    double sum = 0;
    for (Point p : corners(width, height)) {
        Point a, b;
        if (!projectPoint(H, p, a) || !projectPoint(truth, p, b)) {
            return {};
        }
        sum += std::hypot(a.x - b.x, a.y - b.y) / 4;
    }
    if (!std::isfinite(sum)) {
        return {};
    }
    return sum;
}
