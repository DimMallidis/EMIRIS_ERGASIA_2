#include "ivfflat.hpp"
#include "exact.hpp"
#include "kmeans.hpp"
#include <cmath>
#include <stdexcept>

// ceil(sqrt(n)) with integers, so rounding of sqrt cannot give a wrong value for perfect squares
int defaultClusters(int n) {
    int c = static_cast<int>(std::sqrt(static_cast<double>(n)));
    while (c * c < n) {
        ++c;
    }
    while (c > 1 && (c - 1) * (c - 1) >= n) {
        --c;
    }
    return c;
}

// check and save the parameters
IVFFlat::IVFFlat(int kclusters, int nprobe, unsigned seed) : kclusters(kclusters), nprobe(nprobe), seed(seed) {
    if (nprobe <= 0) {
        throw std::invalid_argument("Error: IVFFlat needs nprobe > 0");
    }
}

// cluster the database and fill the inverted lists
void IVFFlat::build(const Matrix& database) {
    data = &database;
    centroids.clear();
    lists.clear();
    if (database.empty()) {
        return;
    }

    int n = static_cast<int>(database.size());
    int k = kclusters > 0 ? kclusters : defaultClusters(n);
    if (k > n) {
        k = n; // cannot have more clusters than points
    }

    KMeansResult clustering = kmeans(database, k, seed);
    centroids = clustering.centroids;
    lists.assign(k, std::vector<int>());
    for (int i = 0; i < n; ++i) {
        lists[clustering.assignments[i]].push_back(i);
    }
}

// the nearest centroids are found with exact search over the centroids
std::vector<int> IVFFlat::candidates(const std::vector<float>& query) const {
    if (data == nullptr) {
        throw std::logic_error("Error: search called before build");
    }

    std::vector<int> result;
    for (const Neighbor& c : exactSearch(centroids, query, nprobe)) {
        result.insert(result.end(), lists[c.index].begin(), lists[c.index].end());
    }
    return result;
}

// exact distances only for the points of the probed lists
std::vector<Neighbor> IVFFlat::search(const std::vector<float>& query, int k) const {
    return rankCandidates(*data, query, candidates(query), k);
}
