#pragma once

#include "GcodeMove.h"
#include <opencv2/core.hpp>
#include <vector>

class GcodeTransform {
public:
    explicit GcodeTransform(const cv::Matx23d& affine = cv::Matx23d::eye());
    static GcodeTransform fromComponents(double rotationRadians, double tx, double ty, double scale = 1.0);
    GcodeMove apply(const GcodeMove& move) const;
    std::vector<GcodeMove> apply(const std::vector<GcodeMove>& moves) const;
    const cv::Matx23d& matrix() const noexcept { return affine_; }

private:
    cv::Matx23d affine_;
};
