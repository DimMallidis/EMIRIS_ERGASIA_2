#ifndef GEOMETRIC_EVALUATION_HPP
#define GEOMETRIC_EVALUATION_HPP

#include "ransac.hpp"           // RansacResult
#include <Eigen/Dense>          // Eigen::Matrix3d
#include <optional>
#include <string>
#include <vector>

// the result of one relevant pair like query I1 and an Ij image
// valid is false when Ij was not among the candidates, RANSAC failed, or a corner did not project to finite coordinates
// corner_error is only meaningful when valid is true, a failed pair never gets an error
struct PairEvaluation {
    int j = 0;                 // 2 to 6
    bool valid = false;
    double corner_error = 0.0; // in pixels of image j
};

// the summary of all relevant pairs of many queries, used to compute the final evaluation metrics
struct GeometricSummary {
    int pairs = 0;           // relevant pairs added, 5 per query, so 115 for 23 queries
    int valid = 0;           // pairs with a valid estimate
    int accurate1 = 0;       // valid pairs with corner error < 1 pixel
    int accurate3 = 0;       // valid pairs with corner error < 3 pixels
    int accurate5 = 0;       // valid pairs with corner error < 5 pixels
    double error_sum = 0.0;  // sum of the corner errors of the valid pairs

    void add(const PairEvaluation& pair);        // add pair to the summary
    double validRate() const;                    // valid / pairs, all pairs, valid or not, are in the denominator
    double accurateRate(double threshold) const; // accurate / pairs, the threshold options are 1,3,5 pixels
    std::optional<double> meanError() const;     // mean corner error of the valid pairs, empty if there are none, NA not 0
};

// reads the true H_1_j (or H_gt for ground truth) homography to see how the query image is actually transformed to the relevant one
// throws error if the file cannot be opened or does not contain exactly 9 finite numbers
Eigen::Matrix3d readGroundTruth(const std::string& path);

// average distance between where H_est and H_gt send the 4 corners of the query image, written into error
// returns false if a corner does not project to finite coordinates with H_est, then the estimate is not valid
// throws error if H_gt cannot project a corner, since the ground truth must always work
bool cornerError(const Eigen::Matrix3d& H_est, const Eigen::Matrix3d& H_gt, int width, int height, double& error);

// evaluates the 5 relevant pairs (I1 with every Ij) for one query
// candidate_ids and results are the top c candidates and their Ransac results, results[i] belongs to candidate_ids[i]
// always returns 5 entries for the 5 relevant pairs, but valid could be false
std::vector<PairEvaluation> evaluateQuery(const std::string& hp_path, const std::string& sequence_id,
                                          const std::vector<std::string>& candidate_ids,
                                          const std::vector<RansacResult>& results);

#endif
