#include "verification.hpp"
#include "metrics.hpp"
#include "rerank.hpp"
#include "sift_matching.hpp"
#include <algorithm>
#include <chrono>
#include <filesystem>
#include <utility>

namespace fs = std::filesystem;

// HPatches candidates have ids such as v_bird/2, MIRFlickr candidates already have a file name
static fs::path candidateImagePath(const Config& config, const std::string& image_id) {
    if (image_id.find('/') != std::string::npos) {
        return fs::path(config.hp_path) / (image_id + ".ppm");
    }
    return fs::path(config.mir_path) / image_id;
}

// the accepted pixel pairs of every candidate, since RANSAC needs them and the counts only have their number
struct MatchingResult {
    std::vector<size_t> counts;
    std::vector<std::vector<Correspondence>> matches;
    double time_ms = 0.0;
};

// load the query features once and compare them with each of the retrieved images
static MatchingResult matchCandidates(const Config& config, const QueryResult& result, const std::string& cache_dir,
                                      cv::Ptr<cv::SIFT>& sift) {
    // the query id is the sequence name, and the query is always its first image
    fs::path query_path = fs::path(config.hp_path) / result.sequence_id / "1.ppm";
    SiftFeatures query = loadOrBuildSiftFeatures(query_path.string(), cache_dir, sift);

    MatchingResult matching;
    matching.counts.reserve(result.ranked_ids.size());
    matching.matches.reserve(result.ranked_ids.size());
    for (const std::string& id : result.ranked_ids) {
        fs::path image_path = candidateImagePath(config, id);
        SiftFeatures candidate = loadOrBuildSiftFeatures(image_path.string(), cache_dir, sift);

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

// the ids of the first 10 candidates in the given order, or all of them if there are fewer
static std::vector<std::string> topIds(const std::vector<std::string>& ranked_ids, const std::vector<size_t>& order) {
    std::vector<std::string> ids;
    for (size_t i = 0; i < std::min<size_t>(10, order.size()); ++i) {
        ids.push_back(ranked_ids[order[i]]);
    }
    return ids;
}

// matches the SIFT features of the query with each of its retrieved candidates and runs RANSAC on every one of them
// then reranks the candidates and computes the metrics of the new rankings
VerifiedQuery verifyQuery(const Config& config, const QueryResult& result, const std::string& cache_dir,
                          cv::Ptr<cv::SIFT>& sift, std::mt19937& rng) {
    MatchingResult matching = matchCandidates(config, result, cache_dir, sift);

    VerifiedQuery verified;
    verified.match_counts = std::move(matching.counts);

    // the matching was already timed per candidate, RANSAC and the reranking are timed here
    auto start = std::chrono::steady_clock::now();
    verified.ransac = ransacCandidates(config, matching, rng);

    // the reranking only changes the order of the candidates, it cannot add relevant images that the index did not return
    std::vector<size_t> order = rerankByInliers(verified.ransac);
    auto end = std::chrono::steady_clock::now();
    verified.verification_ms = matching.time_ms + std::chrono::duration<double, std::milli>(end - start).count();

    order.resize(std::min<size_t>(10, order.size()));
    verified.after_order = order;
    verified.after_ids = topIds(result.ranked_ids, order);
    verified.after = rankingMetrics(verified.after_ids, result.sequence_id);

    // the ranking by SIFT matches is only kept for the comparison of the experimental study
    verified.by_matches = rankingMetrics(topIds(result.ranked_ids, rerankByMatches(verified.match_counts)), result.sequence_id);

    // the homography accuracy is evaluated after the timer, it reads the ground truth from the disk
    // it needs the original candidate list, since RANSAC was run on all of its candidates and not only on the first 10
    verified.pairs = evaluateQuery(config.hp_path, result.sequence_id, result.ranked_ids, verified.ransac);
    return verified;
}

// keep the queries with the wanted prefix and average their metrics and times
VerifySummary summarizeVerified(const std::vector<QueryResult>& results, const std::vector<VerifiedQuery>& verified,
                                int candidates, const std::string& prefix) {
    std::vector<double> before5, before10, before_ap, after5, after10, after_ap, matches5, matches10, matches_ap;
    std::vector<double> candidate_times, verification_times;
    VerifySummary summary;

    for (size_t q = 0; q < results.size(); ++q) {
        if (results[q].sequence_id.compare(0, prefix.size(), prefix) != 0) {
            continue;
        }
        before5.push_back(results[q].recall5);
        before10.push_back(results[q].recall10);
        before_ap.push_back(results[q].ap10);
        after5.push_back(verified[q].after.recall5);
        after10.push_back(verified[q].after.recall10);
        after_ap.push_back(verified[q].after.ap10);
        matches5.push_back(verified[q].by_matches.recall5);
        matches10.push_back(verified[q].by_matches.recall10);
        matches_ap.push_back(verified[q].by_matches.ap10);
        candidate_times.push_back(results[q].time_ms);
        verification_times.push_back(verified[q].verification_ms);

        // a method can return fewer than C candidates, the study has to report how many queries did
        if (results[q].ranked_ids.size() < static_cast<size_t>(candidates)) {
            ++summary.short_queries;
        }
        for (const PairEvaluation& pair : verified[q].pairs) {
            summary.geometry.add(pair);
        }
    }

    summary.queries = static_cast<int>(before_ap.size());
    summary.before = {mean(before5), mean(before10), mean(before_ap)};
    summary.after = {mean(after5), mean(after10), mean(after_ap)};
    summary.by_matches = {mean(matches5), mean(matches10), mean(matches_ap)};
    summary.candidate_ms = mean(candidate_times);
    summary.verification_ms = mean(verification_times);
    return summary;
}
