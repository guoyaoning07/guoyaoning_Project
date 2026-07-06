// puzzlewidget.h —— PuzzleWidget 类声明（View 层）
// 拼块绘制 + 鼠标/键盘交互 + 滑动动画 + 预览/暂停/胜利遮罩
#ifndef PUZZLEWIDGET_H
#define PUZZLEWIDGET_H

#include <QWidget>
#include <QTimer>
#include <QPoint>

class CPuzzle;

class PuzzleWidget : public QWidget {
    Q_OBJECT
public:
    explicit PuzzleWidget(QWidget *parent = nullptr);
    void setPuzzle(CPuzzle *pz);
    void refresh();
    void setShowNumbers(bool s); bool showNumbers() const;
    void setPaused(bool p); bool isPaused() const;
    bool hasImage() const;
    void setAnimSpeed(int pct);
    void startAnimation(int tile, int from, int to);
private slots:
    void animStep();
protected:
    void paintEvent(QPaintEvent *) override;
    void mousePressEvent(QMouseEvent *) override;
    void mouseMoveEvent(QMouseEvent *) override;
    void mouseReleaseEvent(QMouseEvent *) override;
    void leaveEvent(QEvent *) override;
    void keyPressEvent(QKeyEvent *) override;
private:
    void drawTile(QPainter *p, const QRectF &r, int idx, int total, bool hover);
    CPuzzle *m_puzzle = nullptr;
    QTimer *m_atimer;
    int m_atile = -1, m_afrom = -1, m_ato = -1;
    double m_aprog = 0.0, m_aspeed = 1.0;
    // 显示选项
    bool m_showNum = true;
    bool m_paused = false;
    int m_hoverPos = -1;
    QPoint m_dragStart;
    bool m_dragging = false, m_hint = false;
};

#endif
