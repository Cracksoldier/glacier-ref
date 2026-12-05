#pragma once

#include "glacier/core/BoardDocument.h"

#include <QGraphicsItem>
#include <QLineF>
#include <QPolygonF>

namespace glacier::canvas {

// A connection between two groups (spec §3): a straight line from frame border
// to frame border, arrowheads and an optional label. Not a BoardItem: it is
// never part of the item selection, transforms or layout; it follows its
// groups. The line is a cosmetic pen; arrowheads and the label are children
// that ignore the view transform, so all keep their on-screen size at every
// zoom. Lies below all board items.
class ConnectorItem : public QGraphicsItem
{
public:
    enum { Type = UserType + 4 };
    // Child item types (for hit testing).
    enum { ArrowType = UserType + 5, LabelType = UserType + 6 };

    explicit ConnectorItem(const ConnectorData &data);

    int type() const override { return Type; }
    QRectF boundingRect() const override;
    QPainterPath shape() const override;
    void paint(QPainter *painter, const QStyleOptionGraphicsItem *option, QWidget *widget) override;

    const Id &entityId() const { return m_data.id; }
    const ConnectorData &data() const { return m_data; }
    void setData(const ConnectorData &data);

    // The two groups' visible outlines in scene coordinates (frame polygon,
    // or the content rectangle when the frame is hidden).
    void setEndpoints(const QPolygonF &from, const QPolygonF &to);
    // The drawn segment (clipped at both outlines); null if the outlines overlap.
    QLineF line() const { return m_line; }

    // Measures the label again (the application font changed).
    void refreshLabel() { relayout(); }

    void setConnectorSelected(bool selected);
    bool isConnectorSelected() const { return m_selected; }

    // Clips the segment from the centre of `inside` towards `target` at the
    // outline of `inside`; returns the centre if the segment never leaves it.
    static QPointF exitPoint(const QPolygonF &inside, QPointF target);

private:
    void relayout();

    ConnectorData m_data;
    QPolygonF m_from;
    QPolygonF m_to;
    QLineF m_line;
    bool m_selected = false;
    QGraphicsItem *m_arrowAtTo = nullptr;
    QGraphicsItem *m_arrowAtFrom = nullptr;
    QGraphicsItem *m_label = nullptr;
};

} // namespace glacier::canvas
