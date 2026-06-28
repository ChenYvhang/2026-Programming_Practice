#include "visualizer/polymorphismview.h"
#include "visualizer/graphitems.h"
#include <QGraphicsRectItem>
#include <QGraphicsTextItem>
#include <QGraphicsLineItem>
#include <QGraphicsPolygonItem>
#include <QGraphicsPathItem>
#include <QGraphicsOpacityEffect>
#include <QPen>
#include <QBrush>
#include <QFont>
#include <QPainter>
#include <QPainterPath>
#include <QScrollBar>
#include <QEasingCurve>
#include <QSequentialAnimationGroup>
#include <QPauseAnimation>
#include <QtMath>
#include <QWheelEvent>
#include <QPushButton>
#include <QLabel>
#include <QPixmap>
#include <algorithm>
#include <functional>


PolyThemePalette PolyThemePalette::inkWashDefault() {
    PolyThemePalette p;
    p.paper        = QColor(250, 246, 240);
    p.inkDense     = QColor(28,  26,  22);
    p.inkHeavy     = QColor(52,  47,  40);
    p.inkMedium    = QColor(85,  78,  68);
    p.inkLight     = QColor(135, 128, 118);
    p.inkFaint     = QColor(185, 180, 172);
    p.cinnabar     = QColor(192, 55,  48);
    p.cinnabarDark = QColor(155, 38,  32);
    p.sealRed      = QColor(175, 45,  40);
    p.washWarm     = QColor(235, 225, 210, 40);
    p.cellBgA      = QColor(238, 232, 222);
    p.cellBgB      = QColor(228, 222, 212);
    p.vptrBg       = QColor(255, 242, 235);
    p.zoomBg       = QColor(232, 224, 212);
    p.zoomBorder   = QColor(200, 192, 176);
    p.zoomText     = QColor(58,  50,  40);
    p.zoomHover    = QColor(220, 212, 200);
    p.zoomPress    = QColor(200, 192, 180);
    return p;
}

PolyThemePalette PolyThemePalette::darkDefault() {
    PolyThemePalette p;
    p.paper        = QColor(0x1A, 0x1A, 0x1A);
    p.inkDense     = QColor(0xE0, 0xE0, 0xE0);
    p.inkHeavy     = QColor(0xC0, 0xC0, 0xC0);
    p.inkMedium    = QColor(0x90, 0x90, 0x90);
    p.inkLight     = QColor(0x70, 0x70, 0x70);
    p.inkFaint     = QColor(0x4A, 0x4A, 0x4A);
    p.cinnabar     = QColor(0xD9, 0x5A, 0x38);
    p.cinnabarDark = QColor(0xB0, 0x40, 0x28);
    p.sealRed      = QColor(0xC0, 0x48, 0x30);
    p.washWarm     = QColor(0xD9, 0x5A, 0x38, 25);
    p.cellBgA      = QColor(0x28, 0x28, 0x28);
    p.cellBgB      = QColor(0x22, 0x22, 0x22);
    p.vptrBg       = QColor(0x35, 0x25, 0x20);
    p.zoomBg       = QColor(0x2A, 0x2A, 0x2A);
    p.zoomBorder   = QColor(0x3A, 0x3A, 0x3A);
    p.zoomText     = QColor(0xE0, 0xE0, 0xE0);
    p.zoomHover    = QColor(0x35, 0x35, 0x35);
    p.zoomPress    = QColor(0x40, 0x40, 0x40);
    return p;
}

PolyThemePalette PolyThemePalette::fromSemantic(
    QColor bg, QColor /*panel*/, QColor accent, QColor text, QColor textSec)
{
    // 根据背景亮度判断深色还是浅色
    bool dark = (bg.lightnessF() < 0.5);

    PolyThemePalette p;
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
        p.washWarm     = QColor(accent.red(), accent.green(), accent.blue(), 25);
        p.cellBgA      = QColor(0x28, 0x28, 0x28);
        p.cellBgB      = QColor(0x22, 0x22, 0x22);
        p.vptrBg       = QColor(0x35, 0x25, 0x20);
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
        p.washWarm     = QColor(accent.red(), accent.green(), accent.blue(), 40);
        p.cellBgA      = QColor(238, 232, 222);
        p.cellBgB      = QColor(228, 222, 212);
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
static constexpr qreal H_GAP       = 340.0;
static constexpr qreal V_GAP       = 240.0;
static constexpr qreal X_MARGIN    = 16.0;
static constexpr qreal Y_MARGIN    = 52.0;
static constexpr qreal NODE_PAD_H  = 16.0;
static constexpr qreal NODE_PAD_V  = 12.0;
static constexpr qreal MIN_NODE_W  = 220.0;
static constexpr qreal MIN_NODE_H  = 80.0;
static constexpr qreal MAX_NODE_W  = 420.0;


// 构造函数
PolymorphismView::PolymorphismView(QWidget *parent) : QGraphicsView(parent) {
    m_pal = PolyThemePalette::inkWashDefault();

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
void PolymorphismView::setThemeColors(const QColor &bg, const QColor &panel,
                                       const QColor &accent, const QColor &text,
                                       const QColor &textSec)
{
    m_pal = PolyThemePalette::fromSemantic(bg, panel, accent, text, textSec);
    setBackgroundBrush(m_pal.paper);
    reapplyZoomStyles();

    // 如果已有缓存数据，重新渲染以应用新颜色
    if (!m_currentResult.classes.isEmpty() || !m_currentResult.objects.isEmpty()
        || m_currentResult.polymorphicDetected) {
        clearScene();
        m_nodeItems.clear();
        if (m_inStepMode) {
            // 使用步骤过滤后的数据重新渲染，以保留步骤状态
            ParseResult stepResult = m_currentResult;
            stepResult.polySites = m_currentStepData.polySites;
            stepResult.polymorphicDetected = !m_currentStepData.polySites.isEmpty();
            if (!stepResult.classes.isEmpty()) {
                switch (m_viewMode) {
                case InheritanceTree:
                    drawInheritanceTree(stepResult);
                    break;
                case StaticBinding:
                    drawStaticBindingDiagram(stepResult);
                    break;
                case DynamicBinding:
                    drawDynamicBindingDiagram(stepResult);
                    break;
                }
            }
            drawStepInfoBar(m_currentStepData);
        } else {
            visualize(m_currentResult);
        }
    }
}


// 公共 API
void PolymorphismView::visualize(const ParseResult &result) {
    m_currentResult = result;
    m_inStepMode = false;
    if (m_animSeq) { m_animSeq->stop(); delete m_animSeq; m_animSeq = nullptr; }
    clearScene();
    m_nodeItems.clear();
    if (!result.classes.isEmpty()) {
        switch (m_viewMode) {
        case InheritanceTree:
            drawInheritanceTree(result);
            break;
        case StaticBinding:
            drawStaticBindingDiagram(result);
            break;
        case DynamicBinding:
            drawDynamicBindingDiagram(result);
            break;
        }
    }
    refreshScrollbars();
}

void PolymorphismView::visualizeStep(const ExecutionStep &step,
                                      const ParseResult &fullResult)
{
    m_currentResult = fullResult;
    m_inStepMode = true;
    m_currentStepData = step;
    if (m_animSeq) { m_animSeq->stop(); delete m_animSeq; m_animSeq = nullptr; }
    clearScene();
    m_nodeItems.clear();

    // 构建只包含当前步骤多态节点的过滤结果
    ParseResult stepResult = fullResult;
    stepResult.polySites = step.polySites;
    stepResult.polymorphicDetected = !step.polySites.isEmpty();

    if (!stepResult.classes.isEmpty()) {
        switch (m_viewMode) {
        case InheritanceTree:
            drawInheritanceTree(stepResult);
            break;
        case StaticBinding:
            drawStaticBindingDiagram(stepResult);
            break;
        case DynamicBinding:
            drawDynamicBindingDiagram(stepResult);
            break;
        }
    }

    drawStepInfoBar(step);
    refreshScrollbars();
}

void PolymorphismView::drawStepInfoBar(const ExecutionStep &step)
{
    qreal barW = m_scene->sceneRect().width();
    qreal barH = 36.0;
    qreal barX = 0;
    qreal barY = 0;

    QColor barBg = m_pal.paper.lightnessF() < 0.5
        ? QColor(0x2A, 0x2A, 0x2A) : QColor(0xF5, 0xF0, 0xE8);
    QColor barBorder = m_pal.cinnabar;

    m_stepInfoBar = m_scene->addRect(barX, barY, barW, barH,
        QPen(barBorder, 1.5), QBrush(barBg));
    m_stepInfoBar->setZValue(10);

    QString infoText = QStringLiteral("Step %1").arg(step.stepIndex + 1);
    if (!step.description.isEmpty())
        infoText += QStringLiteral("  —  %1").arg(step.description);
    if (step.lineNumber >= 0)
        infoText += QStringLiteral("  (line %1)").arg(step.lineNumber);

    m_stepInfoText = addInkLabel(infoText, barX + 14, barY + 8,
                                  m_pal.cinnabar, 11, true);
    m_stepInfoText->setZValue(11);
}

void PolymorphismView::clearStepHighlight()
{
    m_inStepMode = false;
    if (!m_currentResult.classes.isEmpty() || !m_currentResult.objects.isEmpty()
        || m_currentResult.polymorphicDetected) {
        visualize(m_currentResult);
    }
}

void PolymorphismView::setViewMode(ViewMode mode) {
    if (m_viewMode == mode && !m_nodeItems.isEmpty()) return;
    m_viewMode = mode;
    if (m_animSeq) { m_animSeq->stop(); delete m_animSeq; m_animSeq = nullptr; }
    clearScene();
    m_nodeItems.clear();
    if (m_currentResult.classes.isEmpty()) return;

    // 在步骤间切换模式时保留按步骤过滤的视图
    ParseResult drawResult = m_currentResult;
    if (m_inStepMode) {
        drawResult.polySites = m_currentStepData.polySites;
        drawResult.polymorphicDetected = !m_currentStepData.polySites.isEmpty();
    }

    switch (mode) {
    case InheritanceTree:
        drawInheritanceTree(drawResult);
        break;
    case StaticBinding:
        drawStaticBindingDiagram(drawResult);
        break;
    case DynamicBinding:
        drawDynamicBindingDiagram(drawResult);
        break;
    }

    if (m_inStepMode)
        drawStepInfoBar(m_currentStepData);

    refreshScrollbars();
}

void PolymorphismView::setAnimProgress(qreal p) {
    m_animProgress = p;
}

void PolymorphismView::playAnimation() {
    if (m_currentResult.classes.isEmpty()) return;
    clearScene();
    m_nodeItems.clear();
    drawInheritanceTree(m_currentResult);

    m_animSeq = new QSequentialAnimationGroup();

    auto *pause1 = new QPauseAnimation(1500);
    m_animSeq->addAnimation(pause1);

    auto *trans1 = new QPropertyAnimation(this, "animProgress");
    trans1->setDuration(600);
    trans1->setStartValue(0.0);
    trans1->setEndValue(1.0);
    trans1->setEasingCurve(QEasingCurve::InOutQuad);
    connect(trans1, &QPropertyAnimation::valueChanged, this, [this]() {
        if (m_animProgress > 0.5 && m_animSeq) {
            clearScene();
            m_nodeItems.clear();
            drawStaticBindingDiagram(m_currentResult);
        }
    });
    m_animSeq->addAnimation(trans1);

    auto *pause2 = new QPauseAnimation(1500);
    m_animSeq->addAnimation(pause2);

    auto *trans2 = new QPropertyAnimation(this, "animProgress");
    trans2->setDuration(600);
    trans2->setStartValue(0.0);
    trans2->setEndValue(1.0);
    trans2->setEasingCurve(QEasingCurve::InOutQuad);
    connect(trans2, &QPropertyAnimation::valueChanged, this, [this]() {
        if (m_animProgress > 0.5 && m_animSeq) {
            clearScene();
            m_nodeItems.clear();
            drawDynamicBindingDiagram(m_currentResult);
        }
    });
    m_animSeq->addAnimation(trans2);

    auto *pause3 = new QPauseAnimation(2000);
    m_animSeq->addAnimation(pause3);

    auto *trans3 = new QPropertyAnimation(this, "animProgress");
    trans3->setDuration(600);
    trans3->setStartValue(0.0);
    trans3->setEndValue(1.0);
    trans3->setEasingCurve(QEasingCurve::InOutQuad);
    connect(trans3, &QPropertyAnimation::valueChanged, this, [this]() {
        if (m_animProgress > 0.5 && m_animSeq) {
            clearScene();
            m_nodeItems.clear();
            drawInheritanceTree(m_currentResult);
        }
    });
    m_animSeq->addAnimation(trans3);

    m_animSeq->start(QAbstractAnimation::DeleteWhenStopped);
}


// 缩放控件
void PolymorphismView::setupZoomControls() {
    m_zoomOutBtn = new QPushButton(QStringLiteral("-"), this);
    m_zoomOutBtn->setCursor(Qt::PointingHandCursor);
    connect(m_zoomOutBtn, &QPushButton::clicked, this, &PolymorphismView::zoomOut);

    m_zoomInBtn = new QPushButton(QStringLiteral("+"), this);
    m_zoomInBtn->setCursor(Qt::PointingHandCursor);
    connect(m_zoomInBtn, &QPushButton::clicked, this, &PolymorphismView::zoomIn);

    m_zoomResetBtn = new QPushButton(QStringLiteral("1:1"), this);
    m_zoomResetBtn->setCursor(Qt::PointingHandCursor);
    connect(m_zoomResetBtn, &QPushButton::clicked, this, &PolymorphismView::zoomReset);

    m_zoomLabel = new QLabel(QStringLiteral("100%"), this);
    m_zoomLabel->setAlignment(Qt::AlignCenter);
    m_zoomLabel->setMinimumWidth(48);

    reapplyZoomStyles();
    positionZoomControls();
}

void PolymorphismView::reapplyZoomStyles() {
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

void PolymorphismView::positionZoomControls() {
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

void PolymorphismView::updateZoomLabel() {
    if (m_zoomLabel) {
        m_zoomLabel->setText(QStringLiteral("%1%").arg(qRound(m_scale * 100)));
    }
}

void PolymorphismView::zoomIn() {
    qreal newScale = m_scale * 1.2;
    if (newScale > 5.0) newScale = 5.0;
    qreal factor = newScale / m_scale;
    scale(factor, factor);
    m_scale = newScale;
    updateZoomLabel();
}

void PolymorphismView::zoomOut() {
    qreal newScale = m_scale / 1.2;
    if (newScale < 0.2) newScale = 0.2;
    qreal factor = newScale / m_scale;
    scale(factor, factor);
    m_scale = newScale;
    updateZoomLabel();
}

void PolymorphismView::zoomReset() {
    qreal factor = 1.0 / m_scale;
    scale(factor, factor);
    m_scale = 1.0;
    updateZoomLabel();
}

void PolymorphismView::wheelEvent(QWheelEvent *event) {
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

void PolymorphismView::resizeEvent(QResizeEvent *event) {
    QGraphicsView::resizeEvent(event);
    positionZoomControls();
}

void PolymorphismView::exportToImage(const QString &filePath) {
    QPixmap pixmap(m_scene->sceneRect().size().toSize());
    pixmap.fill(Qt::transparent);
    QPainter painter(&pixmap);
    painter.setRenderHint(QPainter::Antialiasing);
    m_scene->render(&painter);
    pixmap.save(filePath);
}


// 场景辅助函数
void PolymorphismView::clearScene() {
    m_scene->clear();
}

void PolymorphismView::refreshScrollbars() {
    horizontalScrollBar()->setValue(0);
    verticalScrollBar()->setValue(0);
    update();
    viewport()->update();
}


// 动态文本测量
QSizeF PolymorphismView::measureText(const QString &text, const QFont &font) const {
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

QString PolymorphismView::elideText(const QString &text, const QFont &font,
                                     qreal maxW) const {
    QFontMetrics fm(font);
    return fm.elidedText(text, Qt::ElideRight, static_cast<int>(maxW));
}

PolymorphismView::NodeMetrics PolymorphismView::measureNode(
    const ClassInfo &ci) const
{
    NodeMetrics m;
    m.lineYs.clear();
    m.lineWs.clear();

    QFont hdrFont; hdrFont.setPointSize(11); hdrFont.setBold(true);
    QFont subFont; subFont.setPointSize(8); subFont.setBold(false);

    qreal curY = NODE_PAD_V;

    // 1. 标题行："class Foo" 或 "struct Foo"
    QString hdr = ci.isStruct
        ? QStringLiteral("struct %1").arg(ci.name)
        : QStringLiteral("class %1").arg(ci.name);
    QString sizeStr = QStringLiteral("  %1B").arg(ci.objectSize);
    QSizeF hdrSz = measureText(hdr, hdrFont);
    QSizeF sizeSz = measureText(sizeStr, hdrFont);
    qreal totalHeaderW = hdrSz.width() + sizeSz.width();
    qreal maxW = totalHeaderW;
    m.lineYs.append(curY);
    m.lineWs.append(totalHeaderW);
    curY += hdrSz.height() + 4;

    // 2. 继承行
    if (!ci.baseClasses.isEmpty()) {
        QString inh = QStringLiteral(": ");
        for (int bi = 0; bi < ci.baseClasses.size(); ++bi) {
            if (bi > 0) inh += QStringLiteral(", ");
            if (ci.baseClasses[bi].isVirtual) inh += QStringLiteral("virtual ");
            inh += ci.baseClasses[bi].baseName;
        }
        QSizeF inhSz = measureText(inh, subFont);
        if (inhSz.width() > MAX_NODE_W - 2 * NODE_PAD_H) {
            inh = elideText(inh, subFont, MAX_NODE_W - 2 * NODE_PAD_H);
            inhSz = measureText(inh, subFont);
        }
        if (inhSz.width() > maxW) maxW = inhSz.width();
        m.lineYs.append(curY);
        m.lineWs.append(inhSz.width());
        curY += inhSz.height() + 2;
    }

    static constexpr qreal NODE_PAD_BOTTOM = NODE_PAD_V + 8.0;
    m.w = qMax(MIN_NODE_W, maxW + 2 * NODE_PAD_H);
    m.w = qMin(m.w, MAX_NODE_W);
    m.h = curY + NODE_PAD_BOTTOM;
    m.h = qMax(MIN_NODE_H, m.h);
    m.textStartY = NODE_PAD_V;

    return m;
}


// 墨迹绘制
QGraphicsRectItem* PolymorphismView::addInkNode(
    qreal x, qreal y, qreal w, qreal h,
    const QColor &border, int borderW, const QColor &fill)
{
    QColor bleedCol(border.red(), border.green(), border.blue(),
                    border.alpha() / 2);
    auto *r1 = m_scene->addRect(x - 1, y - 1, w + 2, h + 2,
        QPen(bleedCol, borderW + 2.0, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin),
        QBrush(fill));
    r1->setZValue(1);

    auto *r2 = m_scene->addRect(x, y, w, h,
        QPen(border, borderW, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin),
        Qt::NoBrush);
    r2->setZValue(2);
    return r2;
}

QGraphicsTextItem* PolymorphismView::addInkLabel(
    const QString &text, qreal x, qreal y,
    const QColor &color, int pt, bool bold)
{
    auto *item = m_scene->addText(text);
    item->setPos(x, y);
    item->setDefaultTextColor(color);
    QFont f = item->font();
    f.setPointSize(pt);
    f.setBold(bold);
    item->setFont(f);
    item->setZValue(3);
    return item;
}

void PolymorphismView::addInkEdge(
    qreal x1, qreal y1, qreal x2, qreal y2,
    const QColor &color, qreal width, bool dashed,
    const QString &label)
{
    qreal arrowSize = 7.0;
    qreal arrowHeight = arrowSize * 1.4;
    qreal curveEndY = y2 - arrowHeight;
    qreal midY = (y1 + curveEndY) / 2.0;
    qreal ctrlOff = 12.0;

    QPainterPath path;
    path.moveTo(x1, y1);
    path.cubicTo(x1 + ctrlOff, midY, x2 - ctrlOff, midY, x2, curveEndY);

    Qt::PenStyle style = dashed ? Qt::DashLine : Qt::SolidLine;
    QColor bleedC(color.red(), color.green(), color.blue(), color.alpha() / 2);
    m_scene->addPath(path, QPen(bleedC, width + 1.5, style,
        Qt::RoundCap, Qt::RoundJoin));
    m_scene->addPath(path, QPen(color, width, style,
        Qt::RoundCap, Qt::RoundJoin));

    QPolygonF arrow;
    arrow << QPointF(x2, y2)
          << QPointF(x2 - arrowSize, y2 - arrowHeight)
          << QPointF(x2 + arrowSize, y2 - arrowHeight);
    m_scene->addPolygon(arrow, Qt::NoPen, QBrush(color));

    if (!label.isEmpty()) {
        qreal bezierMidX = (x1 + x2) / 2.0;
        qreal bezierMidY = (y1 + curveEndY) / 2.0;
        qreal bezierAngle = qAtan2(curveEndY - y1,
                                   2.0 * (x2 - x1 - ctrlOff)) * 180.0 / M_PI;
        addEdgeLabel(label, bezierMidX, bezierMidY, bezierAngle,
                     m_pal.inkMedium, m_pal.paper);
    }
}

void PolymorphismView::addEdgeLabel(
    const QString &text,
    qreal mx, qreal my, qreal angle,
    const QColor &textColor, const QColor &bgColor)
{
    if (angle > 90.0 || angle < -90.0) {
        angle += 180.0;
    }

    QFont labelFont;
    labelFont.setPointSize(8);

    auto *label = m_scene->addText(text);
    label->setDefaultTextColor(textColor);
    label->setFont(labelFont);

    QRectF br = label->boundingRect();
    qreal tw = br.width();
    qreal th = br.height();
    qreal pad = 4.0;

    QPainterPath mask;
    mask.addRect(-tw / 2.0 - pad, -th / 2.0 - 2,
                  tw + 2 * pad, th + 4);

    QTransform t;
    t.translate(mx, my);
    t.rotate(angle);
    mask = t.map(mask);

    m_scene->addPath(mask, Qt::NoPen, QBrush(bgColor));

    label->setPos(mx - tw / 2.0, my - th / 2.0);
    label->setTransformOriginPoint(tw / 2.0, th / 2.0);
    label->setRotation(angle);
    label->setZValue(4);
}

QGraphicsLineItem* PolymorphismView::addInkHLine(
    qreal x, qreal y, qreal w, const QColor &color, qreal width)
{
    auto *line = m_scene->addLine(x, y, x + w, y,
        QPen(color, width, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
    line->setZValue(1);
    return line;
}


// 装饰元素
void PolymorphismView::drawMountainSilhouette(qreal bottomY, qreal width) {
    QPainterPath path;
    qreal baseY = bottomY + 60;
    path.moveTo(0, baseY);
    struct Peak { qreal x; qreal y; };
    QVector<Peak> peaks = {
        {width * 0.08,  baseY - 45}, {width * 0.18,  baseY - 28},
        {width * 0.30,  baseY - 55}, {width * 0.42,  baseY - 22},
        {width * 0.52,  baseY - 38}, {width * 0.65,  baseY - 18},
        {width * 0.78,  baseY - 48}, {width * 0.90,  baseY - 30},
    };
    for (const auto &p : peaks) path.lineTo(p.x, p.y);
    path.lineTo(width, baseY);
    path.closeSubpath();
    m_scene->addPath(path, Qt::NoPen,
        QBrush(QColor(m_pal.inkFaint.red(), m_pal.inkFaint.green(),
                       m_pal.inkFaint.blue(), 80)));

    QPainterPath path2;
    path2.moveTo(0, baseY);
    QVector<Peak> peaks2 = {
        {width * 0.05,  baseY - 35}, {width * 0.22,  baseY - 52},
        {width * 0.38,  baseY - 25}, {width * 0.50,  baseY - 42},
        {width * 0.60,  baseY - 30}, {width * 0.72,  baseY - 35},
        {width * 0.85,  baseY - 20},
    };
    for (const auto &p : peaks2) path2.lineTo(p.x, p.y);
    path2.lineTo(width, baseY);
    path2.closeSubpath();
    m_scene->addPath(path2, Qt::NoPen,
        QBrush(QColor(m_pal.inkLight.red(), m_pal.inkLight.green(),
                       m_pal.inkLight.blue(), 60)));
}

void PolymorphismView::drawCloudBand(qreal y, qreal width, qreal alpha) {
    for (qreal cx = width * 0.1; cx < width * 0.9; cx += width * 0.15) {
        auto *ellipse = m_scene->addEllipse(cx - 50, y - 8, 100, 16,
            Qt::NoPen, QBrush(QColor(m_pal.inkFaint.red(), m_pal.inkFaint.green(),
                                      m_pal.inkFaint.blue(), static_cast<int>(alpha))));
        ellipse->setZValue(0);
        cx += 30;
    }
}

void PolymorphismView::drawSectionSeal(const QString &text, qreal x, qreal y) {
    m_scene->addRect(x, y, 16, 16,
        QPen(m_pal.sealRed, 1.5), QBrush(Qt::transparent));
    addInkLabel(text, x + 20, y - 2, m_pal.sealRed, 9, true);
}


// 继承树
void PolymorphismView::drawInheritanceTree(const ParseResult &result) {
    // --- 构建树 ---
    QMap<QString, QStringList> children;
    QSet<QString> classNames;
    QStringList roots;

    for (const auto &ci : result.classes)
        classNames.insert(ci.name);

    for (const auto &ci : result.classes) {
        bool hasKnownBase = false;
        for (const auto &base : ci.baseClasses) {
            children[base.baseName].append(ci.name);
            if (classNames.contains(base.baseName)) hasKnownBase = true;
        }
        if (!hasKnownBase) roots.append(ci.name);
    }
    if (roots.isEmpty() && !result.classes.isEmpty())
        roots.append(result.classes[0].name);

    // 预测量所有节点用于动态尺寸计算
    QMap<QString, NodeMetrics> nodeSizes;
    for (const auto &ci : result.classes)
        nodeSizes[ci.name] = measureNode(ci);

    // 使用动态宽度布局
    struct LayoutItem { QString name; int depth; int siblingIdx; qreal nodeW; };
    QVector<QVector<LayoutItem>> generations;
    QStringList visited;

    std::function<void(const QString&, int)> layoutGen =
        [&](const QString &name, int depth) {
            if (visited.contains(name)) return;
            visited.append(name);
            while (generations.size() <= depth)
                generations.append(QVector<LayoutItem>());
            qreal nw = nodeSizes.value(name).w;
            generations[depth].append({name, depth,
                static_cast<int>(generations[depth].size()), nw});
            for (const auto &ch : children[name])
                layoutGen(ch, depth + 1);
        };

    for (const auto &r : roots) layoutGen(r, 0);
    if (generations.isEmpty()) return;

    // 计算画布尺寸
    qreal maxGenWidth = 0;
    for (const auto &gen : generations) {
        qreal totalW = 0;
        for (const auto &it : gen) totalW += it.nodeW;
        totalW += (gen.size() - 1) * 60.0 + 2 * X_MARGIN;
        if (totalW > maxGenWidth) maxGenWidth = totalW;
    }
    qreal canvasW = maxGenWidth;

    qreal maxBottom = Y_MARGIN;
    for (int d = 0; d < generations.size(); ++d) {
        for (const auto &it : generations[d]) {
            qreal nodeBottom = Y_MARGIN + d * V_GAP + nodeSizes[it.name].h;
            maxBottom = qMax(maxBottom, nodeBottom);
        }
    }

    // 为多态指示器预留空间
    qreal indicatorHeight = 0;
    if (result.polymorphicDetected) {
        if (!result.polySites.isEmpty()) {
            indicatorHeight = 80 + 28 + 30 + result.polySites.size() * 24 + 20;
        } else {
            indicatorHeight = 24 + 40;
        }
    }
    qreal canvasH = maxBottom + indicatorHeight + Y_MARGIN;
    m_scene->setSceneRect(0, 0, canvasW, canvasH);

    QFont hdrFont; hdrFont.setPointSize(11); hdrFont.setBold(true);
    QFont subFont; subFont.setPointSize(8); subFont.setBold(false);

    // 创建可拖拽的类节点
    qreal leftmostX = canvasW;
    for (int d = 0; d < generations.size(); ++d) {
        qreal nodeW_sum = 0;
        for (const auto &it : generations[d]) nodeW_sum += it.nodeW;
        qreal gapsW = (generations[d].size() - 1) * 60.0;
        qreal startX = (canvasW - nodeW_sum - gapsW) / 2.0;
        qreal curX = startX;

        for (int si = 0; si < generations[d].size(); ++si) {
            const auto &it = generations[d][si];
            qreal cx = curX;
            leftmostX = qMin(leftmostX, cx);
            qreal cy = Y_MARGIN + d * V_GAP;
            qreal nw = it.nodeW;
            qreal nh = nodeSizes[it.name].h;

            const ClassInfo *ci = nullptr;
            for (const auto &c : result.classes)
                if (c.name == it.name) { ci = &c; break; }
            if (!ci) { curX += nw + 60.0; continue; }

            bool isRoot = ci->baseClasses.isEmpty() ||
                std::none_of(ci->baseClasses.begin(), ci->baseClasses.end(),
                    [&](const InheritanceInfo &b) { return classNames.contains(b.baseName); });

            QColor borderCol = isRoot ? m_pal.inkDense : m_pal.inkHeavy;
            int borderW = isRoot ? 3 : 2;

            // 创建可拖拽的 NodeItem
            auto *node = new NodeItem(nw, nh);
            node->setPos(cx, cy);
            m_scene->addItem(node);

            // 墨迹渗出双层矩形效果
            QColor bleedCol(borderCol.red(), borderCol.green(), borderCol.blue(),
                            borderCol.alpha() / 2);
            node->addChildRect(-1, -1, nw + 2, nh + 2,
                QPen(bleedCol, borderW + 2.0, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin),
                QBrush(m_pal.paper));
            node->addChildRect(0, 0, nw, nh,
                QPen(borderCol, borderW, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin),
                Qt::NoBrush);

            // 标题文本
            QString hdr = ci->isStruct
                ? QStringLiteral("struct %1").arg(ci->name)
                : QStringLiteral("class %1").arg(ci->name);
            node->addChildText(hdr, NODE_PAD_H, NODE_PAD_V, hdrFont, m_pal.inkDense);

            // 大小徽章
            QString sizeStr = QStringLiteral("  %1B").arg(ci->objectSize);
            QFontMetrics hdrFm(hdrFont);
            qreal hdrW = hdrFm.horizontalAdvance(hdr);
            QFont sizeFont; sizeFont.setPointSize(11); sizeFont.setBold(false);
            node->addChildText(sizeStr, NODE_PAD_H + hdrW, NODE_PAD_V,
                               sizeFont, m_pal.inkMedium);

            // 继承行
            const NodeMetrics &nm = nodeSizes[it.name];
            qreal maxTextW = nw - 2 * NODE_PAD_H;
            int lineIdx = 1;
            if (!ci->baseClasses.isEmpty() && lineIdx < nm.lineYs.size()) {
                QString inh = QStringLiteral(": ");
                for (int bi = 0; bi < ci->baseClasses.size(); ++bi) {
                    if (bi > 0) inh += QStringLiteral(", ");
                    if (ci->baseClasses[bi].isVirtual) inh += QStringLiteral("virtual ");
                    inh += ci->baseClasses[bi].baseName;
                }
                QSizeF inhSz = measureText(inh, subFont);
                if (inhSz.width() > maxTextW)
                    inh = elideText(inh, subFont, maxTextW);
                node->addChildText(inh, NODE_PAD_H, nm.lineYs[lineIdx],
                                   subFont, m_pal.inkMedium);
                lineIdx++;
            }

            // 存储 NodeItem 指针用于创建边
            m_nodeItems[ci->name] = node;
            curX += nw + 60.0;
        }
    }

    // 创建节点间动态边
    for (int d = 0; d < static_cast<int>(generations.size()) - 1; ++d) {
        for (const auto &parent : generations[d]) {
            if (!children.contains(parent.name)) continue;

            NodeItem *parentNode = m_nodeItems.value(parent.name, nullptr);
            if (!parentNode) continue;

            for (const auto &cname : children[parent.name]) {
                NodeItem *childNode = m_nodeItems.value(cname, nullptr);
                if (!childNode) continue;

                // 创建动态连接线
                auto *edge = new ConnectionLineItem(
                    parentNode, ConnectionLineItem::BottomCenter,
                    childNode,  ConnectionLineItem::TopCenter);
                edge->setLineStyle(m_pal.inkMedium, 2.0, false);
                edge->setArrowVisible(true);
                edge->setLabel(
                    QString::fromUtf8("inherit"),
                    m_pal.inkMedium, m_pal.paper);
                m_scene->addItem(edge);
            }
        }
    }

    // 多态指示器
    if (result.polymorphicDetected) {
        qreal py = maxBottom + 80;
        qreal px = leftmostX - 20;
        if (!result.polySites.isEmpty()) {
            QFont titleFont; titleFont.setPointSize(13); titleFont.setBold(true);
            QFont lineFont; lineFont.setPointSize(11); lineFont.setBold(false);
            QFontMetrics titleFm(titleFont);
            QFontMetrics lineFm(lineFont);

            QString titleText = QString::fromUtf8("polymorphism sites");
            qreal maxW = titleFm.horizontalAdvance(titleText);

            QVector<QString> lines;
            for (int si = 0; si < result.polySites.size(); ++si) {
                const auto &ps = result.polySites[si];
                QString msg = QString::fromUtf8("%1 [%2 -> %3]")
                    .arg(ps.description, ps.baseType, ps.derivedType);
                lines.append(msg);
                maxW = qMax(maxW, qreal(lineFm.horizontalAdvance(msg)));
            }

            qreal padX  = 14.0;
            qreal padTop = 10.0;
            qreal padBot = 18.0;
            qreal titleH = titleFm.height();
            qreal lineH  = lineFm.height();
            qreal totalH = 30.0 + (lines.size() - 1) * 24.0 + lineH;
            if (titleH > totalH) totalH = titleH;
            qreal boxW = maxW + 2 * padX;
            qreal boxH = totalH + padTop + padBot;
            qreal boxX = px - padX;
            qreal boxY = py - padTop;

            QColor boxFill = m_pal.paper.lightnessF() < 0.5
                ? QColor(0x20, 0x20, 0x20) : QColor(0xFF, 0xFF, 0xFF);
            auto *bgRect = m_scene->addRect(boxX, boxY, boxW, boxH,
                QPen(m_pal.cinnabar, 1.5, Qt::DashLine, Qt::RoundCap, Qt::RoundJoin),
                QBrush(boxFill));
            bgRect->setZValue(0);

            addInkLabel(titleText, px, py, m_pal.cinnabar, 13, true);
            py += 30;
            for (int si = 0; si < lines.size(); ++si) {
                addInkLabel(lines[si], px, py, m_pal.inkDense, 11, false);
                py += 24;
            }
        } else {
            QString polyMsg = QString::fromUtf8(
                "polymorphism: %1 *%2 = %3")
                .arg(result.basePtrType, result.basePtrName,
                     result.derivedObjName);
            addInkLabel(polyMsg, px, py, m_pal.cinnabar, 11, true);
        }
    }
}


// 静态绑定图
void PolymorphismView::drawStaticBindingDiagram(const ParseResult &result) {
    qreal x = X_MARGIN;
    qreal y = 50;

    addInkLabel(
        QString::fromUtf8("编译期：静态绑定 — 基类指针/引用决定可调用接口"),
        x, y, m_pal.inkDense, 14, true);
    addInkLabel(
        QString::fromUtf8("非虚函数编译期直接绑定到基类实现，虚函数通过vptr延迟到运行期分派"),
        x, y + 32, m_pal.inkLight, 9, false);

    y += 54;
    addInkHLine(x, y, 800, m_pal.inkMedium, 1.0);
    y += 32;

    struct PolyPair { QString base; QString derived; QString mechanism; };
    QVector<PolyPair> uniquePairs;
    QSet<QString> seenPairs;
    for (const auto &ps : result.polySites) {
        if (ps.derivedType == QStringLiteral("(runtime)"))
            continue;
        QString key = ps.baseType + "|" + ps.derivedType;
        if (!seenPairs.contains(key)) {
            seenPairs.insert(key);
            uniquePairs.append({ps.baseType, ps.derivedType, ps.mechanism});
        }
    }

    if (uniquePairs.isEmpty()) {
        addInkLabel(QString::fromUtf8("（未检测到多态事件）"),
                    x, y, m_pal.inkLight, 11, false);
        m_scene->setSceneRect(0, 0, 1200, y + 40);
        return;
    }

    static constexpr qreal ROW_H = 26.0;
    static constexpr qreal ROW_GAP = 2.0;
    static constexpr qreal CELL_MIN_W = 260.0;

    QFont nameFont; nameFont.setPointSize(12); nameFont.setBold(true);
    QFont ptrFont;  ptrFont.setPointSize(10); ptrFont.setBold(false);
    QFont cellFont; cellFont.setPointSize(10); cellFont.setBold(false);
    QFontMetrics nameFm(nameFont);
    QFontMetrics ptrFm(ptrFont);
    QFontMetrics cellFm(cellFont);

    // 计算每个多态对的尺寸
    struct PolyRowLayout {
        qreal ptrLabelW;  // "BaseType *" 文本宽度
        qreal nameW;      // "class Derived" 文本宽度
        qreal cellW;      // 单元格行宽度
        int nvfCount;     // 要显示的非虚函数数量
        int totalRows;    // vptr + nvfCount
    };
    QVector<PolyRowLayout> layouts;

    qreal maxPtrW = 80;
    qreal maxNameW = 120;
    qreal maxCellW = CELL_MIN_W;

    for (const auto &pp : uniquePairs) {
        PolyRowLayout lay;

        QString ptrText = pp.mechanism == QStringLiteral("reference")
            ? QStringLiteral("%1 &").arg(pp.base)
            : QStringLiteral("%1 *").arg(pp.base);
        lay.ptrLabelW = ptrFm.horizontalAdvance(ptrText) + 8;
        if (lay.ptrLabelW > maxPtrW) maxPtrW = lay.ptrLabelW;

        QString nameText = QStringLiteral("class %1").arg(pp.derived);
        lay.nameW = nameFm.horizontalAdvance(nameText) + 8;
        if (lay.nameW > maxNameW) maxNameW = lay.nameW;

        lay.nvfCount = 0;
        lay.cellW = CELL_MIN_W;
        if (lay.nameW + 40 > lay.cellW) lay.cellW = lay.nameW + 40;

        for (const auto &ci : result.classes) {
            if (ci.name == pp.base) {
                lay.nvfCount = ci.nonVirtualFuncs.size();
                for (const auto &nvf : ci.nonVirtualFuncs) {
                    QString s = QStringLiteral("%1::%2").arg(ci.name, nvf.name);
                    qreal sw = cellFm.horizontalAdvance(s) + 50;
                    if (sw > lay.cellW) lay.cellW = sw;
                }
                break;
            }
        }
        lay.totalRows = 1 + lay.nvfCount; // vptr + nvfs
        if (lay.cellW > maxCellW) maxCellW = lay.cellW;

        layouts.append(lay);
    }

    // 布局坐标
    qreal ptrX = x;
    qreal arrowLen = 40.0;
    qreal arrowStartX = ptrX + maxPtrW + 10;
    qreal arrowEndX = arrowStartX + arrowLen;
    qreal cellX = qMax(arrowEndX + 12, x + maxPtrW + arrowLen + 16);

    // 指针标签右对齐
    qreal ptrAlignX = arrowStartX - 8;

    qreal maxContentW = cellX + maxCellW + X_MARGIN;
    qreal sceneW = qMax(1200.0, maxContentW);

    for (int pi = 0; pi < uniquePairs.size(); ++pi) {
        const auto &pp = uniquePairs[pi];
        const auto &lay = layouts[pi];

        // 文本高度用于垂直居中
        qreal nameTextH = nameFm.height();
        qreal ptrTextH = ptrFm.height();

        // 两个文本在y坐标处垂直居中对齐
        QString ptrText = pp.mechanism == QStringLiteral("reference")
            ? QStringLiteral("%1 &").arg(pp.base)
            : QStringLiteral("%1 *").arg(pp.base);
        // 指针文本右对齐
        qreal ptrTextX = ptrAlignX - ptrFm.horizontalAdvance(ptrText);
        addInkLabel(ptrText, ptrTextX, y, m_pal.inkMedium, 10, false);

        QString nameText = QStringLiteral("class %1").arg(pp.derived);
        qreal nameTextX = cellX + 14;
        addInkLabel(nameText, nameTextX, y, m_pal.cinnabarDark, 12, true);

        // 箭头
        qreal arrowY = y + qMax(ptrTextH, nameTextH) / 2.0 + 4;  // +4 用于视觉文本居中
        qreal arrowGap1 = 12.0;  // 指针文本末尾到箭头起点的间距
        qreal arrowGap2 = 12.0;  // 箭头终点到单元格起点的间距

        qreal arrowX1 = ptrAlignX + arrowGap1;
        qreal arrowX2 = cellX - arrowGap2;

        QPen dashPen(m_pal.cinnabar, 1.0, Qt::DashLine, Qt::RoundCap, Qt::RoundJoin);
        m_scene->addLine(arrowX1, arrowY, arrowX2 - 4, arrowY, dashPen);

        // 箭头终点与单元格之间的箭头头部
        qreal arrowSize = 5.0;
        QPolygonF arrowHead;
        arrowHead << QPointF(arrowX2, arrowY)
                  << QPointF(arrowX2 - arrowSize, arrowY - arrowSize * 0.6)
                  << QPointF(arrowX2 - arrowSize, arrowY + arrowSize * 0.6);
        m_scene->addPolygon(arrowHead, Qt::NoPen, QBrush(m_pal.cinnabar));

        y += qMax(ptrTextH, nameTextH) + 10;


        qreal cellY = y;

        // vptr 行
        m_scene->addRect(cellX, cellY, maxCellW, ROW_H,
            QPen(m_pal.inkFaint, 0.8), QBrush(m_pal.vptrBg));
        addInkLabel(QString::fromUtf8("vptr：%1类对象创建时生成").arg(pp.derived),
                    cellX + 14, cellY + 0, m_pal.cinnabar, 10, true);
        cellY += ROW_H + ROW_GAP;

        // 非虚函数行
        int nvfIdx = 0;
        for (const auto &ci : result.classes) {
            if (ci.name == pp.base) {
                for (const auto &nvf : ci.nonVirtualFuncs) {
                    QColor cellBg = (nvfIdx % 2 == 0) ? m_pal.cellBgA : m_pal.cellBgB;
                    m_scene->addRect(cellX, cellY, maxCellW, ROW_H,
                        QPen(m_pal.inkFaint, 0.8), QBrush(cellBg));
                    QString nvfStr = QStringLiteral("%1::%2").arg(ci.name, nvf.name);
                    addInkLabel(nvfStr, cellX + 18, cellY + 0,
                                m_pal.inkHeavy, 10, false);
                    cellY += ROW_H + ROW_GAP;
                    nvfIdx++;
                }
                break;
            }
        }

        y = cellY + 24;
    }

    m_scene->setSceneRect(0, 0, sceneW, y + 20);
}


// 动态绑定图
void PolymorphismView::drawDynamicBindingDiagram(const ParseResult &result) {
    qreal x = X_MARGIN;
    qreal y = 50;

    addInkLabel(
        QString::fromUtf8("运行期：动态绑定 — 通过vptr → vtable → func 间接分派"),
        x, y, m_pal.cinnabar, 14, true);
    addInkLabel(
        QString::fromUtf8("对象构造时vptr指向实际类型vtable，调用时经两次间接跳转完成多态分派"),
        x, y + 32, m_pal.inkLight, 9, false);

    y += 54;
    addInkHLine(x, y, 800, m_pal.inkMedium, 1.0);
    y += 32;

    // polySites 去重
    struct PolyPair { QString base; QString derived; QString mechanism; };
    QVector<PolyPair> uniquePairs;
    QSet<QString> seenPairs;
    QSet<QString> baseClassSet;
    for (const auto &ps : result.polySites) {
        if (ps.derivedType == QStringLiteral("(runtime)"))
            continue;
        QString key = ps.baseType + "|" + ps.derivedType;
        if (!seenPairs.contains(key)) {
            seenPairs.insert(key);
            uniquePairs.append({ps.baseType, ps.derivedType, ps.mechanism});
        }
        baseClassSet.insert(ps.baseType);
    }

    if (uniquePairs.isEmpty()) {
        addInkLabel(QString::fromUtf8("（未检测到多态事件）"),
                    x, y, m_pal.inkLight, 11, false);
        m_scene->setSceneRect(0, 0, 1200, y + 40);
        return;
    }

    static constexpr qreal ROW_H  = 26.0;
    static constexpr qreal VGAP   = 30.0;

    QFont nameFont; nameFont.setPointSize(12); nameFont.setBold(true);
    QFont ptrFont;  ptrFont.setPointSize(10); ptrFont.setBold(false);
    QFont cellFont; cellFont.setPointSize(10); cellFont.setBold(false);
    QFontMetrics nameFm(nameFont);
    QFontMetrics ptrFm(ptrFont);

    // 先测量所有区域
    struct SectionSizes {
        qreal ptrLabelW;
        qreal nameW;
        qreal cellW;
    };
    qreal maxPtrW = 80;
    qreal maxCellW = 260;

    QVector<SectionSizes> pairSizes;
    for (const auto &pp : uniquePairs) {
        SectionSizes s;
        QString ptrText = pp.mechanism == QStringLiteral("reference")
            ? QStringLiteral("%1 &").arg(pp.base)
            : QStringLiteral("%1 *").arg(pp.base);
        s.ptrLabelW = ptrFm.horizontalAdvance(ptrText) + 8;
        if (s.ptrLabelW > maxPtrW) maxPtrW = s.ptrLabelW;

        s.nameW = nameFm.horizontalAdvance(pp.derived) + 8;

        s.cellW = 260;
        if (s.nameW + 40 > s.cellW) s.cellW = s.nameW + 40;
        // 同时检查虚表条目宽度
        for (const auto &ci : result.classes) {
            if (ci.name == pp.derived) {
                for (const auto &vtl : ci.vtables)
                    for (const auto &e : vtl.entries) {
                        QString txt = QStringLiteral("[%1] &%2::%3")
                            .arg(e.index).arg(e.className, e.funcName);
                        qreal tw = QFontMetrics(cellFont).horizontalAdvance(txt) + 50;
                        if (tw > s.cellW) s.cellW = tw;
                    }
                break;
            }
        }
        if (s.cellW > maxCellW) maxCellW = s.cellW;
        pairSizes.append(s);
    }

    // 同时测量基类区域
    struct BaseSection { QString name; qreal cellW; };
    QVector<BaseSection> baseSections;
    for (const auto &bn : baseClassSet) {
        // 仅当此类确实拥有虚函数时
        for (const auto &ci : result.classes) {
            if (ci.name == bn && ci.hasVirtual && !ci.vtables.isEmpty()) {
                BaseSection bs;
                bs.name = bn;
                bs.cellW = 260;
                for (const auto &vtl : ci.vtables)
                    for (const auto &e : vtl.entries) {
                        QString txt = QStringLiteral("[%1] &%2::%3")
                            .arg(e.index).arg(e.className, e.funcName);
                        qreal tw = QFontMetrics(cellFont).horizontalAdvance(txt) + 50;
                        if (tw > bs.cellW) bs.cellW = tw;
                    }
                if (bs.cellW > maxCellW) maxCellW = bs.cellW;
                baseSections.append(bs);
                break;
            }
        }
    }

    // 布局几何
    qreal ptrAlignX = x + maxPtrW + 16;    // 指针标签的右边缘
    qreal arrowLen  = 40;
    qreal cellX     = ptrAlignX + arrowLen + 20;

    qreal maxContentW = cellX + maxCellW + X_MARGIN;
    qreal sceneW = qMax(1200.0, maxContentW);

    auto drawOneVTableBlock = [&](const QString &className, qreal blockX,
                                   qreal blockW, qreal &blockY) {
        const ClassInfo *ci = nullptr;
        for (const auto &c : result.classes)
            if (c.name == className) { ci = &c; break; }
        if (!ci || ci->vtables.isEmpty()) return;

        // vptr 行
        m_scene->addRect(blockX, blockY, blockW, ROW_H,
            QPen(m_pal.inkFaint, 0.8), QBrush(m_pal.vptrBg));
        addInkLabel(QStringLiteral("vptr = %1::vptr").arg(className),
                    blockX + 14, blockY + 0, m_pal.cinnabar, 10, true);
        qreal vptrCenterX = blockX + blockW / 2.0;
        blockY += ROW_H + 4;

        // 统计虚表条目总数并测量宽度
        int totalEntries = 0;
        for (const auto &vtl : ci->vtables)
            totalEntries += vtl.entries.size();
        if (totalEntries == 0) { blockY += 8; return; }

        qreal vtH = totalEntries * 22 + 28;
        qreal vtW = blockW;
        qreal vtX = blockX + (blockW - vtW) / 2.0;

        // 从 vptr 中心到虚表顶部的连接线
        m_scene->addLine(vptrCenterX, blockY, vptrCenterX, blockY + 12,
            QPen(m_pal.cinnabar, 1.5, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
        blockY += 12;

        // 虚表框
        QColor vtableFill(m_pal.cinnabar.red(), m_pal.cinnabar.green(),
                          m_pal.cinnabar.blue(),
                          m_pal.paper.lightnessF() < 0.5 ? 30 : 80);
        m_scene->addRect(vtX, blockY, vtW, vtH,
            QPen(m_pal.cinnabar, 1.5, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin),
            QBrush(vtableFill));

        addInkLabel(QStringLiteral("vtable %1  [%2]").arg(className).arg(totalEntries),
                    vtX + 12, blockY + 5, m_pal.cinnabarDark, 9, true);

        qreal entryY = blockY + 24;
        for (const auto &vtl : ci->vtables) {
            for (const auto &entry : vtl.entries) {
                QString eStr = QStringLiteral("[%1]  &%2::%3")
                    .arg(entry.index).arg(entry.className, entry.funcName);
                addInkLabel(eStr, vtX + 16, entryY, m_pal.inkHeavy, 9, false);
                entryY += 22;
            }
        }

        blockY += vtH;
    };

    // 绘制每个多态对
    for (int pi = 0; pi < uniquePairs.size(); ++pi) {
        const auto &pp = uniquePairs[pi];

        qreal nameTextH = nameFm.height();
        qreal ptrTextH = ptrFm.height();

        // 行：指针标签 → 派生类名
        QString ptrText = pp.mechanism == QStringLiteral("reference")
            ? QStringLiteral("%1 &").arg(pp.base)
            : QStringLiteral("%1 *").arg(pp.base);
        qreal ptrTextX = ptrAlignX - ptrFm.horizontalAdvance(ptrText);
        addInkLabel(ptrText, ptrTextX, y, m_pal.inkMedium, 10, false);

        addInkLabel(QStringLiteral("class %1").arg(pp.derived),
                    cellX + 14, y, m_pal.cinnabarDark, 12, true);

        // 箭头
        qreal arrowY = y + qMax(ptrTextH, nameTextH) / 2.0 + 4;  // +4 用于视觉文本居中
        QPen dashPen(m_pal.cinnabar, 1.0, Qt::DashLine, Qt::RoundCap, Qt::RoundJoin);
        m_scene->addLine(ptrAlignX + 12, arrowY, cellX - 12, arrowY, dashPen);
        qreal arrowSize = 5.0;
        QPolygonF arrowHead;
        arrowHead << QPointF(cellX - 6, arrowY)
                  << QPointF(cellX - 6 - arrowSize, arrowY - arrowSize * 0.6)
                  << QPointF(cellX - 6 - arrowSize, arrowY + arrowSize * 0.6);
        m_scene->addPolygon(arrowHead, Qt::NoPen, QBrush(m_pal.cinnabar));

        y += qMax(ptrTextH, nameTextH) + 12;

        // 派生类 vptr + 虚表
        qreal blockY = y;
        drawOneVTableBlock(pp.derived, cellX, maxCellW, blockY);
        y = blockY + VGAP;
    }

    // 绘制基类虚表
    if (!baseSections.isEmpty()) {
        y += 8;
        addInkHLine(x, y, sceneW - 2 * X_MARGIN, m_pal.inkFaint, 0.5);
        y += 16;
        addInkLabel(QString::fromUtf8("基类虚函数表"),
                    x, y, m_pal.inkMedium, 11, true);
        y += 20;

        for (const auto &bs : baseSections) {
            addInkLabel(QStringLiteral("class %1").arg(bs.name),
                        cellX + 14, y, m_pal.cinnabarDark, 12, true);
            y += nameFm.height() + 8;
            qreal blockY = y;
            drawOneVTableBlock(bs.name, cellX, maxCellW, blockY);
            y = blockY + VGAP;
        }
    }

    m_scene->setSceneRect(0, 0, sceneW, y + 20);
}
