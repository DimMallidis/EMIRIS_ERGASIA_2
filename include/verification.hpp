#pragma once

#include "config.hpp"
#include "evaluation.hpp"
#include "verification_types.hpp"
#include <filesystem>

// retrieves the first C candidates of every query, verifies them and ranks them again
// only the verification time is measured, image reading and feature extraction are done before
std::vector<VerificationQueryResult> runVerification(const SearchIndex& index, const VectorSet& database,
                                                     const VectorSet& queries, const Config& config,
                                                     const std::filesystem::path& feature_cache);
// means over the queries whose sequence name starts with prefix, an empty prefix means all queries
VerificationSummary summarizeVerification(const std::vector<VerificationQueryResult>& results, int C,
                                          const std::string& prefix = "");
