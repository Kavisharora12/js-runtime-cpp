@echo off
setlocal
cd /d "%~dp0"
if not exist build\jsruntime.exe (
  call build.bat
  if errorlevel 1 exit /b 1
)

set EXE=build\jsruntime.exe

echo.
echo ========================================
echo   jsruntime demo: if / else
echo   Command: jsruntime demos\demo_if_else.js
echo ========================================
%EXE% demos\demo_if_else.js

echo.
echo ========================================
echo   jsruntime demo: for loops
echo   Command: jsruntime demos\demo_for_loops.js
echo ========================================
%EXE% demos\demo_for_loops.js

echo.
echo ========================================
echo   jsruntime demo: functions
echo   Command: jsruntime demos\demo_functions.js
echo ========================================
%EXE% demos\demo_functions.js

echo.
echo ========================================
echo   jsruntime demo: arrays
echo   Command: jsruntime demos\demo_arrays.js
echo ========================================
%EXE% demos\demo_arrays.js

echo.
echo ========================================
echo   jsruntime demo: map / filter / reduce
echo   Command: jsruntime demos\demo_map_filter_reduce.js
echo ========================================
%EXE% demos\demo_map_filter_reduce.js

echo.
echo All demos finished.
