#include "test_framework.hpp"
#include "evaluation.hpp"
#include "index.hpp"
#include "test_data.hpp"
#include <stdexcept>

// builds a config from command line style arguments
static Config configFrom(std::vector<std::string> args) {
    std::vector<char*> argv;
    static std::string program = "search";
    argv.push_back(program.data());
    for (std::string& a : args) {
        argv.push_back(a.data());
    }
    return parseArguments(static_cast<int>(argv.size()), argv.data());
}

// every flag creates the matching method
TEST(create_index_for_every_method) {
    CHECK(createIndex(configFrom({"-exact"}))->name() == "Exact Search");
    CHECK(createIndex(configFrom({"-lsh"}))->name() == "LSH");
    CHECK(createIndex(configFrom({"-hypercube"}))->name() == "Hypercube");
    CHECK(createIndex(configFrom({"-ivfflat"}))->name() == "IVFFlat");
    CHECK(createIndex(configFrom({"-ivfpq"}))->name() == "IVFPQ");
}

// no method or invalid parameters are errors
TEST(create_index_errors) {
    CHECK_THROWS(createIndex(configFrom({})), std::invalid_argument);
    CHECK_THROWS(createIndex(configFrom({"-lsh", "-k", "0"})), std::invalid_argument);
}

// all methods run end to end on the same synthetic set and find a database point used as query
TEST(all_methods_end_to_end) {
    VectorSet db;
    db.vectors = randomHistograms(500, 16, 12);
    for (int i = 0; i < 500; ++i) {
        db.ids.push_back("im" + std::to_string(i + 1) + ".jpg");
    }
    VectorSet queries;
    queries.vectors = {db.vectors[42]};
    queries.ids = {"v_test"};

    for (std::string method : {"-exact", "-lsh", "-hypercube", "-ivfflat", "-ivfpq"}) {
        Config config = configFrom({method, "-M", "4"});
        std::unique_ptr<SearchIndex> index = createIndex(config);
        index->build(db.vectors);

        std::vector<QueryResult> results = runQueries(*index, db, queries);
        CHECK(results.size() == 1);
        CHECK(!results[0].ranked_ids.empty());
        CHECK(results[0].ranked_ids.size() <= 10);
        if (method != "-ivfpq") {
            // ivfpq ranks by approximate distances, the others re-rank exactly
            CHECK(results[0].ranked_ids[0] == "im43.jpg");
        }
    }
}
