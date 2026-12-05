#include "glacier/core/GroupFrame.h"

#include <algorithm>

namespace glacier {

GroupFrameGeometry groupFrameGeometry(const GroupFrame &frame, const QRectF &contentLocal)
{
    GroupFrameGeometry g;
    if (!frame.visible || contentLocal.isNull() || !contentLocal.isValid())
        return g;
    const double side = std::max(contentLocal.width(), contentLocal.height());
    g.padding = std::max(8.0, 0.02 * side);
    g.borderWidth = std::max(2.0, 0.003 * side);
    const double titleHeight = frame.showTitle ? std::max(24.0, 0.045 * side) : 0.0;
    g.outer = contentLocal.adjusted(-g.padding, -g.padding - titleHeight, g.padding, g.padding);
    if (frame.showTitle) {
        g.title = QRectF(g.outer.left(), g.outer.top(), g.outer.width(), titleHeight);
        g.titleFontPixelSize = titleHeight * 0.58;
    }
    return g;
}

} // namespace glacier
