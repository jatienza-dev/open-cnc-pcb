#pragma once

#include <QByteArray>
#include <QObject>
#include <QThread>
#include <QStringList>
#include <memory>

struct GrblStatus {
    QString state = QStringLiteral("Disconnected");
    double machineX = 0.0, machineY = 0.0, machineZ = 0.0;
    double workX = 0.0, workY = 0.0, workZ = 0.0;
    int plannerFree = -1, receiveFree = -1;
    double feed = 0.0, spindle = 0.0;
};

class GrblSerialWorker;

class GrblConnection final : public QObject {
    Q_OBJECT
public:
    explicit GrblConnection(QObject* parent = nullptr);
    ~GrblConnection() override;
    static QStringList availablePortNames();
    static QString detectedCh340Port();
    bool isConnected() const noexcept { return connected_; }

public slots:
    void connectPort(const QString& portName, int baud = 115200);
    void disconnectPort();
    void sendCommand(const QByteArray& command);
    void requestStatus();
    void softReset();
    void unlock();

signals:
    void connectedChanged(bool connected);
    void statusReceived(const GrblStatus& status);
    void responseReceived(const QString& response);
    void message(const QString& text);
    void connectionError(const QString& message);

private:
    QThread thread_;
    GrblSerialWorker* worker_ = nullptr;
    bool connected_ = false;
};

Q_DECLARE_METATYPE(GrblStatus)
