#ifndef RERANK_HPP
#define RERANK_HPP

#include "ransac.hpp" // RansacResult
#include <cstddef>
#include <vector>

// both functions return the new order of the candidates as positions in the original list
// order[0] is the position of the best candidate, so the original ids are only reordered, never changed
// the result always has one position for each candidate, the caller keeps the first 10

// ranks the candidates by RANSAC inliers, more inliers first
// on a tie the lower median error of the inliers wins, and on a second tie the original order is kept
// results[i] belongs to the i-th candidate, a failed RANSAC counts as 0 inliers and these candidates keep their original order
std::vector<std::size_t> rerankByInliers(const std::vector<RansacResult>& results);

// ranks the candidates by the number of accepted SIFT matches, more matches first, ties keep the original order
// this is the middle ranking of the experimental study, between the original one and the RANSAC one
std::vector<std::size_t> rerankByMatches(const std::vector<std::size_t>& counts);

#endif
