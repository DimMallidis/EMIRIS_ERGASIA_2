#pragma once

#include "verification_types.hpp"

// exact two nearest descriptors, then the strict Lowe ratio test
std::vector<Correspondence> matchSift(const ImageFeatures& query, const ImageFeatures& image, double rho);
