@echo off
cd /d "%~dp0"
if not exist logs mkdir logs
g++ AutoLog.cpp -O2 -Wall -Wextra -municode -mwindows -static -s -o AutoLog.exe
if errorlevel 1 exit /b 1
g++ main.cpp -std=c++17 -O2 -Wall -Wextra -municode -mwindows -static -s -lgdi32 -lcomdlg32 -o HwInfoGraph.exe
