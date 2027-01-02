@echo off
cd /d "%~dp0"
if not exist logs mkdir logs
if not exist build mkdir build
setlocal
set "verify=powershell -NoProfile -ExecutionPolicy Bypass -File licenses\portable.ps1"
%verify% || exit /b 1
windres licenses/notices.rc -o build/notices.o || exit /b 1
g++ AutoLog.cpp build/notices.o -O2 -Wall -Wextra -municode -mwindows -static -s -o AutoLog.exe
if errorlevel 1 exit /b 1
g++ main.cpp build/notices.o -std=c++17 -O2 -Wall -Wextra -municode -mwindows -static -s -lgdi32 -lcomdlg32 -o HwInfoGraph.exe
if errorlevel 1 exit /b 1
%verify% AutoLog.exe || exit /b 1
%verify% HwInfoGraph.exe || exit /b 1
