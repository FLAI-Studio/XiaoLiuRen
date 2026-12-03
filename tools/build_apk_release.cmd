@echo off
rem Build a signed release APK (arm64-v8a).
rem
rem Run tools\build_android.cmd first to create build_android\ and the
rem android-XiaoLiuRen-deployment-settings.json file.
rem
rem Required environment variables:
rem   KS     path to the signing keystore (.jks / .keystore)
rem   PASS   keystore and key password
rem   ALIAS  key alias
rem Optional:
rem   OUT            output APK path (default ..\dist\XiaoLiuRen-arm64-v8a.apk)
rem   QT_ANDROID, ANDROID_SDK_ROOT, JAVA_HOME
setlocal

if not defined QT_ANDROID set "QT_ANDROID=C:\Qt\6.11.2\android_arm64_v8a"
if not defined ANDROID_SDK_ROOT set "ANDROID_SDK_ROOT=%LOCALAPPDATA%\Android\Sdk"
if not defined JAVA_HOME goto :no_java
if not defined KS goto :no_ks
if not defined PASS goto :no_pass
if not defined ALIAS goto :no_alias
if not defined OUT set "OUT=%~dp0..\..\dist\XiaoLiuRen-arm64-v8a.apk"

set "ANDROID_HOME=%ANDROID_SDK_ROOT%"
set "PATH=%QT_ANDROID%\bin;%JAVA_HOME%\bin;%PATH%"
set "BUILD=%~dp0..\build_android"

if not exist "%BUILD%\android-XiaoLiuRen-deployment-settings.json" goto :no_build
if not exist "%~dp0..\..\dist" mkdir "%~dp0..\..\dist"
if exist "%OUT%" del /q "%OUT%"

echo === androiddeployqt (release, signed) ===
"%QT_ANDROID%\..\mingw_64\bin\androiddeployqt.exe" --input "%BUILD%\android-XiaoLiuRen-deployment-settings.json" --output "%BUILD%\android-build" --release --sign "%KS%" %ALIAS% --storepass %PASS% --keypass %PASS% --apk "%OUT%"
if errorlevel 1 exit /b 1

echo === done ===
echo APK: %OUT%
exit /b 0

:no_java
echo [ERROR] JAVA_HOME is not set (JDK 17+ required)
exit /b 1
:no_ks
echo [ERROR] KS is not set
exit /b 1
:no_pass
echo [ERROR] PASS is not set
exit /b 1
:no_alias
echo [ERROR] ALIAS is not set
exit /b 1
:no_build
echo [ERROR] build_android\android-XiaoLiuRen-deployment-settings.json not found
echo         Run tools\build_android.cmd first
exit /b 1