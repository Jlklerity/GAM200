@echo off
REM =============================================================================
REM generate_VSsolution.bat - Generate build_desktop\GAM200.sln and open it.
REM
REM Configure only: nothing in Engine or Game is compiled, so this works even
REM while the sources do not build. Use it to get a solution to edit in.
REM
REM Usage:
REM   generate_VSsolution.bat           configure + open the solution
REM   generate_VSsolution.bat CLEAN     wipe build_desktop first
REM
REM glad's generator needs Python 3.11+ with jinja2. This script finds a
REM compatible Python, installs jinja2 with pip if missing, and passes that
REM same Python to CMake so glad uses the interpreter that has jinja2.
REM
REM Optional: pin the Python that glad's generator runs under.
REM   set GAM200_PYTHON=C:\Path\To\python.exe
REM   Python versions below 3.11 are skipped.
REM =============================================================================

SETLOCAL

SET "BUILD_DIR=build_desktop"
SET "DO_CLEAN="

:parse
IF "%~1"=="" GOTO parsed
IF /I "%~1"=="CLEAN" SET "DO_CLEAN=1"
SHIFT
GOTO parse
:parsed

cmake --version >nul 2>&1
IF %ERRORLEVEL% NEQ 0 (
    echo ERROR: CMake not found in PATH.
    pause
    exit /b 1
)

REM --- Find a Python version 3.11 or newer -----------------------------------
echo [1/4] Checking Python 3.11+ and jinja2 ...
SET "PY_EXE="

REM Try the explicitly configured interpreter first, but only if it is >= 3.11.
IF DEFINED GAM200_PYTHON (
    FOR /F "delims=" %%P IN ('"%GAM200_PYTHON%" -c "import sys; print(sys.executable) if sys.version_info >= (3,11) else sys.exit(1)" 2^>nul') DO SET "PY_EXE=%%P"
)
IF DEFINED PY_EXE GOTO python_found

REM Prefer Python 3.12, then try other common supported versions.
FOR /F "delims=" %%P IN ('py -3.12 -c "import sys; print(sys.executable) if sys.version_info >= (3,11) else sys.exit(1)" 2^>nul') DO SET "PY_EXE=%%P"
IF DEFINED PY_EXE GOTO python_found

FOR /F "delims=" %%P IN ('py -3.14 -c "import sys; print(sys.executable) if sys.version_info >= (3,11) else sys.exit(1)" 2^>nul') DO SET "PY_EXE=%%P"
IF DEFINED PY_EXE GOTO python_found

FOR /F "delims=" %%P IN ('py -3.13 -c "import sys; print(sys.executable) if sys.version_info >= (3,11) else sys.exit(1)" 2^>nul') DO SET "PY_EXE=%%P"
IF DEFINED PY_EXE GOTO python_found

FOR /F "delims=" %%P IN ('py -3.11 -c "import sys; print(sys.executable) if sys.version_info >= (3,11) else sys.exit(1)" 2^>nul') DO SET "PY_EXE=%%P"
IF DEFINED PY_EXE GOTO python_found

REM Last resort: check the Python found on PATH, rejecting versions below 3.11.
FOR /F "delims=" %%P IN ('python -c "import sys; print(sys.executable) if sys.version_info >= (3,11) else sys.exit(1)" 2^>nul') DO SET "PY_EXE=%%P"
IF DEFINED PY_EXE GOTO python_found

echo ERROR: Could not find a working Python 3.11 or newer.
echo        Checked GAM200_PYTHON, Python 3.12, 3.14, 3.13, 3.11, and PATH.
echo        Install Python 3.11 or newer, then run this script again.
echo        https://www.python.org/downloads/
pause
exit /b 1

:python_found
echo       Using Python: %PY_EXE%

REM --- Install jinja2 if missing ----------------------------------------------
"%PY_EXE%" -c "import jinja2" >nul 2>&1
IF %ERRORLEVEL% EQU 0 GOTO jinja2_ok

echo       jinja2 not found - installing with pip ...
"%PY_EXE%" -m pip install jinja2
"%PY_EXE%" -c "import jinja2" >nul 2>&1
IF %ERRORLEVEL% EQU 0 GOTO jinja2_ok

REM A system-wide Python may need a per-user install without admin rights.
echo       Retrying as a per-user install ...
"%PY_EXE%" -m pip install --user jinja2
"%PY_EXE%" -c "import jinja2" >nul 2>&1
IF %ERRORLEVEL% EQU 0 GOTO jinja2_ok

echo ERROR: Could not install jinja2. Install it manually with:
echo        "%PY_EXE%" -m pip install jinja2
pause
exit /b 1

:jinja2_ok
echo       jinja2 OK.

IF DEFINED DO_CLEAN (
    echo CLEAN requested - removing %BUILD_DIR% ...
    IF EXIST %BUILD_DIR% RMDIR /S /Q %BUILD_DIR%
)
IF NOT EXIST %BUILD_DIR% MKDIR %BUILD_DIR%

REM Hand CMake the same Python we just checked, so glad does not pick another.
SET PY_FLAG=-DPython_EXECUTABLE="%PY_EXE:\=/%"

echo [2/4] Configuring ...
cmake -S . -B %BUILD_DIR% -G "Visual Studio 17 2022" -A x64 %PY_FLAG%
IF %ERRORLEVEL% NEQ 0 ( echo Configuration failed. & pause & exit /b 1 )

REM glad's header (glad/gles2.h) is generated at build time, not configure time.
REM Building only that target makes IntelliSense resolve it, and does not touch
REM Engine or Game.
echo [3/4] Generating glad loader for IntelliSense ...
cmake --build %BUILD_DIR% --config Debug --target glad_gles2
IF %ERRORLEVEL% NEQ 0 (
    echo WARNING: glad generation failed. The solution will still open, but
    echo          glad/gles2.h may show as missing until glad builds.
)

echo [4/4] Configuration completed.
echo.
echo Press any key to open Visual Studio...
pause >nul

start "" "%BUILD_DIR%\GAM200.sln"

ENDLOCAL