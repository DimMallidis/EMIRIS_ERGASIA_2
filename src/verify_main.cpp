#include "cached_preprocess.hpp"
#include "config.hpp"
#include "evaluation.hpp"
#include "index.hpp"
#include "output.hpp"
#include <algorithm>
#include <exception>
#include <fstream>
#include <iostream>
#include <stdexcept>

// use the same folder as search so both programs can reuse the vocabulary and BoVW vectors
static const std::string CACHE_DIR = "cache";

// write the initial ranking and retrieval metrics for each query
static void writeCandidateResults(const Config& config, const std::string& method_name,
                                  const std::vector<QueryResult>& results) {
    std::ofstream out(config.output_file);
    if (!out) {
        throw std::runtime_error("Error: Could not open output file " + config.output_file);
    }
    out << method_name << '\n';

    int short_queries = 0;
    for (const QueryResult& result : results) {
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

        out << '\n';
    }

    EvaluationSummary summary = summarize(results);
    out << "MeanBeforeRecall@5: " << summary.mean_recall5 << '\n';
    out << "MeanBeforeRecall@10: " << summary.mean_recall10 << '\n';
    out << "MeanBeforeMAP@10: " << summary.map10 << '\n';
    out << "AverageCandidateTimeMs: " << summary.avg_time_ms << '\n';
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
        writeCandidateResults(config, index->name(), results);
    }
    catch (const std::exception& e) {
        std::cerr << e.what() << '\n';
        return 1;
    }
    return 0;
}
