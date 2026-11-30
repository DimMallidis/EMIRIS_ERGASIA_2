#include "features.hpp"
#include <opencv2/features2d.hpp>
#include <opencv2/imgcodecs.hpp>
#include <stdexcept>
#include <algorithm>

// HPatches ids look like sequence/number, anything else is a MIRFlickr file name
std::filesystem::path imagePath(const Config& config, const std::string& id, bool query) {
    if (query) {
        return std::filesystem::path(config.hp_path) / id / "1.ppm";
    }
    auto slash = id.find('/');
    if (slash == std::string::npos) {
        return std::filesystem::path(config.mir_path) / id;
    }
    return std::filesystem::path(config.hp_path) / id.substr(0, slash) / (id.substr(slash + 1) + ".ppm");
}

// positions and descriptors are stored in the same order
ImageFeatures extractFeatures(const std::filesystem::path& filename, const std::string& id) {
    cv::Mat image = cv::imread(filename.string(), cv::IMREAD_GRAYSCALE);
    if (image.empty()) {
        throw std::runtime_error("Error: cannot read image " + filename.string());
    }
    ImageFeatures features;
    features.id = id;
    features.width = image.cols;
    features.height = image.rows;
    std::vector<cv::KeyPoint> keypoints;
    cv::Mat descriptors;
    cv::SIFT::create()->detectAndCompute(image, cv::noArray(), keypoints, descriptors);
    for (int i = 0; i < descriptors.rows; ++i) {
        features.points.push_back({keypoints[i].pt.x, keypoints[i].pt.y});
        Descriptor descriptor;
        std::copy_n(descriptors.ptr<float>(i), 128, descriptor.begin());
        features.descriptors.push_back(descriptor);
    }
    return features;
}
