#include "CameraCapture.h"
#include "../vision/ArucoDetector.h"

#include <opencv2/videoio.hpp>
#include <opencv2/imgproc.hpp>
#include <QImage>

CameraCapture::CameraCapture(int deviceIndex, QObject* parent)
    : QThread(parent), deviceIndex_(deviceIndex) {}

CameraCapture::~CameraCapture() {
    stopping_.store(true);
    requestInterruption();
    wait();
}

void CameraCapture::setDeviceIndex(int deviceIndex) {
    if (isRunning()) return;
    deviceIndex_ = deviceIndex;
}

void CameraCapture::run() {
    stopping_.store(false);
    cv::VideoCapture camera(deviceIndex_);
    if (!camera.isOpened()) {
        emit cameraError(QStringLiteral("Could not open camera %1").arg(deviceIndex_));
        return;
    }
    cv::Mat frame;
    ArucoDetector detector;
    while (!stopping_.load() && !isInterruptionRequested()) {
        if (!camera.read(frame) || frame.empty()) {
            msleep(20);
            continue;
        }
        cv::Mat rgb;
        if (frame.channels() == 1) cv::cvtColor(frame, rgb, cv::COLOR_GRAY2RGB);
        else cv::cvtColor(frame, rgb, cv::COLOR_BGR2RGB);
        const QImage view(rgb.data, rgb.cols, rgb.rows, static_cast<int>(rgb.step), QImage::Format_RGB888);
        emit frameReady(view.copy());
        QVector<QPointF> points;
        const auto detected = detector.detect(frame);
        points.reserve(static_cast<qsizetype>(detected.size()));
        for (const auto& marker : detected) points.push_back(QPointF(marker.pixel.x, marker.pixel.y));
        emit fiducialsReady(points);
        msleep(16);
    }
    camera.release();
}
