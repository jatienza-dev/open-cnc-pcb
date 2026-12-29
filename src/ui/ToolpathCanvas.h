#pragma once

#include "../core/GcodeMove.h"
#include "../core/GcodeTransform.h"
#include <QWidget>
#include <QColor>
#include <QPixmap>
#include <QPoint>
#include <optional>
#include <vector>

class QPainter;
class QMouseEvent;
class QWheelEvent;
class QResizeEvent;
class ToolpathCanvas final : public QWidget {
    Q_OBJECT
public:
    explicit ToolpathCanvas(QWidget* parent = nullptr);
    void setMoves(std::vector<GcodeMove> original, std::vector<GcodeMove> corrected = {});
    void setLivePosition(double x, double y);
    void fitToPath();
protected:
    void paintEvent(QPaintEvent* event) override;
    void wheelEvent(QWheelEvent* event) override;
    void mousePressEvent(QMouseEvent* event) override;
    void mouseMoveEvent(QMouseEvent* event) override;
    void mouseReleaseEvent(QMouseEvent* event) override;
    void resizeEvent(QResizeEvent* event) override;
private:
    QPointF mapPoint(double x, double y) const;
    void drawPath(QPainter& painter, const std::vector<GcodeMove>& moves, const QColor& color, double width);
    void rebuildPathLayer();
    std::vector<GcodeMove> original_, corrected_;
    double scale_ = 2.0, panX_ = 40.0, panY_ = 40.0;
    double liveX_ = 0.0, liveY_ = 0.0;
    QPoint lastMouse_;
    bool dragging_ = false, hasLive_ = false;
    QPixmap pathLayer_;
    bool pathLayerDirty_ = true;
};
