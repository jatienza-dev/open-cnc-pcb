#pragma once

#include "../core/GcodeTransform.h"
#include "../vision/BoardRegistration.h"
#include <optional>
#include <string>
#include <vector>

class CameraMachineCalibrator {
public:
    void clear();
    void addPair(const cv::Point2f& pixel, const cv::Point2d& design,
                 const cv::Point2d& machine);
    std::optional<GcodeTransform> solve() const;
    std::optional<GcodeTransform> cameraTransform() const;
    std::size_t pairCount() const noexcept { return pixels_.size(); }
    bool save(const std::string& path) const;
    bool load(const std::string& path);
private:
    std::vector<cv::Point2f> pixels_;
    std::vector<cv::Point2d> design_;
    std::vector<cv::Point2d> machine_;
    std::optional<GcodeTransform> transform_;
};
