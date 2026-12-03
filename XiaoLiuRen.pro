QT += core gui widgets
TARGET = XiaoLiuRen
TEMPLATE = app
CONFIG += c++17

SOURCES += main.cpp mainwindow.cpp
HEADERS += mainwindow.h core.h lunardate.h

win32: RC_ICONS = icons/app.ico

# 安卓配置
android {
    ANDROID_PACKAGE_SOURCE_DIR = $$PWD/android
    ANDROID_ABIS = arm64-v8a
    ANDROID_VERSION_NAME = 0.2.1
    ANDROID_VERSION_CODE = 201
}
