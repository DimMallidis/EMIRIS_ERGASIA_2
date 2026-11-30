#pragma once

#include "distance.hpp"
#include "preprocess.hpp"

// the index in points is the row index of the corresponding descriptor
struct SiftFeatures {
    std::vector<Point> points;
    Matrix descriptors;
};

// loads the original SIFT data of one image, extracting and caching it on the first use
SiftFeatures loadOrBuildSiftFeatures(const std::string& image_path, const std::string& cache_dir,
                                    cv::Ptr<cv::SIFT>& sift);
