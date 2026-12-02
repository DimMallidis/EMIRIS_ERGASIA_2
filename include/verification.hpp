#ifndef VERIFICATION_HPP
#define VERIFICATION_HPP

#include "config.hpp"
#include "evaluation.hpp"
#include "geometric_evaluation.hpp"
#include "ransac.hpp"
#include "sift_features.hpp"
#include <random>
#include <string>
#include <vector>

// everything the geometric verification produces for one query
// match_counts[i] and ransac[i] belong to the i-th candidate of the query, in the order given by the index
struct VerifiedQuery {
    std::vector<size_t> match_counts; // accepted SIFT matches of each candidate
    std::vector<RansacResult> ransac; // RANSAC result of each candidate, valid = false when it failed
    double verification_ms = 0.0;     // time of the descriptor matching, RANSAC and reranking, without loading the features

    // the first 10 candidates after the reranking by RANSAC inliers, after_order[i] is the position of after_ids[i] in the original list
    std::vector<size_t> after_order;
    std::vector<std::string> after_ids;
    RankingMetrics after;             // metrics of after_ids
    RankingMetrics by_matches;        // metrics of the first 10 candidates ranked only by their number of SIFT matches

    // the 5 relevant pairs of the query, I1 with I2 to I6, a pair that was not verified is not valid
    std::vector<PairEvaluation> pairs;
};

// matches the SIFT features of the query with each of its retrieved candidates and runs RANSAC on every one of them
// cache_dir is where the SIFT features are cached, the rng is shared by all queries so the run is reproducible with the seed
VerifiedQuery verifyQuery(const Config& config, const QueryResult& result, const std::string& cache_dir,
                          cv::Ptr<cv::SIFT>& sift, std::mt19937& rng);

// the averages of many queries, used for the mean lines of the output file
struct VerifySummary {
    int queries = 0;                // number of queries
    int short_queries = 0;          // queries with fewer than C candidates
    RankingMetrics before;          // mean metrics of the ranking of the index, ap10 is the mAP@10
    RankingMetrics after;           // mean metrics after the reranking by RANSAC inliers
    RankingMetrics by_matches;      // mean metrics of the ranking by SIFT matches
    double candidate_ms = 0.0;      // average time of the retrieval of the candidates
    double verification_ms = 0.0;   // average time of the matching, RANSAC and reranking
    GeometricSummary geometry;      // the relevant pairs of all these queries together
};

// averages over the queries whose id starts with prefix ("" all, "i_" illumination, "v_" viewpoint)
// results[q] and verified[q] belong to the same query
VerifySummary summarizeVerified(const std::vector<QueryResult>& results, const std::vector<VerifiedQuery>& verified,
                                int candidates, const std::string& prefix = "");

#endif
