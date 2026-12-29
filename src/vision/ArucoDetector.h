#pragma once

#include "IFiducialDetector.h"
#include <opencv2/objdetect/aruco_detector.hpp>

class ArucoDetector final : public IFiducialDetector {
public:
    explicit ArucoDetector(int dictionary = cv::aruco::DICT_4X4_50);
    std::vector<DetectedFiducial> detect(const cv::Mat& frame) override;
private:
    cv::aruco::ArucoDetector detector_;
};
