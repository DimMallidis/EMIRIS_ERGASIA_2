#pragma once

#include "distance.hpp"
#include "preprocess.hpp"

// the SIFT features of an image, points[i] is the position of the keypoint with descriptors[i]
struct SiftFeatures {
    std::vector<Point> points;
    Matrix descriptors;
};

// loads the original SIFT data of one image, extracting and caching it on the first use
SiftFeatures loadOrBuildSiftFeatures(const std::string& image_path, const std::string& cache_dir,
                                    cv::Ptr<cv::SIFT>& sift);
