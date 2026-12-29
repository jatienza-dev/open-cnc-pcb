#include "CameraPanel.h"

#include <QPainter>
#include <QMouseEvent>

CameraPanel::CameraPanel(QWidget* parent) : QWidget(parent) {
    setMinimumSize(300, 220);
    setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
    setCursor(Qt::CrossCursor);
}
void CameraPanel::setFrame(const QImage& frame) { frame_ = frame; update(); }
void CameraPanel::setFiducials(const QVector<QPointF>& points) { fiducials_ = points; update(); }
void CameraPanel::paintEvent(QPaintEvent*) {
    QPainter painter(this);
    painter.fillRect(rect(), QColor("#101214"));
    if (frame_.isNull()) {
        painter.setPen(QColor("#9ba3a8"));
        painter.drawText(rect(), Qt::AlignCenter, QStringLiteral("Camera unavailable"));
        return;
    }
    const QSize fit = frame_.size().scaled(size(), Qt::KeepAspectRatio);
    const QRect target((width() - fit.width()) / 2, (height() - fit.height()) / 2, fit.width(), fit.height());
    painter.drawImage(target, frame_);
    painter.setPen(QPen(QColor("#e6a45e"), 2));
    for (const auto& point : fiducials_) {
        const QPointF mapped(target.left() + point.x() * fit.width() / frame_.width(),
                             target.top() + point.y() * fit.height() / frame_.height());
        painter.drawLine(mapped + QPointF(-9, 0), mapped + QPointF(9, 0));
        painter.drawLine(mapped + QPointF(0, -9), mapped + QPointF(0, 9));
        painter.drawEllipse(mapped, 12, 12);
    }
}
void CameraPanel::mousePressEvent(QMouseEvent* event) {
    if (frame_.isNull()) return;
    const QSize fit = frame_.size().scaled(size(), Qt::KeepAspectRatio);
    const QPointF offset((width() - fit.width()) / 2.0, (height() - fit.height()) / 2.0);
    const QPointF local = event->position() - offset;
    if (local.x() < 0 || local.y() < 0 || local.x() >= fit.width() || local.y() >= fit.height()) return;
    emit imageClicked(QPointF(local.x() * frame_.width() / fit.width(),
                              local.y() * frame_.height() / fit.height()));
}
