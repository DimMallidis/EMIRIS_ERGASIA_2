#pragma once

#include "verification_types.hpp"
#include <filesystem>

// reads the 3x3 ground truth homography of HPatches, used only for evaluation
Eigen::Matrix3d readGroundTruth(const std::filesystem::path& filename);
// true if the four corners of the image can be projected with H
bool finiteImageCorners(const Eigen::Matrix3d& H, int width, int height);
// mean distance in pixels between the corners projected with the estimate and with the ground truth
std::optional<double> cornerError(const Eigen::Matrix3d& estimate, const Eigen::Matrix3d& truth, int width, int height);
