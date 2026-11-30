#pragma once

#include "features.hpp"
#include <cstdint>

// FNV-1a hash of a string, the same value on every run, used for cache file names and RANSAC seeds
std::uint64_t stableHash(const std::string& text);
// loads the features of an image from the cache folder, extracts and saves them if the cache file is missing or invalid
ImageFeatures loadFeatures(const std::filesystem::path& filename, const std::string& id,
                           const std::filesystem::path& cache_dir);
