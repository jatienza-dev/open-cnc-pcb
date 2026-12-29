#include "SimulationPlayer.h"

#include <algorithm>
#include <utility>

SimulationPlayer::SimulationPlayer(GrblConnection* connection, QObject* parent)
    : QObject(parent), connection_(connection) {
    connect(&timer_, &QTimer::timeout, this, &SimulationPlayer::advance);
    connect(connection_, &GrblConnection::statusReceived, this, &SimulationPlayer::updateLive);
}

void SimulationPlayer::setMoves(std::vector<GcodeMove> moves) {
    moves_ = std::move(moves);
    index_ = 0;
}
void SimulationPlayer::setSpeed(double movesPerSecond) {
    speed_ = std::max(0.1, movesPerSecond);
    timer_.setInterval(std::max(1, static_cast<int>(1000.0 / speed_)));
}
void SimulationPlayer::setMode(Mode mode) { mode_ = mode; }
void SimulationPlayer::start() {
    if (mode_ == Mode::LiveSync || moves_.empty()) return;
    if (index_ >= static_cast<int>(moves_.size())) {
        index_ = 0;
        x_ = y_ = z_ = 0.0;
    }
    running_ = true;
    setSpeed(speed_);
    timer_.start();
}
void SimulationPlayer::pause() { timer_.stop(); running_ = false; }
void SimulationPlayer::stop() {
    timer_.stop();
    running_ = false;
    index_ = 0;
    x_ = y_ = z_ = 0.0;
    emit positionChanged(x_, y_, z_);
    emit progressChanged(index_, static_cast<int>(moves_.size()));
}
void SimulationPlayer::advance() {
    if (!running_ || index_ >= static_cast<int>(moves_.size())) {
        timer_.stop();
        running_ = false;
        emit finished();
        return;
    }
    const auto& move = moves_[static_cast<std::size_t>(index_++)];
    if (move.x) x_ = *move.x;
    if (move.y) y_ = *move.y;
    if (move.z) z_ = *move.z;
    emit positionChanged(x_, y_, z_);
    emit progressChanged(index_, static_cast<int>(moves_.size()));
    if (index_ >= static_cast<int>(moves_.size())) {
        timer_.stop();
        running_ = false;
        emit finished();
    }
}
void SimulationPlayer::updateLive(const GrblStatus& status) {
    if (mode_ != Mode::LiveSync) return;
    emit positionChanged(status.workX, status.workY, status.workZ);
}
