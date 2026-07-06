// ============================================================
// main.cpp —— 程序入口
//
// Qt 程序的标准启动流程：
//   ① 创建 QApplication（Qt 应用"大脑"，管理事件循环）
//   ② 创建并显示 MainWindow（触发构造函数，创建所有子部件）
//   ③ 调用 app.exec() 进入事件循环，等待用户交互
//      用户关闭窗口时 exec() 返回，程序退出
// ============================================================
#include <QApplication>
#include "mainwindow.h"

int main(int argc, char *argv[]) {
    // ① 创建 Qt 应用（必须第一个创建的 Qt 对象）
    QApplication app(argc, argv);

    // ② 设置组织/应用名（影响 AppData 路径）
    app.setOrganizationName("SlidingPuzzle");
    app.setApplicationName("SlidingPuzzle");

    // ③ 创建并显示主窗口
    MainWindow w;
    w.show();

    // ④ 进入事件循环
    return app.exec();
}
