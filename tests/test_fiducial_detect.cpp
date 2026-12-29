#include "../src/vision/ArucoDetector.h"
#include "../src/vision/HoleDetector.h"
#include <opencv2/imgproc.hpp>
#include <QtTest>
#include <cmath>

class FiducialDetectTests final : public QObject {
    Q_OBJECT
private slots:
    void detectsSyntheticHole() {
        cv::Mat image(240, 320, CV_8UC1, cv::Scalar(255));
        cv::circle(image, cv::Point(150, 110), 24, cv::Scalar(0), 3);
        HoleDetector detector(12.0F, 40.0F);
        const auto found = detector.detect(image);
        QVERIFY(!found.empty());
        QVERIFY(std::hypot(found.front().pixel.x - 150.0F, found.front().pixel.y - 110.0F) < 8.0);
    }

    void detectsSyntheticArucoMarker() {
        cv::Mat marker;
        const auto dictionary = cv::aruco::getPredefinedDictionary(cv::aruco::DICT_4X4_50);
        cv::aruco::generateImageMarker(dictionary, 7, 120, marker);
        cv::Mat image(200, 200, CV_8UC1, cv::Scalar(255));
        marker.copyTo(image(cv::Rect(40, 40, 120, 120)));
        ArucoDetector detector;
        const auto found = detector.detect(image);
        QVERIFY(!found.empty());
        QCOMPARE(found.front().id, 7);
        QVERIFY(std::hypot(found.front().pixel.x - 100.0F, found.front().pixel.y - 100.0F) < 3.0);
    }
};

QTEST_APPLESS_MAIN(FiducialDetectTests)
#include "test_fiducial_detect.moc"
