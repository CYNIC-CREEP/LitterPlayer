@echo off
setlocal
cd /d "%~dp0\.."
if not defined QT_ROOT set "QT_ROOT=%CD%\.tools"
if not defined MPV_DIR set "MPV_DIR=%CD%\.tools\mpv"
if not defined VSCMD_VER (
    if not defined VC_SETUP set "VC_SETUP=%ProgramFiles(x86)%\Microsoft Visual Studio\18\BuildTools\Common7\Tools\VsDevCmd.bat"
)
if not defined VSCMD_VER call "%VC_SETUP%" -arch=x64 -host_arch=x64
if errorlevel 1 exit /b 1
set "PATH=%QT_ROOT%\bin;%PATH%;%LOCALAPPDATA%\Android\Sdk\cmake\4.1.2\bin"
set "QA=OFF"
set "OUT=build"
if "%1"=="qa" (
    set "QA=ON"
    set "OUT=build-qa"
)
cmake -S . -B "%OUT%" -G Ninja -DCMAKE_BUILD_TYPE=Release "-DCMAKE_PREFIX_PATH=%QT_ROOT%" "-DMPV_DIR=%MPV_DIR%" -DPLAYER_QA=%QA%
if errorlevel 1 exit /b 1
cmake --build "%OUT%" --parallel 5
exit /b %ERRORLEVEL%
