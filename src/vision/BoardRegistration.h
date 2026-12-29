#pragma once

#include "../core/GcodeTransform.h"
#include "IFiducialDetector.h"
#include <optional>
#include <vector>

class BoardRegistration {
public:
    static std::optional<GcodeTransform> solve(const std::vector<DetectedFiducial>& detected,
                                               const std::vector<cv::Point2d>& expectedMachine);
};
