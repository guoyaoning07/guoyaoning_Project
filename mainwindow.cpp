// ============================================================
// mainwindow.cpp —— MainWindow 实现（Controller 层）
//
// 职责：
//   1. 创建 CPuzzle（Model）和 PuzzleWidget（View），组装应用
//   2. 创建菜单栏（File/Difficulty/View/Scores/Help）
//   3. 创建状态栏（玩家名 + 统计信息 + 步数 + 用时）
//   4. 用 connect() 连接 CPuzzle 信号到 Widget 和自身槽函数
//   5. 拦截 Ctrl+Z/N/O 作为全局快捷键
//   6. 管理计时器：首次移动启动，拼好时停止
//   7. 管理玩家名持久化（文件读写）
//   8. 调用 HighScoreManager 存取排行榜数据
// ============================================================
#include "mainwindow.h"
#include "cpuzzle.h"
#include "puzzlewidget.h"
#include "highscoremanager.h"
#include <QMenuBar>
#include <QStatusBar>
#include <QMenu>
#include <QActionGroup>
#include <QMessageBox>
#include <QFileDialog>
#include <QInputDialog>
#include <QKeyEvent>
#include <QFile>
#include <QTextStream>
#include <QStandardPaths>
#include <cstdlib>
#include <ctime>

MainWindow::MainWindow(QWidget *parent) : QMainWindow(parent) {
    srand(static_cast<unsigned>(time(nullptr)));
    m_playerName = loadPlayerName();

    // Model + View
    m_puzzle = new CPuzzle(this);
    m_widget = new PuzzleWidget;
    m_widget->setPuzzle(m_puzzle);
    setCentralWidget(m_widget);

    createMenus();

    // 状态栏
    m_movesLabel  = new QLabel("Moves: 0");
    m_timeLabel   = new QLabel("Time: 00:00");
    m_playerLabel = new QLabel(m_playerName);
    m_statsLabel  = new QLabel;
    statusBar()->addWidget(m_playerLabel);
    statusBar()->addWidget(m_statsLabel);
    statusBar()->addPermanentWidget(m_movesLabel);
    statusBar()->addPermanentWidget(m_timeLabel);

    // 信号连接
    connect(m_puzzle, &CPuzzle::boardChanged,
            m_widget, &PuzzleWidget::refresh);
    connect(m_puzzle, &CPuzzle::tileMoved,
            m_widget, &PuzzleWidget::startAnimation);
    connect(m_puzzle, &CPuzzle::moveCountChanged,
            this, &MainWindow::updateStatusBar);

    // 计时器：每 200ms 刷新一次
    m_timer = new QTimer(this);
    m_timer->setInterval(200);
    connect(m_timer, &QTimer::timeout,
            this, &MainWindow::updateStatusBar);

    setWindowTitle("Sliding Puzzle");
    resize(580, 680);
    onNewGame();
}

// ============================================================
// 全局快捷键拦截
// MainWindow 作为顶层窗口，接收未被子控件消化的键盘事件
// Ctrl+Z → 撤销, Ctrl+N → 新游戏, Ctrl+O → 打开图片
// ============================================================
void MainWindow::keyPressEvent(QKeyEvent *ev) {
    if (ev->modifiers() == Qt::ControlModifier) {
        switch (ev->key()) {
        case Qt::Key_Z: onUndo();      return;
        case Qt::Key_N: onNewGame();   return;
        case Qt::Key_O: onLoadImage(); return;
        default: break;
        }
    }
    QMainWindow::keyPressEvent(ev);
}

// ============================================================
// createMenus：创建全部菜单
// File：新游戏 / 加载图片 / 撤销 / 暂停 / 退出
// Difficulty：3x3 ~ 6x6（含非正方形 3x5 / 4x6）
// View：编号开关 / 动画速度（0.5x ~ 2.0x）
// Scores：查看排行榜 / 修改玩家名
// Help：关于 / 操控说明
// ============================================================
void MainWindow::createMenus() {
    // ===== File 菜单 =====
    QMenu *fileMenu = menuBar()->addMenu("&File");
    m_newAction  = fileMenu->addAction("&New Game\tCtrl+N");
    m_loadAction = fileMenu->addAction("&Load Image...\tCtrl+O");
    fileMenu->addSeparator();
    m_undoAction = fileMenu->addAction("&Undo\tCtrl+Z");
    m_undoAction->setEnabled(false);
    fileMenu->addSeparator();
    m_pauseAction = fileMenu->addAction("&Pause");
    m_pauseAction->setCheckable(true);
    fileMenu->addSeparator();
    fileMenu->addAction("E&xit", this, &QMainWindow::close);

    connect(m_newAction,  &QAction::triggered, this, &MainWindow::onNewGame);
    connect(m_loadAction, &QAction::triggered, this, &MainWindow::onLoadImage);
    connect(m_undoAction, &QAction::triggered, this, &MainWindow::onUndo);
    connect(m_pauseAction, &QAction::triggered, this, &MainWindow::onTogglePause);

    // ===== Difficulty 菜单（互斥单选，支持 N×M 非正方形）=====
    QMenu *diffMenu = menuBar()->addMenu("&Difficulty");
    QActionGroup *diffGroup = new QActionGroup(this);
    diffGroup->setExclusive(true);
    addDiff(diffMenu, diffGroup, "&3x3  Easy",       3, 3);
    addDiff(diffMenu, diffGroup, "&3x5  Wide Easy",  3, 5);
    addDiff(diffMenu, diffGroup, "&4x4  Medium",     4, 4);
    addDiff(diffMenu, diffGroup, "&4x6  Wide Medium",4, 6);
    addDiff(diffMenu, diffGroup, "&5x5  Hard",       5, 5);
    addDiff(diffMenu, diffGroup, "&6x6  Expert",     6, 6);

    // ===== View 菜单 =====
    QMenu *viewMenu = menuBar()->addMenu("&View");
    m_showNumAction = viewMenu->addAction("Show &Numbers");
    m_showNumAction->setCheckable(true);
    m_showNumAction->setChecked(true);
    connect(m_showNumAction, &QAction::toggled,
            m_widget, &PuzzleWidget::setShowNumbers);

    // 动画速度子菜单
    QMenu *speedMenu = viewMenu->addMenu("Animation &Speed");
    QActionGroup *speedGroup = new QActionGroup(this);
    speedGroup->setExclusive(true);
    addSpeed(speedMenu, speedGroup, "0.5x  Slow",   50);
    addSpeed(speedMenu, speedGroup, "1.0x  Normal", 100);
    addSpeed(speedMenu, speedGroup, "1.5x  Fast",   150);
    addSpeed(speedMenu, speedGroup, "2.0x  Turbo",  200);

    // ===== Scores 菜单 =====
    QMenu *scoresMenu = menuBar()->addMenu("&Scores");
    scoresMenu->addAction("&View High Scores",
                          this, &MainWindow::onViewScores);
    scoresMenu->addAction("Change &Player Name...",
                          this, &MainWindow::onChangeName);

    // ===== Help 菜单 =====
    QMenu *helpMenu = menuBar()->addMenu("&Help");
    helpMenu->addAction("&About",    this, &MainWindow::onAbout);
    helpMenu->addAction("&Controls", this, &MainWindow::onControls);
}

// 添加难度菜单项（行列独立，支持非正方形）
void MainWindow::addDiff(QMenu *m, QActionGroup *g,
                          const QString &t, int r, int c) {
    QAction *act = m->addAction(t);
    act->setCheckable(true);
    g->addAction(act);
    if (r == 4 && c == 4) act->setChecked(true);

    connect(act, &QAction::triggered, this, [this, r, c]() {
        if (m_puzzle->moveCount() > 0) {
            int ret = QMessageBox::question(this, "Difficulty",
                "Discard current progress?",
                QMessageBox::Yes | QMessageBox::No, QMessageBox::No);
            if (ret != QMessageBox::Yes) return;
        }
        m_puzzle->setSize(r, c);
        if (!m_puzzle->fullImage.isNull())
            m_puzzle->segmentImage();
        m_puzzle->shuffle();
        m_timerRunning = false;
        m_timer->stop();
        m_elapsed.invalidate();
        m_movesLabel->setText("Moves: 0");
        m_timeLabel->setText("Time: 00:00");
        m_undoAction->setEnabled(false);
        m_pauseAction->setChecked(false);
        m_widget->setPaused(false);
    });
}

// 添加动画速度菜单项
void MainWindow::addSpeed(QMenu *m, QActionGroup *g,
                           const QString &t, int pct) {
    QAction *act = m->addAction(t);
    act->setCheckable(true);
    g->addAction(act);
    if (pct == 100) act->setChecked(true);
    connect(act, &QAction::triggered, this,
            [this, pct]() { m_widget->setAnimSpeed(pct); });
}

// ===== 槽函数实现 =====

void MainWindow::onNewGame() {
    m_puzzle->shuffle();
    m_widget->setPaused(false);
    m_pauseAction->setChecked(false);
    m_undoAction->setEnabled(false);
    resetTimer();   // 计时器等首次移动才启动
}

void MainWindow::onLoadImage() {
    QString path = QFileDialog::getOpenFileName(this, "Open Image", "",
        "Images (*.png *.jpg *.jpeg *.bmp *.webp);;All Files (*.*)");
    if (!path.isEmpty()) {
        m_puzzle->fullImage.load(path);
        m_puzzle->segmentImage();
        m_puzzle->shuffle();
        m_undoAction->setEnabled(false);
        resetTimer();
    }
}

void MainWindow::onUndo() {
    if (m_puzzle->undo()) {
        m_undoAction->setEnabled(m_puzzle->canUndo());
        updateStatusBar();
    }
}

void MainWindow::onTogglePause() {
    bool paused = m_pauseAction->isChecked();
    m_widget->setPaused(paused);
    if (paused)
        m_timer->stop();
    else if (m_timerRunning)
        m_timer->start();
}

void MainWindow::onViewScores() {
    QMessageBox::information(this, "High Scores",
                             HighScoreManager::formatted());
}

void MainWindow::onChangeName() {
    bool ok;
    QString name = QInputDialog::getText(this, "Player Name",
        "Enter your name:", QLineEdit::Normal, m_playerName, &ok);
    if (ok && !name.isEmpty()) {
        m_playerName = name;
        m_playerLabel->setText(name);
        savePlayerName(name);
    }
}

void MainWindow::onAbout() {
    QMessageBox::about(this, "About Sliding Puzzle",
        "<h3>Sliding Puzzle</h3>"
        "<p>A feature-rich sliding puzzle game built with C++ and Qt.</p>"
        "<p><b>Features:</b> Drag & Drop | Hover Highlight | "
        "Right-click Hint | NxM Grids | Animation Speed | Stats</p>");
}

void MainWindow::onControls() {
    QMessageBox::information(this, "Controls",
        "<b>Mouse:</b> Click/Drag to move | Right-click for hint<br>"
        "<b>Keyboard:</b> WASD or Arrow Keys<br>"
        "<b>Shortcuts:</b> Ctrl+Z Undo | Ctrl+N New Game | Ctrl+O Load Image");
}

// ============================================================
// updateStatusBar：更新步数/时间/统计；首次移动启动计时；拼好存档弹窗
// 被 CPuzzle::moveCountChanged 信号和 QTimer::timeout 信号触发
// ============================================================
void MainWindow::updateStatusBar() {
    m_movesLabel->setText(
        QString("Moves: %1").arg(m_puzzle->moveCount()));
    m_undoAction->setEnabled(m_puzzle->canUndo());

    // 统计信息：曼哈顿距离估计 + 错位数
    int est = m_puzzle->estimateOptimal();
    int mis = m_puzzle->misplaced();
    m_statsLabel->setText(
        QString("  Est:~%1 steps | Misplaced:%2  ").arg(est).arg(mis));

    // 首次移动启动计时器
    if (m_puzzle->moveCount() == 1 && !m_timerRunning) {
        m_elapsed.start();
        m_timer->start();
        m_timerRunning = true;
    }

    // 更新用时显示
    if (m_timerRunning) {
        qint64 secs = m_elapsed.elapsed() / 1000;
        m_timeLabel->setText(
            QString("Time: %1:%2")
                .arg(secs / 60, 2, 10, QChar('0'))
                .arg(secs % 60, 2, 10, QChar('0')));
    }

    // 拼好：停止计时 + 排行榜 + 弹窗
    if (m_puzzle->isSolved()
        && m_puzzle->moveCount() > 0
        && m_timerRunning) {
        m_timer->stop();
        m_timerRunning = false;
        qint64 secs = m_elapsed.elapsed() / 1000;
        HighScoreManager::add(m_playerName, m_puzzle->moveCount(),
                              static_cast<int>(secs),
                              m_puzzle->rows(), m_puzzle->cols());
        QMessageBox::information(this, "Congratulations!",
            QString("Solved!\nMoves: %1\nTime: %2:%3\nEst: ~%4 steps")
                .arg(m_puzzle->moveCount())
                .arg(secs / 60, 2, 10, QChar('0'))
                .arg(secs % 60, 2, 10, QChar('0'))
                .arg(est));
    }
}

// 重置计时器（不启动，等首次移动）
void MainWindow::resetTimer() {
    m_timer->stop();
    m_timerRunning = false;
    m_elapsed.invalidate();
    m_timeLabel->setText("Time: 00:00");
    m_movesLabel->setText("Moves: 0");
}

// ===== 玩家名持久化 =====

QString MainWindow::loadPlayerName() {
    QFile file(playerNamePath());
    if (file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        QString s = file.readAll().trimmed();
        if (!s.isEmpty()) return s;
    }
    return "Player";
}

void MainWindow::savePlayerName(const QString &name) {
    QFile file(playerNamePath());
    if (file.open(QIODevice::WriteOnly | QIODevice::Text)) {
        QTextStream out(&file);
        out << name;
    }
}

QString MainWindow::playerNamePath() {
    return QStandardPaths::writableLocation(
               QStandardPaths::AppDataLocation) + "/playername.txt";
}
