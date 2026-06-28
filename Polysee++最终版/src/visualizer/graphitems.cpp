#include "visualizer/graphitems.h"
#include <QPainter>
#include <QStyleOptionGraphicsItem>
#include <QGraphicsScene>
#include <QtMath>
#include <QFontMetrics>


NodeItem::NodeItem(qreal w, qreal h, QGraphicsItem *parent)
    : QGraphicsObject(parent), m_w(w), m_h(h)
{
    // 允许拖拽并发送几何变更通知
    setFlag(QGraphicsItem::ItemIsMovable, true);
    setFlag(QGraphicsItem::ItemSendsGeometryChanges, true);
    setFlag(QGraphicsItem::ItemIsSelectable, false);
    // 防止子元素在包围矩形边缘被裁剪
    setFlag(QGraphicsItem::ItemClipsChildrenToShape, false);
}

QRectF NodeItem::boundingRect() const
{
    // 小边距以包含子矩形渗出边框
    return QRectF(-2, -2, m_w + 4, m_h + 4);
}

void NodeItem::paint(QPainter *, const QStyleOptionGraphicsItem *, QWidget *)
{
}

void NodeItem::setNodeSize(qreal w, qreal h)
{
    prepareGeometryChange();
    m_w = w;
    m_h = h;
}

// 子元素

QGraphicsRectItem* NodeItem::addChildRect(qreal x, qreal y, qreal w, qreal h,
                                          const QPen &pen, const QBrush &brush)
{
    auto *item = new QGraphicsRectItem(0, 0, w, h, this);
    item->setPos(x, y);
    item->setPen(pen);
    item->setBrush(brush);
    return item;
}

QGraphicsTextItem* NodeItem::addChildText(const QString &text, qreal x, qreal y,
                                           const QFont &font, const QColor &color)
{
    auto *item = new QGraphicsTextItem(text, this);
    item->setPos(x, y);
    item->setFont(font);
    item->setDefaultTextColor(color);
    return item;
}

QGraphicsLineItem* NodeItem::addChildLine(qreal x1, qreal y1, qreal x2, qreal y2,
                                           const QPen &pen)
{
    auto *item = new QGraphicsLineItem(x1, y1, x2, y2, this);
    item->setPen(pen);
    return item;
}

// 连线
void NodeItem::registerConnection(ConnectionLineItem *conn)
{
    if (conn && !m_connections.contains(conn))
        m_connections.append(conn);
}

void NodeItem::unregisterConnection(ConnectionLineItem *conn)
{
    m_connections.removeAll(conn);
}

// 动态连线跟随
QVariant NodeItem::itemChange(GraphicsItemChange change, const QVariant &value)
{
    if (change == ItemPositionHasChanged) {
        // 通知所有连接的线重新计算几何
        for (auto *conn : m_connections) {
            if (conn)
                conn->updateGeometry();
        }
        emit nodeMoved();
    }
    return QGraphicsObject::itemChange(change, value);
}


ConnectionLineItem::ConnectionLineItem(NodeItem *source, AnchorPoint srcAnchor,
                                       NodeItem *dest,   AnchorPoint dstAnchor,
                                       QGraphicsItem *parent)
    : QGraphicsObject(parent)
    , m_source(source)
    , m_dest(dest)
    , m_srcAnchor(srcAnchor)
    , m_dstAnchor(dstAnchor)
    , m_lineColor(QColor(85, 78, 68))
    , m_lineWidth(2.0)
    , m_dashed(false)
    , m_arrowVisible(true)
{
    if (m_source) m_source->registerConnection(this);
    if (m_dest)   m_dest->registerConnection(this);

    setFlag(QGraphicsItem::ItemIsSelectable, false);

    updateGeometry();
}

void ConnectionLineItem::setLineStyle(const QColor &color, qreal width, bool dashed)
{
    m_lineColor = color;
    m_lineWidth = width;
    m_dashed = dashed;
    update();
}

void ConnectionLineItem::setArrowVisible(bool visible)
{
    m_arrowVisible = visible;
    updateGeometry();
}

void ConnectionLineItem::setLabel(const QString &text, const QColor &textColor,
                                   const QColor &bgColor)
{
    m_labelText      = text;
    m_labelTextColor = textColor;
    m_labelBgColor   = bgColor;
    update();
}

QPointF ConnectionLineItem::getAnchorPoint(NodeItem *node, AnchorPoint anchor) const
{
    if (!node) return QPointF(0, 0);

    QPointF pos = node->scenePos();
    qreal w = node->nodeWidth();
    qreal h = node->nodeHeight();

    switch (anchor) {
    case TopCenter:    return pos + QPointF(w / 2.0, 0.0);
    case BottomCenter: return pos + QPointF(w / 2.0, h);
    case LeftCenter:   return pos + QPointF(0.0, h / 2.0);
    case RightCenter:  return pos + QPointF(w, h / 2.0);
    case Center:       return pos + QPointF(w / 2.0, h / 2.0);
    }
    return pos;
}

void ConnectionLineItem::updateGeometry()
{
    if (!m_source || !m_dest) return;

    prepareGeometryChange();

    QPointF src = getAnchorPoint(m_source, m_srcAnchor);
    QPointF dst = getAnchorPoint(m_dest,   m_dstAnchor);

    setPos(src);

    QPointF relDst = dst - src;
    m_relDst = relDst;

    qreal arrowHeight = m_arrowVisible ? 10.0 : 0.0;
    qreal ctrlOff = qMin(qAbs(relDst.x()) * 0.25, 60.0);
    if (ctrlOff < 12.0) ctrlOff = 12.0;

    qreal midY = relDst.y() / 2.0;
    qreal endY = relDst.y();

    QPainterPath path;
    path.moveTo(0, 0);

    if (m_arrowVisible) {
        // 曲线在箭头之前结束
        qreal curveEndY = endY - arrowHeight;
        qreal curveMidY = (0 + curveEndY) / 2.0;
        path.cubicTo(ctrlOff, curveMidY,
                     relDst.x() - ctrlOff, curveMidY,
                     relDst.x(), curveEndY);
    } else {
        path.cubicTo(ctrlOff, midY,
                     relDst.x() - ctrlOff, midY,
                     relDst.x(), endY);
    }

    m_path = path;

    // 计算包围矩形，为笔宽、箭头、标签留出充裕边距
    qreal margin = 20.0;
    m_bounds = path.boundingRect().adjusted(-margin, -margin, margin, margin);

    if (m_arrowVisible && !path.isEmpty()) {
        qreal arrowSize = 7.0;
        qreal ah = arrowSize * 1.4;
        QPointF tip = relDst;
        QRectF arrowRect(tip.x() - arrowSize, tip.y() - ah,
                         arrowSize * 2, ah);
        m_bounds = m_bounds.united(arrowRect);
    }

    // 计算标签位置和角度
    if (!m_labelText.isEmpty()) {
        qreal t = 0.5;
        qreal oneMinusT = 1.0 - t;
        QPointF c1(ctrlOff, 0.0);
        qreal curveEndY = m_arrowVisible ? endY - arrowHeight : endY;
        QPointF c2(relDst.x() - ctrlOff, curveEndY);
        QPointF curveEnd(relDst.x(), curveEndY);

        qreal bx = oneMinusT*oneMinusT*oneMinusT * 0.0
                 + 3.0*oneMinusT*oneMinusT*t * c1.x()
                 + 3.0*oneMinusT*t*t * c2.x()
                 + t*t*t * curveEnd.x();
        qreal by = oneMinusT*oneMinusT*oneMinusT * 0.0
                 + 3.0*oneMinusT*oneMinusT*t * c1.y()
                 + 3.0*oneMinusT*t*t * c2.y()
                 + t*t*t * curveEnd.y();

        m_labelPos = QPointF(bx, by);

        // 曲线在中点处的角度
        qreal angle = qAtan2(curveEndY, relDst.x()) * 180.0 / M_PI;
        if (angle > 90.0 || angle < -90.0)
            angle += 180.0;
        m_labelAngle = angle;
    }

    update();
}

QRectF ConnectionLineItem::boundingRect() const
{
    return m_bounds;
}

void ConnectionLineItem::paint(QPainter *painter,
                                const QStyleOptionGraphicsItem *,
                                QWidget *)
{
    if (m_path.isEmpty()) return;

    painter->setRenderHint(QPainter::Antialiasing);

    // 渗出线
    QColor bleedColor(m_lineColor.red(), m_lineColor.green(),
                      m_lineColor.blue(), m_lineColor.alpha() / 2);
    Qt::PenStyle style = m_dashed ? Qt::DashLine : Qt::SolidLine;
    QPen bleedPen(bleedColor, m_lineWidth + 1.5, style,
                  Qt::RoundCap, Qt::RoundJoin);
    painter->setPen(bleedPen);
    painter->setBrush(Qt::NoBrush);
    painter->drawPath(m_path);

    // 主线
    QPen mainPen(m_lineColor, m_lineWidth, style, Qt::RoundCap, Qt::RoundJoin);
    painter->setPen(mainPen);
    painter->drawPath(m_path);

    // 目标端箭头
    if (m_arrowVisible) {
        qreal arrowSize = 7.0;
        qreal arrowHeight = arrowSize * 1.4;
        QPointF tip = m_relDst;

        QPolygonF arrow;
        arrow << tip
              << QPointF(tip.x() - arrowSize, tip.y() - arrowHeight)
              << QPointF(tip.x() + arrowSize, tip.y() - arrowHeight);

        painter->setPen(Qt::NoPen);
        painter->setBrush(m_lineColor);
        painter->drawPolygon(arrow);
    }

    // 边标签
    if (!m_labelText.isEmpty()) {
        QFont labelFont;
        labelFont.setPointSize(8);
        QFontMetrics fm(labelFont);
        qreal tw = fm.horizontalAdvance(m_labelText);
        qreal th = fm.height();
        qreal pad = 4.0;

        painter->save();
        painter->translate(m_labelPos);
        painter->rotate(m_labelAngle);

        // 背景遮罩
        painter->setPen(Qt::NoPen);
        painter->setBrush(m_labelBgColor);
        painter->drawRect(QRectF(-tw / 2.0 - pad, -th / 2.0 - 2,
                                  tw + 2.0 * pad, th + 4.0));

        // 文本
        painter->setPen(m_labelTextColor);
        painter->setFont(labelFont);
        painter->drawText(QRectF(-tw / 2.0, -th / 2.0, tw, th),
                          Qt::AlignCenter, m_labelText);
        painter->restore();
    }
}
