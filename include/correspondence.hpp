#pragma once

// a point of an image in pixels, all geometric computations use double
struct Point {
    double x;
    double y;
};

// p_query is a point in the query image
// p_candidate is the corresponding point in the candidate
// the homography maps p_query to p_candidate, the same direction as the HPatches H_1_j
struct Correspondence {
    Point p_query;
    Point p_candidate;
};
