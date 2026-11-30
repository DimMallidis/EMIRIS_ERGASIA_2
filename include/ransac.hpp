#ifndef RANSAC_HPP
#define RANSAC_HPP

#include "homography.hpp"
#include <random>
#include <vector>

// the RANSAC parameters, user inputs with -tau, -T, -p and -adaptive
struct RansacParams {
    double tau;         // -tau, threshold for the reprojection error to consider a match an inlier
    int max_trials;     // -T, the most trials RANSAC is allowed to run
    double confidence;  // -p, the probability of picking at least one sample with 4 correct pairs
    bool adaptive;      // -adaptive, if true, the trial limit is lowered as better hypotheses are found
};

// the struct Ransac returns for a pair of images
// if it fails then valid is false, H is meaningless and the inliers vector is empty, so basically we have 0 inliers
struct RansacResult {
    bool valid = false;
    Eigen::Matrix3d H = Eigen::Matrix3d::Identity(); // final H built from the inliers of the best trial, initialized as the identity matrix
    std::vector<int> inliers;                        // the positions in the matches vector of the inliers
    std::vector<double> errors;                      // reprojection errors of all matches for final H
    double median_error = 0.0;                       // median reprojection error of the final inliers, we use this in case of a tie in the number of inliers, median means we sort and pick the middle one
    int trials = 0;                                  // how many trials actually ran
};

// estimates homography H that for each match sends the query point to the candidate point
// the 4 points of each trial are chosen with rng, so results are reproducable with a seed
RansacResult estimateRansac(const std::vector<Correspondence>& matches, const RansacParams& params, std::mt19937& rng);

#endif
