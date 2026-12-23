@echo off
setlocal
where cmake >nul 2>nul
if errorlevel 1 (
  echo CMake was not found. Install CMake 3.20+ and Visual Studio 2022 C++ Build Tools.
  pause
  exit /b 1
)
cmake -S . -B build -A x64 -DCMAKE_BUILD_TYPE=Release
if errorlevel 1 goto failed
cmake --build build --config Release --parallel
if errorlevel 1 goto failed
echo.
echo Build complete: build\Release\PROJECT_MAX.exe
pause
exit /b 0
:failed
echo.
echo Build failed. Check the error messages above.
pause
exit /b 1
