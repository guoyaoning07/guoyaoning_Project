// highscoremanager.h —— HighScoreManager 声明（工具类）
// 排行榜文件读写，所有方法为静态
#ifndef HIGHSCOREMANAGER_H
#define HIGHSCOREMANAGER_H

#include <QString>
#include <QVector>

class HighScoreManager {
public:
    struct Entry { QString name; int moves, seconds, rows, cols; };
    static QVector<Entry> load();
    static void add(const QString &name, int moves, int seconds, int rows, int cols);
    static QString formatted();
    static QString filePath();
};

#endif
