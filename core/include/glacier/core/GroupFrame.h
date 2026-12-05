#pragma once

#include <QRectF>
#include <QtGlobal>

namespace glacier {

// Glacier blue: the default group frame color (ARGB, opaque).
inline constexpr quint32 DefaultGroupColor = 0xFF5FA8D3u;

// The visible frame around a group (spec §3): a colored border with a
// translucent background and an optional title bar showing the group name,
// like comment boxes in node editors.
struct GroupFrame
{
    bool visible = true;
    quint32 color = DefaultGroupColor; // ARGB; drawn opaque
    bool showTitle = false;

    friend bool operator==(const GroupFrame &, const GroupFrame &) = default;
};

// Frame geometry in group-local units. It is proportional to the content, so
// groups of large and of small pictures both get a usable frame, and it lives
// in the group's frame, so it scales, rotates and flips with the group.
struct GroupFrameGeometry
{
    QRectF outer;        // the whole frame; null if the frame is hidden or the group empty
    QRectF title;        // the title bar inside `outer` (top); null without a title
    double padding = 0.0;
    double borderWidth = 0.0;
    double titleFontPixelSize = 0.0;
};

GroupFrameGeometry groupFrameGeometry(const GroupFrame &frame, const QRectF &contentLocal);

} // namespace glacier
