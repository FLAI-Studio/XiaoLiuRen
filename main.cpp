#include <QApplication>
#include <QLibraryInfo>
#include <QLocale>
#include <QTranslator>

#include "mainwindow.h"

int main(int argc, char* argv[])
{
    QApplication app(argc, argv);
    QApplication::setApplicationName(QStringLiteral("XiaoLiuRen"));
    QApplication::setApplicationVersion(QStringLiteral("0.2.1"));
    QApplication::setOrganizationName(QStringLiteral("Byjsmc"));

    // 让 QMessageBox 等标准对话框显示中文（部署目录里的 translations/qt_zh_CN.qm）
    QTranslator translator;
    if (translator.load(QLocale(), QStringLiteral("qt"), QStringLiteral("_"),
                        QLibraryInfo::path(QLibraryInfo::TranslationsPath))) {
        app.installTranslator(&translator);
    }

    MainWindow w;
    w.show();
    return app.exec();
}
