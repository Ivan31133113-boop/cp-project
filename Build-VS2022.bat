@echo off
cd /d "%~dp0"
cmake -S . -B build -G "Visual Studio 17 2022" -A x64 || goto :failed
cmake --build build --config Release || goto :failed
start "" "build\Release\FrontWheel.exe"
exit /b 0
:failed
pause
exit /b 1
