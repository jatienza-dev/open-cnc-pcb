#include "HoleDetector.h"

#include <opencv2/imgproc.hpp>

HoleDetector::HoleDetector(float minRadius, float maxRadius)
    : minRadius_(minRadius), maxRadius_(maxRadius) {}

std::vector<DetectedFiducial> HoleDetector::detect(const cv::Mat& frame) {
    std::vector<DetectedFiducial> result;
    if (frame.empty()) return result;
    cv::Mat gray;
    if (frame.channels() == 1) gray = frame;
    else cv::cvtColor(frame, gray, cv::COLOR_BGR2GRAY);
    cv::GaussianBlur(gray, gray, cv::Size(7, 7), 1.5);
    std::vector<cv::Vec3f> circles;
    cv::HoughCircles(gray, circles, cv::HOUGH_GRADIENT, 1.2, minRadius_ * 2.0,
                     100.0, 25.0, static_cast<int>(minRadius_), static_cast<int>(maxRadius_));
    result.reserve(circles.size());
    int id = 0;
    for (const auto& circle : circles)
        result.push_back({cv::Point2f(circle[0], circle[1]), id++, 1.0F, circle[2] * 2.0F});
    return result;
}
