#include "GrblConnection.h"

#include <QMetaObject>
#include <QSerialPort>
#include <QSerialPortInfo>
#include <QTimer>
#include <QRegularExpression>

class GrblSerialWorker final : public QObject {
    Q_OBJECT
public:
    explicit GrblSerialWorker(QObject* parent = nullptr) : QObject(parent) {}
    ~GrblSerialWorker() override { if (port_) port_->close(); }

public slots:
    void open(const QString& name, int baud) {
        close();
        port_ = std::make_unique<QSerialPort>();
        port_->setPortName(name);
        port_->setBaudRate(baud);
        port_->setDataBits(QSerialPort::Data8);
        port_->setParity(QSerialPort::NoParity);
        port_->setStopBits(QSerialPort::OneStop);
        port_->setFlowControl(QSerialPort::NoFlowControl);
        connect(port_.get(), &QSerialPort::readyRead, this, &GrblSerialWorker::readAvailable);
        connect(port_.get(), &QSerialPort::errorOccurred, this, [this](QSerialPort::SerialPortError error) {
            if (error != QSerialPort::NoError && port_ && !port_->isOpen())
                emit errorMessage(port_->errorString());
        });
        if (!port_->open(QIODevice::ReadWrite)) {
            emit errorMessage(port_->errorString());
            port_.reset();
            emit opened(false);
            return;
        }
        emit message(QStringLiteral("Connected to %1 at %2 baud").arg(name).arg(baud));
        emit opened(true);
    }

    void close() {
        if (port_) {
            disconnect(port_.get(), nullptr, this, nullptr);
            port_->close();
            port_.reset();
        }
        emit opened(false);
    }

    void write(const QByteArray& bytes) {
        if (!port_ || !port_->isOpen()) {
            emit errorMessage(QStringLiteral("Serial port is not connected"));
            return;
        }
        if (port_->write(bytes) < 0) emit errorMessage(port_->errorString());
    }

    void readAvailable() {
        if (!port_) return;
        input_.append(port_->readAll());
        while (true) {
            const int end = input_.indexOf('\n');
            if (end < 0) break;
            const QString line = QString::fromUtf8(input_.left(end)).trimmed();
            input_.remove(0, end + 1);
            if (line.startsWith('<') && line.endsWith('>')) parseStatus(line);
            else if (!line.isEmpty()) emit response(line);
        }
    }

private:
    static bool triple(const QString& value, double& x, double& y, double& z) {
        const auto parts = value.split(',');
        if (parts.size() < 3) return false;
        bool okX = false, okY = false, okZ = false;
        x = parts[0].toDouble(&okX); y = parts[1].toDouble(&okY); z = parts[2].toDouble(&okZ);
        return okX && okY && okZ;
    }
    void parseStatus(const QString& line) {
        const auto fields = line.mid(1, line.size() - 2).split('|');
        if (fields.isEmpty()) return;
        GrblStatus status;
        status.state = fields[0].section(':', 0, 0);
        for (const QString& field : fields) {
            if (field.startsWith(QStringLiteral("MPos:")))
                triple(field.mid(5), status.machineX, status.machineY, status.machineZ);
            else if (field.startsWith(QStringLiteral("WPos:")))
                triple(field.mid(5), status.workX, status.workY, status.workZ);
            else if (field.startsWith(QStringLiteral("Bf:"))) {
                const auto values = field.mid(3).split(',');
                if (values.size() == 2) {
                    status.plannerFree = values[0].toInt();
                    status.receiveFree = values[1].toInt();
                }
            } else if (field.startsWith(QStringLiteral("FS:"))) {
                const auto values = field.mid(3).split(',');
                if (values.size() == 2) {
                    status.feed = values[0].toDouble();
                    status.spindle = values[1].toDouble();
                }
            }
        }
        emit statusReport(status);
    }

signals:
    void opened(bool value);
    void statusReport(const GrblStatus& value);
    void response(const QString& value);
    void message(const QString& value);
    void errorMessage(const QString& value);

private:
    std::unique_ptr<QSerialPort> port_;
    QByteArray input_;
};

GrblConnection::GrblConnection(QObject* parent) : QObject(parent), worker_(new GrblSerialWorker) {
    qRegisterMetaType<GrblStatus>();
    worker_->moveToThread(&thread_);
    connect(&thread_, &QThread::finished, worker_, &QObject::deleteLater);
    connect(worker_, &GrblSerialWorker::opened, this, [this](bool value) {
        connected_ = value;
        emit connectedChanged(value);
    }, Qt::QueuedConnection);
    connect(worker_, &GrblSerialWorker::statusReport, this, &GrblConnection::statusReceived, Qt::QueuedConnection);
    connect(worker_, &GrblSerialWorker::response, this, &GrblConnection::responseReceived, Qt::QueuedConnection);
    connect(worker_, &GrblSerialWorker::message, this, &GrblConnection::message, Qt::QueuedConnection);
    connect(worker_, &GrblSerialWorker::errorMessage, this, &GrblConnection::connectionError, Qt::QueuedConnection);
    thread_.start();
}

GrblConnection::~GrblConnection() {
    QMetaObject::invokeMethod(worker_, "close", Qt::BlockingQueuedConnection);
    thread_.quit();
    thread_.wait();
}

QStringList GrblConnection::availablePortNames() {
    QStringList names;
    for (const auto& port : QSerialPortInfo::availablePorts()) names << port.portName();
    return names;
}

QString GrblConnection::detectedCh340Port() {
    for (const auto& port : QSerialPortInfo::availablePorts())
        if (port.vendorIdentifier() == 0x1A86 && port.productIdentifier() == 0x7523) return port.portName();
    return {};
}

void GrblConnection::connectPort(const QString& portName, int baud) {
    QMetaObject::invokeMethod(worker_, "open", Qt::QueuedConnection,
        Q_ARG(QString, portName), Q_ARG(int, baud));
}
void GrblConnection::disconnectPort() { QMetaObject::invokeMethod(worker_, "close", Qt::QueuedConnection); }
void GrblConnection::sendCommand(const QByteArray& command) {
    QMetaObject::invokeMethod(worker_, "write", Qt::QueuedConnection, Q_ARG(QByteArray, command));
}
void GrblConnection::requestStatus() {
    if (connected_) sendCommand(QByteArrayLiteral("?"));
}
void GrblConnection::softReset() { sendCommand(QByteArray(1, char(0x18))); }
void GrblConnection::unlock() { sendCommand(QByteArrayLiteral("$X\n")); }

#include "GrblConnection.moc"
