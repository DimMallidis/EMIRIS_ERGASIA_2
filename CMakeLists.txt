cmake_minimum_required(VERSION 3.20)
project(image_search LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if(NOT CMAKE_BUILD_TYPE)
  set(CMAKE_BUILD_TYPE Release)
endif()

# find OpenCV packages, only the required components needed for image search
# core for basic OpenCV functionality
# imgcodecs for reading/writing images
# features2d for feature detection and description 
# (keypoints, image descriptors, etc.)
find_package(OpenCV REQUIRED COMPONENTS core imgcodecs features2d)

add_executable(image_search
    src/main.cpp
    # add new source files as such:
    # src/dataset.cpp
    # src/kmeans.cpp
    # these will be compiled into the image_search executable
)

# executanle name in assignment is search, so set it as such
set_target_properties(image_search PROPERTIES OUTPUT_NAME search)

# this tells CMake where the header files are
target_include_directories(image_search PRIVATE include)

# this tells CMake to compile with the following flags
target_compile_options(image_search PRIVATE -Wall -Wextra -Wpedantic)

# this tells CMake to link the OpenCV libraries to the image_search executable
target_link_libraries(image_search PRIVATE ${OpenCV_LIBS})