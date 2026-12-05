#pragma once

#include <QColor>
#include <QIcon>
#include <QString>

namespace glacier::icons {

// Icons from qlementine-icons (monochrome SVGs, ":/qlementine/icons/16/…").
// They are drawn in a color instead of their own black, so they read well in
// the Glacier dark theme and in any system style.

// Tinted from the application palette at paint time, so a live theme switch
// recolors them: WindowText (normal), disabled WindowText (disabled),
// HighlightedText (active/selected, e.g. the highlighted menu entry).
QIcon themed(const QString &svgPath);

// Always the given color (disabled: the same color, faded), for icons on a
// background that does not follow the theme, such as the ≡ button.
QIcon fixed(const QString &svgPath, const QColor &color);

// The color a themed icon is drawn in for the given mode.
QColor themedColor(QIcon::Mode mode);

} // namespace glacier::icons
