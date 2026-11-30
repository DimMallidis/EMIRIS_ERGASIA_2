#pragma once

#include "config.hpp"
#include "verification_types.hpp"
#include <filesystem>

// path of the image file, query = true gives 1.ppm of the sequence, ids without a slash are MIRFlickr files
std::filesystem::path imagePath(const Config& config, const std::string& image_id, bool query = false);
// reads the image in grayscale and extracts the original SIFT keypoints and descriptors, throws std::runtime_error if the image cannot be read
ImageFeatures extractFeatures(const std::filesystem::path& filename, const std::string& image_id);
