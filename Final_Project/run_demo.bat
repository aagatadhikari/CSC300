@echo off
rem Opens Maze Runner in its own maximized PowerShell window (used by the presentation's demo button).
cd /d "%~dp0"
if not exist maze_runner.exe g++ -std=c++17 -O2 -Isrc src/main.cpp src/ds/*.cpp src/core/*.cpp src/game/*.cpp src/ui/*.cpp src/bench/*.cpp -o maze_runner.exe
start "Maze Runner" /max powershell -NoExit -Command ".\maze_runner.exe"
