#pragma once

#include "index.hpp"

// default number of index clusters, ceil(sqrt(n))
int defaultClusters(int n);

// inverted file flat
// k-means on the database vectors gives kclusters coarse centroids, every vector is stored in the
// inverted list of its centroid, a query checks the lists of its nprobe nearest centroids exactly
class IVFFlat : public SearchIndex {
public:
    // kclusters <= 0 means ceil(sqrt(n)), throws std::invalid_argument if nprobe <= 0
    IVFFlat(int kclusters, int nprobe, unsigned seed);

    void build(const Matrix& database) override;
    std::vector<Neighbor> search(const std::vector<float>& query, int k) const override;
    std::string name() const override { return "IVFFlat"; }

    // number of clusters actually used after build
    int clusters() const { return static_cast<int>(centroids.size()); }

    // all points of the nprobe lists closest to the query
    std::vector<int> candidates(const std::vector<float>& query) const;

private:
    int kclusters;                       // requested number of clusters, <= 0 for the default
    int nprobe;                          // number of nearest lists checked
    unsigned seed;                       // fixed seed of k-means
    const Matrix* data = nullptr;        // database given in build
    Matrix centroids;                    // coarse centroids
    std::vector<std::vector<int>> lists; // lists[c] has the indices of the vectors of cluster c
};
