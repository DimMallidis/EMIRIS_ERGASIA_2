#include "test_framework.hpp"
#include "evaluation.hpp"
#include "exact.hpp"
#include "output.hpp"
#include <sstream>

// small synthetic database, two sequences with two images each and one distractor
static VectorSet smallDatabase() {
    VectorSet db;
    db.vectors = {{1.0f, 0.0f}, {0.9f, 0.1f}, {0.0f, 1.0f}, {0.1f, 0.9f}, {0.5f, 0.5f}};
    db.ids = {"i_a/2", "i_a/3", "v_b/2", "v_b/3", "im1.jpg"};
    return db;
}

// one query per sequence, close to its own images
static VectorSet smallQueries() {
    VectorSet q;
    q.vectors = {{0.95f, 0.05f}, {0.05f, 0.95f}};
    q.ids = {"i_a", "v_b"};
    return q;
}

// ids follow the ranking and the metrics are computed per query
TEST(run_queries_maps_ids_and_metrics) {
    VectorSet db = smallDatabase();
    ExactSearch index;
    index.build(db.vectors);

    std::vector<QueryResult> results = runQueries(index, db, smallQueries(), 3);
    CHECK(results.size() == 2);
    CHECK(results[0].sequence_id == "i_a");
    CHECK(results[0].ranked_ids.size() == 3);
    CHECK(results[0].ranked_ids[2] == "im1.jpg");
    CHECK_NEAR(results[0].recall10, 2.0 / 5.0, 1e-12);
    CHECK_NEAR(results[0].ap10, (1.0 + 1.0) / 5.0, 1e-12);
    CHECK(results[0].time_ms >= 0.0);
}

// ids and vectors of different size are an error
TEST(run_queries_requires_ids) {
    VectorSet db = smallDatabase();
    db.ids.pop_back();
    ExactSearch index;
    index.build(db.vectors);
    CHECK_THROWS(runQueries(index, db, smallQueries()), std::invalid_argument);
}

// summary over all queries and per category, all queries here have less than 10 results
TEST(summary_by_prefix) {
    VectorSet db = smallDatabase();
    ExactSearch index;
    index.build(db.vectors);
    std::vector<QueryResult> results = runQueries(index, db, smallQueries(), 10);

    EvaluationSummary all = summarize(results);
    EvaluationSummary illum = summarize(results, "i_");
    CHECK(all.queries == 2);
    CHECK(illum.queries == 1);
    CHECK(all.short_queries == 2);
    CHECK_NEAR(all.map10, 0.4, 1e-12);
    CHECK_NEAR(summarize(results, "x_").map10, 0.0, 1e-12);
}

// the output follows the format of the assignment line by line
TEST(output_format) {
    QueryResult r;
    r.sequence_id = "v_bird";
    r.ranked_ids = {"v_bird/2", "im5.jpg"};
    r.recall5 = 0.2;
    r.recall10 = 0.2;
    r.ap10 = 0.2;

    EvaluationSummary s;
    s.mean_recall5 = 0.2;
    s.mean_recall10 = 0.2;
    s.map10 = 0.2;
    s.avg_time_ms = 1.5;

    std::ostringstream out;
    writeResults(out, "Exact Search", {r}, s);
    std::string expected =
        "Exact Search\n"
        "Query: v_bird\n"
        "Rank-1: v_bird/2\n"
        "Rank-2: im5.jpg\n"
        "Recall@5: 0.2\n"
        "Recall@10: 0.2\n"
        "AP@10: 0.2\n"
        "\n"
        "Mean Recall@5: 0.2\n"
        "Mean Recall@10: 0.2\n"
        "mAP@10: 0.2\n"
        "Average query time: 1.5\n";
    CHECK(out.str() == expected);
}
