Image search with bag of visual words (HPatches and MIRFlickr)

Language: C++20
Compilation: Makefile with g++, flags -std=c++20 -Wall -Wextra -Wpedantic -O2
Libraries: OpenCV 4, only for reading images and SIFT descriptors
Version control: Git

Team:
- Dimitrios Mallidis: command line configuration, split file, dataset loading, SIFT, vocabulary and bag of visual words
- Evangelos Tampachaniotis: search methods (Exact, LSH, Hypercube, IVFFlat, IVFPQ), k-means, evaluation metrics and output

Pipeline (src/main.cpp):
- images -> SIFT -> vocabulary (k-means on the train sequences) -> bag of visual words vectors -> index of the chosen method -> search -> output file and terminal summary

Compile the code:
make

Run the program, e.g. IVFFlat on the validation set with D = 10000:
./search -hp hpatches -mir mirflickr \
-split data/split.txt -vocab 256 -S 500 -D 10000 \
-set validation -o output.txt \
-ivfflat -kclusters 10 -nprobe 2 -seed 1

- the output file and the terminal output (.log) of every run are kept in results/<set>/runs/

Clean build files:
make clean

Makefile:
- make builds the executable search from every file of src/
- object files are written in build/, -MMD -MP rebuild an object when one of its headers changes
- opencv headers are passed with -isystem so their own warnings are not shown, the project compiles without warnings

Datasets (not part of the repository, ignored by .gitignore):
- hpatches/: one folder per sequence, i_* illumination and v_* viewpoint, images 1.ppm to 6.ppm
- mirflickr/: distractor images im*.jpg
- split.txt: sequence name and set (train, validation or test) on every line
- the datasets can be in any folder, -hp, -mir and -split take relative or absolute paths
- -hp may also be the folder that contains hpatches-sequences-release/ and -mir the folder that contains the extracted mirflickr/
- the paths are checked before the preprocessing, a wrong path stops the program with a message

Configuration and data files:
- include/config.hpp, src/config.cpp: Config struct with every command line parameter, parseArguments, DatasetSplit and readSplitFile
- src/main.cpp: entry point of the program, checks the parameters and the dataset paths and runs the pipeline
- data/split.txt: split of the HPatches sequences (70 train, 23 validation, 23 test)

Preprocessing files:
- include/preprocess.hpp, src/preprocess.cpp: SIFT extraction with OpenCV, sampling of up to S descriptors per train image, k-means of the vocabulary and bag of visual words vectors normalized to sum 1
- include/cached_preprocess.hpp, src/cached_preprocess.cpp: the vocabulary and the vectors are computed once and saved in cache/, the next runs with the same K, S, seed and split read them
- include/vector_cache.hpp, src/vector_cache.cpp: binary file of the ids and vectors of a VectorSet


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
- mirflickr images without SIFT descriptors are replaced by the next ones, if fewer than D of the 25000 images are valid (D = 25000) all valid images are used and their number is printed ("MIRFlickr distractors in the database")
- with the same seed every method gives the same results on every run
