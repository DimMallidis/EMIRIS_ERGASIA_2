#include "test_framework.hpp"
#include "exact.hpp"
#include "lsh.hpp"
#include "test_data.hpp"
#include <stdexcept>

// h(x) = floor((v·x + t) / w) for a hand made projection
TEST(projection_hash_value) {
    RandomProjection p;
    p.v = {1.0f, 2.0f};
    p.t = 0.5f;
    CHECK(projectionHash(p, {1.0f, 1.0f}, 1.0) == 3);   // floor(3.5)
    CHECK(projectionHash(p, {-1.0f, -1.0f}, 1.0) == -3); // floor(-2.5)
    CHECK_THROWS(projectionHash(p, {1.0f}, 1.0), std::invalid_argument);
}

// invalid parameters are rejected
TEST(lsh_invalid_parameters) {
    CHECK_THROWS(LSH(0, 5, 0.05, 1), std::invalid_argument);
    CHECK_THROWS(LSH(4, 0, 0.05, 1), std::invalid_argument);
    CHECK_THROWS(LSH(4, 5, 0.0, 1), std::invalid_argument);
}

// a database point used as query is always in its own buckets, so it is found first
TEST(lsh_finds_identical_point) {
    Matrix db = randomHistograms(200, 16, 7);
    LSH index(4, 5, 0.05, 1);
    index.build(db);
    for (int i = 0; i < 200; i += 37) {
        std::vector<Neighbor> res = index.search(db[i], 10);
        CHECK(!res.empty());
        CHECK(res[0].index == i);
        CHECK(res.size() <= 10);
    }
}

// the same seed gives the same results, the candidates are not repeated
TEST(lsh_deterministic_and_deduplicated) {
    Matrix db = randomHistograms(300, 16, 3);
    LSH a(4, 5, 0.05, 42);
    LSH b(4, 5, 0.05, 42);
    a.build(db);
    b.build(db);

    std::vector<int> cand = a.candidates(db[0]);
    std::vector<char> seen(db.size(), 0);
    for (int c : cand) {
        CHECK(!seen[c]);
        seen[c] = 1;
    }

    std::vector<Neighbor> ra = a.search(db[5], 10);
    std::vector<Neighbor> rb = b.search(db[5], 10);
    CHECK(ra.size() == rb.size());
    for (size_t i = 0; i < ra.size() && i < rb.size(); ++i) {
        CHECK(ra[i].index == rb[i].index);
    }
}

// with a huge cell all points share one bucket, so lsh is the same as exact search
TEST(lsh_large_w_equals_exact) {
    Matrix db = randomHistograms(100, 8, 11);
    LSH index(4, 2, 1e6, 1);
    index.build(db);
    std::vector<float> query = randomHistograms(1, 8, 99)[0];

    std::vector<Neighbor> approx = index.search(query, 10);
    std::vector<Neighbor> exact = exactSearch(db, query, 10);
    CHECK(approx.size() == exact.size());
    for (size_t i = 0; i < exact.size() && i < approx.size(); ++i) {
        CHECK(approx[i].index == exact[i].index);
    }
}

// empty database gives no results
TEST(lsh_empty_database) {
    Matrix db;
    LSH index(4, 5, 0.05, 1);
    index.build(db);
    CHECK(index.search({0.5f, 0.5f}, 10).empty());
}
