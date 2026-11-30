#include "homography.hpp"
#include <algorithm>
#include <cmath>
#include <limits>

// we take the coordinates x,y of the point given in pixels
// write a vector p~ = (x,y,1)
// multiply it with the homography H, and get H*(p~) = (a, b, c)
// the projected point has the coordinates (a/c, b/c) in pixels
bool projectPoint(const Eigen::Matrix3d& H, const Point& p, Point& result) {
    double a = H(0, 0) * p.x + H(0, 1) * p.y + H(0, 2);
    double b = H(1, 0) * p.x + H(1, 1) * p.y + H(1, 2);
    double c = H(2, 0) * p.x + H(2, 1) * p.y + H(2, 2);

    // since c is the denominator, we check that its finite and not too small compared to the point and H
    // the check, like in the slides, is that abs value of c should be larger than threshold * euclidean length of H's third row * euclidean length of the point (x, y, 1)
    // euclidean length for the row is caclulated with the norm() function from Eigen, for the point we did it manually
    double row_norm = H.row(2).norm();
    double point_norm = std::sqrt(p.x * p.x + p.y * p.y + 1.0);
    if (!std::isfinite(c) || std::abs(c) <= EPS_PROJ * row_norm * point_norm) {
        return false;
    }

    // write the projected point into result, and check that it is finite
    result.x = a / c;
    result.y = b / c;
    return std::isfinite(result.x) && std::isfinite(result.y);
}

// euclidean distance between p_candidate and where H sends p_query
double reprojectionError(const Eigen::Matrix3d& H, const Correspondence& c) {
    Point projected;

    // if projection fails, return infinity so that this correspondence counts as an outlier
    if (!projectPoint(H, c.p_query, projected)) {
        return std::numeric_limits<double>::infinity();
    }

    // calculate and return the euclidean distance
    double dx = c.p_candidate.x - projected.x;
    double dy = c.p_candidate.y - projected.y;
    return std::sqrt(dx * dx + dy * dy);
}

// produce a normalization transform T matrix that moves the centroid of the points to the origin and makes their average distance from it sqrt(2)
// false when there are no points, or the average distance is almost 0 or not finite
bool normalizationTransform(const std::vector<Point>& points, Eigen::Matrix3d& T) {

    // if there are no points, we cannot compute the centroid or the average distance
    if (points.empty()) {
        return false;
    }

    // centroid = average of the points, add up the coords and then divide by the number of points
    double cx = 0.0;
    double cy = 0.0;
    for (const Point& p : points) {
        cx += p.x;
        cy += p.y;
    }
    cx /= static_cast<double>(points.size());
    cy /= static_cast<double>(points.size());

    // average distance from the centroid
    double average = 0.0;
    for (const Point& p : points) {
        average += std::sqrt((p.x - cx) * (p.x - cx) + (p.y - cy) * (p.y - cy));
    }
    average /= static_cast<double>(points.size());

    // s cannot be computed reliably when the average distance is almost 0
    // so we return false in that case
    if (!std::isfinite(average) || average <= EPS_NORM) {
        return false;
    }

    // calculate s
    double s = std::sqrt(2.0) / average;

    // fill in T
    T << s, 0.0, -s * cx,
         0.0, s, -s * cy,
         0.0, 0.0, 1.0;
    return true;
}

// check if three points are almost collinear
static bool isAlmostCollinear(const Point& a, const Point& b, const Point& c) {

    //calculate the lengths of the sides of the triangle, hypot calculates sqrt(x^2 + y^2)
    double ab = std::hypot(a.x - b.x, a.y - b.y);
    double ac = std::hypot(a.x - c.x, a.y - c.y);
    double bc = std::hypot(b.x - c.x, b.y - c.y);

    // find the longest side
    double L = std::max(ab, std::max(ac, bc));

    // if the longest side is 0, the points are the same and thus collinear
    if (L == 0.0) {
        return true;
    }

    // collinearity check, just like in front slides
    double cross = (b.x - a.x) * (c.y - a.y) - (b.y - a.y) * (c.x - a.x);
    return std::abs(cross) / (L * L) < EPS_COL;
}

// check if the 4 points of one image are degenerate, when it comes to using them for computing a homography
// degenerate means there is either a repeated point or 3 almost collinear points
static bool isDegenerateImage(const Point (&points)[4]) {

    // check for repeated points
    for (int i = 0; i < 4; ++i) {
        for (int j = i + 1; j < 4; ++j) {
            if (points[i].x == points[j].x && points[i].y == points[j].y) {
                return true;
            }
        }
    }

    // for every triplet of points (iterated through a skip variable), check if they are almost collinear
    for (int skip = 0; skip < 4; ++skip) {
        Point triple[3];
        int k = 0;
        for (int i = 0; i < 4; ++i) {
            if (i != skip) {
                triple[k++] = points[i];
            }
        }
        if (isAlmostCollinear(triple[0], triple[1], triple[2])) {
            return true;
        }
    }
    return false;
}

// sample is a vector of 4 correspondences, 4 points in the query image and 4 points in the candidate image
// we check if the 4 points of each image are degenerate, for both the query and the candidate image, using the isDegenerateImage func
bool isDegenerateSample(const std::vector<Correspondence>& sample) {

    // Ransac should pass exactly 4 correspondences to this function, other size is considered degenerate
    if (sample.size() != 4) {
        return true;
    }

    // iterate through the correspondences and split the points into query and candidate arrays
    Point query[4];
    Point candidate[4];
    for (int i = 0; i < 4; ++i) {
        query[i] = sample[i].p_query;
        candidate[i] = sample[i].p_candidate;
    }

    // for each image, run isDegenerateImage, if either is degenerate, the sample is degenerate, return true
    return isDegenerateImage(query) || isDegenerateImage(candidate);
}

// check if the homography is valid, meaning all 9 entries are finite and H is numerically invertible (sigma3 / sigma1 > EPS_RANK)
bool isValidHomography(const Eigen::Matrix3d& H) {

    // are all entries finite?
    if (!H.allFinite()) {
        return false;
    }

    // copy H (which is a fixed size matrix) into a dynamic size matrix to avoid compiler warnings about SVD on fixed size matrix
    Eigen::MatrixXd M = H;

    // run svd on M (basically H) and extract the 3 sigma values which come sorted in decreasing order
    Eigen::JacobiSVD<Eigen::MatrixXd> svd(M);
    const Eigen::VectorXd& sigma = svd.singularValues();

    // 2 checks, largest sigma should be bigger than 0, and the smallest sigma divided by the largest should be bigger than the threshold
    // otherwise H is squashing the image onto a line
    return sigma(0) > 0.0 && sigma(2) / sigma(0) > EPS_RANK;
}

// normalized DLT, project pdf section II and slides 10-12, 17, 26 of 2.SIFT-RANSAC and 4-5 of Φ2
bool estimateHomography(const std::vector<Correspondence>& correspondences, Eigen::Matrix3d& H) {

    // we need at least 4 pairs, to get 8 equations for the 8 unknowns of H(H has 9 entries, but is defined up to scale)
    int n = static_cast<int>(correspondences.size());
    if (n < 4) {
        return false;
    }

    // normalize each image, we get normalization transforms T_query and T_candidate (T and T' in the slides)
    std::vector<Point> query(n);
    std::vector<Point> candidate(n);
    for (int i = 0; i < n; ++i) {
        query[i] = correspondences[i].p_query;
        candidate[i] = correspondences[i].p_candidate;
    }
    Eigen::Matrix3d T_query;
    Eigen::Matrix3d T_candidate;
    if (!normalizationTransform(query, T_query) || !normalizationTransform(candidate, T_candidate)) {
        return false;
    }

    // build the matrix A, 2 rows for each pair and 9 columns for the H entries
    Eigen::MatrixXd A(2 * n, 9);
    for (int i = 0; i < n; ++i) {

        // this is a manual multiplication of the T matrix and the point vector
        // that way the points are scaled and shifted, meaning normalized
        // x_new = s * (x_old - cx), similarly for y, s is the scale and cx, cy are the centroid coordinates 
        double x = T_query(0, 0) * query[i].x + T_query(0, 2);
        double y = T_query(1, 1) * query[i].y + T_query(1, 2);
        double u = T_candidate(0, 0) * candidate[i].x + T_candidate(0, 2);
        double v = T_candidate(1, 1) * candidate[i].y + T_candidate(1, 2);

        // fill in the 2 rows of A for this pair of points
        A.row(2 * i) << -x, -y, -1.0, 0.0, 0.0, 0.0, u * x, u * y, u;
        A.row(2 * i + 1) << 0.0, 0.0, 0.0, -x, -y, -1.0, v * x, v * y, v;
    }

    // run SVD on A to compute h, the last column of V which is the ninth, computeFullV is needed to get it
    Eigen::JacobiSVD<Eigen::MatrixXd> svd(A, Eigen::ComputeFullV);
    Eigen::VectorXd h = svd.matrixV().col(8);

    // shape h into 3x3 H_normalized
    Eigen::Matrix3d H_normalized;
    H_normalized << h(0), h(1), h(2),
                    h(3), h(4), h(5),
                    h(6), h(7), h(8);

    // calculate the inverse of T_candidate, i did it with Gauss-Jordan but since we know the structure of T_candidate, we add it in manually
    double s_candidate = T_candidate(0, 0);
    Eigen::Matrix3d T_candidate_inverse;
    T_candidate_inverse << 1.0 / s_candidate, 0.0, -T_candidate(0, 2) / s_candidate,
                           0.0, 1.0 / s_candidate, -T_candidate(1, 2) / s_candidate,
                           0.0, 0.0, 1.0;

    // calculate H = T_candidate_inverse * H_normalized * T_query
    // we read the matrices-vector multiplication from right to left
    // p is shrunk by T_query, then has it coords moved by H_normalized, then is retransformed back to pixel coords by T_candidate_inverse
    H = T_candidate_inverse * H_normalized * T_query;

    return isValidHomography(H);
}
