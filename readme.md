Image search with bag of visual words (HPatches and MIRFlickr)

Language: C++20
Compilation: Makefile with g++, flags -std=c++20 -Wall -Wextra -Wpedantic -O2
Libraries: OpenCV 4, only for reading images and SIFT descriptors
Version control: Git

Team:
- Dimitrios Mallidis: command line configuration, split file, dataset loading, SIFT, vocabulary and bag of visual words
- Evangelos Tampachaniotis: search methods (Exact, LSH, Hypercube, IVFFlat, IVFPQ), k-means, evaluation metrics, output and unit tests

Current state:
- the search methods, the metrics, the output and the unit tests are complete
- the command line parsing (parseArguments) and the split file reading (readSplitFile) are complete
- src/main.cpp still only checks the OpenCV integration: it reads a single image, extracts its SIFT features and prints the keypoint count and the descriptor matrix size
- the full pipeline (images -> SIFT -> vocabulary -> bag of visual words vectors -> search -> output) is connected in main.cpp after the data part is ready

Compile the code:
make

Run the executable with a test image (current main.cpp):
./search hpatches/v_bird/1.ppm

Run the full program (when the pipeline is connected), example of the assignment:
./search -hp hpatches -mir mirflickr \
-split split.txt -vocab 256 -S 500 -D 10000 \
-set validation -o output.txt \
-ivfflat -kclusters 100 -nprobe 10 -seed 1

Run the unit tests:
make test

Clean build files:
make clean

Makefile:
- make builds the executable search from every file of src/
- make test builds build/run_tests from every file of src/ except main.cpp and every file of tests/, then runs it
- object files are written in build/, -MMD -MP rebuild an object when one of its headers changes
- opencv headers are passed with -isystem so their own warnings are not shown, the project compiles without warnings

Datasets (not part of the repository, ignored by .gitignore):
- hpatches/: one folder per sequence, i_* illumination and v_* viewpoint, images 1.ppm to 6.ppm
- mirflickr/: distractor images im*.jpg
- split.txt: sequence name and set (train, validation or test) on every line

Configuration and data files:
- include/config.hpp, src/config.cpp: Config struct with every command line parameter, parseArguments, DatasetSplit and readSplitFile
- src/main.cpp: entry point of the program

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

Test files (tests/):
- test_framework.hpp, test_main.cpp: minimal test framework, every TEST registers itself and CHECK counts the failed checks
- test_data.hpp: small synthetic data sets shared by the tests
- test_distance.cpp: known distances, symmetry, empty vectors, dimension mismatch, tie break
- test_exact.cpp: sorted nearest neighbors, fewer than k points, empty database, ties, candidate re-ranking
- test_metrics.cpp: relevance by sequence, Recall@n example of the assignment, AP@10 known values, missing results
- test_evaluation.cpp: query ids and metrics, summaries for all, illumination and viewpoint queries, output format
- test_lsh.cpp: projection value, invalid parameters, identical point found first, determinism, no duplicates, large w equals exact
- test_hypercube.cpp: invalid parameters, probing order by hamming distance, M and probes limits, all vertices equals exact
- test_kmeans.cpp: separated clusters, nearest assignments, determinism, k = n, invalid input
- test_ivfflat.cpp: default ceil(sqrt(n)) clusters, invalid parameters, all lists equals exact, determinism
- test_ivfpq.cpp: invalid parameters, K not divisible by M, ADC equals the distance of the reconstructed vector, defaults
- test_index.cpp: createIndex for every method and every method end to end on synthetic data

General parameters:
- -hp: path of the hpatches folder
- -mir: path of the mirflickr folder
- -split: split file
- -vocab: number of visual words K (k-means centers of the vocabulary)
- -S: max SIFT descriptors used from every image (500)
- -D: number of mirflickr images added to the database
- -set: query set, validation or test
- -o: output file
- -seed: fixed seed of all random choices (1)

Search methods and parameters (all optional, defaults in parentheses):
- -exact: exhaustive search
- -lsh: -k number of h functions in g (4), -L number of hash tables (5), -w cell length (0.05)
- -hypercube: -kproj hypercube dimension (10), -w cell length (0.05), -M max candidate points (500), -probes max vertices checked (10)
- -ivfflat: -kclusters number of clusters (round(n^(1/4)), at least 5), -nprobe lists checked (5)
- -ivfpq: -kclusters (round(n^(1/4)), at least 5), -nprobe (5), -M number of subvectors, K must be divisible by M (16), -nbits 2^nbits codewords per subspace (8)
- -w, -M, -kclusters and -nprobe are shared by the methods that use them, only the chosen method reads them

Output file format:
<METHOD NAME>
Query: <sequence_id>
Rank-1: <image_id>
...
Rank-10: <image_id>
Recall@5: <double>
Recall@10: <double>
AP@10: <double>
(one block for every query)
Mean Recall@5: <double>
Mean Recall@10: <double>
mAP@10: <double>
Average query time: <double>

- sequence_id is the folder of the sequence (e.g. v_bird)
- image_id is <sequence_id>/<number> for hpatches (e.g. v_bird/2) and the file name for mirflickr (e.g. im123.jpg)
- the terminal summary prints the same mean values for all queries and separately for illumination and viewpoint queries, and the number of queries with less than 10 results

Evaluation:
- every query has five relevant images, images 2 to 6 of its own sequence, mirflickr images are never relevant
- Recall@n = |Top_n(Q) ∩ R(Q)| / 5 for n = 5 and n = 10
- AP@10 = (1/5) * sum j / r_j over the relevant images found at positions r_1 < ... < r_m of the top 10
- mAP@10 is the mean AP@10 of all queries

Notes:
- the query time is measured with std::chrono::steady_clock only around the search call, in milliseconds, without image reading, SIFT, vectorization or index construction
- LSH, Hypercube and IVFFlat re-rank their candidates with the exact distance, IVFPQ ranks with the approximate ADC distance
- an approximate method may return less than 10 results, the missing positions count as not relevant
- distances are squared euclidean, they give the same ranking as the euclidean distance without the sqrt
- k-means stops when no assignment changes or after 25 iterations
- the index k-means of IVFFlat and IVFPQ is trained on a random sample of ceil(sqrt(n)) database vectors, then every database vector is assigned to its nearest centroid, the PQ codebooks are trained on the residuals of all n vectors
- with the same seed every method gives the same results on every run
