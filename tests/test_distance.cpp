#include "test_framework.hpp"
#include "distance.hpp"
#include <stdexcept>

// (0,0) - (3,4) is the classic 3-4-5 triangle
TEST(distance_known_values) {
    std::vector<float> a = {0.0f, 0.0f};
    std::vector<float> b = {3.0f, 4.0f};
    CHECK_NEAR(squaredDistance(a, b), 25.0f, 1e-6f);
    CHECK_NEAR(euclideanDistance(a, b), 5.0f, 1e-6f);
}

// distance of a vector from itself is zero and the distance is symmetric
TEST(distance_zero_and_symmetric) {
    std::vector<float> a = {0.25f, 0.5f, 0.25f};
    std::vector<float> b = {0.1f, 0.2f, 0.7f};
    CHECK_NEAR(squaredDistance(a, a), 0.0f, 1e-7f);
    CHECK_NEAR(squaredDistance(a, b), squaredDistance(b, a), 1e-7f);
}

// empty vectors are allowed and have zero distance
TEST(distance_empty_vectors) {
    std::vector<float> a;
    std::vector<float> b;
    CHECK_NEAR(squaredDistance(a, b), 0.0f, 1e-7f);
}

// different dimensions are an error
TEST(distance_dimension_mismatch_throws) {
    std::vector<float> a = {1.0f, 2.0f};
    std::vector<float> b = {1.0f, 2.0f, 3.0f};
    CHECK_THROWS(squaredDistance(a, b), std::invalid_argument);
}

// ties in distance are broken by the smaller index
TEST(closer_neighbor_tie_break) {
    CHECK(closerNeighbor({5, 0.1f}, {2, 0.2f}));
    CHECK(closerNeighbor({2, 0.1f}, {5, 0.1f}));
    CHECK(!closerNeighbor({5, 0.1f}, {2, 0.1f}));
}
