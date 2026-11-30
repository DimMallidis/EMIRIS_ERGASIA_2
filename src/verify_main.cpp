#include "cached_preprocess.hpp"
#include "config.hpp"
#include "verification.hpp"
#include "verification_output.hpp"
#include <opencv2/core.hpp>
#include <filesystem>
#include <iostream>
#include <set>
#include <stdexcept>

// verify executable: checks the arguments and paths, loads the cached vocabulary and vectors, builds the index and verifies the candidates
int main(int argc, char** argv) {
    try {
        Config config = parseArguments(argc, argv);
        validateVerificationConfig(config);
        DatasetSplit split = readSplitFile(config.split_file);
        if (split.train.size() != 70 || split.validation.size() != 23 || split.test.size() != 23) {
            throw std::invalid_argument("Error: the original 70/23/23 split is required");
        }
        std::set<std::string> sequences;
        for (const auto* part : {&split.train, &split.validation, &split.test}) {
            for (const auto& name : *part) {
                if (!sequences.insert(name).second) {
                    throw std::invalid_argument("Error: repeated sequence in split");
                }
            }
        }
        namespace fs = std::filesystem;
        if (!fs::exists(fs::path(config.hp_path) / split.train[0] / "1.ppm") &&
            fs::exists(fs::path(config.hp_path) / "hpatches-sequences-release")) {
            config.hp_path = (fs::path(config.hp_path) / "hpatches-sequences-release").string();
        }
        if (config.D > 0 && !fs::exists(fs::path(config.mir_path) / "im1.jpg") &&
            fs::exists(fs::path(config.mir_path) / "mirflickr")) {
            config.mir_path = (fs::path(config.mir_path) / "mirflickr").string();
        }
        if (!fs::exists(fs::path(config.hp_path) / split.train[0] / "1.ppm")) {
            throw std::invalid_argument("Error: invalid HPatches path");
        }
        if (config.D > 0 && !fs::exists(fs::path(config.mir_path) / "im1.jpg")) {
            throw std::invalid_argument("Error: invalid MIRFlickr path");
        }
        auto index = createIndex(config);
        cv::setNumThreads(1);
        Eigen::setNbThreads(1);
        Matrix centers = loadOrBuildVocabulary(config, split, "cache");
        VectorSet queries, database;
        loadOrBuildVectors(config, split, centers, "cache", queries, database);
        if (queries.ids.size() != 23 || database.ids.size() < 115) {
            throw std::runtime_error("Error: incomplete split data");
        }
        index->build(database.vectors);
        // feature cache of the original SIFT descriptors
        auto results = runVerification(*index, database, queries, config, "cache/features-v1");
        auto parent = fs::path(config.output_file).parent_path();
        if (!parent.empty()) {
            fs::create_directories(parent);
        }
        writeVerificationFile(config.output_file, index->name(), results, config,
                              static_cast<int>(database.ids.size()) - 115);
        printVerificationSummary(std::cout, index->name(), results, config.candidates);
    }
    catch (const std::exception& error) {
        std::cerr << error.what() << "\n";
        return 1;
    }
    return 0;
}
