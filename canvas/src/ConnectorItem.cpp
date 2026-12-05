#include "glacier/canvas/ConnectorItem.h"

#include <QFontMetricsF>
#include <QGuiApplication>
#include <QPainter>
#include <QPainterPath>
#include <QPainterPathStroker>

namespace glacier::canvas {

namespace {

// Margin around the line that covers the cosmetic pen and the selection halo
// (8 device pixels) down to the minimum zoom (0.01).
constexpr double LineMargin = 8.0 / 0.01;
constexpr double ArrowLength = 12.0; // device pixels
constexpr double ArrowWidth = 10.0;
constexpr double LabelMaxWidth = 240.0;
constexpr double LabelPadding = 5.0;

QColor opaque(quint32 argb)
{
    QColor c = QColor::fromRgba(argb);
    c.setAlpha(255);
    return c;
}

QPointF centreOf(const QPolygonF &polygon)
{
    if (polygon.isEmpty())
        return {};
    QPointF sum;
    const qsizetype n = polygon.isClosed() ? polygon.size() - 1 : polygon.size();
    for (qsizetype i = 0; i < n; ++i)
        sum += polygon[i];
    return sum / double(std::max<qsizetype>(1, n));
}

// A filled triangle whose tip is at (0, 0), pointing along +x.
class ArrowHead final : public QGraphicsItem
{
public:
    explicit ArrowHead(QGraphicsItem *parent)
        : QGraphicsItem(parent)
    {
        setFlag(ItemIgnoresTransformations);
    }
    int type() const override { return ConnectorItem::ArrowType; }
    QRectF boundingRect() const override { return {-ArrowLength - 1, -ArrowWidth / 2 - 1, ArrowLength + 2, ArrowWidth + 2}; }
    void paint(QPainter *painter, const QStyleOptionGraphicsItem *, QWidget *) override
    {
        painter->setRenderHint(QPainter::Antialiasing, true);
        painter->setPen(Qt::NoPen);
        painter->setBrush(color);
        const QPointF points[] = {{0, 0}, {-ArrowLength, -ArrowWidth / 2}, {-ArrowLength * 0.8, 0},
                                  {-ArrowLength, ArrowWidth / 2}};
        painter->drawPolygon(points, 4);
    }
    QColor color;
};

// The label box, centred at (0, 0), in device pixels.
class LabelBox final : public QGraphicsItem
{
public:
    explicit LabelBox(QGraphicsItem *parent)
        : QGraphicsItem(parent)
    {
        setFlag(ItemIgnoresTransformations);
    }
    int type() const override { return ConnectorItem::LabelType; }
    QRectF boundingRect() const override { return m_box.adjusted(-2, -2, 2, 2); }
    void paint(QPainter *painter, const QStyleOptionGraphicsItem *, QWidget *) override
    {
        painter->setRenderHint(QPainter::Antialiasing, true);
        painter->setPen(QPen(border, selected ? 2.0 : 1.0));
        painter->setBrush(QColor(0x20, 0x23, 0x27, 230));
        painter->drawRoundedRect(m_box, 4, 4);
        painter->setFont(m_font); // the font the box was measured with
        painter->setPen(QColor(0xE6, 0xE6, 0xE6));
        painter->drawText(m_box.adjusted(LabelPadding, LabelPadding, -LabelPadding, -LabelPadding),
                          Qt::AlignCenter | Qt::TextWordWrap, text);
    }
    void setText(const QString &t)
    {
        prepareGeometryChange();
        text = t;
        m_font = font();
        const QFontMetricsF metrics(m_font);
        const QRectF r = metrics.boundingRect(QRectF(0, 0, LabelMaxWidth, 10000), Qt::AlignCenter | Qt::TextWordWrap, text);
        const QSizeF size(r.width() + 2 * LabelPadding, r.height() + 2 * LabelPadding);
        m_box = QRectF(QPointF(-size.width() / 2, -size.height() / 2), size);
    }
    static QFont font()
    {
        QFont f = QGuiApplication::font();
        f.setPixelSize(12);
        return f;
    }
    QString text;
    QColor border;
    bool selected = false;

private:
    QRectF m_box;
    QFont m_font;
};

} // namespace

ConnectorItem::ConnectorItem(const ConnectorData &data)
    : m_data(data)
{
    setZValue(-1.0); // below every board item (their z starts at 1)
    setAcceptedMouseButtons(Qt::NoButton); // the view hit-tests connections itself
    m_arrowAtTo = new ArrowHead(this);
    m_arrowAtFrom = new ArrowHead(this);
    m_label = new LabelBox(this);
    relayout();
}

void ConnectorItem::setData(const ConnectorData &data)
{
    m_data = data;
    relayout();
    update();
}

void ConnectorItem::setEndpoints(const QPolygonF &from, const QPolygonF &to)
{
    m_from = from;
    m_to = to;
    relayout();
}

void ConnectorItem::setConnectorSelected(bool selected)
{
    if (m_selected == selected)
        return;
    m_selected = selected;
    static_cast<LabelBox *>(m_label)->selected = selected;
    m_label->update();
    update();
}

QPointF ConnectorItem::exitPoint(const QPolygonF &inside, QPointF target)
{
    const QPointF centre = centreOf(inside);
    const QLineF ray(centre, target);
    QPointF best = centre;
    double bestT = -1.0;
    for (qsizetype i = 0; i + 1 < inside.size(); ++i) {
        QPointF hit;
        if (ray.intersects(QLineF(inside[i], inside[i + 1]), &hit) != QLineF::BoundedIntersection)
            continue;
        const double t = QLineF(centre, hit).length();
        if (t > bestT) {
            bestT = t;
            best = hit;
        }
    }
    if (!inside.isClosed() && inside.size() > 2) {
        QPointF hit;
        if (ray.intersects(QLineF(inside.last(), inside.first()), &hit) == QLineF::BoundedIntersection
            && QLineF(centre, hit).length() > bestT)
            best = hit;
    }
    return best;
}

void ConnectorItem::relayout()
{
    prepareGeometryChange();
    m_line = QLineF();
    if (!m_from.isEmpty() && !m_to.isEmpty()) {
        const QPointF a = exitPoint(m_from, centreOf(m_to));
        const QPointF b = exitPoint(m_to, centreOf(m_from));
        // Overlapping outlines: the segment would run backwards; hide it.
        const QLineF centres(centreOf(m_from), centreOf(m_to));
        const QLineF clipped(a, b);
        if (clipped.length() > 1e-6 && QPointF::dotProduct(clipped.p2() - clipped.p1(), centres.p2() - centres.p1()) > 0)
            m_line = clipped;
    }
    const bool visible = !m_line.isNull();
    const QColor color = opaque(m_data.color);
    auto *toArrow = static_cast<ArrowHead *>(m_arrowAtTo);
    auto *fromArrow = static_cast<ArrowHead *>(m_arrowAtFrom);
    toArrow->color = color;
    fromArrow->color = color;
    toArrow->setVisible(visible && m_data.arrows != ConnectorArrows::None);
    fromArrow->setVisible(visible && m_data.arrows == ConnectorArrows::Both);
    if (visible) {
        toArrow->setPos(m_line.p2());
        toArrow->setRotation(-m_line.angle()); // QLineF angles are counter-clockwise
        fromArrow->setPos(m_line.p1());
        fromArrow->setRotation(-m_line.angle() + 180.0);
    }
    auto *label = static_cast<LabelBox *>(m_label);
    label->border = color;
    label->setText(m_data.label);
    label->setVisible(visible && !m_data.label.isEmpty());
    if (visible)
        label->setPos(m_line.center());
    update();
}

QRectF ConnectorItem::boundingRect() const
{
    if (m_line.isNull())
        return {};
    return QRectF(m_line.p1(), m_line.p2()).normalized().adjusted(-LineMargin, -LineMargin, LineMargin, LineMargin);
}

QPainterPath ConnectorItem::shape() const
{
    QPainterPath path;
    if (m_line.isNull())
        return path;
    path.moveTo(m_line.p1());
    path.lineTo(m_line.p2());
    QPainterPathStroker stroker;
    stroker.setWidth(1.0);
    return stroker.createStroke(path);
}

void ConnectorItem::paint(QPainter *painter, const QStyleOptionGraphicsItem *, QWidget *)
{
    if (m_line.isNull())
        return;
    painter->setRenderHint(QPainter::Antialiasing, true);
    if (m_selected) {
        QPen halo(QColor(0x5F, 0xA8, 0xD3, 110), 7.0);
        halo.setCosmetic(true);
        halo.setCapStyle(Qt::RoundCap);
        painter->setPen(halo);
        painter->drawLine(m_line);
    }
    QPen pen(opaque(m_data.color), m_selected ? 3.5 : 2.0);
    pen.setCosmetic(true);
    pen.setCapStyle(Qt::RoundCap);
    painter->setPen(pen);
    painter->drawLine(m_line);
}

} // namespace glacier::canvas
