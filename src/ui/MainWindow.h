#pragma once

#include "../camera/CameraCapture.h"
#include "../camera/CameraCalibrator.h"
#include "../camera/CameraMachineCalibrator.h"
#include "../machine/GcodeStreamer.h"
#include "../simulation/SimulationPlayer.h"
#include <QMainWindow>
#include <QAction>
#include <QPointF>
#include <memory>
#include <optional>
#include <utility>

class ToolpathCanvas;
class CameraPanel;
class JogPanel;
class ConsolePanel;
class StatusBar;
class MainWindow final : public QMainWindow {
    Q_OBJECT
public:
    explicit MainWindow(QWidget* parent = nullptr);
    ~MainWindow() override;
private slots:
    void openGcode();
    void toggleConnection();
    void toggleRun();
    void startCameraCalibration();
    void startMachineCalibration();
    void calibrationPointClicked(const QPointF& pixel);
private:
    void setGcode(const QString& fileName);
    void updateCorrectedPath();
    void addCalibrationPoint();
    std::unique_ptr<GrblConnection> connection_;
    std::unique_ptr<GcodeStreamer> streamer_;
    std::unique_ptr<SimulationPlayer> simulation_;
    std::unique_ptr<CameraCapture> camera_;
    std::unique_ptr<CameraCalibrator> cameraCalibrator_;
    CameraMachineCalibrator machineCalibrator_;
    std::vector<GcodeMove> moves_;
    std::optional<std::pair<cv::Point2d, cv::Point2d>> pendingMachinePoint_;
    QImage latestFrame_;
    cv::Size checkerboardSize_;
    double checkerboardSquareMm_ = 0.0;
    int capturedCheckerboards_ = 0;
    bool cameraCalibrationActive_ = false;
    ToolpathCanvas* canvas_ = nullptr;
    CameraPanel* cameraPanel_ = nullptr;
    JogPanel* jogPanel_ = nullptr;
    ConsolePanel* consolePanel_ = nullptr;
    StatusBar* status_ = nullptr;
    QAction* runAction_ = nullptr;
};
