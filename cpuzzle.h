// cpuzzle.h —— CPuzzle 类声明（Model 层）
// 棋盘数据 + 移动判断 + 打乱算法 + 图片分割 + 信号发射
#ifndef CPUZZLE_H
#define CPUZZLE_H

#include <QObject>
#include <QPixmap>
#include <QVector>

struct HistoryItem { int tile, fromPos, toPos, moveCount; };

class CPuzzle : public QObject {
    Q_OBJECT
public:
    explicit CPuzzle(QObject *parent = nullptr);
    void setSize(int rows, int cols);
    void resetBoard();
    bool moveTile(int pos);
    bool undo();
    bool canUndo() const;
    bool isSolved() const;
    void shuffle();
    QVector<int> board() const;
    int rows() const, cols() const, moveCount() const, emptyPos() const;
    int estimateOptimal() const, misplaced() const;
    QVector<QPixmap> m_tiles;
    QPixmap fullImage;
    void segmentImage();
signals:
    void boardChanged();
    void moveCountChanged(int);
    void puzzleSolved();
    void tileMoved(int, int, int);
private:
    QVector<int> m_board;
    int m_rows, m_cols, m_emptyPos, m_moveCount = 0;
    QVector<HistoryItem> m_history;
};

#endif
