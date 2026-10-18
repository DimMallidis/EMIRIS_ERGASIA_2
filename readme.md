Language: C++
Compilation: The project is configured via a Makefile, utilizing the -O2 flag for optimization.

The program currently accepts a single image path to test OpenCV integration, extracting its SIFT features and printing the total keypoint count and descriptor matrix dimensions.

Compile the code:
make

Run the executable with a test image:
./search hpatches-sequences-release/v_bird/1.ppm

Clean build files:
make clean

Run the unit tests:
make test

Search and evaluation files:
- include/distance.hpp, src/distance.cpp: squared euclidean distance, Matrix and Neighbor types
- include/index.hpp, src/index.cpp: common SearchIndex interface (build, search, name) and createIndex, which creates the method chosen on the command line
- include/exact.hpp, src/exact.cpp: exact top-k search with a bounded max heap, also used to re-rank candidates
- include/projection.hpp, src/projection.cpp: random projections h(x) = floor((v·x + t) / w)
- include/lsh.hpp, src/lsh.cpp: LSH with L hash tables of g(x) = (h_1(x), ..., h_k(x))
- include/hypercube.hpp, src/hypercube.cpp: projection on {0,1}^kproj, probing in increasing hamming distance
- include/kmeans.hpp, src/kmeans.cpp: k-means with k-means++ initialization, used by IVFFlat and IVFPQ
- include/ivfflat.hpp, src/ivfflat.cpp: inverted lists of the coarse clusters, nprobe lists checked exactly
- include/ivfpq.hpp, src/ivfpq.cpp: product quantization of the residuals and asymmetric distance computation
- include/metrics.hpp, src/metrics.cpp: Recall@n, AP@10 and mean values
- include/evaluation.hpp, src/evaluation.cpp: VectorSet (vectors and image ids), query timing and summaries
- include/output.hpp, src/output.cpp: output file in the format of the assignment and terminal summary
- tests/: unit tests on small synthetic data, run with make test

Search methods and parameters (all optional, defaults in parentheses):
- -exact: exhaustive search
- -lsh: -k number of h functions in g (4), -L number of hash tables (5), -w cell length (0.05)
- -hypercube: -kproj hypercube dimension (10), -w cell length (0.05), -M max candidate points (500), -probes max vertices checked (10)
- -ivfflat: -kclusters number of clusters (ceil(sqrt(n))), -nprobe lists checked (5)
- -ivfpq: -kclusters (ceil(sqrt(n))), -nprobe (5), -M number of subvectors, K must be divisible by M (16), -nbits 2^nbits codewords per subspace (8)
- -seed: fixed seed of all random choices (1)

Notes:
- the query time is measured with std::chrono::steady_clock only around the search call, in milliseconds
- LSH, Hypercube and IVFFlat re-rank their candidates with the exact distance, IVFPQ ranks with the approximate ADC distance
- an approximate method may return less than 10 results, the missing positions count as not relevant
