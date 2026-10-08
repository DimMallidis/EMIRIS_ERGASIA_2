#include "test_framework.hpp"
#include "exact.hpp"
#include <stdexcept>

// points on a line, the query at 2.1 has neighbors 2, 3, 1, 4, 0 in this order
TEST(exact_returns_sorted_nearest) {
    Matrix db = {{0.0f}, {1.0f}, {2.0f}, {3.0f}, {4.0f}};
    std::vector<Neighbor> res = exactSearch(db, {2.1f}, 3);

    CHECK(res.size() == 3);
    CHECK(res[0].index == 2);
    CHECK(res[1].index == 3);
    CHECK(res[2].index == 1);
    CHECK_NEAR(res[0].dist, 0.01f, 1e-5f);
    CHECK(res[0].dist <= res[1].dist && res[1].dist <= res[2].dist);
}

// with less than k vectors all of them are returned
TEST(exact_fewer_than_k) {
    Matrix db = {{0.0f, 0.0f}, {1.0f, 1.0f}};
    std::vector<Neighbor> res = exactSearch(db, {0.0f, 0.0f}, 10);
    CHECK(res.size() == 2);
    CHECK(res[0].index == 0);
}

// empty database or k <= 0 give an empty result
TEST(exact_empty_database_and_zero_k) {
    Matrix empty;
    CHECK(exactSearch(empty, {1.0f}, 10).empty());

    Matrix db = {{1.0f}};
    CHECK(exactSearch(db, {1.0f}, 0).empty());
}

// equal distances are ordered by index
TEST(exact_ties_by_index) {
    Matrix db = {{1.0f}, {-1.0f}, {1.0f}};
    std::vector<Neighbor> res = exactSearch(db, {0.0f}, 3);
    CHECK(res[0].index == 0);
    CHECK(res[1].index == 1);
    CHECK(res[2].index == 2);
}

// a query with the wrong dimension is an error
TEST(exact_dimension_mismatch_throws) {
    Matrix db = {{1.0f, 2.0f}};
    CHECK_THROWS(exactSearch(db, {1.0f}, 1), std::invalid_argument);
}

// re-ranking only looks at the given candidates
TEST(rank_candidates_subset) {
    Matrix db = {{0.0f}, {1.0f}, {2.0f}, {3.0f}};
    std::vector<Neighbor> res = rankCandidates(db, {0.0f}, {3, 2}, 10);
    CHECK(res.size() == 2);
    CHECK(res[0].index == 2);
    CHECK(res[1].index == 3);
}

// the class gives the same result as the function and fails before build
TEST(exact_class_interface) {
    Matrix db = {{0.0f}, {5.0f}, {1.0f}};
    ExactSearch index;
    CHECK_THROWS(index.search({0.0f}, 1), std::logic_error);

    index.build(db);
    std::vector<Neighbor> res = index.search({0.9f}, 2);
    CHECK(res.size() == 2);
    CHECK(res[0].index == 2);
    CHECK(res[1].index == 0);
}
