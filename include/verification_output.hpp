#pragma once

#include "config.hpp"
#include "verification_types.hpp"
#include <ostream>

// writes the settings, the per-query rankings, metrics, times and pairs, and the summaries
void writeVerificationResults(std::ostream& out, const std::string& method,
                              const std::vector<VerificationQueryResult>& results, const Config& config,
                              int distractors);
// same as writeVerificationResults, for a file, throws std::runtime_error if it cannot be written
void writeVerificationFile(const std::string& filename, const std::string& method,
                           const std::vector<VerificationQueryResult>& results, const Config& config, int distractors);
// prints only the summaries (all, illumination, viewpoint)
void printVerificationSummary(std::ostream& out, const std::string& method,
                              const std::vector<VerificationQueryResult>& results, int C);
