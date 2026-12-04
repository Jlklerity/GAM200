@echo off
setlocal
cd /d "%~dp0"

echo [1/3] Configuring...
cmake -B build-win -S . -DCMAKE_BUILD_TYPE=Debug -DENABLE_ASAN=OFF
if errorlevel 1 goto :fail

echo.
echo [2/3] Building UnitTests...
cmake --build build-win --config Debug --target UnitTests
if errorlevel 1 goto :fail

echo.
echo [3/3] Running tests...
ctest --test-dir build-win -C Debug --output-on-failure -V
if errorlevel 1 goto :fail

echo.
echo ===== All tests passed =====
pause
endlocal
exit /b 0

:fail
echo.
echo ===== FAILED: see output above =====
pause
endlocal
exit /b 1