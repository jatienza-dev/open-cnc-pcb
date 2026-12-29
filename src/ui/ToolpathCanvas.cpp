#include "ToolpathCanvas.h"

#include <QPainter>
#include <QWheelEvent>
#include <QMouseEvent>
#include <QResizeEvent>
#include <algorithm>
#include <cmath>
#include <utility>

ToolpathCanvas::ToolpathCanvas(QWidget* parent) : QWidget(parent) {
    setMinimumSize(420, 300);
    setMouseTracking(true);
    setAutoFillBackground(false);
}
void ToolpathCanvas::setMoves(std::vector<GcodeMove> original, std::vector<GcodeMove> corrected) {
    original_ = std::move(original);
    corrected_ = std::move(corrected);
    pathLayerDirty_ = true;
    update();
}
void ToolpathCanvas::setLivePosition(double x, double y) {
    liveX_ = x; liveY_ = y; hasLive_ = true; update();
}
QPointF ToolpathCanvas::mapPoint(double x, double y) const {
    return QPointF(panX_ + x * scale_, height() - panY_ - y * scale_);
}
void ToolpathCanvas::drawPath(QPainter& painter, const std::vector<GcodeMove>& moves,
                              const QColor& color, double width) {
    painter.setPen(QPen(color, width, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
    double x = 0.0, y = 0.0;
    bool hasPoint = false;
    for (const auto& move : moves) {
        if (!move.isMotion()) continue;
        const double nextX = move.x.value_or(x);
        const double nextY = move.y.value_or(y);
        if (hasPoint && (move.command == GcodeCommand::ClockwiseArc ||
                         move.command == GcodeCommand::CounterClockwiseArc) && (move.i || move.j)) {
            const double centerX = x + move.i.value_or(0.0);
            const double centerY = y + move.j.value_or(0.0);
            const double startAngle = std::atan2(y - centerY, x - centerX);
            double endAngle = std::atan2(nextY - centerY, nextX - centerX);
            const bool clockwise = move.command == GcodeCommand::ClockwiseArc;
            constexpr double pi = 3.14159265358979323846;
            if (clockwise) while (endAngle >= startAngle) endAngle -= 2.0 * pi;
            else while (endAngle <= startAngle) endAngle += 2.0 * pi;
            const double radius = std::hypot(x - centerX, y - centerY);
            const int segments = std::max(8, static_cast<int>(std::abs(endAngle - startAngle) * 24.0));
            QPointF previous = mapPoint(x, y);
            for (int part = 1; part <= segments; ++part) {
                const double angle = startAngle + (endAngle - startAngle) * part / segments;
                const QPointF point = mapPoint(centerX + radius * std::cos(angle),
                                               centerY + radius * std::sin(angle));
                painter.drawLine(previous, point);
                previous = point;
            }
        } else if (hasPoint) {
            painter.drawLine(mapPoint(x, y), mapPoint(nextX, nextY));
        }
        x = nextX; y = nextY; hasPoint = true;
    }
}
void ToolpathCanvas::paintEvent(QPaintEvent*) {
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing);
    painter.fillRect(rect(), QColor("#171a1d"));
    painter.setPen(QPen(QColor("#272c30"), 1));
    constexpr int grid = 50;
    for (int x = static_cast<int>(panX_) % grid; x < width(); x += grid)
        painter.drawLine(x, 0, x, height());
    for (int y = static_cast<int>(height() - panY_) % grid; y < height(); y += grid)
        painter.drawLine(0, y, width(), y);
    if (pathLayerDirty_) rebuildPathLayer();
    painter.drawPixmap(0, 0, pathLayer_);
    if (hasLive_) {
        const auto point = mapPoint(liveX_, liveY_);
        painter.setPen(Qt::NoPen);
        painter.setBrush(QColor("#ef685e"));
        painter.drawEllipse(point, 5.5, 5.5);
        painter.setPen(QPen(QColor("#ef685e"), 1));
        painter.drawEllipse(point, 10, 10);
    }
}
void ToolpathCanvas::wheelEvent(QWheelEvent* event) {
    const double factor = event->angleDelta().y() > 0 ? 1.12 : 1.0 / 1.12;
    scale_ = std::clamp(scale_ * factor, 0.08, 80.0);
    pathLayerDirty_ = true;
    update();
}
void ToolpathCanvas::mousePressEvent(QMouseEvent* event) {
    if (event->button() == Qt::MiddleButton || event->button() == Qt::RightButton) {
        dragging_ = true; lastMouse_ = event->pos();
    }
}
void ToolpathCanvas::mouseMoveEvent(QMouseEvent* event) {
    if (!dragging_) return;
    const QPoint delta = event->pos() - lastMouse_;
    panX_ += delta.x(); panY_ -= delta.y(); lastMouse_ = event->pos();
    pathLayerDirty_ = true;
    update();
}
void ToolpathCanvas::mouseReleaseEvent(QMouseEvent* event) {
    if (event->button() == Qt::MiddleButton || event->button() == Qt::RightButton) dragging_ = false;
}
void ToolpathCanvas::resizeEvent(QResizeEvent* event) {
    QWidget::resizeEvent(event);
    pathLayerDirty_ = true;
}
void ToolpathCanvas::rebuildPathLayer() {
    pathLayer_ = QPixmap(size());
    pathLayer_.fill(Qt::transparent);
    QPainter painter(&pathLayer_);
    painter.setRenderHint(QPainter::Antialiasing);
    drawPath(painter, original_, QColor("#77838c"), 1.2);
    drawPath(painter, corrected_, QColor("#e6a45e"), 1.7);
    pathLayerDirty_ = false;
}
void ToolpathCanvas::fitToPath() {
    if (original_.empty()) return;
    double minX = 0, maxX = 0, minY = 0, maxY = 0, x = 0, y = 0;
    for (const auto& move : original_) {
        if (!move.isMotion()) continue;
        x = move.x.value_or(x); y = move.y.value_or(y);
        minX = std::min(minX, x); maxX = std::max(maxX, x);
        minY = std::min(minY, y); maxY = std::max(maxY, y);
    }
    const double w = std::max(1.0, maxX - minX), h = std::max(1.0, maxY - minY);
    scale_ = std::min((width() - 50.0) / w, (height() - 50.0) / h);
    panX_ = 25.0 - minX * scale_;
    panY_ = 25.0 - minY * scale_;
    pathLayerDirty_ = true;
    update();
}
