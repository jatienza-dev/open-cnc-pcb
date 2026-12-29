#pragma once

#include <QWidget>

class QComboBox;
class JogPanel final : public QWidget {
    Q_OBJECT
public:
    explicit JogPanel(QWidget* parent = nullptr);
signals:
    void commandRequested(const QByteArray& command);
private:
    void jog(double x, double y, double z = 0.0);
    QComboBox* step_;
};
