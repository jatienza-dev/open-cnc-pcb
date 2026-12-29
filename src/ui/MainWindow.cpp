#include "MainWindow.h"

#include "../core/GcodeParser.h"
#include "../core/GcodeTransform.h"
#include "../core/GcodeWriter.h"
#include "CameraPanel.h"
#include "ConsolePanel.h"
#include "JogPanel.h"
#include "StatusBar.h"
#include "ToolpathCanvas.h"

#include <QAction>
#include <QDockWidget>
#include <QFile>
#include <QFileDialog>
#include <QFileInfo>
#include <QInputDialog>
#include <QMessageBox>
#include <QPushButton>
#include <QToolBar>
#include <QVBoxLayout>
#include <QWidget>
#include <QFile>
#include <QGraphicsDropShadowEffect>
#include <QColor>
#include <QTimer>
#include <opencv2/imgproc.hpp>

MainWindow::MainWindow(QWidget* parent) : QMainWindow(parent) {
    setWindowTitle(QStringLiteral("PCBVisionCNC"));
    resize(1400, 900);
    connection_ = std::make_unique<GrblConnection>();
    streamer_ = std::make_unique<GcodeStreamer>(connection_.get());
    simulation_ = std::make_unique<SimulationPlayer>(connection_.get());
    camera_ = std::make_unique<CameraCapture>(0);

    auto* toolbar = addToolBar(QStringLiteral("Machine"));
    toolbar->setMovable(false);
    auto action = [toolbar](const QString& text) {
        auto* item = toolbar->addAction(text);
        return item;
    };
    connect(action(QStringLiteral("Open G-code")), &QAction::triggered, this, &MainWindow::openGcode);
    connect(action(QStringLiteral("Connect")), &QAction::triggered, this, &MainWindow::toggleConnection);
    connect(action(QStringLiteral("Unlock")), &QAction::triggered, connection_.get(), &GrblConnection::unlock);
    runAction_ = action(QStringLiteral("Run"));
    connect(runAction_, &QAction::triggered, this, &MainWindow::toggleRun);
    connect(action(QStringLiteral("Pause")), &QAction::triggered, streamer_.get(), &GcodeStreamer::pause);
    connect(action(QStringLiteral("Resume")), &QAction::triggered, streamer_.get(), &GcodeStreamer::resume);
    connect(action(QStringLiteral("Stop")), &QAction::triggered, this, [this] {
        streamer_->abort();
        runAction_->setText(QStringLiteral("Run"));
    });
    connect(action(QStringLiteral("Dry run")), &QAction::triggered, simulation_.get(), &SimulationPlayer::start);
    auto* liveSync = action(QStringLiteral("Live sync"));
    liveSync->setCheckable(true);
    connect(liveSync, &QAction::toggled, this, [this](bool enabled) {
        simulation_->setMode(enabled ? SimulationPlayer::Mode::LiveSync : SimulationPlayer::Mode::DryRun);
    });
    connect(action(QStringLiteral("Calibrate camera")), &QAction::triggered,
            this, &MainWindow::startCameraCalibration);
    connect(action(QStringLiteral("Calibrate machine")), &QAction::triggered,
            this, &MainWindow::startMachineCalibration);

    canvas_ = new ToolpathCanvas(this);
    auto* canvasShadow = new QGraphicsDropShadowEffect(canvas_);
    canvasShadow->setBlurRadius(18);
    canvasShadow->setOffset(0, 3);
    canvasShadow->setColor(QColor(0, 0, 0, 90));
    canvas_->setGraphicsEffect(canvasShadow);
    setCentralWidget(canvas_);
    auto* cameraDock = new QDockWidget(QStringLiteral("Camera"), this);
    cameraPanel_ = new CameraPanel(cameraDock);
    auto* cameraShadow = new QGraphicsDropShadowEffect(cameraPanel_);
    cameraShadow->setBlurRadius(16);
    cameraShadow->setOffset(0, 2);
    cameraShadow->setColor(QColor(0, 0, 0, 75));
    cameraPanel_->setGraphicsEffect(cameraShadow);
    cameraDock->setWidget(cameraPanel_);
    addDockWidget(Qt::RightDockWidgetArea, cameraDock);
    auto* jogDock = new QDockWidget(QStringLiteral("Jog"), this);
    jogPanel_ = new JogPanel(jogDock);
    jogDock->setWidget(jogPanel_);
    addDockWidget(Qt::RightDockWidgetArea, jogDock);
    tabifyDockWidget(cameraDock, jogDock);
    cameraDock->raise();
    auto* consoleDock = new QDockWidget(QStringLiteral("Console"), this);
    consolePanel_ = new ConsolePanel(consoleDock);
    consoleDock->setWidget(consolePanel_);
    addDockWidget(Qt::BottomDockWidgetArea, consoleDock);
    status_ = new StatusBar(this);
    setStatusBar(status_);

    connect(camera_.get(), &CameraCapture::frameReady, this, [this](const QImage& frame) {
        latestFrame_ = frame;
        cameraPanel_->setFrame(frame);
    }, Qt::QueuedConnection);
    connect(camera_.get(), &CameraCapture::fiducialsReady,
            cameraPanel_, &CameraPanel::setFiducials, Qt::QueuedConnection);
    connect(camera_.get(), &CameraCapture::cameraError, consolePanel_,
            &ConsolePanel::appendLine, Qt::QueuedConnection);
    connect(cameraPanel_, &CameraPanel::imageClicked, this, &MainWindow::calibrationPointClicked);
    connect(jogPanel_, &JogPanel::commandRequested, connection_.get(), &GrblConnection::sendCommand);
    connect(consolePanel_, &ConsolePanel::commandEntered, connection_.get(), &GrblConnection::sendCommand);
    connect(connection_.get(), &GrblConnection::connectedChanged, status_, &StatusBar::setConnected);
    connect(connection_.get(), &GrblConnection::statusReceived, status_, &StatusBar::setStatus);
    connect(connection_.get(), &GrblConnection::responseReceived, consolePanel_, &ConsolePanel::appendLine);
    connect(connection_.get(), &GrblConnection::message, consolePanel_, &ConsolePanel::appendLine);
    connect(connection_.get(), &GrblConnection::connectionError, consolePanel_, &ConsolePanel::appendLine);
    connect(simulation_.get(), &SimulationPlayer::positionChanged, canvas_,
            [this](double x, double y, double) { canvas_->setLivePosition(x, y); });
    connect(streamer_.get(), &GcodeStreamer::lineSent, consolePanel_, [this](const QString& line) {
        consolePanel_->appendLine(QStringLiteral("> %1").arg(line));
    });
    connect(streamer_.get(), &GcodeStreamer::streamError, this, [this](const QString& error) {
        consolePanel_->appendLine(error);
        if (!streamer_->isRunning()) runAction_->setText(QStringLiteral("Run"));
    });
    connect(streamer_.get(), &GcodeStreamer::finished, this, [this] {
        runAction_->setText(QStringLiteral("Run"));
    });
    connect(streamer_.get(), &GcodeStreamer::progressChanged, this, [this](int sent, int total) {
        statusBar()->showMessage(QStringLiteral("Streaming %1 / %2 lines").arg(sent).arg(total));
    });
    connect(status_, &StatusBar::feedOverrideChanged, this, [this](int percent) {
        QByteArray bytes(1, char(-112));
        int delta = percent - 100;
        const char increaseTen = -111, decreaseTen = -110;
        const char increaseOne = -109, decreaseOne = -108;
        while (delta >= 10) { bytes.append(increaseTen); delta -= 10; }
        while (delta <= -10) { bytes.append(decreaseTen); delta += 10; }
        while (delta > 0) { bytes.append(increaseOne); --delta; }
        while (delta < 0) { bytes.append(decreaseOne); ++delta; }
        connection_->sendCommand(bytes);
    });
    connect(connection_.get(), &GrblConnection::statusReceived, this, [this](const GrblStatus& state) {
        if (state.state.compare(QStringLiteral("Alarm"), Qt::CaseInsensitive) == 0)
            consolePanel_->appendLine(QStringLiteral("Controller alarm: use Unlock to send $X"));
    });
    camera_->start();
    auto* poll = new QTimer(this);
    poll->setInterval(200);
    connect(poll, &QTimer::timeout, connection_.get(), &GrblConnection::requestStatus);
    poll->start();
}

MainWindow::~MainWindow() {
    if (camera_ && camera_->isRunning()) {
        camera_->requestInterruption();
        camera_->wait();
    }
}

void MainWindow::openGcode() {
    const QString fileName = QFileDialog::getOpenFileName(this, QStringLiteral("Open G-code"), {},
        QStringLiteral("G-code (*.gcode *.nc *.ngc *.tap);;All files (*)"));
    if (!fileName.isEmpty()) setGcode(fileName);
}

void MainWindow::setGcode(const QString& fileName) {
    QFile file(fileName);
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        QMessageBox::warning(this, QStringLiteral("Open G-code"), file.errorString());
        return;
    }
    moves_ = GcodeParser::parse(file.readAll().toStdString());
    streamer_->load(moves_);
    simulation_->setMoves(moves_);
    updateCorrectedPath();
    setWindowTitle(QStringLiteral("PCBVisionCNC — %1").arg(QFileInfo(fileName).fileName()));
    statusBar()->showMessage(QStringLiteral("Loaded %1 moves").arg(moves_.size()), 4000);
}

void MainWindow::updateCorrectedPath() {
    const auto transform = machineCalibrator_.solve();
    canvas_->setMoves(moves_, transform ? transform->apply(moves_) : std::vector<GcodeMove>{});
}

void MainWindow::toggleConnection() {
    if (connection_->isConnected()) {
        connection_->disconnectPort();
        return;
    }
    QString port = GrblConnection::detectedCh340Port();
    if (port.isEmpty()) {
        bool ok = false;
        const QStringList ports = GrblConnection::availablePortNames();
        if (ports.isEmpty()) {
            QMessageBox::warning(this, QStringLiteral("Connect"), QStringLiteral("No serial ports were found."));
            return;
        }
        port = QInputDialog::getItem(this, QStringLiteral("Connect to GRBL"), QStringLiteral("Serial port"),
                                     ports, 0, false, &ok);
        if (!ok) return;
    }
    connection_->connectPort(port);
}

void MainWindow::toggleRun() {
    if (moves_.empty()) {
        QMessageBox::information(this, QStringLiteral("Run"), QStringLiteral("Open a G-code file first."));
        return;
    }
    streamer_->start();
    if (streamer_->isRunning()) runAction_->setText(QStringLiteral("Streaming"));
}

void MainWindow::startMachineCalibration() {
    cameraCalibrationActive_ = false;
    machineCalibrator_.clear();
    pendingMachinePoint_.reset();
    QMessageBox::information(this, QStringLiteral("Machine calibration"),
        QStringLiteral("At each of at least three non-collinear fiducials, jog the camera to the mark. Enter the fiducial's expected design X/Y and the current work X/Y, then click the mark center in the camera."));
    addCalibrationPoint();
}

void MainWindow::startCameraCalibration() {
    pendingMachinePoint_.reset();
    bool ok = false;
    const int columns = QInputDialog::getInt(this, QStringLiteral("Camera calibration"),
        QStringLiteral("Checkerboard inner-corner columns"), 9, 2, 30, 1, &ok);
    if (!ok) return;
    const int rows = QInputDialog::getInt(this, QStringLiteral("Camera calibration"),
        QStringLiteral("Checkerboard inner-corner rows"), 6, 2, 30, 1, &ok);
    if (!ok) return;
    const double square = QInputDialog::getDouble(this, QStringLiteral("Camera calibration"),
        QStringLiteral("Square size (mm)"), 5.0, 0.1, 100.0, 2, &ok);
    if (!ok) return;
    checkerboardSize_ = cv::Size(columns, rows);
    checkerboardSquareMm_ = square;
    capturedCheckerboards_ = 0;
    cameraCalibrator_ = std::make_unique<CameraCalibrator>();
    cameraCalibrationActive_ = true;
    statusBar()->showMessage(QStringLiteral("Move the checkerboard to a new angle/position and click its image 12 times"));
}

void MainWindow::addCalibrationPoint() {
    bool okX = false, okY = false;
    const double designX = QInputDialog::getDouble(this, QStringLiteral("Fiducial position"),
        QStringLiteral("Expected design X (mm)"), 0.0, -300.0, 300.0, 3, &okX);
    if (!okX) return;
    const double designY = QInputDialog::getDouble(this, QStringLiteral("Fiducial position"),
        QStringLiteral("Expected design Y (mm)"), 0.0, -180.0, 180.0, 3, &okY);
    if (!okY) return;
    const double machineX = QInputDialog::getDouble(this, QStringLiteral("Fiducial position"),
        QStringLiteral("Current work X (mm)"), 0.0, -300.0, 300.0, 3, &okX);
    if (!okX) return;
    const double machineY = QInputDialog::getDouble(this, QStringLiteral("Fiducial position"),
        QStringLiteral("Current work Y (mm)"), 0.0, -180.0, 180.0, 3, &okY);
    if (!okY) return;
    pendingMachinePoint_ = std::make_pair(cv::Point2d(designX, designY),
                                          cv::Point2d(machineX, machineY));
    statusBar()->showMessage(QStringLiteral("Click the fiducial center in the Camera panel"));
}

void MainWindow::calibrationPointClicked(const QPointF& pixel) {
    if (cameraCalibrationActive_) {
        if (latestFrame_.isNull()) return;
        cv::Mat rgb(latestFrame_.height(), latestFrame_.width(), CV_8UC3,
                    const_cast<uchar*>(latestFrame_.constBits()), latestFrame_.bytesPerLine());
        cv::Mat bgr;
        cv::cvtColor(rgb, bgr, cv::COLOR_RGB2BGR);
        if (!cameraCalibrator_->addCheckerboardFrame(bgr, checkerboardSize_)) {
            statusBar()->showMessage(QStringLiteral("Checkerboard not found; reposition and click again"), 2500);
            return;
        }
        ++capturedCheckerboards_;
        if (capturedCheckerboards_ < 12) {
            statusBar()->showMessage(QStringLiteral("Captured checkerboard view %1 of 12").arg(capturedCheckerboards_));
            return;
        }
        cameraCalibrationActive_ = false;
        if (!cameraCalibrator_->calibrate(bgr.size(), checkerboardSize_, checkerboardSquareMm_)) {
            QMessageBox::warning(this, QStringLiteral("Camera calibration"), QStringLiteral("Calibration failed; capture more varied views and try again."));
            return;
        }
        const QString path = QFileDialog::getSaveFileName(this, QStringLiteral("Save camera calibration"),
            QStringLiteral("camera-calibration.yml"), QStringLiteral("OpenCV YAML (*.yml *.yaml)"));
        if (!path.isEmpty() && !cameraCalibrator_->save(path.toStdString()))
            QMessageBox::warning(this, QStringLiteral("Camera calibration"), QStringLiteral("Could not save calibration."));
        else if (!path.isEmpty())
            statusBar()->showMessage(QStringLiteral("Camera calibration saved (RMS %1 px)").arg(cameraCalibrator_->rms(), 0, 'f', 3));
        return;
    }
    if (!pendingMachinePoint_) return;
    machineCalibrator_.addPair(cv::Point2f(static_cast<float>(pixel.x()), static_cast<float>(pixel.y())),
                               pendingMachinePoint_->first, pendingMachinePoint_->second);
    pendingMachinePoint_.reset();
    if (machineCalibrator_.pairCount() < 3) {
        addCalibrationPoint();
        return;
    }
    const auto path = QFileDialog::getSaveFileName(this, QStringLiteral("Save machine calibration"),
        QStringLiteral("machine-calibration.yml"), QStringLiteral("OpenCV YAML (*.yml *.yaml)"));
    if (!path.isEmpty() && machineCalibrator_.save(path.toStdString())) {
        updateCorrectedPath();
        statusBar()->showMessage(QStringLiteral("Machine calibration saved"), 5000);
    } else if (!path.isEmpty()) {
        QMessageBox::warning(this, QStringLiteral("Calibration"), QStringLiteral("Could not solve or save calibration."));
    }
}
