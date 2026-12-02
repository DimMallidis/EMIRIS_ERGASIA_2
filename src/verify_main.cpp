#include "cached_preprocess.hpp"
#include "config.hpp"
#include "evaluation.hpp"
#include "index.hpp"
#include "output.hpp"
#include "verification.hpp"
#include <exception>
#include <iostream>
#include <random>

// use the same folder as search so both programs can reuse the vocabulary and BoVW vectors
static const std::string CACHE_DIR = "cache";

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
        writeVerifyResultsFile(config.output_file, index->name(), config.candidates, results, verified);
        printVerifySummary(std::cout, index->name(), config.candidates, results, verified);
    }
    catch (const std::exception& e) {
        std::cerr << e.what() << '\n';
        return 1;
    }
    return 0;
}
