/* ----------------------------------------------
//		文件名：		main.cpp
//		创建者：		ouxinyu
//		创建时间：	    2026-4-7
//		功能描述：	    程序启动，分流测试模式与UI模式
// ----------------------------------------------*/

#ifdef _MSC_VER
#pragma execution_character_set("utf-8") // 防止中文注释被吞
#endif

#include <QApplication>
#include <QCoreApplication>
#include <QTranslator>
#include <QDebug>
#include <QPixmapCache>
#include <iostream>

// 包含 Windows API 头文件，用于动态接管控制台
#ifdef _WIN32
#include <windows.h>
#endif

#include "controller/gamemanager.h"
#include "controller/commandparser.h"

int main(int argc, char* argv[]) {
    // 先解析命令行，测试模式避免初始化 GUI 应用对象
    controller::ParserResult objResult = controller::CommandParser::parse(argc, argv);

    if (objResult.bIsTestMode) {
        QCoreApplication app(argc, argv);

#ifdef _WIN32
        if (AttachConsole(ATTACH_PARENT_PROCESS)) {
            if (!freopen("CONOUT$", "w", stdout)) {
                std::cerr << "Failed to redirect stdout." << std::endl;
            }
            if (!freopen("CONOUT$", "w", stderr)) {
                std::cerr << "Failed to redirect stderr." << std::endl;
            }
        }
#endif
        qInstallMessageHandler([](QtMsgType, const QMessageLogContext&, const QString& msg) {
            std::cout << msg.toStdString() << std::endl;
        });

        bool bSuccess = controller::GameManager::runTestMode(objResult);

        return bSuccess ? 0 : 1; // 成功返回 0，失败返回非 0
    }

    QApplication::setAttribute(Qt::AA_EnableHighDpiScaling);
    QApplication app(argc, argv);

    QTranslator appTranslator;
    if (appTranslator.load("typegame_en.qm", app.applicationDirPath() + "/translations")) {
        app.installTranslator(&appTranslator);
    }

    QTranslator qtBaseTranslator;
    if (qtBaseTranslator.load("qt_zh_CN.qm", app.applicationDirPath() + "/translations/qt_base")) {
        app.installTranslator(&qtBaseTranslator);
    }

    // 增大 QPixmapCache 容量，避免主菜单预加载的子游戏资源被频繁淘汰
    QPixmapCache::setCacheLimit(65536); // 64 MB
    controller::GameManager::runUIMode();
    return app.exec();
}
