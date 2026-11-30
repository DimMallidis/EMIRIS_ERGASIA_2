#include "verification.hpp"
#include "feature_cache.hpp"
#include "geometry_metrics.hpp"
#include "matching.hpp"
#include "metrics.hpp"
#include "ransac.hpp"
#include "rerank.hpp"
#include <chrono>
#include <exception>
#include <iostream>
#include <map>
#include <stdexcept>
#include <unordered_set>

using Clock = std::chrono::steady_clock;

// elapsed time in milliseconds
static double milliseconds(Clock::time_point start, Clock::time_point end) {
    return std::chrono::duration<double, std::milli>(end - start).count();
}

// metrics of one ranking, a ranking shorter than 10 is allowed
static RetrievalMetrics retrieval(const std::vector<std::string>& ids, const std::string& query) {
    return {recallAtN(ids, query, 5), recallAtN(ids, query, 10), averagePrecisionAt10(ids, query)};
}

// for every query: retrieval of C candidates, loading of features and ground truth, timed verification, metrics
std::vector<VerificationQueryResult> runVerification(const SearchIndex& index, const VectorSet& database,
                                                     const VectorSet& queries, const Config& config,
                                                     const std::filesystem::path& cache) {
    if (queries.ids.size() != queries.vectors.size() || database.ids.size() != database.vectors.size()) {
        throw std::invalid_argument("Error: mismatched vectors and ids");
    }
    const RansacParams params{config.tau, config.ransac_trials, config.confidence, config.adaptive};
    std::vector<VerificationQueryResult> results;
    for (std::size_t q = 0; q < queries.ids.size(); ++q) {
        VerificationQueryResult result;
        result.sequence_id = queries.ids[q];
        auto start = Clock::now();
        auto neighbors = index.search(queries.vectors[q], config.candidates);
        result.candidate_time_ms = milliseconds(start, Clock::now());
        std::unordered_set<int> seen;
        for (const auto& n : neighbors) {
            if (n.index < 0 || static_cast<std::size_t>(n.index) >= database.ids.size() ||
                !seen.insert(n.index).second) {
                throw std::runtime_error("Error: invalid or repeated candidate index");
            }
            result.before_ids.push_back(database.ids[n.index]);
        }
        // all disk access, extraction, and ground-truth reading happen outside query timing
        auto query = loadFeatures(imagePath(config, result.sequence_id, true), result.sequence_id, cache);
        std::vector<ImageFeatures> images;
        std::map<std::string, Eigen::Matrix3d> truth;
        for (const auto& id : result.before_ids) {
            images.push_back(loadFeatures(imagePath(config, id), id, cache));
            if (isRelevant(id, result.sequence_id)) {
                truth.emplace(id, readGroundTruth(std::filesystem::path(config.hp_path) / result.sequence_id /
                                                  ("H_1_" + id.substr(id.find('/') + 1))));
            }
        }
        result.candidates.resize(images.size());
        std::vector<std::exception_ptr> errors(images.size());
        start = Clock::now();
        // each pair has its own seed, independent of the index, candidate order and thread scheduling
#pragma omp parallel for schedule(dynamic)
        for (int i = 0; i < static_cast<int>(images.size()); ++i) {
            try {
                auto& candidate = result.candidates[i];
                candidate.image_id = images[i].id;
                candidate.original_rank = i;
                auto matches = matchSift(query, images[i], config.rho);
                candidate.match_count = matches.size();
                std::uint64_t seed =
                    stableHash(std::to_string(config.seed) + ":" + result.sequence_id + ":" + candidate.image_id);
                std::seed_seq sequence{static_cast<unsigned>(seed), static_cast<unsigned>(seed >> 32)};
                std::mt19937 rng(sequence);
                candidate.geometry = estimateRansac(matches, params, rng);
                // a homography that sends a corner of the image to infinity is not accepted
                if (candidate.geometry.valid && !finiteImageCorners(candidate.geometry.H, query.width, query.height)) {
                    const int trials = candidate.geometry.trials;
                    candidate.geometry = RansacResult{};
                    candidate.geometry.trials = trials;
                }
            }
            catch (...) {
                errors[i] = std::current_exception();
            }
        }
        for (const auto& error : errors) {
            if (error) {
                std::rethrow_exception(error);
            }
        }
        // geometric ranking
        auto order = rerankCandidates(result.candidates);
        for (auto i : order) {
            result.after_ids.push_back(result.candidates[i].image_id);
        }
        result.verification_time_ms = milliseconds(start, Clock::now());
        for (auto i : rerankCandidates(result.candidates, true)) {
            result.matches_ids.push_back(result.candidates[i].image_id);
        }
        for (auto& candidate : result.candidates) {
            auto gt = truth.find(candidate.image_id);
            if (candidate.geometry.valid && gt != truth.end()) {
                candidate.corner_error = cornerError(candidate.geometry.H, gt->second, query.width, query.height);
            }
        }
        result.before = retrieval(result.before_ids, result.sequence_id);
        result.matches = retrieval(result.matches_ids, result.sequence_id);
        result.after = retrieval(result.after_ids, result.sequence_id);
        std::cerr << "verify: " << (q + 1) << "/" << queries.ids.size() << " " << result.sequence_id
                  << " candidates=" << result.candidates.size() << " time=" << result.verification_time_ms << " ms\n";
        results.push_back(std::move(result));
    }
    return results;
}

// sums the metrics of the matching queries and divides by their number
VerificationSummary summarizeVerification(const std::vector<VerificationQueryResult>& results, int C,
                                          const std::string& prefix) {
    VerificationSummary summary;
    double corner_sum = 0;
    auto add = [](RetrievalMetrics& total, const RetrievalMetrics& value) {
        total.recall5 += value.recall5;
        total.recall10 += value.recall10;
        total.ap10 += value.ap10;
    };
    for (const auto& result : results) {
        if (result.sequence_id.compare(0, prefix.size(), prefix) != 0) {
            continue;
        }
        ++summary.queries;
        if (result.candidates.size() < static_cast<std::size_t>(C)) {
            ++summary.short_queries;
        }
        add(summary.before, result.before);
        add(summary.matches, result.matches);
        add(summary.after, result.after);
        summary.candidate_time_ms += result.candidate_time_ms;
        summary.verification_time_ms += result.verification_time_ms;
        for (const auto& c : result.candidates) {
            if (c.corner_error) {
                ++summary.valid_pairs;
                corner_sum += *c.corner_error;
                if (*c.corner_error < 1) {
                    ++summary.accurate1_pairs;
                }
                if (*c.corner_error < 3) {
                    ++summary.accurate3_pairs;
                }
                if (*c.corner_error < 5) {
                    ++summary.accurate5_pairs;
                }
            }
        }
    }
    if (summary.queries) {
        for (auto* metrics : {&summary.before, &summary.matches, &summary.after}) {
            metrics->recall5 /= summary.queries;
            metrics->recall10 /= summary.queries;
            metrics->ap10 /= summary.queries;
        }
        summary.candidate_time_ms /= summary.queries;
        summary.verification_time_ms /= summary.queries;
    }
    if (summary.valid_pairs) {
        summary.mean_corner_error = corner_sum / summary.valid_pairs;
    }
    return summary;
}
