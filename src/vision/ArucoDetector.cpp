#include "ArucoDetector.h"

ArucoDetector::ArucoDetector(int dictionary)
    : detector_(cv::aruco::getPredefinedDictionary(dictionary)) {}

std::vector<DetectedFiducial> ArucoDetector::detect(const cv::Mat& frame) {
    std::vector<DetectedFiducial> result;
    if (frame.empty()) return result;
    std::vector<int> ids;
    std::vector<std::vector<cv::Point2f>> corners;
    detector_.detectMarkers(frame, corners, ids);
    result.reserve(ids.size());
    for (std::size_t n = 0; n < ids.size(); ++n) {
        cv::Point2f center{};
        for (const auto& point : corners[n]) center += point;
        if (!corners[n].empty()) center *= 1.0F / static_cast<float>(corners[n].size());
        result.push_back({center, ids[n], 1.0F, 0.0F});
    }
    return result;
}
