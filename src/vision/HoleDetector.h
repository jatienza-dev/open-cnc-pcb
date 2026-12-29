#pragma once

#include "IFiducialDetector.h"

class HoleDetector final : public IFiducialDetector {
public:
    explicit HoleDetector(float minRadius = 3.0F, float maxRadius = 80.0F);
    std::vector<DetectedFiducial> detect(const cv::Mat& frame) override;
private:
    float minRadius_;
    float maxRadius_;
};
