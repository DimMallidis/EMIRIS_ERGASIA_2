#include "output.hpp"
#include <algorithm>
#include <filesystem>
#include <fstream>
#include <optional>
#include <stdexcept>

// the output file is written at the end, so a wrong -o path is reported before the long run
void checkOutputFile(const std::string& filename) {
    namespace fs = std::filesystem;

    bool existed = fs::exists(filename);
    std::ofstream file(filename, std::ios::app); // app does not erase an existing file
    if (!file.is_open()) {
        throw std::invalid_argument("Error: cannot write output file " + filename + ", check -o");
    }
    file.close();
    if (!existed) {
        fs::remove(filename); // no empty file is left behind if the run fails later
    }
}

// one block per query, missing ranks (less than 10 results) are not printed
void writeResults(std::ostream& out, const std::string& method_name,
                  const std::vector<QueryResult>& results, const EvaluationSummary& summary) {
    out << method_name << "\n";

    for (const QueryResult& r : results) {
        out << "Query: " << r.sequence_id << "\n";
        for (size_t i = 0; i < r.ranked_ids.size(); ++i) {
            out << "Rank-" << (i + 1) << ": " << r.ranked_ids[i] << "\n";
        }
        out << "Recall@5: " << r.recall5 << "\n";
        out << "Recall@10: " << r.recall10 << "\n";
        out << "AP@10: " << r.ap10 << "\n";
        out << "\n";
    }

    out << "Mean Recall@5: " << summary.mean_recall5 << "\n";
    out << "Mean Recall@10: " << summary.mean_recall10 << "\n";
    out << "mAP@10: " << summary.map10 << "\n";
    out << "Average query time: " << summary.avg_time_ms << "\n";
}

// open the output file and write to it
void writeResultsFile(const std::string& filename, const std::string& method_name,
                      const std::vector<QueryResult>& results, const EvaluationSummary& summary) {
    std::ofstream file(filename);
    if (!file.is_open()) {
        throw std::runtime_error("Error: Could not open output file");
    }
    writeResults(file, method_name, results, summary);
}

// one line per group of queries
void printSummary(std::ostream& out, const std::string& method_name, const std::vector<QueryResult>& results) {
    const std::string groups[3][2] = {{"", "all"}, {"i_", "illumination"}, {"v_", "viewpoint"}};

    out << method_name << "\n";
    for (const auto& group : groups) {
        EvaluationSummary s = summarize(results, group[0]);
        out << "  " << group[1] << " (" << s.queries << " queries)"
            << ": Recall@5 " << s.mean_recall5
            << ", Recall@10 " << s.mean_recall10
            << ", mAP@10 " << s.map10
            << ", time " << s.avg_time_ms << " ms"
            << ", <10 results " << s.short_queries << "\n";
    }
}

// writes a double, or NA when there is no value, an unavailable error is never written as 0
static void writeOptional(std::ostream& out, const std::optional<double>& value) {
    if (value) {
        out << *value;
    }
    else {
        out << "NA";
    }
}

// one block per query, then the mean lines, the lines of the ranking by SIFT matches are extra, for the comparison of the study
void writeVerifyResultsFile(const std::string& filename, const std::string& method_name, int candidates,
                            const std::vector<QueryResult>& results, const std::vector<VerifiedQuery>& verified) {
    std::ofstream out(filename);
    if (!out) {
        throw std::runtime_error("Error: Could not open output file " + filename);
    }
    out << method_name << '\n';

    for (size_t q = 0; q < results.size(); ++q) {
        const QueryResult& result = results[q];
        const VerifiedQuery& v = verified[q];

        out << "Query: " << result.sequence_id << '\n';
        out << "Candidates: " << result.ranked_ids.size() << '\n';
        for (size_t i = 0; i < std::min<size_t>(10, result.ranked_ids.size()); ++i) {
            out << "Before-Rank-" << (i + 1) << ": " << result.ranked_ids[i] << '\n';
        }

        // after_order[i] is the position of the i-th image in the original candidate list, where its RANSAC result is
        for (size_t i = 0; i < v.after_ids.size(); ++i) {
            const RansacResult& r = v.ransac[v.after_order[i]];
            out << "After-Rank-" << (i + 1) << ": " << v.after_ids[i] << '\n';
            out << "After-Inliers-" << (i + 1) << ": " << r.inliers.size() << '\n';
            out << "After-MedianError-" << (i + 1) << ": ";
            writeOptional(out, r.valid ? std::optional<double>(r.median_error) : std::nullopt);
            out << '\n';
        }

        out << "Before-Recall@5: " << result.recall5 << '\n';
        out << "Before-Recall@10: " << result.recall10 << '\n';
        out << "Before-AP@10: " << result.ap10 << '\n';
        out << "After-Recall@5: " << v.after.recall5 << '\n';
        out << "After-Recall@10: " << v.after.recall10 << '\n';
        out << "After-AP@10: " << v.after.ap10 << '\n';
        out << "Matches-Recall@5: " << v.by_matches.recall5 << '\n';
        out << "Matches-Recall@10: " << v.by_matches.recall10 << '\n';
        out << "Matches-AP@10: " << v.by_matches.ap10 << '\n';
        out << '\n';
    }

    VerifySummary s = summarizeVerified(results, verified, candidates);
    out << "MeanBeforeRecall@5: " << s.before.recall5 << '\n';
    out << "MeanBeforeRecall@10: " << s.before.recall10 << '\n';
    out << "MeanBeforeMAP@10: " << s.before.ap10 << '\n';
    out << "MeanAfterRecall@5: " << s.after.recall5 << '\n';
    out << "MeanAfterRecall@10: " << s.after.recall10 << '\n';
    out << "MeanAfterMAP@10: " << s.after.ap10 << '\n';
    out << "MeanMatchesRecall@5: " << s.by_matches.recall5 << '\n';
    out << "MeanMatchesRecall@10: " << s.by_matches.recall10 << '\n';
    out << "MeanMatchesMAP@10: " << s.by_matches.ap10 << '\n';
    out << "AverageCandidateTimeMs: " << s.candidate_ms << '\n';
    out << "AverageVerificationTimeMs: " << s.verification_ms << '\n';
    out << "AverageTotalTimeMs: " << s.candidate_ms + s.verification_ms << '\n';
    out << "ValidHomographyRate: " << s.geometry.validRate() << '\n';
    out << "AccurateHomographyRate5px: " << s.geometry.accurateRate(5.0) << '\n';
    out << "MeanCornerErrorPx: ";
    writeOptional(out, s.geometry.meanError());
    out << '\n';
    out << "QueriesWithFewerThanC: " << s.short_queries << '\n';

    out.close();
    if (!out) {
        throw std::runtime_error("Error: Could not write output file " + filename);
    }
}

// one line per group of queries
void printVerifySummary(std::ostream& out, const std::string& method_name, int candidates,
                        const std::vector<QueryResult>& results, const std::vector<VerifiedQuery>& verified) {
    const std::string groups[3][2] = {{"", "all"}, {"i_", "illumination"}, {"v_", "viewpoint"}};

    out << method_name << "\n";
    for (const auto& group : groups) {
        VerifySummary s = summarizeVerified(results, verified, candidates, group[0]);
        out << "  " << group[1] << " (" << s.queries << " queries)"
            << ": mAP@10 before " << s.before.ap10 << ", after " << s.after.ap10
            << ", Recall@10 before " << s.before.recall10 << ", after " << s.after.recall10
            << ", valid " << s.geometry.validRate()
            << ", accurate 5px " << s.geometry.accurateRate(5.0)
            << ", verification " << s.verification_ms << " ms"
            << ", <C results " << s.short_queries << "\n";
    }
}
