#include "CameraMachineCalibrator.h"

#include <opencv2/core/persistence.hpp>
#include <utility>

void CameraMachineCalibrator::clear() {
    pixels_.clear();
    design_.clear();
    machine_.clear();
    transform_.reset();
}

void CameraMachineCalibrator::addPair(const cv::Point2f& pixel, const cv::Point2d& design,
                                      const cv::Point2d& machine) {
    pixels_.push_back(pixel);
    design_.push_back(design);
    machine_.push_back(machine);
    transform_.reset();
}

std::optional<GcodeTransform> CameraMachineCalibrator::solve() const {
    if (transform_) return transform_;
    if (design_.size() < 3 || design_.size() != machine_.size()) return std::nullopt;
    std::vector<DetectedFiducial> detections;
    detections.reserve(design_.size());
    for (const auto& point : design_)
        detections.push_back({cv::Point2f(static_cast<float>(point.x), static_cast<float>(point.y)),
                              -1, 1.0F, 0.0F});
    return BoardRegistration::solve(detections, machine_);
}

std::optional<GcodeTransform> CameraMachineCalibrator::cameraTransform() const {
    if (pixels_.size() < 3 || pixels_.size() != machine_.size()) return std::nullopt;
    std::vector<DetectedFiducial> detections;
    detections.reserve(pixels_.size());
    for (const auto& point : pixels_) detections.push_back({point, -1, 1.0F, 0.0F});
    return BoardRegistration::solve(detections, machine_);
}

bool CameraMachineCalibrator::save(const std::string& path) const {
    const auto solved = solve();
    const auto camera = cameraTransform();
    if (!solved || !camera) return false;
    cv::Mat designMatrix(2, 3, CV_64F), cameraMatrix(2, 3, CV_64F);
    for (int row = 0; row < 2; ++row) {
        for (int col = 0; col < 3; ++col) {
            designMatrix.at<double>(row, col) = solved->matrix()(row, col);
            cameraMatrix.at<double>(row, col) = camera->matrix()(row, col);
        }
    }
    cv::FileStorage file(path, cv::FileStorage::WRITE);
    if (!file.isOpened()) return false;
    file << "design_to_machine" << designMatrix << "pixel_to_machine" << cameraMatrix;
    return true;
}

bool CameraMachineCalibrator::load(const std::string& path) {
    cv::FileStorage file(path, cv::FileStorage::READ);
    cv::Mat matrix;
    if (!file.isOpened()) return false;
    file["design_to_machine"] >> matrix;
    if (matrix.rows != 2 || matrix.cols != 3) return false;
    matrix.convertTo(matrix, CV_64F);
    cv::Matx23d affine;
    for (int row = 0; row < 2; ++row)
        for (int col = 0; col < 3; ++col) affine(row, col) = matrix.at<double>(row, col);
    transform_ = GcodeTransform(affine);
    return true;
}
