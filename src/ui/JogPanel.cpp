#include "JogPanel.h"

#include <QGridLayout>
#include <QPushButton>
#include <QComboBox>
#include <QLabel>

JogPanel::JogPanel(QWidget* parent) : QWidget(parent) {
    auto* layout = new QGridLayout(this);
    layout->setSpacing(7);
    auto* stepLabel = new QLabel(QStringLiteral("Step (mm)"), this);
    step_ = new QComboBox(this);
    step_->addItems({QStringLiteral("0.1"), QStringLiteral("1"), QStringLiteral("10")});
    step_->setCurrentIndex(1);
    auto button = [this, layout](const QString& text, int row, int col, double x, double y, double z = 0.0) {
        auto* item = new QPushButton(text, this);
        item->setMinimumSize(52, 38);
        connect(item, &QPushButton::clicked, this, [this, x, y, z] { jog(x, y, z); });
        layout->addWidget(item, row, col);
    };
    layout->addWidget(stepLabel, 0, 0); layout->addWidget(step_, 0, 1, 1, 2);
    button("Y+", 1, 1, 0, 1); button("X-", 2, 0, -1, 0);
    button("XY", 2, 1, 0, 0); button("X+", 2, 2, 1, 0); button("Y-", 3, 1, 0, -1);
    button("Z+", 1, 3, 0, 0, 1); button("Z-", 3, 3, 0, 0, -1);
    auto* home = new QPushButton(QStringLiteral("Home"), this);
    auto* zeroXY = new QPushButton(QStringLiteral("Zero XY"), this);
    auto* zeroZ = new QPushButton(QStringLiteral("Zero Z"), this);
    layout->addWidget(home, 4, 0, 1, 2); layout->addWidget(zeroXY, 4, 2); layout->addWidget(zeroZ, 4, 3);
    connect(home, &QPushButton::clicked, this, [this] { emit commandRequested("$H\n"); });
    connect(zeroXY, &QPushButton::clicked, this, [this] { emit commandRequested("G10 L20 P1 X0 Y0\n"); });
    connect(zeroZ, &QPushButton::clicked, this, [this] { emit commandRequested("G10 L20 P1 Z0\n"); });
}
void JogPanel::jog(double x, double y, double z) {
    const double step = step_->currentText().toDouble();
    const QByteArray command = QStringLiteral("$J=G91 X%1 Y%2 Z%3 F500\n")
        .arg(x * step, 0, 'f', 3).arg(y * step, 0, 'f', 3).arg(z * step, 0, 'f', 3).toUtf8();
    emit commandRequested(command);
}
