#pragma once

#include "../machine/GrblConnection.h"
#include <QStatusBar>

class QLabel;
class QSlider;
class StatusBar final : public QStatusBar {
    Q_OBJECT
public:
    explicit StatusBar(QWidget* parent = nullptr);
public slots:
    void setConnected(bool connected);
    void setStatus(const GrblStatus& status);
signals:
    void feedOverrideChanged(int percent);
private:
    QLabel* connection_;
    QLabel* state_;
    QLabel* position_;
    QSlider* override_;
};
