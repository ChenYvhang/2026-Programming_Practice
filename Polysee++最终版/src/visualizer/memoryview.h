#pragma once
#include <QGraphicsView>
#include <QGraphicsScene>
#include <QPropertyAnimation>
#include <QFontMetrics>
#include <QWheelEvent>
#include <QPushButton>
#include <QLabel>
#include <QPainter>
#include <QGraphicsRectItem>
#include <QContextMenuEvent>
#include <QMouseEvent>
#include "model/parseddata.h"

class NodeItem;
class ConnectionLineItem;

struct MemRow {
    enum Type { Vptr, Member, BaseHeader, Padding };
    QString label;
    int offset = 0;
    int size = 0;
    Type type = Member;
};
using MemRowList = QVector<MemRow>;


// 主题调色板
struct MemThemePalette {
    QColor paper;
    QColor inkDense;
    QColor inkHeavy;
    QColor inkMedium;
    QColor inkLight;
    QColor inkFaint;
    QColor cinnabar;
    QColor cinnabarDark;
    QColor sealRed;
    QColor stackBorder;
    QColor stackHeader;
    QColor heapBorder;
    QColor heapHeader;
    QColor cellBgA;
    QColor cellBgB;
    QColor paddingBg;
    QColor vptrBg;
    QColor zoomBg;
    QColor zoomBorder;
    QColor zoomText;
    QColor zoomHover;
    QColor zoomPress;

    static MemThemePalette fromSemantic(QColor bg, QColor panel,
                                        QColor accent, QColor text,
                                        QColor textSec);
    static MemThemePalette inkWashDefault();
    static MemThemePalette darkDefault();
};

class MemoryView : public QGraphicsView {
    Q_OBJECT
    Q_PROPERTY(qreal animProgress READ animProgress WRITE setAnimProgress)
public:
    explicit MemoryView(QWidget *parent = nullptr);
    void visualize(const ParseResult &result);

    // 逐步可视化
    void visualizeStep(const ExecutionStep &step, const ParseResult &fullResult);
    void highlightNewlyCreatedObjects(const QStringList &objectNames);
    void clearStepHighlight();

    qreal animProgress() const { return m_animProgress; }
    void setAnimProgress(qreal p);

    // 主题
    void setThemeColors(const QColor &bg, const QColor &panel,
                        const QColor &accent, const QColor &text,
                        const QColor &textSec);

    // 缩放
    qreal currentScale() const { return m_scale; }
    void exportToImage(const QString &filePath);

    // AI驱动的导航和what-if
    bool focusAndPulse(const QString &selector);
    void visualizeWhatIf(const ParseResult &hypotheticalResult, const QString &title, const QString &note);

signals:
    void explainElementRequested(const QString &question, const QString &elementContext);
    void focusElementRequested(const QString &selector, const QString &elementContext);

public slots:
    void zoomIn();
    void zoomOut();
    void zoomReset();

protected:
    void wheelEvent(QWheelEvent *event) override;
    void resizeEvent(QResizeEvent *event) override;
    void contextMenuEvent(QContextMenuEvent *event) override;
    void mousePressEvent(QMouseEvent *event) override;

private:
    void clearScene();
    void refreshScrollbars();

    QSizeF measure(const QString &text, const QFont &font) const;
    QString elide(const QString &text, const QFont &font, qreal maxW) const;

    // 父级感知
    void addInkRect(qreal x, qreal y, qreal w, qreal h,
                    const QColor &border, int borderW, const QColor &fill);
    QGraphicsTextItem* addLabel(const QString &text, qreal x, qreal y,
                                 const QColor &color, int pt, bool bold);
    void addHLine(qreal x, qreal y, qreal w,
                  const QColor &color, qreal width);
    QGraphicsRectItem* addRectToParent(qreal x, qreal y, qreal w, qreal h,
                         const QPen &pen, const QBrush &brush);
    QGraphicsLineItem* addLineToParent(qreal x1, qreal y1, qreal x2, qreal y2,
                         const QPen &pen);

    void drawStackColumn(const QVector<ObjectInstance> &objs,
                          const QVector<ClassInfo> &classes,
                          qreal x, qreal y, qreal w);
    void drawHeapColumn(const QVector<ObjectInstance> &objs,
                         const QVector<ClassInfo> &classes,
                         qreal x, qreal y, qreal w);
    qreal drawObjectDetail(const ObjectInstance &obj, const ClassInfo &ci,
                          const QVector<ClassInfo> &allClasses,
                          qreal x, qreal y, qreal w,
                          qreal bracketX = -1, int bracketVisible = -1,
                          const QVector<PtrRefViewer> &rightBrackets = {});
    void drawVTableBox(const ClassInfo &ci, qreal x, qreal y, qreal w);
    void collectMemRows(const ClassInfo &ci, const QVector<ClassInfo> &allClasses,
                        int baseOffset, MemRowList &rows);
    QGraphicsRectItem* drawPaddingRow(qreal x, qreal y, qreal w, int bytes,
                                      const ObjectInstance *obj = nullptr,
                                      int offset = -1);

    void drawMountainFooter(qreal bottomY, qreal width);
    void drawCloudSeparator(qreal x, qreal y, qreal w);

    // AI/检查辅助函数
    void tagItem(QGraphicsItem *item, const QString &selector,
                 const QString &kind, const QString &context);
    QString contextForRow(const ObjectInstance &obj, const ClassInfo &ci,
                          const MemRow &row) const;
    QGraphicsItem* semanticItemAt(const QPoint &viewportPos) const;
    void addWhatIfBanner(const QString &title, const QString &note);

    // 缩放
    void setupZoomControls();
    void updateZoomLabel();
    void positionZoomControls();
    void reapplyZoomStyles();

    QGraphicsScene *m_scene;
    qreal m_animProgress = 0.0;
    ParseResult m_currentResult;

    // 主题
    MemThemePalette m_pal;

    // 缩放状态
    qreal m_scale = 1.0;
    QPushButton *m_zoomInBtn = nullptr;
    QPushButton *m_zoomOutBtn = nullptr;
    QPushButton *m_zoomResetBtn = nullptr;
    QLabel *m_zoomLabel = nullptr;

    // 父级感知绘制
    QGraphicsItem *m_drawParent = nullptr;

    // 逐步可视化
    QStringList m_highlightedObjects;
    QGraphicsRectItem* m_stepInfoBar = nullptr;
    QGraphicsTextItem* m_stepInfoText = nullptr;

    // AI导航叠加层
    QVector<QGraphicsRectItem*> m_aiPulseOverlays;

    // 内存的列布局右边缘，用于 What-If 横幅对齐
    qreal m_lastContentRight = 800.0;
};
