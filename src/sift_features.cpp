#include "sift_features.hpp"
#include <cstdint>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <stdexcept>
#include <unistd.h>

namespace fs = std::filesystem;

// file layout: descriptor count, then one (x, y, descriptor) record for each keypoint
static bool readFeatures(const fs::path& path, SiftFeatures& features) {
    std::ifstream in(path, std::ios::binary | std::ios::ate);
    if (!in) {
        return false;
    }

    auto length = in.tellg();
    in.seekg(0);
    uint64_t count = 0;
    in.read(reinterpret_cast<char*>(&count), sizeof(count));

    // check the file length before using count to allocate memory
    constexpr uint64_t record_size = 2 * sizeof(double) + SIFT_DIMENSION * sizeof(float);
    if (!in || length < static_cast<std::streamoff>(sizeof(count))) {
        return false;
    }
    uint64_t bytes = static_cast<uint64_t>(length) - sizeof(count);
    if (bytes % record_size != 0 || count != bytes / record_size) {
        return false;
    }

    SiftFeatures loaded;
    loaded.points.reserve(count);
    loaded.descriptors.reserve(count);
    for (uint64_t i = 0; i < count; ++i) {
        Point point{};
        std::vector<float> descriptor(SIFT_DIMENSION);
        in.read(reinterpret_cast<char*>(&point.x), sizeof(point.x));
        in.read(reinterpret_cast<char*>(&point.y), sizeof(point.y));
        in.read(reinterpret_cast<char*>(descriptor.data()), SIFT_DIMENSION * sizeof(float));
        if (!in) {
            return false;
        }
        loaded.points.push_back(point);
        loaded.descriptors.push_back(std::move(descriptor));
    }
    features = std::move(loaded);
    return true;
}

static void writeFeatures(const fs::path& path, const SiftFeatures& features) {
    fs::create_directories(path.parent_path());

    // each process gets its own temporary file, and readers only see the completed file
    std::string tmp = path.string() + ".XXXXXX";
    int fd = mkstemp(tmp.data());
    if (fd == -1) {
        throw std::runtime_error("Error: Could not create SIFT cache file " + tmp);
    }
    close(fd);

    try {
        std::ofstream out(tmp, std::ios::binary);
        uint64_t count = features.points.size();
        out.write(reinterpret_cast<const char*>(&count), sizeof(count));
        for (size_t i = 0; i < features.points.size(); ++i) {
            const Point& point = features.points[i];
            out.write(reinterpret_cast<const char*>(&point.x), sizeof(point.x));
            out.write(reinterpret_cast<const char*>(&point.y), sizeof(point.y));
            out.write(reinterpret_cast<const char*>(features.descriptors[i].data()),
                      SIFT_DIMENSION * sizeof(float));
        }
        out.close();
        if (!out) {
            throw std::runtime_error("Error: Could not write SIFT cache file " + tmp);
        }
        fs::rename(tmp, path);
    }
    catch (...) {
        std::error_code ignored;
        fs::remove(tmp, ignored);
        throw;
    }
}

SiftFeatures loadOrBuildSiftFeatures(const std::string& image_path, const std::string& cache_dir,
                                    cv::Ptr<cv::SIFT>& sift) {
    fs::path image = fs::canonical(image_path);

    // the same image may be retrieved for many queries or runs with different parameters
    // keep one feature file per source image, using its absolute path to distinguish datasets
    fs::path cache_path = fs::path(cache_dir) / "sift-v1" / image.relative_path();
    cache_path += ".bin";

    SiftFeatures features;
    auto image_time = fs::last_write_time(image);
    std::error_code cache_error;
    auto cache_time = fs::last_write_time(cache_path, cache_error);
    if (!cache_error && cache_time >= image_time && readFeatures(cache_path, features)) {
        return features;
    }

    features.descriptors = extractSIFT(image.string(), sift, &features.points);
    writeFeatures(cache_path, features);
    return features;
}
