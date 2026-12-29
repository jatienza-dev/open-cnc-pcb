#include "StatusBar.h"

#include <QLabel>
#include <QSlider>

StatusBar::StatusBar(QWidget* parent) : QStatusBar(parent) {
    connection_ = new QLabel(QStringLiteral("● Offline"), this);
    state_ = new QLabel(QStringLiteral("Disconnected"), this);
    position_ = new QLabel(QStringLiteral("WPos  X 0.000  Y 0.000  Z 0.000"), this);
    override_ = new QSlider(Qt::Horizontal, this);
    override_->setRange(10, 200); override_->setValue(100); override_->setMaximumWidth(110);
    addWidget(connection_); addWidget(state_); addWidget(position_, 1);
    addPermanentWidget(new QLabel(QStringLiteral("Feed"), this));
    addPermanentWidget(override_);
    connect(override_, &QSlider::valueChanged, this, &StatusBar::feedOverrideChanged);
}
void StatusBar::setConnected(bool connected) {
    connection_->setText(connected ? QStringLiteral("● Connected") : QStringLiteral("● Offline"));
    connection_->setStyleSheet(connected ? QStringLiteral("color:#75c79a") : QStringLiteral("color:#e06f67"));
}
void StatusBar::setStatus(const GrblStatus& status) {
    state_->setText(status.state);
    const QString key = status.state.compare(QStringLiteral("Alarm"), Qt::CaseInsensitive) == 0
        ? QStringLiteral("#e06f67") : status.state.compare(QStringLiteral("Run"), Qt::CaseInsensitive) == 0
        ? QStringLiteral("#e6a45e") : status.state.compare(QStringLiteral("Hold"), Qt::CaseInsensitive) == 0
        ? QStringLiteral("#d7bd7b") : QStringLiteral("#75c79a");
    state_->setStyleSheet(QStringLiteral("color:%1;font-weight:600").arg(key));
    position_->setText(QStringLiteral("WPos  X %1  Y %2  Z %3  |  F %4")
        .arg(status.workX, 0, 'f', 3).arg(status.workY, 0, 'f', 3)
        .arg(status.workZ, 0, 'f', 3).arg(status.feed, 0, 'f', 0));
}
