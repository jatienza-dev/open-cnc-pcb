#include "CameraCalibrator.h"

#include <opencv2/calib3d.hpp>
#include <opencv2/imgproc.hpp>
#include <opencv2/core/persistence.hpp>
#include <utility>

bool CameraCalibrator::addCheckerboardFrame(const cv::Mat& frame, const cv::Size& innerCorners) {
    if (frame.empty()) return false;
    cv::Mat gray;
    if (frame.channels() == 1) gray = frame;
    else cv::cvtColor(frame, gray, cv::COLOR_BGR2GRAY);
    std::vector<cv::Point2f> corners;
    if (!cv::findChessboardCorners(gray, innerCorners, corners,
                                   cv::CALIB_CB_ADAPTIVE_THRESH | cv::CALIB_CB_NORMALIZE_IMAGE)) return false;
    cv::cornerSubPix(gray, corners, cv::Size(11, 11), cv::Size(-1, -1),
                     cv::TermCriteria(cv::TermCriteria::EPS | cv::TermCriteria::COUNT, 30, 0.01));
    imagePoints_.push_back(std::move(corners));
    return true;
}

bool CameraCalibrator::calibrate(const cv::Size& imageSize, const cv::Size& innerCorners, double squareSize) {
    if (imagePoints_.size() < 3 || squareSize <= 0.0) return false;
    std::vector<cv::Point3f> board;
    for (int y = 0; y < innerCorners.height; ++y)
        for (int x = 0; x < innerCorners.width; ++x)
            board.emplace_back(static_cast<float>(x * squareSize), static_cast<float>(y * squareSize), 0.0F);
    std::vector<std::vector<cv::Point3f>> objectPoints(imagePoints_.size(), board);
    std::vector<cv::Mat> rotations, translations;
    rms_ = cv::calibrateCamera(objectPoints, imagePoints_, imageSize, cameraMatrix_, distortion_,
                               rotations, translations);
    return !cameraMatrix_.empty() && !distortion_.empty();
}

bool CameraCalibrator::save(const std::string& path) const {
    if (cameraMatrix_.empty() || distortion_.empty()) return false;
    cv::FileStorage file(path, cv::FileStorage::WRITE);
    if (!file.isOpened()) return false;
    file << "camera_matrix" << cameraMatrix_ << "distortion_coefficients" << distortion_ << "rms" << rms_;
    return true;
}

bool CameraCalibrator::load(const std::string& path) {
    cv::FileStorage file(path, cv::FileStorage::READ);
    if (!file.isOpened()) return false;
    file["camera_matrix"] >> cameraMatrix_;
    file["distortion_coefficients"] >> distortion_;
    file["rms"] >> rms_;
    return !cameraMatrix_.empty() && !distortion_.empty();
}
