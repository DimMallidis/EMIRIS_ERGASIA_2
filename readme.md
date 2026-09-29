Language: C++
Compilation: The project is configured via a Makefile, utilizing the -O2 flag for optimization.

The program currently accepts a single image path to test OpenCV integration, extracting its SIFT features and printing the total keypoint count and descriptor matrix dimensions.

Compile the code:
make

Run the executable with a test image:
./search hpatches-sequences-release/v_bird/1.ppm

Clean build files:
make clean
