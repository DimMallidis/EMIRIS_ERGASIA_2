#pragma once
#include <vector>

namespace image_search {

// help func for euclidean distance
double squaredDistance(const std::vector<float>& a, const std::vector<float>& b);

// exact search for nearest neighbor
std::vector<int> exactSearch(const std::vector<std::vector<float>>& database, const std::vector<float>& query);

}