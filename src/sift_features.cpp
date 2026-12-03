#include "sift_features.hpp"
#include <cstdint>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <stdexcept>
#include <unistd.h>

namespace fs = std::filesystem;

// reads one image's cache file into features, returns false if the file is missing, damaged or incomplete
// file layout: descriptor/keypoint count, then for each keypoint its x, y coords and 128 descriptor values
static bool readFeatures(const fs::path& path, SiftFeatures& features) {

    //open in binary mode at the end of the file, so tellg gives the file size
    std::ifstream in(path, std::ios::binary | std::ios::ate);
    if (!in) {
        return false;
    }

    // get the file length and go to the beginning to read the count of keypoints
    auto length = in.tellg();
    in.seekg(0);
    uint64_t count = 0;
    in.read(reinterpret_cast<char*>(&count), sizeof(count));

    // check if the file size is what we expect before we reserve mem
    // otherwise file is damaged or incomplete
    constexpr uint64_t record_size = 2 * sizeof(double) + SIFT_DIMENSION * sizeof(float);
    if (!in || length < static_cast<std::streamoff>(sizeof(count))) {
        return false;
    }
    uint64_t bytes = static_cast<uint64_t>(length) - sizeof(count);
    if (bytes % record_size != 0 || count != bytes / record_size) {
        return false;
    }

    // read the keypoints into a separate struct, features is only changed if everything was read
    SiftFeatures loaded;
    loaded.points.resize(count);
    loaded.descriptors.resize(count * SIFT_DIMENSION);
    for (uint64_t i = 0; i < count; ++i) {
        Point& point = loaded.points[i];
        float* descriptor = loaded.descriptors.data() + i * SIFT_DIMENSION;
        in.read(reinterpret_cast<char*>(&point.x), sizeof(point.x));
        in.read(reinterpret_cast<char*>(&point.y), sizeof(point.y));
        in.read(reinterpret_cast<char*>(descriptor), SIFT_DIMENSION * sizeof(float));
        if (!in) {
            return false;
        }
    }
    features = std::move(loaded);
    return true;
}

// saves one image's features to its cache file, consistent with the layout used by readFeatures
static void writeFeatures(const fs::path& path, const SiftFeatures& features) {

    // create the cache folders if they don't exist yet
    fs::create_directories(path.parent_path());

    // each process gets its own temporary file, and readers only see the completed file, we rename at the end
    // for safety
    std::string tmp = path.string() + ".XXXXXX";
    int fd = mkstemp(tmp.data());
    if (fd == -1) {
        throw std::runtime_error("Error: Could not create SIFT cache file " + tmp);
    }
    close(fd);

    try {
        // write the features
        std::ofstream out(tmp, std::ios::binary);
        uint64_t count = features.size();
        out.write(reinterpret_cast<const char*>(&count), sizeof(count));
        for (size_t i = 0; i < features.size(); ++i) {
            const Point& point = features.points[i];
            out.write(reinterpret_cast<const char*>(&point.x), sizeof(point.x));
            out.write(reinterpret_cast<const char*>(&point.y), sizeof(point.y));
            out.write(reinterpret_cast<const char*>(features.descriptor(i)),
                      SIFT_DIMENSION * sizeof(float));
        }
        out.close();
        if (!out) {
            throw std::runtime_error("Error: Could not write SIFT cache file " + tmp);
        }

        // get the cache file its real final name
        fs::rename(tmp, path);
    }
    catch (...) {
        // if anything goes wrong, delete the temporary file and pass the error on
        std::error_code ignored;
        fs::remove(tmp, ignored);
        throw;
    }
}

SiftFeatures loadOrBuildSiftFeatures(const std::string& image_path, const std::string& cache_dir,
                                    cv::Ptr<cv::SIFT>& sift) {

    // the cache file has the full path of the image, so images with the same name don't clash
    // sift-v1 is the version of the cache file format, so if we change it we can ignore old cache files
    fs::path image = fs::canonical(image_path);
    fs::path cache_path = fs::path(cache_dir) / "sift-v1" / image.relative_path();
    cache_path += ".bin";

    // use the cache file only if it exists, is newer than the image, and can be read
    SiftFeatures features;
    auto image_time = fs::last_write_time(image);
    std::error_code cache_error;
    auto cache_time = fs::last_write_time(cache_path, cache_error);
    if (!cache_error && cache_time >= image_time && readFeatures(cache_path, features)) {
        return features;
    }

    // otherwise run SIFT on the image and save the result for next time
    // extractSIFT gives one vector per descriptor, we copy them one after the other into the single array
    std::vector<std::vector<float>> extracted = extractSIFT(image.string(), sift, &features.points);
    features.descriptors.reserve(extracted.size() * SIFT_DIMENSION);
    for (const std::vector<float>& descriptor : extracted) {
        features.descriptors.insert(features.descriptors.end(), descriptor.begin(), descriptor.end());
    }
    writeFeatures(cache_path, features);
    return features;
}
