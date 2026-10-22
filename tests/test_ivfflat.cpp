#include "test_framework.hpp"
#include "exact.hpp"
#include "ivfflat.hpp"
#include "test_data.hpp"
#include <stdexcept>

// ceil(sqrt(n)) for perfect squares and the values around them
TEST(training_sample_ceil_sqrt) {
    CHECK(trainingSampleSize(1) == 1);
    CHECK(trainingSampleSize(15) == 4);
    CHECK(trainingSampleSize(16) == 4);
    CHECK(trainingSampleSize(17) == 5);
    CHECK(trainingSampleSize(1115) == 34);
    CHECK(trainingSampleSize(25115) == 159);
}

// round(n^(1/4)) with the minimum of 5, for the database sizes of the experiments
TEST(default_clusters_fourth_root) {
    CHECK(defaultClusters(1) == 1);
    CHECK(defaultClusters(100) == 5);
    CHECK(defaultClusters(1115) == 6);
    CHECK(defaultClusters(5115) == 8);
    CHECK(defaultClusters(10115) == 10);
    CHECK(defaultClusters(25115) == 13);
}

// invalid nprobe is rejected
TEST(ivfflat_invalid_parameters) {
    CHECK_THROWS(IVFFlat(10, 0, 1), std::invalid_argument);
}

// default and capped number of clusters
TEST(ivfflat_cluster_count) {
    Matrix db = randomHistograms(100, 8, 1);
    IVFFlat by_default(0, 5, 1);
    by_default.build(db);
    CHECK(by_default.clusters() == 5);

    Matrix small = randomHistograms(3, 8, 1);
    IVFFlat capped(10, 5, 1);
    capped.build(small);
    CHECK(capped.clusters() == 3);
}

// checking all lists is the same as exact search
TEST(ivfflat_all_lists_equals_exact) {
    Matrix db = randomHistograms(300, 16, 4);
    IVFFlat index(12, 12, 1);
    index.build(db);
    std::vector<float> query = randomHistograms(1, 16, 50)[0];

    CHECK(index.candidates(query).size() == db.size());
    std::vector<Neighbor> approx = index.search(query, 10);
    std::vector<Neighbor> exact = exactSearch(db, query, 10);
    for (size_t i = 0; i < exact.size() && i < approx.size(); ++i) {
        CHECK(approx[i].index == exact[i].index);
    }
}

// with nprobe = 1 a database point used as query is found, and fewer than n points are checked
TEST(ivfflat_single_probe) {
    Matrix db = randomHistograms(400, 16, 8);
    IVFFlat index(20, 1, 3);
    index.build(db);
    CHECK(index.candidates(db[7]).size() < db.size());
    CHECK(index.search(db[7], 1)[0].index == 7);
}

// same seed gives the same result
TEST(ivfflat_deterministic) {
    Matrix db = randomHistograms(200, 8, 6);
    IVFFlat a(0, 2, 9);
    IVFFlat b(0, 2, 9);
    a.build(db);
    b.build(db);
    std::vector<float> query = randomHistograms(1, 8, 60)[0];
    std::vector<Neighbor> ra = a.search(query, 10);
    std::vector<Neighbor> rb = b.search(query, 10);
    CHECK(ra.size() == rb.size());
    for (size_t i = 0; i < ra.size() && i < rb.size(); ++i) {
        CHECK(ra[i].index == rb[i].index);
    }
}
