#include <opencv2/opencv.hpp>
#include <iostream>
#include <vector>

int main(int argc, char** argv) {
    if (argc < 2) {
        std::cerr << "Usage: ./search <image_path>\n";
        return 1;
    }

    // read image in grayscale and check if it loaded
    cv::Mat gray = cv::imread(argv[1], cv::IMREAD_GRAYSCALE);
    if (gray.empty()) {
        std::cerr << "Image didnt load\n";
        return 1;
    }

    // initialize sift
    auto sift = cv::SIFT::create();

    // make containers for keypoints and descriptors
    std::vector<cv::KeyPoint> keypoints;
    cv::Mat descriptors;
    
    // fill containers
    sift->detectAndCompute(gray, cv::noArray(), keypoints, descriptors);

    // print results
    std::cout << "Found " << keypoints.size() << " keypoints.\n";
    std::cout << "Descriptor matrix size: " << descriptors.rows << " x " << descriptors.cols << "\n";

    return 0;
}