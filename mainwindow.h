// mainwindow.h —— MainWindow 类声明（Controller 层）
// 菜单栏 + 状态栏 + 信号连接 + 快捷键 + 计时管理 + 玩家名持久化
#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QLabel>
#include <QTimer>
#include <QElapsedTimer>
#include <QAction>

class CPuzzle;
class PuzzleWidget;

class MainWindow : public QMainWindow {
    Q_OBJECT
public:
    explicit MainWindow(QWidget *parent = nullptr);
    ~MainWindow() override = default;
protected:
    void keyPressEvent(QKeyEvent *ev) override;
private:
    void createMenus();
    void addDiff(QMenu *m, QActionGroup *g, const QString &t, int r, int c);
    void addSpeed(QMenu *m, QActionGroup *g, const QString &t, int pct);
    void resetTimer();
    QString loadPlayerName();
    void savePlayerName(const QString &n);
    static QString playerNamePath();
private slots:
    void onNewGame(); void onLoadImage(); void onUndo(); void onTogglePause();
    void onViewScores(); void onChangeName(); void onAbout(); void onControls();
    void updateStatusBar();
private:
    // Model 和 View
    CPuzzle *m_puzzle;
    PuzzleWidget *m_widget;
    QLabel *m_movesLabel, *m_timeLabel, *m_playerLabel, *m_statsLabel;
    QTimer *m_timer; QElapsedTimer m_elapsed; bool m_timerRunning = false;
    QString m_playerName;
    // 菜单项指针（用于更新 enable/check 状态）
    QAction *m_undoAction, *m_pauseAction, *m_showNumAction, *m_newAction, *m_loadAction;
};

#endif
