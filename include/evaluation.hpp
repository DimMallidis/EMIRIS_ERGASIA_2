#pragma once

#include "index.hpp"
#include <string>
#include <vector>

// BoVW vectors and their image ids
struct VectorSet {
    Matrix vectors;
    std::vector<std::string> ids; // image names in same order as the bovw vcectors
};

// the three quality metrics of one ranked list of a query
struct RankingMetrics {
    double recall5 = 0.0;  // Recall@5
    double recall10 = 0.0; // Recall@10
    double ap10 = 0.0;     // AP@10
};

// the result of one query
struct QueryResult {
    std::string sequence_id;              // for example: v_bird
    std::vector<std::string> ranked_ids;  // retrieved ids, best first
    double recall5 = 0.0;                 // Recall@5
    double recall10 = 0.0;                // Recall@10
    double ap10 = 0.0;                    // AP@10
    double time_ms = 0.0;                 // search time
};

// averages over many queries
struct EvaluationSummary {
    int queries = 0;             // number of queries
    double mean_recall5 = 0.0;   // Mean Recall@5
    double mean_recall10 = 0.0;  // Mean Recall@10
    double map10 = 0.0;          // mAP@10
    double avg_time_ms = 0.0;    // average search time
    int short_queries = 0;       // queries with fewer than 10 results
};

// metrics of any ranked list of the query, so the ranking before and after the reranking use the same code
// positions that the list does not have count as not relevant, the denominators stay 5
RankingMetrics rankingMetrics(const std::vector<std::string>& ranked_ids, const std::string& sequence_id);

// runs all queries, k results each, only the search is timed
std::vector<QueryResult> runQueries(const SearchIndex& index, const VectorSet& database,
                                    const VectorSet& queries, int k = 10);

// averages over the queries whose id starts with prefix ("" all, "i_" illumination, "v_" viewpoint)
EvaluationSummary summarize(const std::vector<QueryResult>& results, const std::string& prefix = "");
