#ifndef HOMOGRAPHY_HPP
#define HOMOGRAPHY_HPP

#include <Eigen/Dense> // used for matrices, vectors, SVD and etc
#include <vector>

// a point of an image in pixels, all computations use double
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

// thresholds
const double EPS_COL = 1e-4;    // collinearity, meaning the threshold determining if the points are considered collinear
const double EPS_RANK = 1e-12;  // invertibility, meaning the threshold for sigma3 / sigma1 of H (weakest / strongest stretch), if too small, H squashes the image onto a line and is rejected
const double EPS_PROJ = 1e-12;  // projection, meaning the threshold for the denominator c compared to the size of H and the point, if too small, the point would be sent to infinity
const double EPS_NORM = 1e-12;  // normalization, meaning the threshold for the average distance of the points from their centroid, if too small, s = sqrt(2) / average cannot be computed

// writes into result where H sends p, false when the denominator c is almost 0 or the result is not finite
bool projectPoint(const Eigen::Matrix3d& H, const Point& p, Point& result);

// returns the distance in pixels between the point produced by projectPoint and the actual corresponding point
// returns infinity when the denominator c is almost 0 or the result is not finite, so that this correspondence counts as an outlier
double reprojectionError(const Eigen::Matrix3d& H, const Correspondence& c);

// produce a normalization transform T matrix that moves the centroid of the points to the origin and makes their average distance from it sqrt(2)
// false when there are no points, or the average distance is almost 0 or not finite
bool normalizationTransform(const std::vector<Point>& points, Eigen::Matrix3d& T);

// true when the 4 points of the sample have a repeated point or 3 almost collinear points in any image
bool isDegenerateSample(const std::vector<Correspondence>& sample);

// is valid if all 9 entries are finite and H is numerically invertible (sigma3 / sigma1 > EPS_RANK)
bool isValidHomography(const Eigen::Matrix3d& H);

// produces a homography H with normalized DLT and SVD, given 4 or more correspondences
// false when there are fewer than 4 correspondences, normalization fails, or the H that is produced is not valid
bool estimateHomography(const std::vector<Correspondence>& correspondences, Eigen::Matrix3d& H);

#endif
