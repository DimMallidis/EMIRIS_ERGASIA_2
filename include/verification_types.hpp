#pragma once

#include "ransac.hpp"
#include <array>
#include <cstddef>
#include <optional>
#include <string>
#include <vector>

// original SIFT descriptor, 128 floats
using Descriptor = std::array<float, 128>;

// positions and original descriptors have the same row order
struct ImageFeatures {
    std::string id;
    int width = 0;
    int height = 0;
    std::vector<Point> points;
    std::vector<Descriptor> descriptors;
};

// everything measured for one candidate image of one query
// original_rank is the position in the first retrieval, corner_error is set only for relevant images and is never used for ranking
struct CandidateVerification {
    std::string image_id;
    std::size_t original_rank = 0;
    std::size_t match_count = 0;
    RansacResult geometry;
    std::optional<double> corner_error;
};

// Recall@5, Recall@10 and AP@10 of one ranking
struct RetrievalMetrics {
    double recall5 = 0.0;
    double recall10 = 0.0;
    double ap10 = 0.0;
};

// rankings before verification, by match count and after verification, with their metrics and times of one query
struct VerificationQueryResult {
    std::string sequence_id;
    std::vector<CandidateVerification> candidates;
    std::vector<std::string> before_ids;
    std::vector<std::string> matches_ids;
    std::vector<std::string> after_ids;
    RetrievalMetrics before, matches, after;
    double candidate_time_ms = 0.0;
    double verification_time_ms = 0.0;
};

// means over a group of queries, the pair counts use the five relevant images of every query as denominator
struct VerificationSummary {
    int queries = 0;
    int short_queries = 0;
    RetrievalMetrics before, matches, after;
    double candidate_time_ms = 0.0;
    double verification_time_ms = 0.0;
    int valid_pairs = 0;
    int accurate1_pairs = 0;
    int accurate3_pairs = 0;
    int accurate5_pairs = 0;
    std::optional<double> mean_corner_error;
};
