@echo off
setlocal
cd /d "%~dp0"
if not exist build mkdir build
g++ -std=c++14 -I include src\main.cpp src\value.cpp src\lexer.cpp src\parser.cpp src\interpreter.cpp -O3 -o build\jsruntime.exe
if errorlevel 1 exit /b 1
echo Build successful: build\jsruntime.exe
echo Usage: jsruntime test.js
