2η Προγραμματιστική Εργασία, Κ23γ

Ευάγγελος Ταμπαχανιώτης
ΑΜ: 1115202100181

Δημήτριος Μαλλίδης
ΑΜ: 1115202300109

Language: C++20

Compilation: Makefile with g++, flags -std=c++20 -Wall -Wextra -Wpedantic -O2

We used OpenCV only for reading images and extracting SIFT keypoints/descriptors. Also, Eigen was used only for the SVD and basic matrix operations. We wrote the descriptor matching, the DLT homography and RANSAC without calling `cv::findHomography` anywhere.

## What this assignment is about

In assignment 1 every image is turned into a normalized Bag of Visual Words (BoVW) histogram, and a search method (Exact, LSH, Hypercube, IVFFlat or IVFPQ) returns the images closest to the query. A histogram like that says nothing about where the keypoints were in the image, so it can rank an image highly even if its keypoints are not arranged like the query's.

In this assignment 2 we take the first C candidates the search method returns that are 50 by default and we check whether each one is geometrically consistent with the query. For every candidate we match the original SIFT descriptors against the query, estimate a homography with RANSAC and count how many matches agree with it these are the inliers. We then reorder the C candidates by that count and keep the best 10. Reranking can only reorder the candidates, so it cannot bring back a relevant image that the search method did not return in its top C. After, we compare three rankings which are the original one, the one by number of accepted SIFT matches, and the one by RANSAC inliers. We also measure how accurate the estimated homographies are against the ground truth that HPatches provides.

We reuse the code of assignment 1, so the vocabulary, the BoVW vectors and the five index types are the same.

## How the data flows in our assignment

We describe it in the order that `verify` runs, so it can be read next to `src/verify_main.cpp`.

# More analytically

1. **Arguments.** `config.cpp` parses the options of assignment 1 plus the new ones (`-C`, `-rho`, `-tau`, `-T`, `-p`, `-adaptive`). `validateVerificationConfig` is stricter than the search program, for example `-C` must be at least 10, `-rho` must be in (0,1) and `-kclusters` is required for IVFFlat/IVFPQ. We also check that the `-o` file can be written before any heavy work starts, so we don't lose a long run to a typo in the path.

2. **Vocabulary and BoVW vectors.** the `cached_preprocess.cpp` file loads the vocabulary and the vectors from the `cache/` folder, or builds them if they are not there. We deliberately use the same cache folder as `search`, so the two programs never repeat this work and always see the same representation.

3. **Retrieving the candidates.** We build the chosen index once and run every query which are the I1 of each sequence of the chosen set with `C` as the number of results. This gives the list `Top_C(Q)`, which we call the original ranking. A method may return fewer than C images, and then we verify only those. We count these queries and report them in the project.

4. **SIFT features of the images.** For the query and for each candidate, file `sift_features.cpp` gives us the keypoint coordinates and the original 128-d descriptors. They are stored in a binary cache (`cache/sift-v1/`) after the first time, so the SIFT extraction is done once per image across all our experiments. We store all descriptors of an image in one flat array to keep them close in memory.

5. **Matching.** the `sift_matching.cpp` file finds, for each query descriptor, the two nearest candidate descriptors with Euclidean distance and keeps the nearest only if `d1 < rho * d2` named as the Lowe's test. To make this faster we compare squared distances, so we use `rho^2` and we stop adding up a distance as soon as it can no longer be one of the two nearest. The output is a list of accepted pairs of pixel coordinates in form (query point, candidate point). Their number M is also what the "ranking by SIFT matches" uses.

6. **Homography and RANSAC.** `ransac.cpp` file repeats the following: first pick 4 random matches, then skip the sample if it is degenerate like repeated points, three almost collinear points, in either image, compute H with the normalized DLT of `homography.cpp` (build A, solve `Ah = 0` with SVD and undo the normalization with `H = T'^-1 Hn T`), reject H if it is not finite or not invertible, and count the matches whose reprojection error is below `tau`. The best hypothesis has the most inliers and on a tie the lowest median error. With `-adaptive 1` the maximum number of trials is lowered using `T_new = ceil(log(1-p) / log(1-w^4))` and we handle `w = 0` and `w = 1` separately because our formula breaks there. When the search is over we refit H using only the inliers of the best hypothesis, so we have a new normalization from those points, and then check all M original matches again with the refit H to get the final inliers and errors. A candidate with fewer than 4 matches, or without a valid H, gets zero inliers and the error is `NA`.

7. **Reranking.** `rerank.cpp` file sorts the candidates by final inliers, then by the smaller median error, then by the original order, which is the stable sort. Failed candidates have 0 inliers and so they keep their original relative order at the end. We keep the first 10. Separately we also rank by the number of SIFT matches, only for the comparison in the report.

8. **Evaluation.** Recall@5, Recall@10 and AP@10 are computed before and after the reranking in `metrics.cpp` file with the definitions of assignment 1. For the homography accuracy implemented in `geometric_evaluation.cpp` file we go through the five relevant pairs I1-Ij of each query. We read the ground truth `H_1_j` from HPatches that are used only here, never in the estimation and we compute the mean distance between where the estimate and the ground truth send the 4 corners of I1. A pair counts as valid if it was in `Top_C(Q)` and RANSAC returned a valid H and as accurate if its corner error is below 5 pixels. A pair that was not retrieved, or whose RANSAC failed and this counts as a failure in both rates and never gets a corner error and so it never becomes 0.

9. **Timing.** We time the retrieval of the C candidates separately from the matching, RANSAC and reranking. Image reading, SIFT extraction, vocabulary training and index building are outside of both timers.

10. **Output.** te `output.cpp` file writes, for each query, the first 10 images before and after the reranking, with the inliers and median error of the "after" ones, then the metrics, then the means, the times and the three homography numbers stated as `ValidHomographyRate`, `AccurateHomographyRate5px`, `MeanCornerErrorPx`. The same summary is printed to the terminal, for all sequences and also separately for illumination (`i_`) and viewpoint (`v_`) sequences.

RANSAC uses one random generator that is created from `-seed`, so the same command always gives the same output.

Implementation files added or changed in this assignment  and the rest are those of assignment 1:

- "src/verify_main.cpp", the entry point of `verify`. Prepares the data like `search`, retrieves the candidates and then runs the verification of every query.

- "src/verification.cpp", for each query, matches the candidates, runs RANSAC, reranks, times the stages and computes the metrics. It also averages everything over the queries.

- "src/sift_features.cpp", extracts the SIFT keypoints and descriptors of an image and caches them in binary files.

- "src/sift_matching.cpp", nearest neighbour matching of descriptors with Lowe's ratio test.

- "src/homography.cpp", normalized DLT with SVD, point projection, reprojection error, degeneracy checks.

- "src/ransac.cpp", the RANSAC loop, the adaptive trial limit and the refit.

- "src/rerank.cpp", reranking by inliers and by number of matches.

- "src/geometric_evaluation.cpp", reads the ground truth homographies and computes the corner error and the validity/accuracy rates.

- "src/output.cpp", also writes the output file of `verify` and its summary.

- "src/config.cpp", also parses and validates the new options.

## How to build and run our assignment and respective programs

We build both programs with the Makefile:

    make

This creates `./search` from assignment 1 and `./verify` from assignment 2. We can also build only one of them with `make verify`. To remove the executables and the object files we use `make clean`. The `cache/` folder is not removed by `make clean`, on purpose, since rebuilding it takes a long time.

An example run on the validation set, with 10,000 MIRFlickr images, IVFFlat as the retrieval method, and the default verification parameters written out. You can replace the paths with the ones on your system:

    ./verify -hp <path-to-hpatches> -mir <path-to-mirflickr> \
    -split <path-to-split.txt> -vocab 256 -S 500 -D 10000 \
    -set validation -ivfflat -kclusters 16 -nprobe 5 \
    -C 50 -rho 0.8 -tau 3 -T 2000 -p 0.99 -adaptive 1 \
    -seed 1 -o results.txt

The first run is slow because the vocabulary, the BoVW vectors and the SIFT features of all candidates are computed and cached. The next runs reuse the cache, so changing only `-C`, `-rho`, `-tau`, `-T` or the retrieval method is much faster.

The options of assignment 1 are the same more specifically `-hp`, `-mir`, `-split`, `-vocab`, `-S`, `-D`, `-set`, `-seed`, `-o`, one of `-exact`, `-lsh`, `-hypercube`, `-ivfflat`, `-ivfpq`, and the parameters of each method. The new options, with their defaults in parentheses are the following,

- "-C": number of candidates to verify (50, must be at least 10)
- "-rho": Lowe ratio threshold (0.8)
- "-tau": reprojection error threshold in pixels (3)
- "-T": maximum number of RANSAC trials (2000)
- "-p": desired probability of RANSAC finding a good sample (0.99)
- "-adaptive": 1 to lower the number of trials as better hypotheses are found, 0 to always use `-T` (1)

For IVFFlat and IVFPQ, `-kclusters` must be given, because there is no default value in this assignment.

## Use of AI

We used AI tools as a helping tool and not to do the assignment. Specifically, we used it for formatting and cosmetting which is the styling of the source files and some comments at specific places in the code. Secondly, we used it as help on specific functions that where on parts of the skeleton of the programs-scripts that where used to finish the experimental part of our project.
