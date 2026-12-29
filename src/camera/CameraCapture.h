#pragma once

#include <QImage>
#include <QThread>
#include <atomic>
#include <QPointF>
#include <QVector>

class CameraCapture final : public QThread {
    Q_OBJECT
public:
    explicit CameraCapture(int deviceIndex = 0, QObject* parent = nullptr);
    ~CameraCapture() override;
    void setDeviceIndex(int deviceIndex);
signals:
    void frameReady(const QImage& frame);
    void fiducialsReady(const QVector<QPointF>& points);
    void cameraError(const QString& message);
protected:
    void run() override;
private:
    std::atomic_bool stopping_{false};
    int deviceIndex_;
};
