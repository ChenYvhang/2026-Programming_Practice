#include "visualizer/memoryview.h"
#include "visualizer/graphitems.h"
#include <QGraphicsRectItem>
#include <QGraphicsTextItem>
#include <QGraphicsLineItem>
#include <QGraphicsPathItem>
#include <QGraphicsOpacityEffect>
#include <QPen>
#include <QBrush>
#include <QFont>
#include <QPainter>
#include <QPainterPath>
#include <QScrollBar>
#include <QEasingCurve>
#include <QtMath>
#include <QWheelEvent>
#include <QPushButton>
#include <QLabel>
#include <QPixmap>
#include <QMenu>
#include <QTimer>
#include <QVariant>
#include <QContextMenuEvent>
#include <QMouseEvent>


MemThemePalette MemThemePalette::inkWashDefault() {
    MemThemePalette p;
    p.paper        = QColor(250, 246, 240);
    p.inkDense     = QColor(28,  26,  22);
    p.inkHeavy     = QColor(52,  47,  40);
    p.inkMedium    = QColor(85,  78,  68);
    p.inkLight     = QColor(135, 128, 118);
    p.inkFaint     = QColor(185, 180, 172);
    p.cinnabar     = QColor(192, 55,  48);
    p.cinnabarDark = QColor(155, 38,  32);
    p.sealRed      = QColor(175, 45,  40);
    p.stackBorder  = QColor(62,  56,  48);
    p.stackHeader  = QColor(232, 225, 214);
    p.heapBorder   = QColor(68,  55,  42);
    p.heapHeader   = QColor(232, 223, 210);
    p.cellBgA      = QColor(238, 232, 222);
    p.cellBgB      = QColor(230, 224, 214);
    p.paddingBg    = QColor(245, 242, 237);
    p.vptrBg       = QColor(255, 242, 235);
    p.zoomBg       = QColor(232, 224, 212);
    p.zoomBorder   = QColor(200, 192, 176);
    p.zoomText     = QColor(58,  50,  40);
    p.zoomHover    = QColor(220, 212, 200);
    p.zoomPress    = QColor(200, 192, 180);
    return p;
}

MemThemePalette MemThemePalette::darkDefault() {
    MemThemePalette p;
    p.paper        = QColor(0x1A, 0x1A, 0x1A);
    p.inkDense     = QColor(0xE0, 0xE0, 0xE0);
    p.inkHeavy     = QColor(0xC0, 0xC0, 0xC0);
    p.inkMedium    = QColor(0x90, 0x90, 0x90);
    p.inkLight     = QColor(0x70, 0x70, 0x70);
    p.inkFaint     = QColor(0x4A, 0x4A, 0x4A);
    p.cinnabar     = QColor(0xD9, 0x5A, 0x38);
    p.cinnabarDark = QColor(0xB0, 0x40, 0x28);
    p.sealRed      = QColor(0xC0, 0x48, 0x30);
    p.stackBorder  = QColor(0x50, 0x50, 0x50);
    p.stackHeader  = QColor(0x2A, 0x2A, 0x2A);
    p.heapBorder   = QColor(0x50, 0x50, 0x50);
    p.heapHeader   = QColor(0x2A, 0x2A, 0x2A);
    p.cellBgA      = QColor(0x28, 0x28, 0x28);
    p.cellBgB      = QColor(0x22, 0x22, 0x22);
    p.paddingBg    = QColor(0x1E, 0x1E, 0x1E);
    p.vptrBg       = QColor(0x30, 0x20, 0x1A);
    p.zoomBg       = QColor(0x2A, 0x2A, 0x2A);
    p.zoomBorder   = QColor(0x3A, 0x3A, 0x3A);
    p.zoomText     = QColor(0xE0, 0xE0, 0xE0);
    p.zoomHover    = QColor(0x35, 0x35, 0x35);
    p.zoomPress    = QColor(0x40, 0x40, 0x40);
    return p;
}

MemThemePalette MemThemePalette::fromSemantic(
    QColor bg, QColor /*panel*/, QColor accent, QColor text, QColor textSec)
{
    bool dark = (bg.lightnessF() < 0.5);

    MemThemePalette p;
    p.paper    = bg;
    p.cinnabar = accent;
    p.sealRed  = accent.darker(115);

    if (dark) {
        p.inkDense     = text;
        p.inkHeavy     = text.darker(120);
        p.inkMedium    = textSec;
        p.inkLight     = textSec.darker(120);
        p.inkFaint     = QColor(0x4A, 0x4A, 0x4A);
        p.cinnabarDark = accent.darker(130);
        p.stackBorder  = QColor(0x50, 0x50, 0x50);
        p.stackHeader  = QColor(0x2A, 0x2A, 0x2A);
        p.heapBorder   = QColor(0x50, 0x50, 0x50);
        p.heapHeader   = QColor(0x2A, 0x2A, 0x2A);
        p.cellBgA      = QColor(0x28, 0x28, 0x28);
        p.cellBgB      = QColor(0x22, 0x22, 0x22);
        p.paddingBg    = QColor(0x1E, 0x1E, 0x1E);
        p.vptrBg       = QColor(0x30, 0x20, 0x1A);
        p.zoomBg       = QColor(0x2A, 0x2A, 0x2A);
        p.zoomBorder   = QColor(0x3A, 0x3A, 0x3A);
        p.zoomText     = text;
        p.zoomHover    = QColor(0x35, 0x35, 0x35);
        p.zoomPress    = QColor(0x40, 0x40, 0x40);
    } else {
        p.inkDense     = text;
        p.inkHeavy     = text.lighter(130);
        p.inkMedium    = textSec;
        p.inkLight     = textSec.lighter(130);
        p.inkFaint     = QColor(185, 180, 172);
        p.cinnabarDark = accent.darker(130);
        p.stackBorder  = QColor(62,  56,  48);
        p.stackHeader  = QColor(232, 225, 214);
        p.heapBorder   = QColor(68,  55,  42);
        p.heapHeader   = QColor(232, 223, 210);
        p.cellBgA      = QColor(238, 232, 222);
        p.cellBgB      = QColor(230, 224, 214);
        p.paddingBg    = QColor(245, 242, 237);
        p.vptrBg       = QColor(255, 242, 235);
        p.zoomBg       = QColor(232, 224, 212);
        p.zoomBorder   = QColor(200, 192, 176);
        p.zoomText     = text;
        p.zoomHover    = QColor(220, 212, 200);
        p.zoomPress    = QColor(200, 192, 180);
    }
    return p;
}


// 几何常量
static constexpr qreal MARGIN  = 50.0;
static constexpr qreal ROW_H   = 26.0;
static constexpr qreal MAX_COL_W = 500.0;

static constexpr int ROLE_SELECTOR = Qt::UserRole + 11;
static constexpr int ROLE_KIND     = Qt::UserRole + 12;
static constexpr int ROLE_CONTEXT  = Qt::UserRole + 13;


// 构造函数
MemoryView::MemoryView(QWidget *parent) : QGraphicsView(parent) {
    m_pal = MemThemePalette::inkWashDefault();

    m_scene = new QGraphicsScene(this);
    setScene(m_scene);
    setRenderHint(QPainter::Antialiasing);
    setBackgroundBrush(m_pal.paper);
    setDragMode(QGraphicsView::ScrollHandDrag);
    setTransformationAnchor(QGraphicsView::AnchorUnderMouse);
    setFrameShape(QFrame::NoFrame);
    setHorizontalScrollBarPolicy(Qt::ScrollBarAsNeeded);
    setVerticalScrollBarPolicy(Qt::ScrollBarAsNeeded);
    m_scene->setSceneRect(0, 0, 1200, 800);

    setupZoomControls();
}


// 主题
void MemoryView::setThemeColors(const QColor &bg, const QColor &panel,
                                 const QColor &accent, const QColor &text,
                                 const QColor &textSec)
{
    m_pal = MemThemePalette::fromSemantic(bg, panel, accent, text, textSec);
    setBackgroundBrush(m_pal.paper);
    reapplyZoomStyles();

    // 如果已有缓存数据则重新渲染
    if (!m_currentResult.classes.isEmpty() || !m_currentResult.objects.isEmpty()) {
        clearScene();
        visualize(m_currentResult);
    }
}


// 缩放控件
void MemoryView::setupZoomControls() {
    m_zoomOutBtn = new QPushButton(QStringLiteral("-"), this);
    m_zoomOutBtn->setCursor(Qt::PointingHandCursor);
    connect(m_zoomOutBtn, &QPushButton::clicked, this, &MemoryView::zoomOut);

    m_zoomInBtn = new QPushButton(QStringLiteral("+"), this);
    m_zoomInBtn->setCursor(Qt::PointingHandCursor);
    connect(m_zoomInBtn, &QPushButton::clicked, this, &MemoryView::zoomIn);

    m_zoomResetBtn = new QPushButton(QStringLiteral("1:1"), this);
    m_zoomResetBtn->setCursor(Qt::PointingHandCursor);
    connect(m_zoomResetBtn, &QPushButton::clicked, this, &MemoryView::zoomReset);

    m_zoomLabel = new QLabel(QStringLiteral("100%"), this);
    m_zoomLabel->setAlignment(Qt::AlignCenter);
    m_zoomLabel->setMinimumWidth(48);

    reapplyZoomStyles();
    positionZoomControls();
}

void MemoryView::reapplyZoomStyles() {
    QString btnStyle = QStringLiteral(
        "QPushButton {"
        "  background-color: %1;"
        "  border: 1px solid %2;"
        "  color: %3;"
        "  font-size: 11px;"
        "  font-weight: bold;"
        "  border-radius: 3px;"
        "  min-width: 28px;"
        "  max-width: 28px;"
        "  min-height: 28px;"
        "  max-height: 28px;"
        "}"
        "QPushButton:hover { background-color: %4; }"
        "QPushButton:pressed { background-color: %5; }")
        .arg(m_pal.zoomBg.name())
        .arg(m_pal.zoomBorder.name())
        .arg(m_pal.zoomText.name())
        .arg(m_pal.zoomHover.name())
        .arg(m_pal.zoomPress.name());

    QString labelStyle = QStringLiteral(
        "QLabel {"
        "  background-color: %1;"
        "  border: 1px solid %2;"
        "  color: %3;"
        "  font-size: 11px;"
        "  padding: 2px 6px;"
        "  border-radius: 3px;"
        "  min-height: 24px;"
        "}")
        .arg(m_pal.zoomBg.name())
        .arg(m_pal.zoomBorder.name())
        .arg(m_pal.zoomText.name());

    if (m_zoomOutBtn)  m_zoomOutBtn->setStyleSheet(btnStyle);
    if (m_zoomInBtn)   m_zoomInBtn->setStyleSheet(btnStyle);
    if (m_zoomResetBtn) m_zoomResetBtn->setStyleSheet(btnStyle);
    if (m_zoomLabel)   m_zoomLabel->setStyleSheet(labelStyle);
}

void MemoryView::positionZoomControls() {
    if (!m_zoomOutBtn || !m_zoomInBtn || !m_zoomResetBtn || !m_zoomLabel)
        return;

    int margin = 10;
    int btnSize = 28;
    int labelW = 48;
    int spacing = 4;

    int totalW = btnSize + spacing + labelW + spacing + btnSize + spacing + btnSize;
    int startX = width() - totalW - margin;
    int y = height() - btnSize - margin;

    m_zoomOutBtn->setGeometry(startX, y, btnSize, btnSize);
    m_zoomLabel->setGeometry(startX + btnSize + spacing, y, labelW, btnSize);
    m_zoomResetBtn->setGeometry(startX + btnSize + spacing + labelW + spacing, y, btnSize, btnSize);
    m_zoomInBtn->setGeometry(startX + btnSize + spacing + labelW + spacing + btnSize + spacing, y, btnSize, btnSize);

    m_zoomOutBtn->raise();
    m_zoomInBtn->raise();
    m_zoomResetBtn->raise();
    m_zoomLabel->raise();
}

void MemoryView::updateZoomLabel() {
    if (m_zoomLabel) {
        m_zoomLabel->setText(QStringLiteral("%1%").arg(qRound(m_scale * 100)));
    }
}

void MemoryView::zoomIn() {
    qreal newScale = m_scale * 1.2;
    if (newScale > 5.0) newScale = 5.0;
    qreal factor = newScale / m_scale;
    scale(factor, factor);
    m_scale = newScale;
    updateZoomLabel();
}

void MemoryView::zoomOut() {
    qreal newScale = m_scale / 1.2;
    if (newScale < 0.2) newScale = 0.2;
    qreal factor = newScale / m_scale;
    scale(factor, factor);
    m_scale = newScale;
    updateZoomLabel();
}

void MemoryView::zoomReset() {
    qreal factor = 1.0 / m_scale;
    scale(factor, factor);
    m_scale = 1.0;
    updateZoomLabel();
}

void MemoryView::wheelEvent(QWheelEvent *event) {
    if (event->modifiers() & Qt::ControlModifier) {
        QPoint numDegrees = event->angleDelta() / 8;
        QPoint numSteps = numDegrees / 15;
        int step = numSteps.y();

        if (step > 0) {
            qreal newScale = m_scale * 1.1;
            if (newScale > 5.0) newScale = 5.0;
            qreal factor = newScale / m_scale;
            scale(factor, factor);
            m_scale = newScale;
        } else if (step < 0) {
            qreal newScale = m_scale / 1.1;
            if (newScale < 0.2) newScale = 0.2;
            qreal factor = newScale / m_scale;
            scale(factor, factor);
            m_scale = newScale;
        }
        updateZoomLabel();
        event->accept();
    } else {
        QGraphicsView::wheelEvent(event);
    }
}

void MemoryView::resizeEvent(QResizeEvent *event) {
    QGraphicsView::resizeEvent(event);
    positionZoomControls();
}

void MemoryView::exportToImage(const QString &filePath) {
    QPixmap pixmap(m_scene->sceneRect().size().toSize());
    pixmap.fill(Qt::transparent);
    QPainter painter(&pixmap);
    painter.setRenderHint(QPainter::Antialiasing);
    m_scene->render(&painter);
    pixmap.save(filePath);
}


// 测量辅助函数
QSizeF MemoryView::measure(const QString &text, const QFont &font) const {
    QFontMetrics fm(font);
    QStringList lines = text.split('\n');
    qreal maxW = 0;
    for (const auto &line : lines) {
        qreal lw = fm.horizontalAdvance(line);
        if (lw > maxW) maxW = lw;
    }
    qreal h = lines.size() * (fm.height() + 2);
    return QSizeF(maxW, h);
}

QString MemoryView::elide(const QString &text, const QFont &font, qreal maxW) const {
    QFontMetrics fm(font);
    return fm.elidedText(text, Qt::ElideRight, static_cast<int>(maxW));
}


// 公共 API
void MemoryView::visualize(const ParseResult &result) {
    m_currentResult = result;
    clearScene();

    if (result.objects.isEmpty()) {
        addLabel(
            QString::fromUtf8("请输入包含对象实例化的C++代码"),
            MARGIN, 50, m_pal.inkMedium, 14, false);
        addLabel(
            QString::fromUtf8("例如: Animal a;  或  Animal *p = new Animal();"),
            MARGIN, 80, m_pal.inkLight, 10, false);
        refreshScrollbars();
        return;
    }

    // 区分栈对象和堆对象
    QVector<ObjectInstance> stackObjs, heapObjs;
    for (const auto &obj : result.objects) {
        if (obj.allocType == AllocType::Stack)
            stackObjs.append(obj);
        else
            heapObjs.append(obj);
    }

    // 测量内容以动态确定列宽
    QFont hdrFont; hdrFont.setPointSize(10); hdrFont.setBold(true);
    QFont memFont; memFont.setPointSize(9); memFont.setBold(false);
    QFont vptrFont; vptrFont.setPointSize(9); vptrFont.setBold(true);
    QFont vtFont; vtFont.setPointSize(8); vtFont.setBold(false);

    qreal colW = 360.0;

    auto measureObjWidth = [&](const QVector<ObjectInstance> &objs) -> qreal {
        qreal mw = 300.0;
        for (const auto &obj : objs) {
            const ClassInfo *ci = nullptr;
            for (const auto &c : result.classes)
                if (c.name == obj.className) { ci = &c; break; }
            if (!ci) continue;

            QString hdr = QStringLiteral("%1 %2").arg(obj.className, obj.name);
            mw = qMax(mw, measure(hdr, hdrFont).width() + 60);

            MemRowList rows;
            collectMemRows(*ci, result.classes, 0, rows);

            for (const auto &row : rows) {
                QString label;
                switch (row.type) {
                case MemRow::BaseHeader:
                    label = row.label;
                    mw = qMax(mw, measure(label, hdrFont).width() + 60);
                    break;
                case MemRow::Vptr:
                    label = QStringLiteral("[+%1] vptr  (%2B)")
                        .arg(row.offset, 3).arg(row.size);
                    mw = qMax(mw, measure(label, vptrFont).width() + 60);
                    break;
                case MemRow::Member:
                    label = QStringLiteral("[+%1] %2  (%3B)")
                        .arg(row.offset, 3).arg(row.label).arg(row.size);
                    mw = qMax(mw, measure(label, memFont).width() + 60);
                    break;
                case MemRow::Padding:
                    label = QStringLiteral("[padding %1B]").arg(row.size);
                    mw = qMax(mw, measure(label, memFont).width() + 60);
                    break;
                }
            }

            for (const auto &vf : ci->virtualFuncs) {
                QString es = QStringLiteral("[%1] &%2::%3")
                    .arg(vf.vtableIndex).arg(vf.className, vf.name);
                mw = qMax(mw, measure(es, vtFont).width() + 60);
            }
        }
        return mw;
    };

    qreal stackW = stackObjs.isEmpty() ? 0 : measureObjWidth(stackObjs);
    qreal heapW  = heapObjs.isEmpty()  ? 0 : measureObjWidth(heapObjs);
    colW = qMin(qMax(qMax(stackW, heapW), 360.0), MAX_COL_W);

    qreal leftX  = MARGIN;
    qreal rightX = MARGIN + colW + 170;  // 列间距
    qreal rightMargin = 150;  // 堆列右侧空间，用于指针卡片
    qreal startY = 50;

    auto calcDetailHeight = [&](const ClassInfo &ci) -> qreal {
        MemRowList rows;
        collectMemRows(ci, result.classes, 0, rows);
        int numRows = rows.size();
        int vtableExtra = 0;
        for (const auto &row : rows) {
            if (row.type == MemRow::Vptr && row.offset == 0
                && !ci.virtualFuncs.isEmpty()) {
                vtableExtra = ci.virtualFuncs.size() * 20 + 20;
                break;
            }
        }
        if (numRows == 0 && !ci.hasVirtual)
            numRows = 1;
        return numRows * (ROW_H + 2.0) + vtableExtra + 24.0;
    };

    auto calcColumnHeight = [&](const QVector<ObjectInstance> &objs) -> qreal {
        qreal h = 50;
        for (const auto &obj : objs) {
            const ClassInfo *ci = nullptr;
            for (const auto &c : result.classes)
                if (c.name == obj.className) { ci = &c; break; }
            if (!ci) continue;
            h += 40 + calcDetailHeight(*ci) + 62;
        }
        return h;
    };

    qreal stackH = stackObjs.isEmpty() ? 0 : calcColumnHeight(stackObjs);
    qreal heapH  = heapObjs.isEmpty()  ? 0 : calcColumnHeight(heapObjs);
    qreal totalH = qMax(startY + qMax(stackH, heapH) + 100, 600.0);
    qreal sceneW = qMax(rightX + colW + rightMargin + MARGIN, 1600.0);
    // 内存最右列右边缘，用于 What-If 横幅对齐
    m_lastContentRight = heapObjs.isEmpty()
        ? (stackObjs.isEmpty() ? MARGIN + 360.0 : leftX + colW)
        : rightX + colW;
    m_scene->setSceneRect(0, 0, sceneW, totalH);

    if (!stackObjs.isEmpty())
        drawStackColumn(stackObjs, result.classes, leftX, startY, colW);
    if (!heapObjs.isEmpty())
        drawHeapColumn(heapObjs, result.classes, rightX, startY, colW);

    refreshScrollbars();
}

void MemoryView::setAnimProgress(qreal p) {
    m_animProgress = p;
}


// 场景辅助函数
void MemoryView::clearScene() {
    m_drawParent = nullptr;
    m_aiPulseOverlays.clear();
    m_scene->clear();
    m_stepInfoBar = nullptr;
    m_stepInfoText = nullptr;
}

void MemoryView::refreshScrollbars() {
    horizontalScrollBar()->setValue(0);
    verticalScrollBar()->setValue(0);
    update();
    viewport()->update();
}


// 绘制原语
void MemoryView::addInkRect(qreal x, qreal y, qreal w, qreal h,
                             const QColor &border, int borderW,
                             const QColor &fill) {
    QColor bleedC(border.red(), border.green(), border.blue(),
                  border.alpha() / 2);
    QPen bleedPen(bleedC, borderW + 1.5, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin);
    QPen sharpPen(border, borderW, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin);

    if (m_drawParent) {
        qreal relX = x - m_drawParent->scenePos().x();
        qreal relY = y - m_drawParent->scenePos().y();
        auto *r1 = new QGraphicsRectItem(0, 0, w + 1, h + 1, m_drawParent);
        r1->setPos(relX - 0.5, relY - 0.5);
        r1->setPen(bleedPen);
        r1->setBrush(QBrush(fill));
        auto *r2 = new QGraphicsRectItem(0, 0, w, h, m_drawParent);
        r2->setPos(relX, relY);
        r2->setPen(sharpPen);
        r2->setBrush(Qt::NoBrush);
    } else {
        m_scene->addRect(x - 0.5, y - 0.5, w + 1, h + 1, bleedPen, QBrush(fill));
        m_scene->addRect(x, y, w, h, sharpPen, Qt::NoBrush);
    }
}

QGraphicsTextItem* MemoryView::addLabel(
    const QString &text, qreal x, qreal y,
    const QColor &color, int pt, bool bold)
{
    QGraphicsTextItem *item;
    if (m_drawParent) {
        qreal relX = x - m_drawParent->scenePos().x();
        qreal relY = y - m_drawParent->scenePos().y();
        item = new QGraphicsTextItem(text, m_drawParent);
        item->setPos(relX, relY);
    } else {
        item = m_scene->addText(text);
        item->setPos(x, y);
    }
    item->setDefaultTextColor(color);
    QFont f = item->font();
    f.setPointSize(pt);
    f.setBold(bold);
    item->setFont(f);
    item->setZValue(3);
    return item;
}

void MemoryView::addHLine(qreal x, qreal y, qreal w,
                           const QColor &color, qreal width) {
    QPen pen(color, width, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin);
    if (m_drawParent) {
        qreal relX = x - m_drawParent->scenePos().x();
        qreal relY = y - m_drawParent->scenePos().y();
        auto *line = new QGraphicsLineItem(relX, relY, relX + w, relY,
                                           m_drawParent);
        line->setPen(pen);
    } else {
        m_scene->addLine(x, y, x + w, y, pen);
    }
}


// 父级感知辅助函数
QGraphicsRectItem* MemoryView::addRectToParent(qreal x, qreal y, qreal w, qreal h,
                                  const QPen &pen, const QBrush &brush)
{
    QGraphicsRectItem *item = nullptr;
    if (m_drawParent) {
        qreal relX = x - m_drawParent->scenePos().x();
        qreal relY = y - m_drawParent->scenePos().y();
        item = new QGraphicsRectItem(0, 0, w, h, m_drawParent);
        item->setPos(relX, relY);
        item->setPen(pen);
        item->setBrush(brush);
    } else {
        item = m_scene->addRect(x, y, w, h, pen, brush);
    }
    return item;
}

QGraphicsLineItem* MemoryView::addLineToParent(qreal x1, qreal y1, qreal x2, qreal y2,
                                  const QPen &pen)
{
    QGraphicsLineItem *item = nullptr;
    if (m_drawParent) {
        qreal relX1 = x1 - m_drawParent->scenePos().x();
        qreal relY1 = y1 - m_drawParent->scenePos().y();
        qreal relX2 = x2 - m_drawParent->scenePos().x();
        qreal relY2 = y2 - m_drawParent->scenePos().y();
        item = new QGraphicsLineItem(relX1, relY1, relX2, relY2,
                                           m_drawParent);
        item->setPen(pen);
    } else {
        item = m_scene->addLine(x1, y1, x2, y2, pen);
    }
    return item;
}


// 装饰元素
void MemoryView::drawMountainFooter(qreal bottomY, qreal width) {
    QPainterPath path;
    qreal baseY = bottomY + 40;
    path.moveTo(0, baseY);
    struct Peak { qreal x; qreal y; };
    QVector<Peak> peaks = {
        {width * 0.05, baseY - 38}, {width * 0.15, baseY - 22},
        {width * 0.25, baseY - 48}, {width * 0.35, baseY - 18},
        {width * 0.48, baseY - 35}, {width * 0.60, baseY - 25},
        {width * 0.72, baseY - 42}, {width * 0.85, baseY - 20},
    };
    for (const auto &p : peaks) path.lineTo(p.x, p.y);
    path.lineTo(width, baseY);
    path.closeSubpath();
    m_scene->addPath(path, Qt::NoPen,
        QBrush(QColor(m_pal.inkFaint.red(), m_pal.inkFaint.green(),
                       m_pal.inkFaint.blue(), 70)));

    QPainterPath path2;
    path2.moveTo(0, baseY);
    QVector<Peak> peaks2 = {
        {width * 0.08, baseY - 28}, {width * 0.20, baseY - 42},
        {width * 0.32, baseY - 20}, {width * 0.45, baseY - 32},
        {width * 0.58, baseY - 22}, {width * 0.70, baseY - 38},
        {width * 0.80, baseY - 25},
    };
    for (const auto &p : peaks2) path2.lineTo(p.x, p.y);
    path2.lineTo(width, baseY);
    path2.closeSubpath();
    m_scene->addPath(path2, Qt::NoPen,
        QBrush(QColor(m_pal.inkLight.red(), m_pal.inkLight.green(),
                       m_pal.inkLight.blue(), 60)));
}

void MemoryView::drawCloudSeparator(qreal x, qreal y, qreal w) {
    for (qreal cx = x + 40; cx < x + w - 40; cx += 70) {
        m_scene->addEllipse(cx - 35, y - 5, 70, 10,
            Qt::NoPen, QBrush(QColor(m_pal.inkFaint.red(), m_pal.inkFaint.green(),
                                      m_pal.inkFaint.blue(), 70)));
    }
}


// 栈列
void MemoryView::drawStackColumn(
    const QVector<ObjectInstance> &objs,
    const QVector<ClassInfo> &classes,
    qreal x, qreal y, qreal w)
{
    addLabel(QString::fromUtf8("栈内存 Stack"),
             x, y - 4, m_pal.inkDense, 12, true);
    addLabel(QString::fromUtf8("自动管理生命周期"),
             x + 24, y + 18, m_pal.inkLight, 8, false);

    y += 40;
    addHLine(x, y, w, m_pal.inkMedium, 1.0);
    y += 18;

    QFont hdrFont; hdrFont.setPointSize(10); hdrFont.setBold(true);

    for (const auto &obj : objs) {
        const ClassInfo *ci = nullptr;
        for (const auto &c : classes)
            if (c.name == obj.className) { ci = &c; break; }
        if (!ci) continue;

        qreal objStartY = y;

        // 计算对象总高度
        MemRowList rows;
        collectMemRows(*ci, classes, 0, rows);
        int numRows = rows.size();
        int vtableExtra = 0;
        for (const auto &row : rows) {
            if (row.type == MemRow::Vptr && row.offset == 0
                && !ci->virtualFuncs.isEmpty()) {
                vtableExtra = ci->virtualFuncs.size() * 20 + 20;
                break;
            }
        }
        if (numRows == 0 && !ci->hasVirtual) numRows = 1;
        qreal detailH = numRows * (ROW_H + 2.0) + vtableExtra + 24.0;
        qreal totalObjH = 24.0 + detailH + 14.0 + 24.0;

        // 创建可拖拽的 NodeItem 包装器
        auto *node = new NodeItem(w, totalObjH);
        node->setPos(x, objStartY);
        tagItem(node,
                QStringLiteral("object:%1 class:%2 stack").arg(obj.name, obj.className),
                QStringLiteral("object"),
                QString::fromUtf8("用户正在询问栈对象 %1（动态类型 %2，地址 0x%3，大小 %4B）的整体内存块。")
                    .arg(obj.name, obj.className)
                    .arg(obj.address, 4, 16, QChar('0'))
                    .arg(obj.size));
        m_scene->addItem(node);
        m_drawParent = node;

        // 绘制头部
        QString hdr = QStringLiteral("%1 %2").arg(obj.className, obj.name);
        QString addrStr = QStringLiteral("@ 0x%1 [%2B]")
            .arg(obj.address, 4, 16, QChar('0')).arg(obj.size);
        QSizeF hdrSz = measure(hdr, hdrFont);
        qreal maxHdrW = w - 170;
        if (hdrSz.width() > maxHdrW) {
            hdr = elide(hdr, hdrFont, maxHdrW);
        }
        addLabel(hdr, x + 8, y, m_pal.inkDense, 10, true);
        addLabel(addrStr, x + w - 145, y, m_pal.inkLight, 8, false);
        y += 24;

        // 绘制详情
        y += drawObjectDetail(obj, *ci, classes, x + 6, y, w - 12,
                             -1, -1, obj.viewers);
        y += 14;
        y += 24;

        // 高亮新创建的对象
        if (m_highlightedObjects.contains(obj.name)) {
            qreal objH = y - objStartY;
            addRectToParent(x - 4, objStartY - 4, w + 8, objH + 8,
                QPen(m_pal.cinnabar, 2, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin),
                Qt::NoBrush);
        }

        // 解除父级绑定
        m_drawParent = nullptr;
    }
}


// 堆列
void MemoryView::drawHeapColumn(
    const QVector<ObjectInstance> &objs,
    const QVector<ClassInfo> &classes,
    qreal x, qreal y, qreal w)
{
    addLabel(QString::fromUtf8("堆内存 Heap"),
             x, y - 4, m_pal.inkDense, 12, true);
    addLabel(QString::fromUtf8("手动管理 new/delete"),
             x + 24, y + 18, m_pal.inkLight, 8, false);

    y += 40;
    addHLine(x, y, w, m_pal.inkMedium, 1.0);
    y += 18;

    QFont hdrFont; hdrFont.setPointSize(10); hdrFont.setBold(true);

    for (const auto &obj : objs) {
        const ClassInfo *ci = nullptr;
        for (const auto &c : classes)
            if (c.name == obj.className) { ci = &c; break; }
        if (!ci) continue;

        qreal objStartY = y;

        // 构建右侧查看器
        QVector<PtrRefViewer> rightViewers;
        if (!obj.ptrType.isEmpty()) {
            PtrRefViewer primary;
            primary.ptrName = obj.name;
            primary.ptrType = obj.ptrType;
            primary.isReference = false;
            rightViewers.append(primary);
        }
        // 同时包含数据模型中的任何查看器
        for (const auto &v : obj.viewers)
            rightViewers.append(v);

        // 计算对象总高度
        MemRowList rows;
        collectMemRows(*ci, classes, 0, rows);
        int numRows = rows.size();
        int vtableExtra = 0;
        for (const auto &row : rows) {
            if (row.type == MemRow::Vptr && row.offset == 0
                && !ci->virtualFuncs.isEmpty()) {
                vtableExtra = ci->virtualFuncs.size() * 20 + 20;
                break;
            }
        }
        if (numRows == 0 && !ci->hasVirtual) numRows = 1;
        qreal detailH = numRows * (ROW_H + 2.0) + vtableExtra + 24.0;
        qreal totalObjH = 24.0 + detailH + 14.0 + 24.0;

        // 创建可拖拽的NodeItem包装器
        auto *node = new NodeItem(w, totalObjH);
        node->setPos(x, objStartY);
        tagItem(node,
                QStringLiteral("object:%1 class:%2 heap ptr:%3").arg(obj.name, obj.className, obj.ptrType),
                QStringLiteral("object"),
                QString::fromUtf8("用户正在询问堆对象 %1（实际类型 %2，静态指针类型 %3，地址 0x%4，大小 %5B）的整体内存块。")
                    .arg(obj.name, obj.className, obj.ptrType)
                    .arg(obj.address, 4, 16, QChar('0'))
                    .arg(obj.size));
        m_scene->addItem(node);
        m_drawParent = node;

        // "new X()" 头部
        QString hdr = QStringLiteral("new %1()").arg(obj.className);
        QString addrStr = QStringLiteral("@ 0x%1 [%2B]")
            .arg(obj.address, 4, 16, QChar('0')).arg(ci->objectSize);
        QSizeF hdrSz = measure(hdr, hdrFont);
        qreal maxHdrW = w - 170;
        if (hdrSz.width() > maxHdrW) {
            hdr = elide(hdr, hdrFont, maxHdrW);
        }
        addLabel(hdr, x + 8, y, m_pal.inkDense, 10, true);
        addLabel(addrStr, x + w - 145, y, m_pal.inkLight, 8, false);
        y += 24;

        y += drawObjectDetail(obj, *ci, classes, x + 6, y, w - 12,
                             -1, -1, rightViewers);
        y += 14;
        y += 24;

        // 高亮新创建的对象
        if (m_highlightedObjects.contains(obj.name)) {
            qreal objH = y - objStartY;
            addRectToParent(x - 4, objStartY - 4, w + 8, objH + 8,
                QPen(m_pal.cinnabar, 2, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin),
                Qt::NoBrush);
        }

        // 解除父级绑定
        m_drawParent = nullptr;
    }
}


// 对象详情
void MemoryView::collectMemRows(const ClassInfo &ci,
                                 const QVector<ClassInfo> &allClasses,
                                 int baseOffset, MemRowList &rows) {
    int offset = baseOffset;

    // 首先处理非虚基类
    for (const auto &base : ci.baseClasses) {
        if (base.isVirtual) continue;
        const ClassInfo *baseCi = nullptr;
        for (const auto &c : allClasses) {
            if (c.name == base.baseName) { baseCi = &c; break; }
        }
        if (!baseCi) continue;

        MemRow header;
        header.label = QStringLiteral("Base: %1").arg(baseCi->name);
        header.offset = offset;
        header.size = baseCi->objectSize;
        header.type = MemRow::BaseHeader;
        rows.append(header);

        collectMemRows(*baseCi, allClasses, offset, rows);
        offset += baseCi->objectSize;
    }

    // 自己的vptr
    if (ci.hasOwnVptr) {
        MemRow vr;
        vr.label = QStringLiteral("vptr");
        vr.offset = offset;
        vr.size = 8;
        vr.type = MemRow::Vptr;
        rows.append(vr);
        offset += 8;
    }

    // 自己的成员
    for (int mi = 0; mi < ci.memberVars.size(); ++mi) {
        const auto &mv = ci.memberVars[mi];
        int absOffset = baseOffset + mv.offset;

        if (absOffset > offset) {
            int pad = absOffset - offset;
            if (pad > 0 && pad < 64) {
                MemRow pr;
                pr.label = QStringLiteral("padding");
                pr.offset = offset;
                pr.size = pad;
                pr.type = MemRow::Padding;
                rows.append(pr);
            }
        }

        MemRow mr;
        mr.label = QStringLiteral("%1 %2").arg(mv.type, mv.name);
        mr.offset = absOffset;
        mr.size = mv.size;
        mr.type = MemRow::Member;
        rows.append(mr);

        offset = absOffset + mv.size;
    }

    // 尾部填充
    int classEnd = baseOffset + ci.objectSize;
    if (offset < classEnd) {
        int tailPad = classEnd - offset;
        if (tailPad > 0 && tailPad < 64) {
            MemRow pr;
            pr.label = QStringLiteral("padding");
            pr.offset = offset;
            pr.size = tailPad;
            pr.type = MemRow::Padding;
            rows.append(pr);
        }
    }
}

qreal MemoryView::drawObjectDetail(
    const ObjectInstance &obj, const ClassInfo &ci,
    const QVector<ClassInfo> &allClasses,
    qreal x, qreal y, qreal w,
    qreal bracketX, int bracketVisible,
    const QVector<PtrRefViewer> &rightBrackets)
{
    qreal startY = y;
    qreal cy = y;

    QFont vptrFont; vptrFont.setPointSize(9); vptrFont.setBold(true);
    QFont memFont;  memFont.setPointSize(9);  memFont.setBold(false);
    QFont vtFont;   vtFont.setPointSize(8);   vtFont.setBold(false);

    MemRowList rows;
    collectMemRows(ci, allClasses, 0, rows);

    if (rows.isEmpty() && !ci.hasVirtual) {
        addLabel(QString::fromUtf8("(空类, 1B 占位)"),
                 x + 10, cy, m_pal.inkLight, 8, false);
        cy += ROW_H;
    }

    int expectedOff = 0;
    int memberColorIdx = 0;
    bool vtableDrawn = false;

    // 跟踪括号位置
    qreal firstDataY = -1;
    qreal leftBoundaryY = -1;
    bool hasLeftBracket = bracketX > 0 && bracketVisible > 0 && bracketVisible < ci.objectSize;

    // 计算右侧括号可见尺寸
    struct RightBracket {
        qreal bx;         // 括号的 x 位置
        int visibleSize;  // 字节边界
        QString label;
        bool isRef;
        qreal boundaryY;
    };
    QVector<RightBracket> rightBkts;
    qreal rightGap = 8;
    for (int vi = 0; vi < rightBrackets.size(); ++vi) {
        const auto &vw = rightBrackets[vi];
        int vs = ci.objectSize;
        if (vw.ptrType != ci.name) {
            for (const auto &c : allClasses)
                if (c.name == vw.ptrType) { vs = c.objectSize; break; }
        }
        RightBracket rb;
        rb.bx = x + w + rightGap + vi * 22;
        rb.visibleSize = vs;
        rb.label = QStringLiteral("%1 %2%3").arg(vw.ptrType, vw.isReference ? "&" : "*", vw.ptrName);
        rb.isRef = vw.isReference;
        rb.boundaryY = -1;
        rightBkts.append(rb);
    }

    for (int ri = 0; ri < rows.size(); ++ri) {
        const auto &row = rows[ri];

        if (row.offset > expectedOff) {
            int gap = row.offset - expectedOff;
            if (gap > 0 && gap < 64) {
                drawPaddingRow(x, cy, w, gap, &obj, expectedOff);
                cy += ROW_H + 2;
            }
        }

        // 跟踪第一个数据行
        bool isDataRow = (row.type != MemRow::BaseHeader);
        if (isDataRow && firstDataY < 0)
            firstDataY = cy;

        switch (row.type) {
        case MemRow::BaseHeader: {
            expectedOff = row.offset;
            QColor baseHdrBg(m_pal.paper.lightnessF() < 0.5
                ? QColor(0x30, 0x30, 0x30) : QColor(220, 215, 205));
            auto *rowItem = addRectToParent(x, cy, w, ROW_H,
                QPen(m_pal.inkFaint, 0.6), QBrush(baseHdrBg));
            QString baseName = row.label;
            if (baseName.startsWith(QStringLiteral("Base:"), Qt::CaseInsensitive))
                baseName = baseName.mid(5).trimmed();
            tagItem(rowItem,
                    QStringLiteral("object:%1 base:%2 base_class:%3 offset:%4")
                        .arg(obj.name, row.label, baseName).arg(row.offset),
                    QStringLiteral("base"),
                    contextForRow(obj, ci, row));
            addLabel(row.label, x + 10, cy + 3, m_pal.inkMedium, 8, true);
            addLabel(QStringLiteral("(%1B)").arg(row.size),
                     x + w - 60, cy + 3, m_pal.inkLight, 7, false);
            cy += ROW_H + 2;
            break;
        }
        case MemRow::Vptr: {
            auto *rowItem = addRectToParent(x, cy, w, ROW_H,
                QPen(m_pal.inkFaint, 0.8), QBrush(m_pal.vptrBg));
            tagItem(rowItem,
                    QStringLiteral("object:%1 vptr class:%2 offset:%3").arg(obj.name, ci.name).arg(row.offset),
                    QStringLiteral("vptr"),
                    contextForRow(obj, ci, row));
            QString vs = QStringLiteral("[+%1] vptr  (%2B)")
                .arg(row.offset, 3).arg(row.size);
            QSizeF vsSz = measure(vs, vptrFont);
            if (vsSz.width() > w - 20)
                vs = elide(vs, vptrFont, w - 20);
            addLabel(vs, x + 10, cy + 2, m_pal.cinnabar, 9, true);
            cy += ROW_H + 2;

            if (!vtableDrawn && !ci.virtualFuncs.isEmpty()) {
                drawVTableBox(ci, x + 12, cy, w - 24);
                cy += ci.virtualFuncs.size() * 20 + 20;
                vtableDrawn = true;
            }
            break;
        }
        case MemRow::Member: {
            QColor cellBg = (memberColorIdx % 2 == 0) ? m_pal.cellBgA : m_pal.cellBgB;
            memberColorIdx++;
            auto *rowItem = addRectToParent(x, cy, w, ROW_H,
                QPen(m_pal.inkFaint, 0.8), QBrush(cellBg));
            QString memberName = row.label.section(QLatin1Char(' '), -1).trimmed();
            while (memberName.startsWith(QLatin1Char('*')) || memberName.startsWith(QLatin1Char('&')))
                memberName.remove(0, 1);
            tagItem(rowItem,
                    QStringLiteral("object:%1 member:%2 field:%3 class:%4 offset:%5")
                        .arg(obj.name, row.label, memberName, ci.name).arg(row.offset),
                    QStringLiteral("member"),
                    contextForRow(obj, ci, row));
            QString ms = QStringLiteral("[+%1] %2  (%3B)")
                .arg(row.offset, 3).arg(row.label).arg(row.size);
            QSizeF msSz = measure(ms, memFont);
            if (msSz.width() > w - 20)
                ms = elide(ms, memFont, w - 20);
            addLabel(ms, x + 10, cy + 2, m_pal.inkHeavy, 9, false);
            cy += ROW_H + 2;
            break;
        }
        case MemRow::Padding: {
            drawPaddingRow(x, cy, w, row.size, &obj, row.offset);
            cy += ROW_H + 2;
            break;
        }
        }

        if (row.type != MemRow::BaseHeader)
            expectedOff = row.offset + row.size;

        // 检查左括号边界
        if (hasLeftBracket && leftBoundaryY < 0
            && isDataRow && row.offset + row.size >= bracketVisible) {
            leftBoundaryY = cy;
        }

        // 检查右侧括号边界
        for (auto &rb : rightBkts) {
            if (rb.boundaryY < 0 && isDataRow
                && row.offset + row.size >= rb.visibleSize) {
                rb.boundaryY = cy;
            }
        }
    }

    // 绘制左括号
    if (hasLeftBracket && firstDataY > 0) {
        qreal bTop = firstDataY;
        qreal bBot = (leftBoundaryY > 0) ? leftBoundaryY : cy;
        // 顶部横线帽
        addLineToParent(bracketX, bTop, bracketX + 6, bTop,
            QPen(m_pal.sealRed, 1.5, Qt::DashLine));
        // 垂直线
        addLineToParent(bracketX, bTop, bracketX, bBot,
            QPen(m_pal.sealRed, 1.5, Qt::DashLine));
        // 底部横线帽
        addLineToParent(bracketX, bBot, bracketX + 6, bBot,
            QPen(m_pal.sealRed, 1.5, Qt::DashLine));
        // 虚线边界线
        if (leftBoundaryY > 0) {
            addLineToParent(x, leftBoundaryY, x + w, leftBoundaryY,
                QPen(m_pal.sealRed, 1.2, Qt::DashLine));
        }
    }

    // 绘制右侧括号及居中卡片
    for (int vi = 0; vi < rightBkts.size(); ++vi) {
        const auto &rb = rightBkts[vi];
        const auto &vw = rightBrackets[vi];
        if (firstDataY < 0) continue;

        qreal bTop = firstDataY;
        qreal bBot = (rb.boundaryY > 0) ? rb.boundaryY : cy;

        // 虚线垂直括号，帽指向对象方向
        addLineToParent(rb.bx, bTop, rb.bx - 6, bTop,
            QPen(m_pal.sealRed, 1.5, Qt::DashLine));
        addLineToParent(rb.bx, bTop, rb.bx, bBot,
            QPen(m_pal.sealRed, 1.5, Qt::DashLine));
        addLineToParent(rb.bx, bBot, rb.bx - 6, bBot,
            QPen(m_pal.sealRed, 1.5, Qt::DashLine));

        // 边界线
        if (rb.boundaryY > 0) {
            addLineToParent(x, rb.boundaryY, x + w, rb.boundaryY,
                QPen(m_pal.sealRed, 1.2, Qt::DashLine));
        }

        // 卡片在可见范围内垂直居中
        qreal cardW = 118;
        qreal cardH = 36;
        qreal cardX = rb.bx + 6;
        qreal midY = (bTop + bBot) / 2.0;
        qreal cardY = midY - cardH / 2.0;

        QColor cardBg(m_pal.paper.lightnessF() < 0.5
            ? QColor(0x35, 0x35, 0x35) : QColor(238, 232, 222));
        addRectToParent(cardX, cardY, cardW, cardH,
            QPen(m_pal.sealRed, 1.5, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin),
            QBrush(cardBg));

        // 标签：类型 + *名称 或 &名称
        QString cardLabel = QStringLiteral("%1 %2%3")
            .arg(vw.ptrType, vw.isReference ? QStringLiteral("&") : QStringLiteral("*"), vw.ptrName);
        QFont cardFont; cardFont.setPointSize(8); cardFont.setBold(true);
        QSizeF clSz = measure(cardLabel, cardFont);
        if (clSz.width() > cardW - 12)
            cardLabel = elide(cardLabel, cardFont, cardW - 12);
        addLabel(cardLabel, cardX + 8, cardY + 2, m_pal.sealRed, 8, true);

        // 子注释
        QString note = vw.isReference
            ? QString::fromUtf8("引用, 在栈上")
            : QString::fromUtf8("指针, 在栈上");
        if (obj.allocType == AllocType::Heap && !vw.isReference)
            note = QString::fromUtf8("在栈上, 指向此堆");
        addLabel(note, cardX + 8, cardY + 20, m_pal.inkLight, 6, false);
    }

    cy += 2;
    addHLine(x, cy, w, m_pal.inkFaint, 1.0);
    cy += 4;
    addLabel(QStringLiteral("size: %1B  align: %2B")
                 .arg(ci.objectSize).arg(ci.alignment),
             x + 10, cy, m_pal.inkLight, 8, false);

    return cy - startY + 6;
}


// 虚表详情框
void MemoryView::drawVTableBox(const ClassInfo &ci, qreal x, qreal y, qreal w) {
    int n = ci.virtualFuncs.size();
    qreal h = n * 20 + 14;

    QFont vtFont; vtFont.setPointSize(8);
    QFontMetrics vtFm(vtFont);

    qreal neededW = 200.0;
    for (int i = 0; i < n; ++i) {
        const auto &vf = ci.virtualFuncs[i];
        QString entry = QStringLiteral("[%1] &%2::%3").arg(i).arg(vf.className, vf.name);
        if (vf.isDestructor) entry += QStringLiteral(" [dtor]");
        if (vf.isPure) entry += QStringLiteral(" = 0");
        neededW = qMax(neededW, vtFm.horizontalAdvance(entry) + 50.0);
    }
    w = qMax(w, neededW);

    QColor vtFill(m_pal.cinnabar.red(), m_pal.cinnabar.green(),
                  m_pal.cinnabar.blue(),
                  m_pal.paper.lightnessF() < 0.5 ? 30 : 120);
    auto *vtBox = addRectToParent(x, y, w, h,
        QPen(m_pal.cinnabar, 1.0, Qt::DashLine, Qt::RoundCap, Qt::RoundJoin),
        QBrush(vtFill));
    tagItem(vtBox,
            QStringLiteral("vtable:%1 class:%1").arg(ci.name),
            QStringLiteral("vtable"),
            QString::fromUtf8("用户正在询问 %1 的虚表区域。该区域列出 vptr 指向的 virtual function entries，用于运行时动态分派。")
                .arg(ci.name));

    for (int i = 0; i < n; ++i) {
        const auto &vf = ci.virtualFuncs[i];
        QString entry = QStringLiteral("[%1] &%2::%3")
                            .arg(i).arg(vf.className, vf.name);
        if (vf.isDestructor) entry += QStringLiteral(" [dtor]");
        if (vf.isPure) entry += QStringLiteral(" = 0");

        if (vtFm.horizontalAdvance(entry) > w - 20) {
            entry = vtFm.elidedText(entry, Qt::ElideRight, static_cast<int>(w - 20));
        }

        auto *entryLabel = addLabel(entry, x + 10, y + 6 + i * 20, m_pal.cinnabarDark, 8, false);
        tagItem(entryLabel,
                QStringLiteral("vtable:%1 entry:%2 func:%3").arg(ci.name).arg(i).arg(vf.name),
                QStringLiteral("vtable-entry"),
                QString::fromUtf8("用户正在询问 %1 虚表中的第 %2 项：%3::%4。它决定该槽位的动态分派目标。")
                    .arg(ci.name).arg(i).arg(vf.className, vf.name));

        addLineToParent(x - 16, y + 14 + i * 20,
                        x + 4, y + 14 + i * 20,
                        QPen(m_pal.cinnabar, 1.0, Qt::DashLine));
    }
}


// 对齐填充行
QGraphicsRectItem* MemoryView::drawPaddingRow(qreal x, qreal y, qreal w, int bytes,
                                      const ObjectInstance *obj, int offset) {
    auto *padItem = addRectToParent(x, y, w, ROW_H,
        QPen(m_pal.inkFaint, 0.5, Qt::DashLine), QBrush(m_pal.paddingBg));

    if (obj) {
        QString selector = QStringLiteral("object:%1 padding offset:%2 size:%3")
            .arg(obj->name).arg(offset).arg(bytes);
        QString ctx = QString::fromUtf8(
            "用户正在询问对象 %1（类型 %2）中 offset +%3 处的 %4B padding。"
            "这通常由成员变量对齐或对象尾部对齐产生，并不保存有效业务数据。")
            .arg(obj->name, obj->className).arg(offset).arg(bytes);
        tagItem(padItem, selector, QStringLiteral("padding"), ctx);
    }

    QColor hatchColor(m_pal.inkFaint.red(), m_pal.inkFaint.green(),
                      m_pal.inkFaint.blue(), 80);
    QPen hatchPen(hatchColor, 0.3);
    for (qreal px = x; px < x + w; px += 7) {
        addLineToParent(px, y, px + ROW_H, y + ROW_H, hatchPen);
    }

    addLabel(QString::fromUtf8("[padding %1B]").arg(bytes),
             x + 10, y + 3, m_pal.inkLight, 7, false);
    return padItem;
}



// AI 语义标记、反向查询与导航
void MemoryView::tagItem(QGraphicsItem *item, const QString &selector,
                         const QString &kind, const QString &context)
{
    if (!item) return;
    item->setData(ROLE_SELECTOR, selector);
    item->setData(ROLE_KIND, kind);
    item->setData(ROLE_CONTEXT, context);
    item->setToolTip(QStringLiteral("%1\n%2").arg(selector, kind));
}

QString MemoryView::contextForRow(const ObjectInstance &obj, const ClassInfo &ci,
                                  const MemRow &row) const
{
    QString kind;
    switch (row.type) {
    case MemRow::Vptr:       kind = QStringLiteral("vptr"); break;
    case MemRow::Member:     kind = QStringLiteral("member"); break;
    case MemRow::BaseHeader: kind = QStringLiteral("base subobject"); break;
    case MemRow::Padding:    kind = QStringLiteral("padding"); break;
    }

    QString alloc = (obj.allocType == AllocType::Stack)
        ? QString::fromUtf8("栈")
        : QString::fromUtf8("堆");

    if (row.type == MemRow::Vptr) {
        return QString::fromUtf8(
            "用户正在询问 %1对象 %2（动态类型 %3）在 offset +%4 的 vptr。"
            "vptr 通常占 %5B，指向该对象当前动态类型对应的 vtable，是 virtual call 运行时分派的入口。")
            .arg(alloc, obj.name, ci.name).arg(row.offset).arg(row.size);
    }
    if (row.type == MemRow::Padding) {
        return QString::fromUtf8(
            "用户正在询问 %1对象 %2（类型 %3）在 offset +%4 的 padding，大小 %5B。"
            "它通常由成员对齐或尾部补齐产生。")
            .arg(alloc, obj.name, ci.name).arg(row.offset).arg(row.size);
    }
    if (row.type == MemRow::BaseHeader) {
        return QString::fromUtf8(
            "用户正在询问 %1对象 %2（动态类型 %3）的基类子对象 %4，起始 offset +%5，估计大小 %6B。")
            .arg(alloc, obj.name, ci.name, row.label).arg(row.offset).arg(row.size);
    }
    return QString::fromUtf8(
        "用户正在询问 %1对象 %2（类型 %3）中的成员 %4，offset +%5，大小 %6B。")
        .arg(alloc, obj.name, ci.name, row.label).arg(row.offset).arg(row.size);
}

QGraphicsItem* MemoryView::semanticItemAt(const QPoint &viewportPos) const
{
    const auto itemsUnderCursor = items(viewportPos);
    for (QGraphicsItem *item : itemsUnderCursor) {
        QGraphicsItem *cur = item;
        while (cur) {
            if (!cur->data(ROLE_CONTEXT).toString().isEmpty())
                return cur;
            cur = cur->parentItem();
        }
    }
    return nullptr;
}

void MemoryView::contextMenuEvent(QContextMenuEvent *event)
{
    QGraphicsItem *sem = semanticItemAt(event->pos());
    if (!sem) {
        QGraphicsView::contextMenuEvent(event);
        return;
    }

    QString context = sem->data(ROLE_CONTEXT).toString();
    QString selector = sem->data(ROLE_SELECTOR).toString();
    QString kind = sem->data(ROLE_KIND).toString();

    QMenu menu(this);
    QAction *explainAction = menu.addAction(QString::fromUtf8("呼叫 PolySee 解释此区块"));
    QAction *highlightAction = menu.addAction(QString::fromUtf8("定位 / 闪烁此区块"));
    QAction *chosen = menu.exec(event->globalPos());

    if (chosen == explainAction) {
        QString question = QString::fromUtf8("解释我右键选中的内存区块：%1。请结合当前代码说明它为什么出现在这里，以及常见误解是什么。")
            .arg(selector);
        emit explainElementRequested(question,
            QString::fromUtf8("【可视化元素上下文】\nselector: %1\nkind: %2\n%3")
                .arg(selector, kind, context));
        event->accept();
        return;
    }
    if (chosen == highlightAction) {
        focusAndPulse(selector);
        emit focusElementRequested(selector, context);
        event->accept();
        return;
    }

    QGraphicsView::contextMenuEvent(event);
}

void MemoryView::mousePressEvent(QMouseEvent *event)
{
    if (event->button() == Qt::LeftButton) {
        QGraphicsItem *sem = semanticItemAt(event->pos());
        if (sem) {
            QString selector = sem->data(ROLE_SELECTOR).toString();
            QString context = sem->data(ROLE_CONTEXT).toString();
            if (!selector.isEmpty()) {
                focusAndPulse(selector);
                emit focusElementRequested(selector, context);
            }
        }
    }
    QGraphicsView::mousePressEvent(event);
}

bool MemoryView::focusAndPulse(const QString &selector)
{
    QString needle = selector.trimmed().toLower();
    if (needle.isEmpty()) return false;

    for (auto *overlay : m_aiPulseOverlays) {
        if (overlay && overlay->scene())
            overlay->scene()->removeItem(overlay);
        delete overlay;
    }
    m_aiPulseOverlays.clear();

    QVector<QGraphicsItem*> matches;
    const auto all = m_scene->items();
    for (QGraphicsItem *item : all) {
        QString semantic = item->data(ROLE_SELECTOR).toString().toLower();
        QString context = item->data(ROLE_CONTEXT).toString().toLower();
        QString kind = item->data(ROLE_KIND).toString().toLower();
        if (semantic.isEmpty() && context.isEmpty()) continue;

        bool ok = semantic.contains(needle) || context.contains(needle) || kind == needle;
        if (!ok && needle.contains('.')) {
            QStringList parts = needle.split('.', Qt::SkipEmptyParts);
            ok = true;
            for (const QString &part : parts) {
                if (!semantic.contains(part) && !context.contains(part)) {
                    ok = false;
                    break;
                }
            }
        }
        if (!ok && needle.contains('/')) {
            QStringList parts = needle.split('/', Qt::SkipEmptyParts);
            ok = true;
            for (const QString &part : parts) {
                if (!semantic.contains(part) && !context.contains(part)) {
                    ok = false;
                    break;
                }
            }
        }
        if (ok) matches.append(item);
    }

    if (matches.isEmpty())
        return false;

    QGraphicsItem *first = matches.first();
    centerOn(first);

    int count = 0;
    for (QGraphicsItem *item : matches) {
        if (count++ >= 8) break;
        QRectF r = item->sceneBoundingRect().adjusted(-6, -6, 6, 6);
        auto *box = m_scene->addRect(r, QPen(QColor(220, 40, 30), 3, Qt::SolidLine), Qt::NoBrush);
        box->setZValue(10000);
        m_aiPulseOverlays.append(box);
    }

    auto *timer = new QTimer(this);
    timer->setInterval(180);
    int *ticks = new int(0);
    connect(timer, &QTimer::timeout, this, [this, timer, ticks]() {
        ++(*ticks);
        bool visible = ((*ticks) % 2) == 0;
        for (auto *box : m_aiPulseOverlays)
            if (box) box->setVisible(visible);
        if (*ticks >= 12) {
            for (auto *box : m_aiPulseOverlays) {
                if (box && box->scene()) box->scene()->removeItem(box);
                delete box;
            }
            m_aiPulseOverlays.clear();
            timer->stop();
            timer->deleteLater();
            delete ticks;
        }
    });
    timer->start();
    return true;
}

void MemoryView::addWhatIfBanner(const QString &title, const QString &note)
{
    QString safeTitle = title.isEmpty() ? QString::fromUtf8("What-If 平行时空快照") : title;
    QString safeNote = note;
    if (safeNote.length() > 160)
        safeNote = safeNote.left(157) + QStringLiteral("...");

    qreal w = m_lastContentRight - MARGIN;
    qreal h = safeNote.isEmpty() ? 46.0 : 70.0;
    QColor bg(m_pal.cinnabar.red(), m_pal.cinnabar.green(), m_pal.cinnabar.blue(),
              m_pal.paper.lightnessF() < 0.5 ? 55 : 38);
    auto *bar = m_scene->addRect(MARGIN, 8, w, h,
        QPen(m_pal.cinnabar, 1.2, Qt::DashLine, Qt::RoundCap, Qt::RoundJoin),
        QBrush(bg));
    bar->setZValue(9999);
    auto *t = addLabel(safeTitle, MARGIN + 14, 15, m_pal.inkDense, 11, true);
    t->setZValue(10000);
    if (!safeNote.isEmpty()) {
        auto *n = addLabel(safeNote, MARGIN + 14, 40, m_pal.inkMedium, 9, false);
        n->setZValue(10000);
    }
}

void MemoryView::visualizeWhatIf(const ParseResult &hypotheticalResult,
                                 const QString &title,
                                 const QString &note)
{
    visualize(hypotheticalResult);

    // 将内容下移为横幅腾出空间
    QString safeNote = note;
    if (safeNote.length() > 160)
        safeNote = safeNote.left(157) + QStringLiteral("...");
    qreal bannerH = safeNote.isEmpty() ? 46.0 : 70.0;
    qreal shiftY = bannerH + 8;

    const auto allItems = m_scene->items();
    for (auto *item : allItems) {
        if (item->parentItem() == nullptr)
            item->moveBy(0, shiftY);
    }

    QRectF sr = m_scene->sceneRect();
    m_scene->setSceneRect(0, 0, sr.width(), sr.height() + shiftY);

    addWhatIfBanner(title, note);
}


// 逐步可视化
void MemoryView::visualizeStep(const ExecutionStep &step, const ParseResult &fullResult) {
    m_currentResult = fullResult;
    clearScene();
    m_highlightedObjects = step.newlyCreatedObjects;

    // 过滤对象，仅显示活跃的
    QVector<ObjectInstance> filteredObjs;
    for (const auto &obj : fullResult.objects) {
        if (step.activeObjectNames.contains(obj.name))
            filteredObjs.append(obj);
    }

    // 过滤查看器
    int stepEnd = step.stmtEndPos;
    for (auto &obj : filteredObjs) {
        QVector<PtrRefViewer> activeViewers;
        for (const auto &v : obj.viewers) {
            if (v.startPos == 0 || v.startPos < stepEnd)
                activeViewers.append(v);
        }
        obj.viewers = activeViewers;
    }

    if (filteredObjs.isEmpty()) {
        addLabel(QString::fromUtf8("此步骤没有活跃对象"),
                 MARGIN, 100, m_pal.inkMedium, 12, false);
        if (!step.codeSnippet.isEmpty()) {
            addLabel(step.codeSnippet,
                     MARGIN, 130, m_pal.inkLight, 10, false);
        }
        refreshScrollbars();
        return;
    }

    // 区分栈对象和堆对象
    QVector<ObjectInstance> stackObjs, heapObjs;
    for (const auto &obj : filteredObjs) {
        if (obj.allocType == AllocType::Stack)
            stackObjs.append(obj);
        else
            heapObjs.append(obj);
    }

    // 测量内容以动态确定列宽
    QFont hdrFont; hdrFont.setPointSize(10); hdrFont.setBold(true);
    QFont memFont; memFont.setPointSize(9); memFont.setBold(false);
    QFont vptrFont; vptrFont.setPointSize(9); vptrFont.setBold(true);
    QFont vtFont; vtFont.setPointSize(8); vtFont.setBold(false);

    qreal colW = 360.0;

    auto measureObjWidth = [&](const QVector<ObjectInstance> &objs) -> qreal {
        qreal mw = 300.0;
        for (const auto &obj : objs) {
            const ClassInfo *ci = nullptr;
            for (const auto &c : fullResult.classes)
                if (c.name == obj.className) { ci = &c; break; }
            if (!ci) continue;

            QString hdr = QStringLiteral("%1 %2").arg(obj.className, obj.name);
            mw = qMax(mw, measure(hdr, hdrFont).width() + 60);

            MemRowList rows;
            collectMemRows(*ci, fullResult.classes, 0, rows);

            for (const auto &row : rows) {
                QString label;
                switch (row.type) {
                case MemRow::BaseHeader:
                    label = row.label;
                    mw = qMax(mw, measure(label, hdrFont).width() + 60);
                    break;
                case MemRow::Vptr:
                    label = QStringLiteral("[+%1] vptr  (%2B)")
                        .arg(row.offset, 3).arg(row.size);
                    mw = qMax(mw, measure(label, vptrFont).width() + 60);
                    break;
                case MemRow::Member:
                    label = QStringLiteral("[+%1] %2  (%3B)")
                        .arg(row.offset, 3).arg(row.label).arg(row.size);
                    mw = qMax(mw, measure(label, memFont).width() + 60);
                    break;
                case MemRow::Padding:
                    label = QStringLiteral("[padding %1B]").arg(row.size);
                    mw = qMax(mw, measure(label, memFont).width() + 60);
                    break;
                }
            }

            for (const auto &vf : ci->virtualFuncs) {
                QString es = QStringLiteral("[%1] &%2::%3")
                    .arg(vf.vtableIndex).arg(vf.className, vf.name);
                mw = qMax(mw, measure(es, vtFont).width() + 60);
            }
        }
        return mw;
    };

    qreal stackW = stackObjs.isEmpty() ? 0 : measureObjWidth(stackObjs);
    qreal heapW  = heapObjs.isEmpty()  ? 0 : measureObjWidth(heapObjs);
    colW = qMin(qMax(qMax(stackW, heapW), 360.0), MAX_COL_W);

    qreal leftX  = MARGIN;
    qreal rightX = MARGIN + colW + 170;
    qreal rightMargin = 150;

    auto calcDetailHeight = [&](const ClassInfo &ci) -> qreal {
        MemRowList rows;
        collectMemRows(ci, fullResult.classes, 0, rows);
        int numRows = rows.size();
        int vtableExtra = 0;
        for (const auto &row : rows) {
            if (row.type == MemRow::Vptr && row.offset == 0
                && !ci.virtualFuncs.isEmpty()) {
                vtableExtra = ci.virtualFuncs.size() * 20 + 20;
                break;
            }
        }
        if (numRows == 0 && !ci.hasVirtual)
            numRows = 1;
        return numRows * (ROW_H + 2.0) + vtableExtra + 24.0;
    };

    auto calcColumnHeight = [&](const QVector<ObjectInstance> &objs) -> qreal {
        qreal h = 50;
        for (const auto &obj : objs) {
            const ClassInfo *ci = nullptr;
            for (const auto &c : fullResult.classes)
                if (c.name == obj.className) { ci = &c; break; }
            if (!ci) continue;
            h += 40 + calcDetailHeight(*ci) + 62;
        }
        return h;
    };

    // 构建信息栏
    int totalSteps = fullResult.executionTrace.totalSteps();
    QString infoLine1 = QStringLiteral("Step %1/%2: %3")
        .arg(step.stepIndex + 1).arg(totalSteps).arg(step.description);

    QFont infoFont; infoFont.setPointSize(11); infoFont.setBold(true);
    QFont codeFont; codeFont.setPointSize(9); codeFont.setBold(false);
    QSizeF line1Size = measure(infoLine1, infoFont);
    QSizeF line2Size = step.codeSnippet.isEmpty() ? QSizeF(0, 0) : measure(step.codeSnippet, codeFont);

    qreal infoBarH = 16 + line1Size.height() + (step.codeSnippet.isEmpty() ? 0 : 8 + line2Size.height()) + 12;
    qreal infoBarW = qMax(line1Size.width(), line2Size.width()) + 24;

    // 信息栏背景
    QColor infoBg(m_pal.cinnabar.red(), m_pal.cinnabar.green(),
                  m_pal.cinnabar.blue(), m_pal.paper.lightnessF() < 0.5 ? 45 : 30);
    m_stepInfoBar = m_scene->addRect(MARGIN, 8, infoBarW, infoBarH,
        QPen(m_pal.cinnabar, 1.0, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin),
        QBrush(infoBg));

    qreal textY = 14;
    m_stepInfoText = addLabel(infoLine1, MARGIN + 12, textY, m_pal.inkDense, 11, true);
    textY += line1Size.height() + 4;
    if (!step.codeSnippet.isEmpty()) {
        addLabel(step.codeSnippet, MARGIN + 12, textY, m_pal.inkMedium, 9, false);
    }

    qreal startY = 20 + infoBarH;
    qreal stackH = stackObjs.isEmpty() ? 0 : calcColumnHeight(stackObjs);
    qreal heapH  = heapObjs.isEmpty()  ? 0 : calcColumnHeight(heapObjs);
    qreal totalH = qMax(startY + qMax(stackH, heapH) + 100, 600.0);
    qreal sceneW = qMax(qMax(rightX + colW + rightMargin + MARGIN, infoBarW + 2 * MARGIN), 1600.0);
    m_scene->setSceneRect(0, 0, sceneW, totalH);

    if (!stackObjs.isEmpty())
        drawStackColumn(stackObjs, fullResult.classes, leftX, startY, colW);
    if (!heapObjs.isEmpty())
        drawHeapColumn(heapObjs, fullResult.classes, rightX, startY, colW);

    refreshScrollbars();
}

void MemoryView::highlightNewlyCreatedObjects(const QStringList &objectNames) {
    m_highlightedObjects = objectNames;
}

void MemoryView::clearStepHighlight() {
    m_highlightedObjects.clear();
    if (!m_currentResult.classes.isEmpty() || !m_currentResult.objects.isEmpty()) {
        clearScene();
        visualize(m_currentResult);
    }
}
