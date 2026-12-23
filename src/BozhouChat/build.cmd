@echo off
setlocal
cd /d "%~dp0"
if not defined QTDIR set "QTDIR=%~dp0..\..\tools\Qt\6.8.3\msvc2022_64"
if not exist "%QTDIR%\bin\windeployqt.exe" (
    echo Set QTDIR to your Qt 6.8 MSVC x64 installation.
    exit /b 1
)
if not defined VSINSTALLDIR call "C:\Program Files\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvars64.bat" >nul
set "PATH=%QTDIR%\bin;%PATH%"
if not exist out mkdir out
set "TMP=%CD%\out"
set "TEMP=%TMP%"
if not defined BOZHOU_CHECKS set BOZHOU_CHECKS=OFF
cmake -S . -B out -G Ninja -DCMAKE_BUILD_TYPE=Release "-DCMAKE_PREFIX_PATH=%QTDIR%" -DBOZHOU_CHECKS=%BOZHOU_CHECKS%
if errorlevel 1 exit /b 1
cmake --build out -j 5
if errorlevel 1 exit /b 1
if not exist out\app\Qt6Core.dll "%QTDIR%\bin\windeployqt.exe" --release --no-translations --no-opengl-sw --no-system-d3d-compiler --no-compiler-runtime out\app\BozhouChat.exe
if not exist out\app\Qt6Core.dll exit /b 1
exit /b 0
