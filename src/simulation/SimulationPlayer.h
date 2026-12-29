#pragma once

#include "../core/GcodeMove.h"
#include "../machine/GrblConnection.h"
#include <QObject>
#include <QTimer>
#include <vector>

class SimulationPlayer final : public QObject {
    Q_OBJECT
public:
    enum class Mode { DryRun, LiveSync };
    Q_ENUM(Mode)
    explicit SimulationPlayer(GrblConnection* connection, QObject* parent = nullptr);
    void setMoves(std::vector<GcodeMove> moves);
    void setSpeed(double movesPerSecond);
    int currentIndex() const noexcept { return index_; }
public slots:
    void start();
    void pause();
    void stop();
    void setMode(Mode mode);
signals:
    void positionChanged(double x, double y, double z);
    void progressChanged(int index, int total);
    void finished();
private slots:
    void advance();
    void updateLive(const GrblStatus& status);
private:
    GrblConnection* connection_;
    std::vector<GcodeMove> moves_;
    QTimer timer_;
    Mode mode_ = Mode::DryRun;
    int index_ = 0;
    double x_ = 0.0, y_ = 0.0, z_ = 0.0, speed_ = 30.0;
    bool running_ = false;
};
