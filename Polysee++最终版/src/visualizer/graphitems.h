#pragma once
#include <QGraphicsObject>
#include <QGraphicsRectItem>
#include <QGraphicsTextItem>
#include <QGraphicsLineItem>
#include <QGraphicsScene>
#include <QPen>
#include <QBrush>
#include <QFont>
#include <QColor>
#include <QPainterPath>
#include <QList>
#include <QPointF>
#include <QRectF>

// 前向声明
class ConnectionLineItem;


// 可拖拽的可视化节点容器
class NodeItem : public QGraphicsObject {
    Q_OBJECT
public:
    explicit NodeItem(qreal w, qreal h, QGraphicsItem *parent = nullptr);

    // 所有创建的子元素会自动随此节点移动。
    QGraphicsRectItem* addChildRect(qreal x, qreal y, qreal w, qreal h,
                                    const QPen &pen, const QBrush &brush);
    QGraphicsTextItem* addChildText(const QString &text, qreal x, qreal y,
                                    const QFont &font, const QColor &color);
    QGraphicsLineItem* addChildLine(qreal x1, qreal y1, qreal x2, qreal y2,
                                    const QPen &pen);

    // 连线
    void registerConnection(ConnectionLineItem *conn);
    void unregisterConnection(ConnectionLineItem *conn);

    // 尺寸
    qreal nodeWidth()  const { return m_w; }
    qreal nodeHeight() const { return m_h; }
    void setNodeSize(qreal w, qreal h);

    // QGraphicsItem接口
    QRectF boundingRect() const override;
    void paint(QPainter *painter, const QStyleOptionGraphicsItem *option,
               QWidget *widget) override;

signals:
    void nodeMoved();

protected:
    QVariant itemChange(GraphicsItemChange change, const QVariant &value) override;

private:
    qreal m_w;
    qreal m_h;
    QList<ConnectionLineItem*> m_connections;
};


// 两个 NodeItem 之间的动态连线
class ConnectionLineItem : public QGraphicsObject {
    Q_OBJECT
public:
    enum AnchorPoint {
        TopCenter,
        BottomCenter,
        LeftCenter,
        RightCenter,
        Center
    };

    ConnectionLineItem(NodeItem *source, AnchorPoint srcAnchor,
                       NodeItem *dest,   AnchorPoint dstAnchor,
                       QGraphicsItem *parent = nullptr);

    // 样式
    void setLineStyle(const QColor &color, qreal width, bool dashed);
    void setArrowVisible(bool visible);
    void setLabel(const QString &text, const QColor &textColor,
                  const QColor &bgColor);

    // 节点访问
    NodeItem* sourceNode() const { return m_source; }
    NodeItem* destNode()   const { return m_dest; }

    // 几何更新（节点移动时调用）
    void updateGeometry();

    // QGraphicsItem接口
    QRectF boundingRect() const override;
    void paint(QPainter *painter, const QStyleOptionGraphicsItem *option,
               QWidget *widget) override;

private:
    QPointF getAnchorPoint(NodeItem *node, AnchorPoint anchor) const;

    NodeItem *m_source;
    NodeItem *m_dest;
    AnchorPoint m_srcAnchor;
    AnchorPoint m_dstAnchor;

    // 样式
    QColor m_lineColor;
    qreal  m_lineWidth;
    bool   m_dashed;
    bool   m_arrowVisible;

    // 标签
    QString m_labelText;
    QColor  m_labelTextColor;
    QColor  m_labelBgColor;

    // 内存模块的几何信息
    QRectF       m_bounds;
    QPainterPath m_path;
    QPointF      m_relDst;  // 目标点相对于源节点的坐标（item坐标系）
    QPointF      m_labelPos;   // 标签中点在item坐标系中的位置
    qreal        m_labelAngle;
};
