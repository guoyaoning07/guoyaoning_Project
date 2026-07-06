// ============================================================
// cpuzzle.cpp —— CPuzzle 实现（Model 层）
//
// 核心算法说明：
//   1. 棋盘存储：一维数组 board[位置] = 拼块编号
//      坐标换算：row = pos / cols,  col = pos % cols
//      选择一维数组的原因：空格只需 1 个 int，交换只需操作两个元素
//   2. 移动判断：曼哈顿距离 |行差| + |列差| == 1 表示相邻
//   3. 打乱算法：从已解状态执行 N³ 次随机合法移动
//      每次移动可逆 → 打乱结果 100% 可解
//   4. 撤销：历史栈（QVector 后进先出），每步压入，撤销时弹出反操作
// ============================================================
#include "cpuzzle.h"
#include <cstdlib>

CPuzzle::CPuzzle(QObject *parent) : QObject(parent) { setSize(4, 4); }

void CPuzzle::setSize(int r, int c) {
    m_rows = r; m_cols = c;
    int n = r * c;
    m_board = QVector<int>(n);
    m_tiles = QVector<QPixmap>(n);
    resetBoard();
    emit boardChanged();
}

void CPuzzle::resetBoard() {
    int n = m_rows * m_cols;
    for (int i = 0; i < n - 1; i++) m_board[i] = i;
    m_board[n - 1] = -1;
    m_emptyPos = n - 1;
    m_moveCount = 0;
    m_history.clear();
}

// 移动拼块：越界检查 → 空格检查 → 相邻检查（曼哈顿距离）→ 交换
bool CPuzzle::moveTile(int pos) {
    int n = m_rows * m_cols;
    if (pos < 0 || pos >= n) return false;
    if (m_board[pos] == -1) return false;

    int cr = pos / m_cols, cc = pos % m_cols;
    int er = m_emptyPos / m_cols, ec = m_emptyPos % m_cols;
    if (abs(cr - er) + abs(cc - ec) != 1) return false;

    int tile = m_board[pos], fp = pos, tp = m_emptyPos;
    m_history.append({tile, fp, tp, m_moveCount});
    m_board[tp] = tile;
    m_board[fp] = -1;
    m_emptyPos = fp;
    m_moveCount++;

    emit tileMoved(tile, fp, tp);
    emit boardChanged();
    emit moveCountChanged(m_moveCount);
    if (isSolved()) emit puzzleSolved();
    return true;
}

// 撤销：从历史栈弹出最后一条，反向操作
bool CPuzzle::undo() {
    if (m_history.isEmpty()) return false;
    auto h = m_history.takeLast();
    m_board[h.fromPos] = h.tile;
    m_board[h.toPos] = -1;
    m_emptyPos = h.toPos;
    m_moveCount = h.moveCount;
    emit boardChanged();
    emit moveCountChanged(m_moveCount);
    return true;
}

bool CPuzzle::canUndo() const { return !m_history.isEmpty(); }

// ============================================================
// isSolved：判断拼图是否完成
// 条件①：空格在右下角（最后一个位置）
// 条件②：前 n-1 个格子中 board[i] == i
// ============================================================
bool CPuzzle::isSolved() const {
    int n = m_rows * m_cols;
    if (m_emptyPos != n - 1) return false;
    for (int i = 0; i < n - 1; i++)
        if (m_board[i] != i) return false;
    return true;
}

// 打乱：从已解状态执行 N³ 次随机合法移动 → 100% 可解
void CPuzzle::shuffle() {
    resetBoard();
    int n = m_rows * m_cols;
    for (int k = 0; k < n * n * n; k++) {
        int er = m_emptyPos / m_cols, ec = m_emptyPos % m_cols;
        int ns[4], cn = 0;
        if (er > 0)            ns[cn++] = m_emptyPos - m_cols;
        if (er < m_rows - 1)   ns[cn++] = m_emptyPos + m_cols;
        if (ec > 0)            ns[cn++] = m_emptyPos - 1;
        if (ec < m_cols - 1)   ns[cn++] = m_emptyPos + 1;
        int t = ns[rand() % cn];
        m_board[m_emptyPos] = m_board[t];
        m_board[t] = -1;
        m_emptyPos = t;
    }
    if (isSolved()) shuffle();   // 极小概率恰好还原 → 重来
    m_moveCount = 0;
    m_history.clear();
    emit boardChanged();
    emit moveCountChanged(0);
}

// getter 函数
QVector<int> CPuzzle::board() const { return m_board; }
int CPuzzle::rows() const { return m_rows; }
int CPuzzle::cols() const { return m_cols; }
int CPuzzle::moveCount() const { return m_moveCount; }
int CPuzzle::emptyPos() const { return m_emptyPos; }

// 曼哈顿距离启发函数：估计最少剩余步数
int CPuzzle::estimateOptimal() const {
    int n = m_rows * m_cols, sum = 0;
    for (int i = 0; i < n; i++) {
        int t = m_board[i];
        if (t < 0) continue;
        sum += abs(t / m_cols - i / m_cols)
             + abs(t % m_cols - i % m_cols);
    }
    return sum;
}

// 错位拼块计数
int CPuzzle::misplaced() const {
    int n = m_rows * m_cols, cnt = 0;
    for (int i = 0; i < n - 1; i++)
        if (m_board[i] != i && m_board[i] >= 0) cnt++;
    return cnt;
}

// ============================================================
// segmentImage：居中裁剪原图 → 切成 N×M 块
// 1. 宽高对齐到行列数整数倍（保证每块像素尺寸一致）
// 2. 逐行逐列用 QPixmap::copy 裁剪，存入 m_tiles 数组
// ============================================================
void CPuzzle::segmentImage() {
    if (fullImage.isNull()) { m_tiles.clear(); return; }
    int sw = fullImage.width(), sh = fullImage.height();
    int uw = (sw / m_cols) * m_cols, uh = (sh / m_rows) * m_rows;
    if (uw < m_cols || uh < m_rows) return;
    QPixmap cr = fullImage.copy((sw - uw) / 2, (sh - uh) / 2, uw, uh);
    int tw = uw / m_cols, th = uh / m_rows;
    m_tiles.clear();
    for (int r = 0; r < m_rows; r++)
        for (int c = 0; c < m_cols; c++)
            m_tiles.append(cr.copy(c * tw, r * th, tw, th));
    emit boardChanged();
}
