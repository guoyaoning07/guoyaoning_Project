// ============================================================
// puzzlewidget.cpp —— PuzzleWidget 实现（View 层）
//
// 关键实现说明：
//   1. 绘制（paintEvent）：两遍法
//      第一遍画所有非动画拼块和空格
//      第二遍单独画正在滑动的拼块（插值位置）
//   2. 滑动动画：QTimer 每 16ms 一帧（≈60fps）
//      线性插值：current = from + (to - from) × progress
//   3. 拖拽交互：mousePressEvent 记录起点
//      mouseMoveEvent 检测位移超过半格 → 触发移动
//      mouseReleaseEvent 位移不足半格 → 当作点击
//   4. 悬浮高亮：setMouseTracking(true) 启用追踪
//      在 paintEvent 中给 hovered 的拼块叠加半透明白色
//   5. 右键提示：在拼块中央显示目标位置的颜色，辅助判断
// ============================================================
#include "puzzlewidget.h"
#include "cpuzzle.h"
#include <QPainter>
#include <QMouseEvent>
#include <QKeyEvent>

PuzzleWidget::PuzzleWidget(QWidget *parent) : QWidget(parent) {
    setMinimumSize(300, 300);
    setFocusPolicy(Qt::StrongFocus);    // 允许接收键盘事件
    setMouseTracking(true);             // 不按鼠标也能追踪移动
    m_atimer = new QTimer(this);
    m_atimer->setInterval(16);          // 16ms ≈ 60fps 动画
    connect(m_atimer, &QTimer::timeout, this, &PuzzleWidget::animStep);
}

void PuzzleWidget::setPuzzle(CPuzzle *pz) { m_puzzle = pz; update(); }
void PuzzleWidget::refresh() { update(); }
void PuzzleWidget::setShowNumbers(bool s) { m_showNum = s; update(); }
bool PuzzleWidget::showNumbers() const { return m_showNum; }
void PuzzleWidget::setPaused(bool p) { m_paused = p; update(); }
bool PuzzleWidget::isPaused() const { return m_paused; }
bool PuzzleWidget::hasImage() const {
    return m_puzzle && !m_puzzle->fullImage.isNull();
}
void PuzzleWidget::setAnimSpeed(int pct) { m_aspeed = pct / 100.0; }

// 收到 tileMoved 信号：记录动画参数，启动计时器
void PuzzleWidget::startAnimation(int tile, int from, int to) {
    m_atile = tile;
    m_afrom = from;
    m_ato = to;
    m_aprog = 0.0;
    m_atimer->start();
}

// 动画每帧：推进进度，到达 1.0 后停止
void PuzzleWidget::animStep() {
    m_aprog += 0.12 * m_aspeed;
    if (m_aprog >= 1.0) {
        m_aprog = 1.0;
        m_atimer->stop();
        m_atile = -1;
    }
    update();
}

// ============================================================
// paintEvent：绘制函数（Qt 在需要时自动调用）
// 两遍绘制法：
//   第一遍 → 遍历 board，画空格和所有非动画拼块
//   第二遍 → 单独画动画拼块（插值位置 = from + (to-from) × progress）
// 额外绘制：原图预览（左上角）、暂停遮罩、胜利遮罩
// ============================================================
void PuzzleWidget::paintEvent(QPaintEvent *) {
    if (!m_puzzle) return;

    QPainter p(this);
    p.setRenderHint(QPainter::SmoothPixmapTransform);
    p.setRenderHint(QPainter::Antialiasing);

    int R = m_puzzle->rows(), C = m_puzzle->cols();
    int tw = width() / C, th = height() / R;

    // 背景渐变
    QLinearGradient bg(0, 0, 0, height());
    bg.setColorAt(0.0, QColor(45, 45, 48));
    bg.setColorAt(1.0, QColor(55, 55, 60));
    p.fillRect(rect(), bg);

    QVector<int> bd = m_puzzle->board();

    // 第一遍：非动画拼块和空格
    for (int pos = 0; pos < bd.size(); pos++) {
        int idx = bd[pos];
        if (idx == m_atile) idx = -1;   // 动画拼块在 board 位置画成空格
        int row = pos / C, col = pos % C;
        bool hovered = (pos == m_hoverPos && idx >= 0);
        drawTile(&p, QRectF(col * tw + 2, row * th + 2, tw - 4, th - 4),
                 idx, bd.size(), hovered);
    }

    // 第二遍：动画拼块画在起点到终点的插值位置
    if (m_atile >= 0) {
        int fr = m_afrom / C, fc = m_afrom % C;
        int tr = m_ato / C, tc = m_ato % C;
        double x = (fc + (tc - fc) * m_aprog) * tw + 2;
        double y = (fr + (tr - fr) * m_aprog) * th + 2;
        drawTile(&p, QRectF(x, y, tw - 4, th - 4),
                 m_atile, bd.size(), false);
    }

    // 左上角原图预览
    if (hasImage() && !m_puzzle->isSolved()) {
        int pw = qMin(100, width() / 6), ph = qMin(100, height() / 6);
        p.setPen(QPen(QColor(255, 255, 255, 100), 2));
        p.setBrush(QColor(30, 30, 33, 200));
        p.drawRoundedRect(7, 7, pw + 4, ph + 16, 6, 6);
        p.drawPixmap(QRect(10, 10, pw, ph),
            m_puzzle->fullImage.scaled(pw, ph,
                Qt::KeepAspectRatio, Qt::SmoothTransformation));
        p.setBrush(Qt::NoBrush);
        p.setPen(QColor(255, 255, 255, 180));
        p.setFont(QFont("Arial", 9));
        p.drawText(11, ph + 24, "Preview");
    }

    // 暂停遮罩
    if (m_paused) {
        p.fillRect(rect(), QColor(0, 0, 0, 160));
        p.setPen(Qt::white);
        p.setFont(QFont("Arial", 28, QFont::Bold));
        p.drawText(rect(), Qt::AlignCenter,
                   "Paused\n\nUse File->Pause to resume");
    }

    // 胜利遮罩
    if (m_puzzle->isSolved() && m_puzzle->moveCount() > 0 && !m_paused) {
        p.fillRect(rect(), QColor(0, 180, 0, 40));
        p.setPen(Qt::white);
        p.setFont(QFont("Arial", 36, QFont::Bold));
        p.drawText(rect(), Qt::AlignCenter, "Solved!");
    }
}

// 鼠标按下：左键记录拖拽起点，右键切换提示模式
void PuzzleWidget::mousePressEvent(QMouseEvent *ev) {
    if (!m_puzzle || m_atimer->isActive() || m_paused) return;
    if (m_puzzle->isSolved()) { m_puzzle->shuffle(); return; }
    if (ev->button() == Qt::RightButton) {
        m_hint = !m_hint;
        update();
        return;
    }
    if (ev->button() == Qt::LeftButton) {
        m_dragStart = ev->pos();
        m_dragging = true;
    }
}

// 鼠标移动：悬浮高亮 + 拖拽检测（超半格触发移动）
void PuzzleWidget::mouseMoveEvent(QMouseEvent *ev) {
    if (!m_puzzle) return;
    int C = m_puzzle->cols(), R = m_puzzle->rows();
    int col = qBound(0, ev->pos().x() / (width() / C), C - 1);
    int row = qBound(0, ev->pos().y() / (height() / R), R - 1);
    int pos = row * C + col;

    if (pos != m_hoverPos) { m_hoverPos = pos; update(); }

    if (m_dragging && !m_atimer->isActive()) {
        int dx = qAbs(ev->pos().x() - m_dragStart.x());
        int dy = qAbs(ev->pos().y() - m_dragStart.y());
        if (dx > width() / C / 2 || dy > height() / R / 2) {
            m_puzzle->moveTile(pos);
            m_dragging = false;
        }
    }
}

// 鼠标释放：位移不足半格 → 当作点击
void PuzzleWidget::mouseReleaseEvent(QMouseEvent *ev) {
    if (!m_puzzle || !m_dragging) return;
    m_dragging = false;
    int C = m_puzzle->cols(), R = m_puzzle->rows();
    int dx = qAbs(ev->pos().x() - m_dragStart.x());
    int dy = qAbs(ev->pos().y() - m_dragStart.y());
    if (dx <= width() / C / 2 && dy <= height() / R / 2) {
        int col = qBound(0, ev->pos().x() / (width() / C), C - 1);
        int row = qBound(0, ev->pos().y() / (height() / R), R - 1);
        m_puzzle->moveTile(row * C + col);
    }
}

void PuzzleWidget::leaveEvent(QEvent *) { m_hoverPos = -1; update(); }

// 键盘操控：WASD/方向键（按空格反方向移动拼块）
void PuzzleWidget::keyPressEvent(QKeyEvent *ev) {
    if (!m_puzzle || m_paused) return;
    int ep = m_puzzle->emptyPos(), C = m_puzzle->cols();
    int er = ep / C, ec = ep % C, target = -1;

    switch (ev->key()) {
    case Qt::Key_Up:    case Qt::Key_W:
        target = (er < m_puzzle->rows() - 1) ? ep + C : -1; break;
    case Qt::Key_Down:  case Qt::Key_S:
        target = (er > 0) ? ep - C : -1; break;
    case Qt::Key_Left:  case Qt::Key_A:
        target = (ec < C - 1) ? ep + 1 : -1; break;
    case Qt::Key_Right: case Qt::Key_D:
        target = (ec > 0) ? ep - 1 : -1; break;
    default:
        QWidget::keyPressEvent(ev);
        return;
    }

    if (target >= 0) m_puzzle->moveTile(target);
}

// 绘制单个拼块：图片/纯色 + 圆角边框 + 高光 + 编号 + 悬浮高亮 + 位置提示
void PuzzleWidget::drawTile(QPainter *p, const QRectF &rect,
                             int idx, int total, bool hover) {
    QRectF in = rect.adjusted(2, 2, -2, -2);

    // 空格
    if (idx == -1) {
        p->fillRect(in, QColor(30, 30, 33));
        return;
    }

    // 图片或纯色填充
    if (idx < m_puzzle->m_tiles.size()
        && !m_puzzle->m_tiles[idx].isNull())
        p->drawPixmap(in.toRect(), m_puzzle->m_tiles[idx]);
    else
        p->fillRect(in, QColor::fromHsv((idx * 360 / total) % 360, 180, 220));

    // 悬浮高亮
    if (hover) p->fillRect(in, QColor(255, 255, 255, 40));

    // 右键提示：中央显示目标位置的颜色
    if (m_hint && idx >= 0) {
        QRectF hr(in.x() + in.width() * 0.3, in.y() + in.height() * 0.3,
                  in.width() * 0.4, in.height() * 0.4);
        p->fillRect(hr, QColor::fromHsv((idx * 360 / total) % 360,
                                         100, 255, 70));
    }

    // 圆角边框
    p->setPen(QPen(QColor(100, 100, 105), 1));
    p->setBrush(Qt::NoBrush);
    p->drawRoundedRect(in, 4, 4);

    // 顶部高光（立体感）
    QLinearGradient gl(in.topLeft(), in.bottomLeft());
    gl.setColorAt(0.0, QColor(255, 255, 255, 30));
    gl.setColorAt(0.3, QColor(255, 255, 255, 0));
    p->fillRect(QRectF(in.x(), in.y(), in.width(), in.height()), gl);

    // 编号文字（白字 + 黑色阴影）
    if (m_showNum && idx >= 0) {
        int fs = qMax(8, (int)(qMin(in.width(), in.height()) / 4));
        p->setFont(QFont("Arial", fs, QFont::Bold));
        p->setPen(QColor(0, 0, 0, 140));
        p->drawText(in.adjusted(1, 1, 1, 1), Qt::AlignCenter,
                    QString::number(idx + 1));
        p->setPen(QColor(255, 255, 255, 230));
        p->drawText(in, Qt::AlignCenter, QString::number(idx + 1));
    }
}
