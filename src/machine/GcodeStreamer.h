#pragma once

#include "GrblConnection.h"
#include "../core/GcodeMove.h"
#include <QObject>
#include <QQueue>
#include <QTimer>
#include <vector>

class GcodeStreamer final : public QObject {
    Q_OBJECT
public:
    explicit GcodeStreamer(GrblConnection* connection, QObject* parent = nullptr);
    void load(const std::vector<GcodeMove>& moves);
    void loadLines(const QStringList& lines);
    bool isRunning() const noexcept { return running_; }

public slots:
    void start();
    void pause();
    void resume();
    void abort();

signals:
    void progressChanged(int sent, int total);
    void lineSent(const QString& line);
    void finished();
    void streamError(const QString& error);

private slots:
    void pump();
    void onResponse(const QString& response);

private:
    struct Pending { int bytes; QString line; };
    GrblConnection* connection_;
    QQueue<QString> lines_;
    QQueue<Pending> pending_;
    QTimer timer_;
    int total_ = 0;
    int sent_ = 0;
    int bytesInFlight_ = 0;
    bool running_ = false;
    bool paused_ = false;
};
