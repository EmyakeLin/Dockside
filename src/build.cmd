@echo off
setlocal
cd /d "%~dp0.."
call "C:\Program Files\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvars64.bat" >nul
if not exist build mkdir build
if not defined QTDIR set "QTDIR=%CD%\tools\Qt\6.8.3\msvc2022_64"
set "PATH=%QTDIR%\bin;%PATH%"
set "TMP=%CD%\build"
set "TEMP=%TMP%"
if not defined BOZHOU_CHECKS set "BOZHOU_CHECKS=OFF"
cmake -S src -B build -G Ninja -DCMAKE_BUILD_TYPE=Release -DBOZHOU_CHECKS=%BOZHOU_CHECKS% "-DCMAKE_PREFIX_PATH=%QTDIR%" || exit /b 1
cmake --build build --parallel 8 || exit /b 1
if not exist app\Qt6Svg.dll (
 windeployqt --release --no-translations --no-compiler-runtime --no-opengl-sw --no-system-d3d-compiler --no-system-dxc-compiler --skip-plugin-types networkinformation,tls,sqldrivers,styles,imageformats,iconengines,platforminputcontexts,generic app\Bozhou.exe
)
exit /b %errorlevel%
