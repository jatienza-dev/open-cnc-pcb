#include "GcodeStreamer.h"
#include "../core/GcodeWriter.h"

GcodeStreamer::GcodeStreamer(GrblConnection* connection, QObject* parent)
    : QObject(parent), connection_(connection) {
    timer_.setInterval(4);
    connect(&timer_, &QTimer::timeout, this, &GcodeStreamer::pump);
    connect(connection_, &GrblConnection::responseReceived, this, &GcodeStreamer::onResponse);
}

void GcodeStreamer::load(const std::vector<GcodeMove>& moves) {
    QStringList lines;
    for (const auto& move : moves) {
        const auto line = QString::fromStdString(GcodeWriter::writeMove(move)).trimmed();
        if (!line.isEmpty()) lines << line;
    }
    loadLines(lines);
}

void GcodeStreamer::loadLines(const QStringList& lines) {
    if (running_) {
        emit streamError(QStringLiteral("Cannot replace a running stream"));
        return;
    }
    lines_.clear();
    pending_.clear();
    bytesInFlight_ = sent_ = 0;
    for (const auto& line : lines) if (!line.trimmed().isEmpty()) lines_.enqueue(line.trimmed());
    total_ = lines_.size();
    emit progressChanged(0, total_);
}

void GcodeStreamer::start() {
    if (running_ || lines_.isEmpty()) return;
    if (!connection_->isConnected()) {
        emit streamError(QStringLiteral("Connect to the controller before streaming"));
        return;
    }
    running_ = true;
    paused_ = false;
    timer_.start();
}

void GcodeStreamer::pause() {
    if (!running_ || paused_) return;
    paused_ = true;
    connection_->sendCommand(QByteArray(1, '!'));
}
void GcodeStreamer::resume() {
    if (!running_ || !paused_) return;
    paused_ = false;
    connection_->sendCommand(QByteArray(1, '~'));
}

void GcodeStreamer::abort() {
    timer_.stop();
    lines_.clear();
    pending_.clear();
    bytesInFlight_ = 0;
    running_ = paused_ = false;
    connection_->softReset();
}

void GcodeStreamer::pump() {
    if (!running_ || paused_) return;
    while (!lines_.isEmpty()) {
        const QString line = lines_.head();
        const QByteArray bytes = (line + QLatin1Char('\n')).toUtf8();
        if (bytes.size() > 127) {
            timer_.stop();
            running_ = false;
            emit streamError(QStringLiteral("G-code line exceeds the 127-byte GRBL RX buffer: %1").arg(line));
            return;
        }
        if (bytesInFlight_ + bytes.size() > 127) break;
        lines_.dequeue();
        const int byteCount = static_cast<int>(bytes.size());
        pending_.enqueue({byteCount, line});
        bytesInFlight_ += byteCount;
        connection_->sendCommand(bytes);
        emit lineSent(line);
        emit progressChanged(++sent_, total_);
    }
    if (lines_.isEmpty() && pending_.isEmpty()) {
        timer_.stop();
        running_ = false;
        emit finished();
    }
}

void GcodeStreamer::onResponse(const QString& response) {
    if (!response.startsWith(QStringLiteral("ok"), Qt::CaseInsensitive) &&
        !response.startsWith(QStringLiteral("error:"), Qt::CaseInsensitive)) return;
    if (pending_.isEmpty()) return;
    const Pending completed = pending_.dequeue();
    bytesInFlight_ = qMax(0, bytesInFlight_ - completed.bytes);
    if (response.startsWith(QStringLiteral("error:"), Qt::CaseInsensitive))
        emit streamError(QStringLiteral("%1: %2").arg(response, completed.line));
    if (running_ && !paused_) pump();
}
