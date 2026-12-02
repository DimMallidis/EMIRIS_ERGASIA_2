#include "cached_preprocess.hpp"
#include "config.hpp"
#include "evaluation.hpp"
#include "index.hpp"
#include "output.hpp"
#include "verification.hpp"
#include <algorithm>
#include <exception>
#include <fstream>
#include <iostream>
#include <random>
#include <stdexcept>

// use the same folder as search so both programs can reuse the vocabulary and BoVW vectors
static const std::string CACHE_DIR = "cache";

// write the initial ranking and the number of accepted SIFT matches for every candidate
// verified[q] holds the matches and the RANSAC results of the candidates of query q
static void writeMatchingResults(const Config& config, const std::string& method_name,
                                 const std::vector<QueryResult>& results,
                                 const std::vector<VerifiedQuery>& verified) {
    std::ofstream out(config.output_file);
    if (!out) {
        throw std::runtime_error("Error: Could not open output file " + config.output_file);
    }
    out << method_name << '\n';

    int short_queries = 0;
    double total_verification_ms = 0.0;
    for (size_t q = 0; q < results.size(); ++q) {
        const QueryResult& result = results[q];
        total_verification_ms += verified[q].verification_ms;

        out << "Query: " << result.sequence_id << '\n';
        out << "Candidates: " << result.ranked_ids.size() << '\n';
        if (result.ranked_ids.size() < static_cast<size_t>(config.candidates)) {
            ++short_queries;
        }
        for (size_t i = 0; i < std::min<size_t>(10, result.ranked_ids.size()); ++i) {
            out << "Before-Rank-" << (i + 1) << ": " << result.ranked_ids[i] << '\n';
        }
        out << "Before-Recall@5: " << result.recall5 << '\n';
        out << "Before-Recall@10: " << result.recall10 << '\n';
        out << "Before-AP@10: " << result.ap10 << '\n';

        for (size_t i = 0; i < result.ranked_ids.size(); ++i) {
            out << "Candidate-" << (i + 1) << ": " << result.ranked_ids[i] << '\n';
            out << "Candidate-Matches-" << (i + 1) << ": " << verified[q].match_counts[i] << '\n';

            // a failed RANSAC has no inliers, and no median error so we write NA, never 0
            const RansacResult& r = verified[q].ransac[i];
            out << "Candidate-Inliers-" << (i + 1) << ": " << r.inliers.size() << '\n';
            if (r.valid) {
                out << "Candidate-MedianError-" << (i + 1) << ": " << r.median_error << '\n';
            }
            else {
                out << "Candidate-MedianError-" << (i + 1) << ": NA\n";
            }
        }
        out << '\n';
    }

    EvaluationSummary summary = summarize(results);
    out << "MeanBeforeRecall@5: " << summary.mean_recall5 << '\n';
    out << "MeanBeforeRecall@10: " << summary.mean_recall10 << '\n';
    out << "MeanBeforeMAP@10: " << summary.map10 << '\n';
    out << "AverageCandidateTimeMs: " << summary.avg_time_ms << '\n';
    out << "AverageVerificationTimeMs: " << (results.empty() ? 0.0 : total_verification_ms / results.size()) << '\n';
    out << "QueriesWithFewerThanC: " << short_queries << '\n';
    out.close();
    if (!out) {
        throw std::runtime_error("Error: Could not write output file " + config.output_file);
    }
}

int main(int argc, char** argv) {
    try {
        Config config = parseArguments(argc, argv);
        validateVerificationConfig(config);
        checkOutputFile(config.output_file);
        std::unique_ptr<SearchIndex> index = createIndex(config);

        // the training sequences build the vocabulary, the chosen split gives the query and database vectors
        DatasetSplit split = readSplitFile(config.split_file);
        checkPaths(config, split);
        Matrix centers = loadOrBuildVocabulary(config, split, CACHE_DIR);
        VectorSet queries;
        VectorSet database;
        loadOrBuildVectors(config, split, centers, CACHE_DIR, queries, database);

        // build the index once, then retrieve up to C candidates per query in the original order
        index->build(database.vectors);
        std::vector<QueryResult> results = runQueries(*index, database, queries, config.candidates);
        // BoVW is only used to select the images, matching uses their original SIFT features
        cv::Ptr<cv::SIFT> sift = cv::SIFT::create();

        // matching and RANSAC run only on the candidates of each query, with one rng created from the seed
        std::mt19937 rng(config.seed);
        std::vector<VerifiedQuery> verified;
        verified.reserve(results.size());
        for (const QueryResult& result : results) {
            verified.push_back(verifyQuery(config, result, CACHE_DIR, sift, rng));
        }
        writeMatchingResults(config, index->name(), results, verified);
    }
    catch (const std::exception& e) {
        std::cerr << e.what() << '\n';
        return 1;
    }
    return 0;
}
