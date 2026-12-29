#pragma once

#include <opencv2/core.hpp>
#include <string>
#include <vector>

class CameraCalibrator {
public:
    bool addCheckerboardFrame(const cv::Mat& frame, const cv::Size& innerCorners);
    bool calibrate(const cv::Size& imageSize, const cv::Size& innerCorners, double squareSize);
    bool save(const std::string& path) const;
    bool load(const std::string& path);
    const cv::Mat& cameraMatrix() const noexcept { return cameraMatrix_; }
    const cv::Mat& distortion() const noexcept { return distortion_; }
    double rms() const noexcept { return rms_; }
private:
    std::vector<std::vector<cv::Point2f>> imagePoints_;
    cv::Mat cameraMatrix_;
    cv::Mat distortion_;
    double rms_ = 0.0;
};
