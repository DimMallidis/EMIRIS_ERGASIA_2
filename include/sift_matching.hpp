#pragma once

#include "sift_features.hpp"

// for each query descriptor, matches its best candidate if it passes Lowe's ratio test
// returns pixel coordinates in query-to-candidate order, ready for geometric verification
std::vector<Correspondence> matchSift(const SiftFeatures& query, const SiftFeatures& candidate,
                                      double rho);
