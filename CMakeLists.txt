cmake_minimum_required(VERSION 3.21)
project(PCBVisionCNC VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTOUIC ON)
set(CMAKE_AUTORCC ON)

find_package(Qt6 6.2 REQUIRED COMPONENTS Core Widgets SerialPort)
find_package(OpenCV REQUIRED COMPONENTS core imgproc videoio calib3d objdetect)

set(APP_SOURCES
    src/main.cpp
    src/core/GcodeMove.cpp
    src/core/GcodeParser.cpp
    src/core/GcodeTransform.cpp
    src/core/GcodeWriter.cpp
    src/machine/GrblConnection.cpp
    src/machine/GcodeStreamer.cpp
    src/vision/ArucoDetector.cpp
    src/vision/HoleDetector.cpp
    src/vision/BoardRegistration.cpp
    src/camera/CameraCapture.cpp
    src/camera/CameraCalibrator.cpp
    src/camera/CameraMachineCalibrator.cpp
    src/simulation/StockModel.cpp
    src/simulation/MaterialRemoval.cpp
    src/simulation/SimulationPlayer.cpp
    src/ui/MainWindow.cpp
    src/ui/ToolpathCanvas.cpp
    src/ui/CameraPanel.cpp
    src/ui/JogPanel.cpp
    src/ui/ConsolePanel.cpp
    src/ui/StatusBar.cpp
    src/ui/MainWindow.ui
    src/ui/JogPanel.ui
    resources/resources.qrc
)

if(WIN32)
    add_executable(PCBVisionCNC WIN32 ${APP_SOURCES})
else()
    add_executable(PCBVisionCNC ${APP_SOURCES})
endif()

target_include_directories(PCBVisionCNC PRIVATE src ${OpenCV_INCLUDE_DIRS})
target_link_libraries(PCBVisionCNC PRIVATE
    Qt6::Core Qt6::Widgets Qt6::SerialPort ${OpenCV_LIBS}
)
if(MSVC)
    target_compile_options(PCBVisionCNC PRIVATE /W4 /permissive-)
else()
    target_compile_options(PCBVisionCNC PRIVATE -Wall -Wextra -Wpedantic)
endif()

include(CTest)
if(BUILD_TESTING)
    find_package(Qt6 6.2 REQUIRED COMPONENTS Test)
    function(add_pcbvision_test target test_source)
        add_executable(${target} ${test_source} ${ARGN})
        target_include_directories(${target} PRIVATE src ${OpenCV_INCLUDE_DIRS})
        target_link_libraries(${target} PRIVATE Qt6::Core Qt6::Test ${OpenCV_LIBS})
        add_test(NAME ${target} COMMAND ${target})
    endfunction()
    add_pcbvision_test(test_gcode_parser tests/test_gcode_parser.cpp
        src/core/GcodeMove.cpp src/core/GcodeParser.cpp src/core/GcodeWriter.cpp)
    add_pcbvision_test(test_transform tests/test_transform.cpp
        src/core/GcodeMove.cpp src/core/GcodeTransform.cpp)
    add_pcbvision_test(test_fiducial_detect tests/test_fiducial_detect.cpp
        src/vision/ArucoDetector.cpp src/vision/HoleDetector.cpp)
endif()
