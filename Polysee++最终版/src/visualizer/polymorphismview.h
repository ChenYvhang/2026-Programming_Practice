#pragma once
#include <QGraphicsView>
#include <QGraphicsScene>
#include <QTimer>
#include <QPropertyAnimation>
#include <QParallelAnimationGroup>
#include <QSequentialAnimationGroup>
#include <QFontMetrics>
#include <QWheelEvent>
#include <QPushButton>
#include <QLabel>
#include <QPainter>
#include "model/parseddata.h"

// 前向声明
class NodeItem;
class ConnectionLineItem;


// 主题调色板
struct PolyThemePalette {
    QColor paper;
    QColor inkDense;
    QColor inkHeavy;
    QColor inkMedium;
    QColor inkLight;
    QColor inkFaint;
    QColor cinnabar;
    QColor cinnabarDark;
    QColor sealRed;
    QColor washWarm;
    QColor cellBgA;
    QColor cellBgB;
    QColor vptrBg;
    QColor zoomBg;
    QColor zoomBorder;
    QColor zoomText;
    QColor zoomHover;
    QColor zoomPress;


    static PolyThemePalette fromSemantic(QColor bg, QColor panel,
                                         QColor accent, QColor text,
                                         QColor textSec);
    // 浅色模式
    static PolyThemePalette inkWashDefault();
    // 深色模式
    static PolyThemePalette darkDefault();
};

class PolymorphismView : public QGraphicsView {
    Q_OBJECT
    Q_PROPERTY(qreal animProgress READ animProgress WRITE setAnimProgress)
public:
    enum ViewMode {
        InheritanceTree,
        StaticBinding,
        DynamicBinding
    };

    explicit PolymorphismView(QWidget *parent = nullptr);
    void visualize(const ParseResult &result);

    qreal animProgress() const { return m_animProgress; }
    void setAnimProgress(qreal p);

    void setViewMode(ViewMode mode);
    ViewMode viewMode() const { return m_viewMode; }

    // 主题
    void setThemeColors(const QColor &bg, const QColor &panel,
                        const QColor &accent, const QColor &text,
                        const QColor &textSec);

    // 缩放
    qreal currentScale() const { return m_scale; }
    void exportToImage(const QString &filePath);

    // 逐步可视化
    void visualizeStep(const ExecutionStep &step, const ParseResult &fullResult);
    void clearStepHighlight();

public slots:
    void playAnimation();
    void zoomIn();
    void zoomOut();
    void zoomReset();

protected:
    void wheelEvent(QWheelEvent *event) override;
    void resizeEvent(QResizeEvent *event) override;

private:
    void clearScene();
    void refreshScrollbars();
    void drawInheritanceTree(const ParseResult &result);
    void drawStaticBindingDiagram(const ParseResult &result);
    void drawDynamicBindingDiagram(const ParseResult &result);

    void drawMountainSilhouette(qreal bottomY, qreal width);
    void drawCloudBand(qreal y, qreal width, qreal alpha);
    void drawSectionSeal(const QString &text, qreal x, qreal y);

    struct NodeMetrics {
        qreal w, h;
        qreal textStartY;
        QVector<qreal> lineYs;
        QVector<qreal> lineWs;
    };
    NodeMetrics measureNode(const ClassInfo &ci) const;
    QSizeF measureText(const QString &text, const QFont &font) const;
    QString elideText(const QString &text, const QFont &font, qreal maxW) const;

    QGraphicsRectItem* addInkNode(qreal x, qreal y, qreal w, qreal h,
                                   const QColor &border, int borderW,
                                   const QColor &fill);
    QGraphicsTextItem* addInkLabel(const QString &text, qreal x, qreal y,
                                    const QColor &color, int pt, bool bold);
    void addInkEdge(qreal x1, qreal y1, qreal x2, qreal y2,
                    const QColor &color, qreal width, bool dashed,
                    const QString &label = QString());
    void addEdgeLabel(const QString &text,
                      qreal mx, qreal my, qreal angle,
                      const QColor &textColor, const QColor &bgColor);
    QGraphicsLineItem* addInkHLine(qreal x, qreal y, qreal w,
                                    const QColor &color, qreal width);

    // 缩放控件
    void setupZoomControls();
    void updateZoomLabel();
    void positionZoomControls();
    void reapplyZoomStyles();

    QGraphicsScene *m_scene;
    qreal m_animProgress = 0.0;
    ParseResult m_currentResult;

    QMap<QString, NodeItem*> m_nodeItems;

    QSequentialAnimationGroup *m_animSeq = nullptr;
    ViewMode m_viewMode = InheritanceTree;

    // 主题
    PolyThemePalette m_pal;

    // 缩放状态
    qreal m_scale = 1.0;
    QPushButton *m_zoomInBtn = nullptr;
    QPushButton *m_zoomOutBtn = nullptr;
    QPushButton *m_zoomResetBtn = nullptr;
    QLabel *m_zoomLabel = nullptr;

    // 逐步信息栏
    QGraphicsRectItem* m_stepInfoBar = nullptr;
    QGraphicsTextItem* m_stepInfoText = nullptr;

    // 步骤模式状态（在视图模式切换之间保留）
    bool m_inStepMode = false;
    ExecutionStep m_currentStepData;

    void drawStepInfoBar(const ExecutionStep &step);
};
