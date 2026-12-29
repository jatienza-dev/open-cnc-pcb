#include "BoardRegistration.h"

#include <opencv2/calib3d.hpp>

std::optional<GcodeTransform> BoardRegistration::solve(
    const std::vector<DetectedFiducial>& detected,
    const std::vector<cv::Point2d>& expectedMachine) {
    if (detected.size() != expectedMachine.size() || detected.size() < 3) return std::nullopt;
    std::vector<cv::Point2d> imagePoints;
    imagePoints.reserve(detected.size());
    for (const auto& fiducial : detected) imagePoints.emplace_back(fiducial.pixel.x, fiducial.pixel.y);
    cv::Mat inliers;
    const cv::Mat affine = cv::estimateAffine2D(imagePoints, expectedMachine, inliers,
                                                cv::RANSAC, 2.0, 2000, 0.99, 10);
    if (affine.empty()) return std::nullopt;
    cv::Mat matrix;
    affine.convertTo(matrix, CV_64F);
    cv::Matx23d transform;
    for (int row = 0; row < 2; ++row)
        for (int col = 0; col < 3; ++col) transform(row, col) = matrix.at<double>(row, col);
    return GcodeTransform(transform);
}
