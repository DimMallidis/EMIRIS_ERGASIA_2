#include "cached_preprocess.hpp"
#include "config.hpp"
#include "evaluation.hpp"
#include "index.hpp"
#include "output.hpp"
#include "ransac.hpp"
#include "sift_matching.hpp"
#include <algorithm>
#include <chrono>
#include <exception>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <random>
#include <stdexcept>
#include <utility>

namespace fs = std::filesystem;

// use the same folder as search so both programs can reuse the vocabulary and BoVW vectors
static const std::string CACHE_DIR = "cache";

// HPatches candidates have ids such as v_bird/2, MIRFlickr candidates already have a file name
static fs::path candidateImagePath(const Config& config, const std::string& image_id) {
    if (image_id.find('/') != std::string::npos) {
        return fs::path(config.hp_path) / (image_id + ".ppm");
    }
    return fs::path(config.mir_path) / image_id;
}

// counts[i] and matches[i] belong to ranked_ids[i], in the order given by the index
// matches keeps the accepted pixel pairs of every candidate, since RANSAC needs them and counts only has their number
struct MatchingResult {
    std::vector<size_t> counts;
    std::vector<std::vector<Correspondence>> matches;
    double time_ms = 0.0;
};

// load the query features once and compare them with each of the retrieved images
static MatchingResult matchCandidates(const Config& config, const QueryResult& result,
                                      cv::Ptr<cv::SIFT>& sift) {
    // the query id is the sequence name, and the query is always its first image
    fs::path query_path = fs::path(config.hp_path) / result.sequence_id / "1.ppm";
    SiftFeatures query = loadOrBuildSiftFeatures(query_path.string(), CACHE_DIR, sift);

    MatchingResult matching;
    matching.counts.reserve(result.ranked_ids.size());
    matching.matches.reserve(result.ranked_ids.size());
    for (const std::string& id : result.ranked_ids) {
        fs::path image_path = candidateImagePath(config, id);
        SiftFeatures candidate = loadOrBuildSiftFeatures(image_path.string(), CACHE_DIR, sift);

        // extraction and cache reads are outside the timer, only descriptor matching is timed here
        auto start = std::chrono::steady_clock::now();
        std::vector<Correspondence> matches = matchSift(query, candidate, config.rho);
        auto end = std::chrono::steady_clock::now();
        matching.time_ms += std::chrono::duration<double, std::milli>(end - start).count();

        // matches contains ordered pairs of pixel locations, ready for the homography stage
        // we store them as they are, the count is taken before the move since the vector is empty after it
        matching.counts.push_back(matches.size());
        matching.matches.push_back(std::move(matches));
    }
    return matching;
}

// run RANSAC on the matches of each candidate, results[i] belongs to ranked_ids[i] like in matching
// a candidate with fewer than 4 matches or without a good homography gets a result with valid = false
// the same rng is passed to all candidates, so the whole run is reproducible with the seed
static std::vector<RansacResult> ransacCandidates(const Config& config, const MatchingResult& matching,
                                                  std::mt19937& rng) {

    // the RANSAC parameters come directly from the user inputs
    RansacParams params{config.tau, config.ransac_trials, config.confidence, config.adaptive};

    std::vector<RansacResult> results;
    results.reserve(matching.matches.size());
    for (const std::vector<Correspondence>& matches : matching.matches) {
        results.push_back(estimateRansac(matches, params, rng));
    }
    return results;
}

// write the initial ranking and the number of accepted SIFT matches for every candidate
// ransac[q][i] is the RANSAC result of the i-th candidate of query q
static void writeMatchingResults(const Config& config, const std::string& method_name,
                                 const std::vector<QueryResult>& results,
                                 const std::vector<MatchingResult>& matching,
                                 const std::vector<std::vector<RansacResult>>& ransac) {
    std::ofstream out(config.output_file);
    if (!out) {
        throw std::runtime_error("Error: Could not open output file " + config.output_file);
    }
    out << method_name << '\n';

    int short_queries = 0;
    double total_matching_ms = 0.0;
    for (size_t q = 0; q < results.size(); ++q) {
        const QueryResult& result = results[q];
        total_matching_ms += matching[q].time_ms;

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
            out << "Candidate-Matches-" << (i + 1) << ": " << matching[q].counts[i] << '\n';

            // a failed RANSAC has no inliers, and no median error so we write NA, never 0
            const RansacResult& r = ransac[q][i];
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
    out << "AverageMatchingTimeMs: " << (results.empty() ? 0.0 : total_matching_ms / results.size()) << '\n';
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
        std::vector<MatchingResult> matching;
        matching.reserve(results.size());
        for (const QueryResult& result : results) {
            matching.push_back(matchCandidates(config, result, sift));
        }

        // RANSAC runs only on the candidates of each query, with one rng created from the seed
        std::mt19937 rng(config.seed);
        std::vector<std::vector<RansacResult>> ransac;
        ransac.reserve(results.size());
        for (const MatchingResult& m : matching) {
            ransac.push_back(ransacCandidates(config, m, rng));
        }
        writeMatchingResults(config, index->name(), results, matching, ransac);
    }
    catch (const std::exception& e) {
        std::cerr << e.what() << '\n';
        return 1;
    }
    return 0;
}
