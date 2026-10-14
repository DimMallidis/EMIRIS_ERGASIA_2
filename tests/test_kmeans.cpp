#include "test_framework.hpp"
#include "kmeans.hpp"
#include <random>
#include <stdexcept>

// three well separated groups of points around known centers
static Matrix threeGroups(unsigned seed) {
    std::mt19937 rng(seed);
    std::normal_distribution<float> noise(0.0f, 0.05f);
    const float centers[3][2] = {{0.0f, 0.0f}, {5.0f, 5.0f}, {10.0f, 0.0f}};

    Matrix data;
    for (int g = 0; g < 3; ++g) {
        for (int i = 0; i < 30; ++i) {
            data.push_back({centers[g][0] + noise(rng), centers[g][1] + noise(rng)});
        }
    }
    return data;
}

// every true center is found by one centroid and every group gets one cluster
TEST(kmeans_finds_separated_clusters) {
    Matrix data = threeGroups(1);
    KMeansResult res = kmeans(data, 3, 42);
    CHECK(res.centroids.size() == 3);
    CHECK(res.assignments.size() == data.size());

    Matrix truth = {{0.0f, 0.0f}, {5.0f, 5.0f}, {10.0f, 0.0f}};
    for (const auto& center : truth) {
        int c = nearestCentroid(res.centroids, center);
        CHECK(squaredDistance(res.centroids[c], center) < 0.01f);
    }

    // points of the same group share a cluster
    for (int g = 0; g < 3; ++g) {
        for (int i = 1; i < 30; ++i) {
            CHECK(res.assignments[g * 30 + i] == res.assignments[g * 30]);
        }
    }
}

// every point is assigned to its nearest centroid after convergence
TEST(kmeans_assignments_are_nearest) {
    Matrix data = threeGroups(2);
    KMeansResult res = kmeans(data, 4, 7);
    for (size_t i = 0; i < data.size(); ++i) {
        CHECK(res.assignments[i] == nearestCentroid(res.centroids, data[i]));
    }
}

// same seed gives the same centroids
TEST(kmeans_deterministic) {
    Matrix data = threeGroups(3);
    KMeansResult a = kmeans(data, 3, 5);
    KMeansResult b = kmeans(data, 3, 5);
    CHECK(a.assignments == b.assignments);
    CHECK(a.centroids == b.centroids);
}

// k = n puts every point in its own cluster, duplicate points do not break the initialization
TEST(kmeans_k_equals_n_and_duplicates) {
    Matrix data = {{1.0f}, {2.0f}, {3.0f}};
    KMeansResult res = kmeans(data, 3, 1);
    for (size_t i = 0; i < data.size(); ++i) {
        CHECK(squaredDistance(res.centroids[res.assignments[i]], data[i]) == 0.0f);
    }

    Matrix same = {{1.0f}, {1.0f}, {1.0f}};
    CHECK(kmeans(same, 2, 1).centroids.size() == 2);
}

// invalid k or empty data are rejected
TEST(kmeans_invalid_input) {
    Matrix data = {{1.0f}, {2.0f}};
    CHECK_THROWS(kmeans(data, 0, 1), std::invalid_argument);
    CHECK_THROWS(kmeans(data, 3, 1), std::invalid_argument);
    CHECK_THROWS(kmeans(Matrix(), 1, 1), std::invalid_argument);
}
