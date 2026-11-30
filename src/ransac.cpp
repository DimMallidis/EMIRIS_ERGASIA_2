#include "ransac.hpp"
#include <algorithm>
#include <cmath>
#include <limits>

// pick 4 different random positions out of n matches
// the randomness is fair since we create a die with n sides and roll it with rng
// a position that was already picked is drawn again, so no repeats
// we demand an array of 4 ints and fill it with the positions
static void sampleFour(int n, std::mt19937& rng, int (&sample)[4]) {

    // make a n faced die
    std::uniform_int_distribution<int> pick(0, n - 1);

    // roll 4 times, if a position was already picked, roll again
    for (int i = 0; i < 4; ++i) {
        bool repeated = true;
        while (repeated) {
            sample[i] = pick(rng);
            repeated = false;
            for (int j = 0; j < i; ++j) {
                if (sample[j] == sample[i]) {
                    repeated = true;
                }
            }
        }
    }
}

// median (διάμεσος) of the values, used to calc the median reprojection error of the inliers
// we sort the values and pick the middle one, or average the two middle ones if there is an even number of them
// if there are no values (no inliers) we return +inf so an empty inliers set wont win a tie
static double median(std::vector<double> values) {

    // if no values, meaning no inliers, return +inf
    if (values.empty()) {
        return std::numeric_limits<double>::infinity();
    }

    // sort the values, pick the middle one if its an odd count or average the two middle ones if its an even count
    std::sort(values.begin(), values.end());
    std::size_t middle = values.size() / 2;
    if (values.size() % 2 == 1) {
        return values[middle];
    }
    return (values[middle - 1] + values[middle]) / 2.0;
}

// given a homography H, check the reprojection error of all matches and return the median error of the inliers
static double scoreHypothesis(const Eigen::Matrix3d& H, const std::vector<Correspondence>& matches, double tau,
                              std::vector<int>& inliers, std::vector<double>& errors) {

    // reset the output vectors
    inliers.clear();
    errors.assign(matches.size(), 0.0);

    // check the reprojection error of all matches, if it is below tau then it is an inlier, so store pos and error
    std::vector<double> inlier_errors;
    for (std::size_t i = 0; i < matches.size(); ++i) {
        errors[i] = reprojectionError(H, matches[i]);
        if (errors[i] < tau) {
            inliers.push_back(static_cast<int>(i));
            inlier_errors.push_back(errors[i]);
        }
    }

    // return the median error of the inliers
    return median(inlier_errors);
}

// this function compares two hypotheses, the one with more inliers is better
// if they have the same number of inliers, the one with the lower median reprojection error is better
// on a complete tie, returns false, meaning use the hypothesis we already have
static bool isBetter(int count, double median_error, int best_count, double best_median) {
    if (count != best_count) {
        return count > best_count;
    }
    return median_error < best_median;
}

// for w = 0 the limit is not lowered, since the denominator would be log(1) = 0, meaning division by zero
// for w = 1 its handled by the caller, which stops the trials and goes straight to refit since we got the best hypothesis possible, all matches are inliers
// for the inbetween values, we adaptively adjust the trial limit
// we use log1p(x) which is more accurate than log(1+x) for small x
static int adaptiveLimit(int best_count, int M, double p, int limit) {

    // if we have no inliers, dont lower the limit
    if (best_count == 0) {
        return limit;
    }

    // w = (best count of inliers yet) / (total number of matches)
    // also calculate t_new, the new number of needed trials, use ceil to definitely have enough trials
    double w = static_cast<double>(best_count) / static_cast<double>(M);
    double t_new = std::ceil(std::log1p(-p) / std::log1p(-std::pow(w, 4)));

    // if we learn that we need fewer trials than the current limit, lower the limit, otherwise keep it as is
    // we first compare t_new with the limit cast to double because it could be huge
    // only if it is smaller than the limit, we cast it to int and return it
    if (t_new < static_cast<double>(limit)) {
        return static_cast<int>(t_new);
    }
    return limit;
}

// main Ransac function
RansacResult estimateRansac(const std::vector<Correspondence>& matches, const RansacParams& params, std::mt19937& rng) {

    // struct to fill and return
    RansacResult result;

    // we need at least 4 matches to estimate an H, otherwise ransac fails
    int M = static_cast<int>(matches.size());
    if (M < 4) {
        return result;
    }

    // keep track of the best hypothesis so far
    // initialize the values to be compared with
    int best_count = -1;
    double best_median = std::numeric_limits<double>::infinity();
    std::vector<int> best_inliers;

    // these are reused in every trial
    std::vector<int> inliers;
    std::vector<double> errors;
    std::vector<Correspondence> sample(4);
    int positions[4];

    // start the trials, stop if we hit the limit
    int limit = params.max_trials;
    for (int t = 1; t <= params.max_trials; ++t) {
        if (t > limit) {
            break;
        }
        result.trials = t;

        // sample the 4 pairs which are the least needed to estimate an H
        sampleFour(M, rng, positions);
        for (int i = 0; i < 4; ++i) {
            sample[i] = matches[positions[i]];
        }

        // if a sample is degenerate, we skip it but still count it as a trial
        if (isDegenerateSample(sample)) {
            continue;
        }

        // homography from the 4 pairs, skipped if it is not valid
        Eigen::Matrix3d H;
        if (!estimateHomography(sample, H)) {
            continue;
        }

        // score the H we just estimated and check if its better than the best one we have so far
        double median_error = scoreHypothesis(H, matches, params.tau, inliers, errors);
        int count = static_cast<int>(inliers.size());
        if (isBetter(count, median_error, best_count, best_median)) {
            best_count = count;
            best_median = median_error;
            best_inliers = inliers;

            if (params.adaptive) {
                
                // in the case w = 1, meaning all matches are inliers, we stop the loop and go straight to refit, since we got the best hypothesis possible
                if (best_count == M) {
                    break;
                }

                // since we are using the adaptive option, we lower the limit of trials if we can
                limit = adaptiveLimit(best_count, M, params.confidence, limit);
            }
        }
    }

    // check before refitting if we have at least 4 inliers, otherwise ransac fails
    // this checks if a valid hypothesis was found and if there are sufficient inliers
    if (best_count < 4) {
        return result;
    }

    // refit the homography using all the inliers of the best hypothesis
    std::vector<Correspondence> best_matches;
    for (int i : best_inliers) {
        best_matches.push_back(matches[i]);
    }
    Eigen::Matrix3d H_refit;
    if (!estimateHomography(best_matches, H_refit)) {
        return result;
    }

    // check all matches again under the new homography, to get final inliers and errors
    double final_median = scoreHypothesis(H_refit, matches, params.tau, inliers, errors);

    // make sure we have at least 4 inliers after the refit, otherwise ransac fails
    if (inliers.size() < 4) {
        return result;
    }

    // fill the result struct and return it
    result.valid = true;
    result.H = H_refit;
    result.inliers = inliers;
    result.errors = errors;
    result.median_error = final_median;
    return result;
}
