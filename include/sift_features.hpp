#pragma once

#include "preprocess.hpp" // SIFT_DIMENSION, Point, extractSIFT
#include <cstddef>
#include <vector>

// the SIFT features of an image, points[i] is the position of the keypoint with descriptor i
// all descriptors are stored one after the other in one array, descriptor i is at descriptors[i * SIFT_DIMENSION]
struct SiftFeatures {
    std::vector<Point> points;
    std::vector<float> descriptors;

    // number of keypoints, one descriptor each
    std::size_t size() const { return points.size(); }

    // pointer to the 128 values of descriptor i
    const float* descriptor(std::size_t i) const { return descriptors.data() + i * SIFT_DIMENSION; }
};

// loads the original SIFT data of one image, extracting and caching it on the first use
SiftFeatures loadOrBuildSiftFeatures(const std::string& image_path, const std::string& cache_dir,
                                    cv::Ptr<cv::SIFT>& sift);
