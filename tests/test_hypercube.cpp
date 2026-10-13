#include "test_framework.hpp"
#include "exact.hpp"
#include "hypercube.hpp"
#include "test_data.hpp"
#include <bitset>
#include <set>
#include <stdexcept>

// number of different bits of two vertices
static int hamming(uint32_t a, uint32_t b) {
    return static_cast<int>(std::bitset<32>(a ^ b).count());
}

// invalid parameters are rejected
TEST(hypercube_invalid_parameters) {
    CHECK_THROWS(Hypercube(0, 0.05, 500, 10, 1), std::invalid_argument);
    CHECK_THROWS(Hypercube(31, 0.05, 500, 10, 1), std::invalid_argument);
    CHECK_THROWS(Hypercube(10, 0.0, 500, 10, 1), std::invalid_argument);
    CHECK_THROWS(Hypercube(10, 0.05, 0, 10, 1), std::invalid_argument);
    CHECK_THROWS(Hypercube(10, 0.05, 500, 0, 1), std::invalid_argument);
}

// probes start from the query vertex, never decrease in hamming distance and never repeat
TEST(hypercube_probe_order_hamming) {
    std::vector<uint32_t> order = Hypercube::probeOrder(0b0101, 4, 16);
    CHECK(order.size() == 16);
    CHECK(order[0] == 0b0101);
    std::set<uint32_t> unique(order.begin(), order.end());
    CHECK(unique.size() == 16);
    for (size_t i = 1; i < order.size(); ++i) {
        CHECK(hamming(order[i - 1], 0b0101) <= hamming(order[i], 0b0101));
    }
    // 1 vertex at distance 0 and 4 at distance 1
    for (size_t i = 1; i <= 4; ++i) {
        CHECK(hamming(order[i], 0b0101) == 1);
    }
}

// the order stops at the requested number of vertices
TEST(hypercube_probe_order_count) {
    CHECK(Hypercube::probeOrder(0, 10, 10).size() == 10);
    CHECK(Hypercube::probeOrder(0, 3, 100).size() == 8);
}

// never more than M candidates, and a point used as query is in its own vertex
TEST(hypercube_respects_M) {
    Matrix db = randomHistograms(500, 16, 5);
    Hypercube index(3, 1e6, 50, 8, 1);  // huge w, every point in the same vertex
    index.build(db);
    CHECK(index.candidates(db[0]).size() == 50);
    CHECK(index.search(db[0], 10).size() == 10);
}

// with probes = 1 only the query vertex is checked
TEST(hypercube_single_probe_same_vertex) {
    Matrix db = randomHistograms(300, 16, 9);
    Hypercube index(6, 0.05, 1000, 1, 3);
    index.build(db);
    uint32_t qv = index.vertex(db[10]);
    std::vector<int> cand = index.candidates(db[10]);
    CHECK(!cand.empty());
    for (int c : cand) {
        CHECK(index.vertex(db[c]) == qv);
    }
    CHECK(index.search(db[10], 1)[0].index == 10);
}

// checking every vertex without a candidate limit gives the exact result
TEST(hypercube_all_vertices_equals_exact) {
    Matrix db = randomHistograms(200, 8, 13);
    Hypercube index(4, 0.05, 1000, 16, 2);
    index.build(db);
    std::vector<float> query = randomHistograms(1, 8, 77)[0];

    std::vector<Neighbor> approx = index.search(query, 10);
    std::vector<Neighbor> exact = exactSearch(db, query, 10);
    CHECK(approx.size() == exact.size());
    for (size_t i = 0; i < exact.size() && i < approx.size(); ++i) {
        CHECK(approx[i].index == exact[i].index);
    }
}

// same seed gives the same vertices
TEST(hypercube_deterministic) {
    Matrix db = randomHistograms(50, 8, 21);
    Hypercube a(10, 0.05, 500, 10, 7);
    Hypercube b(10, 0.05, 500, 10, 7);
    a.build(db);
    b.build(db);
    for (const auto& x : db) {
        CHECK(a.vertex(x) == b.vertex(x));
    }
}
