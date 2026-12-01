#include "geometric_evaluation.hpp"
#include "homography.hpp" // projectPoint
#include "metrics.hpp"
#include <algorithm>
#include <cmath>
#include <filesystem>
#include <fstream>
#include <opencv2/imgcodecs.hpp>
#include <stdexcept>

namespace fs = std::filesystem;

// a valid pair adds its corner error, a failed pair only counts in the denominator
void GeometricSummary::add(const PairEvaluation& pair) {
    ++pairs;
    if (!pair.valid) {
        return;
    }
    ++valid;
    error_sum += pair.corner_error;
    if (pair.corner_error < 1.0) {
        ++accurate1;
    }
    if (pair.corner_error < 3.0) {
        ++accurate3;
    }
    if (pair.corner_error < 5.0) {
        ++accurate5;
    }
}

double GeometricSummary::validRate() const {
    return pairs == 0 ? 0.0 : static_cast<double>(valid) / pairs;
}

double GeometricSummary::accurateRate(double threshold) const {
    if (pairs == 0) {
        return 0.0;
    }
    int count = 0;
    if (threshold == 1.0) {
        count = accurate1;
    }
    else if (threshold == 3.0) {
        count = accurate3;
    }
    else if (threshold == 5.0) {
        count = accurate5;
    }
    else {
        throw std::invalid_argument("Error: accurate rate is only counted for 1, 3 and 5 pixels");
    }
    return static_cast<double>(count) / pairs;
}

// the mean is taken only over the valid pairs, with no valid pair there is no mean
std::optional<double> GeometricSummary::meanError() const {
    if (valid == 0) {
        return std::nullopt;
    }
    return error_sum / valid;
}

// reads the ground truth H or stops with an error if the file cannot be opened or does not contain exactly 9 finite numbers
Eigen::Matrix3d readGroundTruth(const std::string& path) {
    std::ifstream file(path);
    if (!file.is_open()) {
        throw std::runtime_error("Error: could not open ground truth homography " + path);
    }

    // 9 numbers, row by row
    Eigen::Matrix3d H;
    for (int r = 0; r < 3; ++r) {
        for (int c = 0; c < 3; ++c) {
            if (!(file >> H(r, c)) || !std::isfinite(H(r, c))) {
                throw std::runtime_error("Error: ground truth homography " + path + " must contain 9 finite numbers");
            }
        }
    }

    // anything after the 9 numbers means the file is not what we expect
    std::string extra;
    if (file >> extra) {
        throw std::runtime_error("Error: ground truth homography " + path + " has more than 9 numbers");
    }
    return H;
}

// the 4 corners of an image, as the centers of its corner pixels, the same convention as the SIFT keypoints
static void imageCorners(int width, int height, Point (&corners)[4]) {
    double right = static_cast<double>(width - 1);
    double bottom = static_cast<double>(height - 1);
    corners[0] = {0.0, 0.0};
    corners[1] = {right, 0.0};
    corners[2] = {right, bottom};
    corners[3] = {0.0, bottom};
}

bool cornerError(const Eigen::Matrix3d& H_est, const Eigen::Matrix3d& H_gt, int width, int height, double& error) {
    Point corners[4];
    imageCorners(width, height, corners);

    double sum = 0.0;
    for (const Point& corner : corners) {
        Point estimated;
        Point truth;

        // a corner that our H cannot project to finite coordinates makes the estimate not valid
        if (!projectPoint(H_est, corner, estimated)) {
            return false;
        }
        if (!projectPoint(H_gt, corner, truth)) {
            throw std::runtime_error("Error: the ground truth homography cannot project a corner of the image");
        }
        double dx = estimated.x - truth.x;
        double dy = estimated.y - truth.y;
        sum += std::sqrt(dx * dx + dy * dy);
    }
    error = sum / 4.0;
    return true;
}

// width and height of an image, read only when a corner error is needed
static void readImageSize(const std::string& path, int& width, int& height) {
    cv::Mat image = cv::imread(path, cv::IMREAD_GRAYSCALE);
    if (image.empty()) {
        throw std::runtime_error("Error: could not read image " + path);
    }
    width = image.cols;
    height = image.rows;
}

// evaluates the 5 relevant pairs (I1 with every Ij) for one query
// candidate_ids and results are the top c candidates and their Ransac results, results[i] belongs to candidate_ids[i]
// always returns 5 entries for the 5 relevant pairs, but valid could be false
std::vector<PairEvaluation> evaluateQuery(const std::string& hp_path, const std::string& sequence_id,
                                          const std::vector<std::string>& candidate_ids,
                                          const std::vector<RansacResult>& results) {

    // check that every candidate has a ransac result
    if (candidate_ids.size() != results.size()) {
        throw std::invalid_argument("Error: every candidate must have exactly one RANSAC result");
    }

    // get path to sequence of images
    fs::path sequence = fs::path(hp_path) / sequence_id;

    // init variables to read the size of the query image only once
    int width = 0;
    int height = 0;
    bool size_known = false;

    // loop through the 5 relevant pairs
    std::vector<PairEvaluation> pairs;
    pairs.reserve(RELEVANT_PER_QUERY);
    for (int j = 2; j <= 1 + RELEVANT_PER_QUERY; ++j) {
        PairEvaluation pair;
        pair.j = j;

        // find Ij among the candidates, if it is not there the pair failed
        std::string id = sequence_id + "/" + std::to_string(j);
        auto found = std::find(candidate_ids.begin(), candidate_ids.end(), id);
        if (found == candidate_ids.end()) {
            pairs.push_back(pair);
            continue;
        }

        // RANSAC failed for Ij, the pair failed
        const RansacResult& result = results[found - candidate_ids.begin()];
        if (!result.valid) {
            pairs.push_back(pair);
            continue;
        }

        // the corners belong to the query image I1, its size is read once per query
        if (!size_known) {
            readImageSize((sequence / "1.ppm").string(), width, height);
            size_known = true;
        }

        // get ground truth and calculate the corner error
        Eigen::Matrix3d H_gt = readGroundTruth((sequence / ("H_1_" + std::to_string(j))).string());
        pair.valid = cornerError(result.H, H_gt, width, height, pair.corner_error);
        if (!pair.valid) {
            pair.corner_error = 0.0;
        }
        pairs.push_back(pair);
    }
    return pairs;
}
