@echo off
rem 构建 XiaoLiuRen Android APK（arm64-v8a，debug 签名）
rem
rem 使用前设置以下环境变量（或在下面改默认值）：
rem   QT_ANDROID        Qt for Android 目录，例如 C:\Qt\6.11.2\android_arm64_v8a
rem   ANDROID_SDK_ROOT  Android SDK，例如 %LOCALAPPDATA%\Android\Sdk
rem   ANDROID_NDK_ROOT  可选，默认 %ANDROID_SDK_ROOT%\ndk\27.2.12479018
rem   JAVA_HOME         JDK 17+
setlocal

if not defined QT_ANDROID set "QT_ANDROID=C:\Qt\6.11.2\android_arm64_v8a"
if not defined ANDROID_SDK_ROOT set "ANDROID_SDK_ROOT=%LOCALAPPDATA%\Android\Sdk"
if not defined ANDROID_NDK_ROOT set "ANDROID_NDK_ROOT=%ANDROID_SDK_ROOT%\ndk\27.2.12479018"
if not defined JAVA_HOME (
    echo [ERROR] 请先设置 JAVA_HOME 指向 JDK 17+
    exit /b 1
)

set "ANDROID_HOME=%ANDROID_SDK_ROOT%"
set "PATH=%QT_ANDROID%\bin;%JAVA_HOME%\bin;%PATH%"
where mingw32-make >nul 2>nul || set "PATH=C:\Qt\Tools\mingw1310_64\bin;%PATH%"

set "PRO=%~dp0..\XiaoLiuRen.pro"
set "BUILD=%~dp0..\build_android"

if exist "%BUILD%" rmdir /s /q "%BUILD%"
mkdir "%BUILD%"
cd /d "%BUILD%"

echo === qmake ===
call "%QT_ANDROID%\bin\qmake.bat" "%PRO%" -spec android-clang CONFIG+=release ANDROID_ABIS=arm64-v8a
if errorlevel 1 exit /b 1

echo === make ===
mingw32-make -j8
if errorlevel 1 exit /b 1

echo === apk ===
mingw32-make apk
if errorlevel 1 exit /b 1

echo === done ===
echo APK: %BUILD%\android-build\build\outputs\apk\debug\android-build-debug.apk
exit /b 0
