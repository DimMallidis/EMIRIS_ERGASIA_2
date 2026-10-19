#include "config.hpp"
#include "evaluation.hpp"
#include "index.hpp"
#include "output.hpp"
#include "preprocess.hpp"
#include <chrono>
#include <exception>
#include <iostream>
#include <stdexcept>

// parameters without a default value must be given on the command line
static void checkConfig(const Config& config) {
    if (config.hp_path.empty() || config.split_file.empty() || config.output_file.empty()) {
        throw std::invalid_argument("Error: -hp, -split and -o are required");
    }
    if (config.D > 0 && config.mir_path.empty()) {
        throw std::invalid_argument("Error: -mir is required when -D is larger than 0");
    }
    if (config.vocab <= 0 || config.S <= 0 || config.D < 0) {
        throw std::invalid_argument("Error: -vocab and -S must be positive and -D must not be negative");
    }
    if (config.query_set != "validation" && config.query_set != "test") {
        throw std::invalid_argument("Error: -set must be validation or test");
    }
}

// the preprocessing gives {id, vector} pairs, the search part expects the vectors and the ids separately
static VectorSet toVectorSet(const std::vector<ImageVector>& images) {
    VectorSet set;
    set.vectors.reserve(images.size());
    set.ids.reserve(images.size());
    for (const ImageVector& image : images) {
        set.vectors.push_back(image.vec);
        set.ids.push_back(image.id);
    }
    return set;
}

int main(int argc, char** argv) {
    try {
        Config config = parseArguments(argc, argv);
        checkConfig(config);

        // the method is created first, so a wrong method is reported before the long preprocessing
        std::unique_ptr<SearchIndex> index = createIndex(config);

        // train sequences build the vocabulary, the chosen set gives the queries and their relevant images
        DatasetSplit split = readSplitFile(config.split_file);
        const std::vector<std::string>& active_seqs = (config.query_set == "test") ? split.test : split.validation;

        std::vector<std::vector<float>> centers = buildVocabulary(config.hp_path, split.train, config.vocab, config.S, config.seed);

        std::vector<ImageVector> query_images;
        std::vector<ImageVector> database_images;
        buildQueriesAndDatabase(config, active_seqs, centers, query_images, database_images);
        VectorSet queries = toVectorSet(query_images);
        VectorSet database = toVectorSet(database_images);

        auto start = std::chrono::steady_clock::now();
        index->build(database.vectors);
        std::cerr << "index: " << index->name() << " built in "
                  << std::chrono::duration<double>(std::chrono::steady_clock::now() - start).count() << " s\n";

        std::vector<QueryResult> results = runQueries(*index, database, queries);
        writeResultsFile(config.output_file, index->name(), results, summarize(results));
        printSummary(std::cout, index->name(), results);
    }
    catch (const std::exception& e) {
        std::cerr << e.what() << "\n";
        return 1;
    }
    return 0;
}
