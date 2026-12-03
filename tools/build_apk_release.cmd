@echo off
rem 生成已签名的 release APK（arm64-v8a）
rem
rem 前置：先运行 tools\build_android.cmd，生成 build_android\ 与 deployment settings。
rem 必填环境变量：
rem   KS    签名 keystore 路径（.jks / .keystore）
rem   PASS  keystore 与 key 密码
rem   ALIAS key 别名
rem 可选环境变量：
rem   OUT           输出 APK 路径，默认 ..\dist\XiaoLiuRen-arm64-v8a.apk
rem   QT_ANDROID    Qt for Android 目录
rem   ANDROID_SDK_ROOT / JAVA_HOME
setlocal

if not defined QT_ANDROID set "QT_ANDROID=C:\Qt\6.11.2\android_arm64_v8a"
if not defined ANDROID_SDK_ROOT set "ANDROID_SDK_ROOT=%LOCALAPPDATA%\Android\Sdk"
if not defined JAVA_HOME (
    echo [ERROR] 请先设置 JAVA_HOME 指向 JDK 17+
    exit /b 1
)
if not defined KS (
    echo [ERROR] 请设置 KS 指向签名 keystore
    exit /b 1
)
if not defined PASS (
    echo [ERROR] 请设置 PASS
    exit /b 1
)
if not defined ALIAS (
    echo [ERROR] 请设置 ALIAS
    exit /b 1
)
if not defined OUT set "OUT=%~dp0..\..\dist\XiaoLiuRen-arm64-v8a.apk"

set "ANDROID_HOME=%ANDROID_SDK_ROOT%"
set "PATH=%QT_ANDROID%\bin;%JAVA_HOME%\bin;%PATH%"
set "BUILD=%~dp0..\build_android"

if not exist "%BUILD%\android-XiaoLiuRen-deployment-settings.json" (
    echo [ERROR] 未找到 %BUILD%\android-XiaoLiuRen-deployment-settings.json，请先运行 build_android.cmd
    exit /b 1
)
if not exist "%~dp0..\..\dist" mkdir "%~dp0..\..\dist"
if exist "%OUT%" del /q "%OUT%"

echo === androiddeployqt ^(release, signed^) ===
"%QT_ANDROID%\..\mingw_64\bin\androiddeployqt.exe" ^
    --input "%BUILD%\android-XiaoLiuRen-deployment-settings.json" ^
    --output "%BUILD%\android-build" ^
    --release ^
    --sign "%KS%" %ALIAS% --storepass %PASS% --keypass %PASS% ^
    --apk "%OUT%"
if errorlevel 1 exit /b 1

echo === done ===
echo APK: %OUT%
exit /b 0
