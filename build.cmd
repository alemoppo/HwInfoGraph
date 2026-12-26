@echo off
cd /d "%~dp0"
if not exist logs mkdir logs
g++ main.cpp -std=c++17 -O2 -Wall -Wextra -municode -mwindows -static -s -lgdi32 -lcomdlg32 -o HwInfoGraph.exe
