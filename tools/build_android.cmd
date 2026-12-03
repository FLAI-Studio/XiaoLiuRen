@echo off
rem Build XiaoLiuRen APK (arm64-v8a, debug-signed).
rem
rem Environment variables (defaults shown):
rem   QT_ANDROID        C:\Qt\6.11.2\android_arm64_v8a
rem   ANDROID_SDK_ROOT  %LOCALAPPDATA%\Android\Sdk
rem   ANDROID_NDK_ROOT  %ANDROID_SDK_ROOT%\ndk\27.2.12479018
rem   JAVA_HOME         JDK 17+
setlocal

if not defined QT_ANDROID set "QT_ANDROID=C:\Qt\6.11.2\android_arm64_v8a"
if not defined ANDROID_SDK_ROOT set "ANDROID_SDK_ROOT=%LOCALAPPDATA%\Android\Sdk"
if not defined ANDROID_NDK_ROOT set "ANDROID_NDK_ROOT=%ANDROID_SDK_ROOT%\ndk\27.2.12479018"
if not defined JAVA_HOME goto :no_java

set "ANDROID_HOME=%ANDROID_SDK_ROOT%"
set "PATH=%QT_ANDROID%\bin;%JAVA_HOME%\bin;%PATH%"
where mingw32-make >nul 2>nul || set "PATH=C:\Qt\Tools\mingw1310_64\bin;%PATH%"
where mingw32-make >nul 2>nul || goto :no_make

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

:no_java
echo [ERROR] JAVA_HOME is not set (JDK 17+ required)
exit /b 1

:no_make
echo [ERROR] mingw32-make not found, add Qt Tools to PATH
exit /b 1