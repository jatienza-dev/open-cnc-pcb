#pragma once

#include <opencv2/core.hpp>
#include <vector>

struct DetectedFiducial {
    cv::Point2f pixel;
    int id = -1;
    float confidence = 1.0F;
    float diameterPixels = 0.0F;
};

class IFiducialDetector {
public:
    virtual ~IFiducialDetector() = default;
    virtual std::vector<DetectedFiducial> detect(const cv::Mat& frame) = 0;
};
