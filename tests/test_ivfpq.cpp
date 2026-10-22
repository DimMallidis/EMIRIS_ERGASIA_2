#include "test_framework.hpp"
#include "exact.hpp"
#include "ivfpq.hpp"
#include "test_data.hpp"
#include <stdexcept>

// invalid parameters are rejected
TEST(ivfpq_invalid_parameters) {
    CHECK_THROWS(IVFPQ(0, 0, 4, 8, 1), std::invalid_argument);
    CHECK_THROWS(IVFPQ(0, 5, 0, 8, 1), std::invalid_argument);
    CHECK_THROWS(IVFPQ(0, 5, 4, 0, 1), std::invalid_argument);
    CHECK_THROWS(IVFPQ(0, 5, 4, 9, 1), std::invalid_argument);
}

// K must be divisible by M
TEST(ivfpq_dimension_not_divisible) {
    Matrix db = randomHistograms(50, 10, 1);
    IVFPQ index(0, 5, 4, 4, 1);
    CHECK_THROWS(index.build(db), std::invalid_argument);
}

// the returned distance is the exact distance of the query from the reconstructed vector
TEST(ivfpq_adc_equals_reconstructed_distance) {
    Matrix db = randomHistograms(300, 16, 2);
    IVFPQ index(8, 8, 4, 4, 1);
    index.build(db);
    std::vector<float> query = randomHistograms(1, 16, 40)[0];

    std::vector<Neighbor> res = index.search(query, 10);
    CHECK(res.size() == 10);
    for (const Neighbor& n : res) {
        CHECK_NEAR(n.dist, squaredDistance(query, index.reconstruct(n.index)), 1e-6f);
    }
    for (size_t i = 1; i < res.size(); ++i) {
        CHECK(res[i - 1].dist <= res[i].dist);
    }
}

// with at most 2^nbits points every point is its own codeword, so the codes are lossless
TEST(ivfpq_lossless_when_few_points) {
    Matrix db = randomHistograms(20, 8, 3);
    IVFPQ index(4, 4, 2, 5, 1);
    index.build(db);
    for (int i = 0; i < 20; ++i) {
        CHECK(squaredDistance(index.reconstruct(i), db[i]) < 1e-10f);
    }

    std::vector<float> query = randomHistograms(1, 8, 41)[0];
    std::vector<Neighbor> approx = index.search(query, 5);
    std::vector<Neighbor> exact = exactSearch(db, query, 5);
    for (size_t i = 0; i < exact.size() && i < approx.size(); ++i) {
        CHECK(approx[i].index == exact[i].index);
    }
}

// default number of clusters, empty database and fewer results than k
TEST(ivfpq_defaults_and_edges) {
    Matrix db = randomHistograms(64, 16, 4);
    IVFPQ index(0, 1, 16, 8, 1);
    index.build(db);
    CHECK(index.clusters() == 5);
    CHECK(index.search(db[0], 100).size() <= db.size());

    Matrix empty;
    IVFPQ none(0, 5, 4, 8, 1);
    none.build(empty);
    CHECK(none.search({0.5f, 0.5f, 0.0f, 0.0f}, 10).empty());
}

// same seed gives the same result
TEST(ivfpq_deterministic) {
    Matrix db = randomHistograms(200, 16, 5);
    IVFPQ a(0, 3, 4, 6, 9);
    IVFPQ b(0, 3, 4, 6, 9);
    a.build(db);
    b.build(db);
    std::vector<Neighbor> ra = a.search(db[1], 10);
    std::vector<Neighbor> rb = b.search(db[1], 10);
    CHECK(ra.size() == rb.size());
    for (size_t i = 0; i < ra.size() && i < rb.size(); ++i) {
        CHECK(ra[i].index == rb[i].index);
    }
}
