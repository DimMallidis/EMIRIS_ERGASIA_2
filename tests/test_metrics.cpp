#include "test_framework.hpp"
#include "metrics.hpp"

// only images of the same sequence are relevant, a common prefix is not enough
TEST(relevance_by_sequence_prefix) {
    CHECK(isRelevant("v_bird/2", "v_bird"));
    CHECK(!isRelevant("v_birdhouse/2", "v_bird"));
    CHECK(!isRelevant("im123.jpg", "v_bird"));
    CHECK(!isRelevant("v_bird", "v_bird"));
}

// example of the assignment, 3 of the 5 relevant images in the top 10 give Recall@10 = 0.6
TEST(recall_assignment_example) {
    std::vector<std::string> ranked = {
        "v_bird/2", "im1.jpg", "im2.jpg", "v_bird/4", "im3.jpg",
        "im4.jpg", "v_bird/6", "im5.jpg", "im6.jpg", "im7.jpg"};
    CHECK_NEAR(recallAtN(ranked, "v_bird", 10), 0.6, 1e-12);
    CHECK_NEAR(recallAtN(ranked, "v_bird", 5), 0.4, 1e-12);
}

// relevant at ranks 1, 3, 6 give AP = (1/1 + 2/3 + 3/6) / 5
TEST(average_precision_known_value) {
    std::vector<std::string> ranked = {
        "v_boat/2", "im1.jpg", "v_boat/3", "im2.jpg", "im3.jpg",
        "v_boat/5", "im4.jpg", "im5.jpg", "im6.jpg", "im7.jpg"};
    double expected = (1.0 + 2.0 / 3.0 + 3.0 / 6.0) / 5.0;
    CHECK_NEAR(averagePrecisionAt10(ranked, "v_boat"), expected, 1e-12);
}

// all five relevant images at the top give perfect scores
TEST(metrics_perfect_ranking) {
    std::vector<std::string> ranked = {
        "i_x/2", "i_x/3", "i_x/4", "i_x/5", "i_x/6",
        "im1.jpg", "im2.jpg", "im3.jpg", "im4.jpg", "im5.jpg"};
    CHECK_NEAR(recallAtN(ranked, "i_x", 5), 1.0, 1e-12);
    CHECK_NEAR(averagePrecisionAt10(ranked, "i_x"), 1.0, 1e-12);
}

// relevant images after rank 10 are ignored
TEST(average_precision_ignores_after_top10) {
    std::vector<std::string> ranked(10, "im1.jpg");
    ranked.push_back("i_x/2");
    CHECK_NEAR(averagePrecisionAt10(ranked, "i_x"), 0.0, 1e-12);
    CHECK_NEAR(recallAtN(ranked, "i_x", 10), 0.0, 1e-12);
}

// less than 10 results, the missing positions count as not relevant
TEST(metrics_with_missing_results) {
    std::vector<std::string> ranked = {"im1.jpg", "i_x/3"};
    CHECK_NEAR(recallAtN(ranked, "i_x", 10), 0.2, 1e-12);
    CHECK_NEAR(averagePrecisionAt10(ranked, "i_x"), (1.0 / 2.0) / 5.0, 1e-12);
    CHECK_NEAR(recallAtN({}, "i_x", 10), 0.0, 1e-12);
    CHECK_NEAR(averagePrecisionAt10({}, "i_x"), 0.0, 1e-12);
}

// mean of values and of an empty list
TEST(mean_values) {
    CHECK_NEAR(mean({0.2, 0.4, 0.6}), 0.4, 1e-12);
    CHECK_NEAR(mean({}), 0.0, 1e-12);
}
