#pragma once

#include <QWidget>
#include <QImage>
#include <QPointF>
#include <QMouseEvent>
#include <QPointF>

class QLabel;
class CameraPanel final : public QWidget {
    Q_OBJECT
public:
    explicit CameraPanel(QWidget* parent = nullptr);
    void setFrame(const QImage& frame);
    void setFiducials(const QVector<QPointF>& points);
signals:
    void imageClicked(const QPointF& pixel);
protected:
    void paintEvent(QPaintEvent* event) override;
    void mousePressEvent(QMouseEvent* event) override;
private:
    QImage frame_;
    QVector<QPointF> fiducials_;
};
