@echo off
echo ============================================
echo   Knowledge Base - Build and Deploy
echo ============================================
echo.

call "C:\Program Files\Microsoft Visual Studio\2022\Professional\VC\Auxiliary\Build\vcvarsall.bat" x64

set CMAKE="C:\Program Files\Microsoft Visual Studio\2022\Professional\Common7\IDE\CommonExtensions\Microsoft\CMake\CMake\bin\cmake.exe"
set NINJA="C:\Program Files\Microsoft Visual Studio\2022\Professional\Common7\IDE\CommonExtensions\Microsoft\CMake\Ninja\ninja.exe"
set QTDIR=D:\Qt6\6.5.3\msvc2019_64

cd /d D:\VibeCoding\colinvbc\knowledge-base\build

echo [1/3] Running CMake configure...
%CMAKE% -G Ninja -DCMAKE_MAKE_PROGRAM=%NINJA% -DCMAKE_PREFIX_PATH=%QTDIR% -DCMAKE_BUILD_TYPE=Release ..

if %ERRORLEVEL% NEQ 0 (
    echo CMake configure FAILED!
    pause
    exit /b 1
)

echo.
echo [2/3] Building project...
%NINJA% -j4

if %ERRORLEVEL% NEQ 0 (
    echo Build FAILED!
    pause
    exit /b 1
)

echo.
echo [3/3] Deploying Qt DLLs...
cd bin
%QTDIR%\bin\windeployqt.exe KnowledgeBase.exe --release --no-translations --no-opengl-sw

echo.
echo ============================================
echo   Build and Deploy succeeded!
echo   Run: D:\VibeCoding\colinvbc\knowledge-base\build\bin\KnowledgeBase.exe
echo ============================================
pause
