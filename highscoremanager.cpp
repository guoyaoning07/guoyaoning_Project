// highscoremanager.cpp —— HighScoreManager 实现
// 文件格式：每行 "玩家名|步数|秒数|行数|列数"，按"步数×100+秒数"排名
#include "highscoremanager.h"
#include <QFile>
#include <QFileInfo>
#include <QTextStream>
#include <QStandardPaths>
#include <QDir>
#include <algorithm>

QVector<HighScoreManager::Entry> HighScoreManager::load() {
    QVector<Entry> scores;
    QFile file(filePath());
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) return scores;
    QTextStream in(&file);
    while (!in.atEnd()) {
        auto parts = in.readLine().split('|');
        if (parts.size() >= 5)
            scores.append({parts[0], parts[1].toInt(), parts[2].toInt(),
                           parts[3].toInt(), parts[4].toInt()});
    }
    return scores;
}

// 添加新记录，按综合分数排序（步数权重 100，秒数权重 1），保留前 10 名
void HighScoreManager::add(const QString &name, int moves, int seconds, int rows, int cols) {
    auto scores = load(); scores.append({name, moves, seconds, rows, cols});
    std::sort(scores.begin(), scores.end(), [](const Entry &a, const Entry &b) {
        return a.moves * 100 + a.seconds < b.moves * 100 + b.seconds;
    });
    if (scores.size() > 10) scores.resize(10);
    QDir().mkpath(QFileInfo(filePath()).absolutePath()); // 确保目录存在
    QFile file(filePath());
    if (file.open(QIODevice::WriteOnly | QIODevice::Text)) {
        QTextStream out(&file);
        for (auto &e : scores)
            out << e.name << '|' << e.moves << '|' << e.seconds << '|'
                << e.rows << '|' << e.cols << '\n';
    }
}

QString HighScoreManager::formatted() {
    auto scores = load();
    if (scores.isEmpty()) return "(No records)";
    QString text;
    for (int i = 0; i < scores.size(); i++) {
        auto &e = scores[i];
        text += QString("%1. %2 [%3x%4] %5 moves %6:%7\n")
                    .arg(i + 1).arg(e.name).arg(e.rows).arg(e.cols).arg(e.moves)
                    .arg(e.seconds / 60, 2, 10, QChar('0'))
                    .arg(e.seconds % 60, 2, 10, QChar('0'));
    }
    return text;
}

// 文件路径：C:/Users/xxx/AppData/Local/SlidingPuzzle/highscores.txt
QString HighScoreManager::filePath() {
    return QStandardPaths::writableLocation(QStandardPaths::AppDataLocation) + "/highscores.txt";
}
