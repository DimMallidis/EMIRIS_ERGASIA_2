#pragma once

#include "verification_types.hpp"
// order of the candidates, by inliers, then median error, then original rank
// with by_matches = true the match count is used instead of the geometry
std::vector<std::size_t> rerankCandidates(const std::vector<CandidateVerification>& candidates,
                                          bool by_matches = false);
