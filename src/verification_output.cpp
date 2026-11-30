#include "verification_output.hpp"
#include "verification.hpp"
#include "rerank.hpp"
#include <algorithm>
#include <fstream>
#include <iomanip>
#include <stdexcept>

// prints the value or NA
static void optional(std::ostream& out, std::optional<double> value) {
    if (value) {
        out << *value;
    }
    else {
        out << "NA";
    }
}

// Recall@5, Recall@10 and AP@10 (MAP@10 for means) with a name prefix
static void metrics(std::ostream& out, const std::string& prefix, const RetrievalMetrics& m, bool mean = false) {
    out << prefix << "Recall@5: " << m.recall5 << "\n"
        << prefix << "Recall@10: " << m.recall10 << "\n"
        << prefix << (mean ? "MAP@10: " : "AP@10: ") << m.ap10 << "\n";
}

// rates use 5 relevant pairs per query as denominator
static void summary(std::ostream& out, const VerificationSummary& s) {
    out << "Queries: " << s.queries << "\nShortCandidateQueries: " << s.short_queries << "\n";
    metrics(out, "MeanBefore", s.before, true);
    metrics(out, "MeanMatches", s.matches, true);
    metrics(out, "MeanAfter", s.after, true);
    double denominator = 5.0 * s.queries;
    out << "AverageCandidateTimeMs: " << s.candidate_time_ms
        << "\nAverageVerificationTimeMs: " << s.verification_time_ms
        << "\nAverageTotalTimeMs: " << s.candidate_time_ms + s.verification_time_ms
        << "\nRelevantPairCount: " << static_cast<int>(denominator)
        << "\nValidHomographyRate: " << (denominator ? s.valid_pairs / denominator : 0)
        << "\nAccurateHomographyRate1px: " << (denominator ? s.accurate1_pairs / denominator : 0)
        << "\nAccurateHomographyRate3px: " << (denominator ? s.accurate3_pairs / denominator : 0)
        << "\nAccurateHomographyRate5px: " << (denominator ? s.accurate5_pairs / denominator : 0)
        << "\nMeanCornerErrorPx: ";
    optional(out, s.mean_corner_error);
    out << "\n";
}

// settings, then one block per query, then the summaries of all, illumination (i_) and viewpoint (v_) queries
void writeVerificationResults(std::ostream& out, const std::string& method,
                              const std::vector<VerificationQueryResult>& results, const Config& config,
                              int distractors) {
    out << std::setprecision(12) << method << "\nRequestedDistractors: " << config.D
        << "\nActualDistractors: " << distractors << "\nC: " << config.candidates << "\nRho: " << config.rho
        << "\nTau: " << config.tau << "\nMaxTrials: " << config.ransac_trials << "\nConfidence: " << config.confidence
        << "\nAdaptive: " << config.adaptive << "\nSeed: " << config.seed << "\nSet: " << config.query_set << "\n";
    for (const auto& q : results) {
        out << "\nQuery: " << q.sequence_id << "\nCandidates: " << q.candidates.size() << "\n";
        for (std::size_t i = 0; i < std::min<std::size_t>(10, q.before_ids.size()); ++i) {
            out << "Before-Rank-" << i + 1 << ": " << q.before_ids[i] << "\n";
        }
        for (std::size_t i = 0; i < std::min<std::size_t>(10, q.matches_ids.size()); ++i) {
            out << "Matches-Rank-" << i + 1 << ": " << q.matches_ids[i] << "\n";
        }
        auto order = rerankCandidates(q.candidates);
        for (std::size_t i = 0; i < std::min<std::size_t>(10, order.size()); ++i) {
            const auto& c = q.candidates[order[i]];
            out << "After-Rank-" << i + 1 << ": " << c.image_id << "\nAfter-Inliers-" << i + 1 << ": "
                << (c.geometry.valid ? c.geometry.inliers.size() : 0) << "\nAfter-MedianError-" << i + 1 << ": ";
            optional(out, c.geometry.valid ? std::optional<double>{c.geometry.median_error} : std::nullopt);
            out << "\n";
        }
        metrics(out, "Before-", q.before);
        metrics(out, "Matches-", q.matches);
        metrics(out, "After-", q.after);
        out << "CandidateTimeMs: " << q.candidate_time_ms << "\nVerificationTimeMs: " << q.verification_time_ms
            << "\nTotalTimeMs: " << q.candidate_time_ms + q.verification_time_ms << "\n";
        // per-pair audit fields support success/failure examples without using GT for ranking
        for (const auto& c : q.candidates) {
            out << "Pair: " << c.image_id << " matches=" << c.match_count
                << " inliers=" << (c.geometry.valid ? c.geometry.inliers.size() : 0) << " trials=" << c.geometry.trials
                << " corner_error=";
            optional(out, c.corner_error);
            out << "\n";
        }
    }
    out << "\nSummary: all\n";
    summary(out, summarizeVerification(results, config.candidates));
    for (const auto& prefix : {std::string("i_"), std::string("v_")}) {
        out << "\nSummary: " << prefix << "\n";
        summary(out, summarizeVerification(results, config.candidates, prefix));
    }
    if (!out) {
        throw std::runtime_error("Error: writing verification results failed");
    }
}

// opens the file and checks that everything was written
void writeVerificationFile(const std::string& filename, const std::string& method,
                           const std::vector<VerificationQueryResult>& results, const Config& config, int distractors) {
    std::ofstream out(filename);
    if (!out) {
        throw std::runtime_error("Error: cannot open output file " + filename);
    }
    writeVerificationResults(out, method, results, config, distractors);
    out.close();
    if (!out) {
        throw std::runtime_error("Error: cannot finish output file " + filename);
    }
}

// same summaries as the output file, for the terminal
void printVerificationSummary(std::ostream& out, const std::string& method,
                              const std::vector<VerificationQueryResult>& results, int C) {
    out << method << "\n";
    for (const auto& prefix : {std::string(""), std::string("i_"), std::string("v_")}) {
        out << "Summary: " << (prefix.empty() ? "all" : prefix) << "\n";
        summary(out, summarizeVerification(results, C, prefix));
    }
}
