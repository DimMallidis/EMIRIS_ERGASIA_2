#include "feature_cache.hpp"
#include <opencv2/core/version.hpp>
#include <cmath>
#include <fstream>
#include <iomanip>
#include <sstream>
#include <stdexcept>

// FNV-1a with the 64-bit offset and prime
std::uint64_t stableHash(const std::string& text) {
    std::uint64_t hash = 14695981039346656037ULL;
    for (unsigned char c : text) {
        hash ^= c;
        hash *= 1099511628211ULL;
    }
    return hash;
}

// raw binary read and write of one value
template <class T> static bool read(std::istream& stream, T& value) {
    return static_cast<bool>(stream.read(reinterpret_cast<char*>(&value), sizeof(value)));
}

template <class T> static void write(std::ostream& stream, const T& value) {
    stream.write(reinterpret_cast<const char*>(&value), sizeof(value));
}

// cache file: magic, count, width, height, then position and descriptor of every keypoint
ImageFeatures loadFeatures(const std::filesystem::path& source, const std::string& id,
                           const std::filesystem::path& dir) {
    namespace fs = std::filesystem;
    // cache identity includes source metadata and the SIFT implementation version
    auto canonical = fs::canonical(source);
    std::string fingerprint = canonical.string() + ":" + std::to_string(fs::file_size(source)) + ":" +
                              std::to_string(fs::last_write_time(source).time_since_epoch().count()) + ":" +
                              CV_VERSION + ":SIFT-default-v1";
    std::ostringstream key;
    key << std::hex << stableHash(fingerprint);
    fs::path file = dir / (key.str() + ".bin");
    // a file is used only if the header and the exact file size are right and all values are finite
    constexpr std::uint64_t magic = 0x5349465446503031ULL;
    ImageFeatures result;
    result.id = id;
    std::ifstream in(file, std::ios::binary);
    std::uint64_t signature = 0, count = 0, width = 0, height = 0;
    if (in && read(in, signature) && read(in, count) && read(in, width) && read(in, height) && signature == magic &&
        count <= 10000000 && width > 0 && width <= 1000000 && height > 0 && height <= 1000000 &&
        fs::file_size(file) == 4 * sizeof(std::uint64_t) + count * (2 * sizeof(double) + 128 * sizeof(float))) {
        result.width = static_cast<int>(width);
        result.height = static_cast<int>(height);
        result.points.resize(count);
        result.descriptors.resize(count);
        bool valid = true;
        for (std::size_t i = 0; i < count; ++i) {
            valid = read(in, result.points[i].x) && read(in, result.points[i].y) && valid;
            in.read(reinterpret_cast<char*>(result.descriptors[i].data()), 128 * sizeof(float));
            valid = valid && static_cast<bool>(in) && std::isfinite(result.points[i].x) &&
                    std::isfinite(result.points[i].y);
            for (float value : result.descriptors[i]) {
                valid = valid && std::isfinite(value);
            }
        }
        if (valid) {
            return result;
        }
    }
    // the cache was missing or invalid, extract again and write through a temporary file so that a partial file is never read
    result = extractFeatures(source, id);
    fs::create_directories(dir);
    fs::path temporary = file;
    temporary += ".tmp";
    {
        std::ofstream out(temporary, std::ios::binary | std::ios::trunc);
        write(out, magic);
        write(out, static_cast<std::uint64_t>(result.points.size()));
        write(out, static_cast<std::uint64_t>(result.width));
        write(out, static_cast<std::uint64_t>(result.height));
        for (std::size_t i = 0; i < result.points.size(); ++i) {
            write(out, result.points[i].x);
            write(out, result.points[i].y);
            out.write(reinterpret_cast<const char*>(result.descriptors[i].data()), 128 * sizeof(float));
        }
        out.close();
        if (!out) {
            throw std::runtime_error("Error: could not write feature cache " + temporary.string());
        }
    }
    fs::rename(temporary, file);
    return result;
}
