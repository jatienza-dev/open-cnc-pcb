# PCBVisionCNC

PCBVisionCNC is a native C++17 desktop control application for the Lunyee 3018 Pro Ultra (300 x 180 x 45 mm) with a GRBL 1.1 controller. It provides G-code preview and affine board registration using camera fiducials, plus asynchronous serial streaming, camera display, jogging, and a dry-run path player.

## Requirements

- CMake 3.21 or newer
- Visual Studio 2022 C++ tools (MSVC) on Windows
- Qt 6.2+ modules: Core, Widgets, SerialPort, and Test for tests
- OpenCV 4.7+ with `core`, `imgproc`, `videoio`, `calib3d`, and `objdetect` (ArUco is in `objdetect`)
- vcpkg (recommended) or compatible Qt/OpenCV packages discoverable by CMake

## Configure and build (Windows, vcpkg)

From a Visual Studio Developer PowerShell in the project directory (assuming vcpkg is checked out at `C:\dev\vcpkg`):

```powershell
cmake -S . -B build -G "Visual Studio 17 2022" -A x64 `
  -DCMAKE_TOOLCHAIN_FILE=C:/dev/vcpkg/scripts/buildsystems/vcpkg.cmake
cmake --build build --config Release
ctest --test-dir build -C Release --output-on-failure
```

The executable is `build\Release\PCBVisionCNC.exe`. The manifest installs the declared dependencies automatically during configure. To install them separately:

```powershell
C:\dev\vcpkg\vcpkg.exe install --triplet x64-windows
```

For an existing Qt/OpenCV installation, configure with its package prefixes instead:

```powershell
cmake -S . -B build -DCMAKE_PREFIX_PATH="C:/Qt/6.7.3/msvc2022_64;C:/opencv"
cmake --build build --config Release
```

## Deployment

The default vcpkg triplet builds a native executable but dynamically links Qt/OpenCV. It starts as a normal native process—there is no interpreter unpacking step as with a PyInstaller/Python build. For a machine without Qt/OpenCV installed, deploy all non-system runtime DLLs alongside the executable:

```powershell
& "C:\Qt\6.7.3\msvc2022_64\bin\windeployqt.exe" `
  --release --compiler-runtime --dir "package" "build\Release\PCBVisionCNC.exe"
Copy-Item "build\Release\PCBVisionCNC.exe" "package\"
Copy-Item "C:\dev\vcpkg\installed\x64-windows\bin\*.dll" "package\"
```

Add the OpenCV and vcpkg runtime DLLs from the matching `x64-windows\bin` directory to `package` as well. If a static Qt build is available, configure against it; OpenCV and the MSVC runtime may still require redistributable DLLs. Verify deployment on a clean Windows machine.

## Machine and vision workflow

1. Connect the CH340 USB cable and power the CNC. The Connect button detects VID `0x1A86`, PID `0x7523`; if it cannot identify that adapter, select a listed serial port.
2. Load a `.gcode`, `.nc`, `.ngc`, or `.tap` file. The canvas shows the source path and any saved/solved corrected overlay.
3. Use the Jog dock to move in 0.1–10 mm steps. Home requires GRBL homing switches/configuration; Zero XY/Z writes the current work coordinate to zero.
4. For machine registration, choose **Calibrate machine**. At each of at least three non-collinear fiducials, enter the expected design X/Y and current work X/Y, then click the mark center in the camera panel. The saved YAML includes design-to-machine correction and pixel-to-machine calibration maps.
5. Connect before Run. Streaming uses the GRBL 127-byte receive-buffer character-count protocol and processes `ok`/`error` acknowledgments asynchronously. Alarm states are shown in the status bar; send `$X` from the console to unlock after resolving the cause.

Use **Calibrate camera** to capture 12 checkerboard views by repositioning the board and clicking each visible checkerboard in the camera dock. Machine registration uses clicked image fiducials; ensure the camera and board remain fixed after calibration. Validate work coordinates and safe Z clearance before milling. The preview is not a substitute for a physical dry run.

## Implemented behavior and limits

- GRBL status parsing includes `MPos`, `WPos`, `Bf`, and `FS`; serial input/output runs on a worker thread.
- OpenCV capture runs off the GUI thread; QImages are copied before queued delivery.
- G-code motion records preserve comments, unknown-only lines, and unrecognized words; affine correction leaves Z/feed unchanged and rotates/scales I/J without applying translation.
- The stock heightmap and swept-tool removal routines are available to simulation clients; the current UI displays path/live position rather than a shaded stock renderer.
- GRBL streaming assumes the 127-byte RX capacity and acknowledgment order. It sends realtime status requests separately from buffered G-code.
