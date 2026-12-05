#pragma once

#include "glacier/core/GroupFrame.h"

#include <QColor>
#include <QDialog>
#include <QList>
#include <QString>

class QCheckBox;
class QLabel;
class QLineEdit;
class QToolButton;

namespace glacier {

// Frame of groups (spec §3): visible or not, one color (border, translucent
// background, title bar) from presets or a custom color, and the optional
// title, which shows the group name. The name field is only offered for a
// single group.
class GroupStyleDialog : public QDialog
{
    Q_OBJECT

public:
    GroupStyleDialog(const GroupFrame &frame, const QString &name, bool singleGroup, QWidget *parent = nullptr);

    GroupFrame frame() const;
    QString name() const;

    // The preset colors (ARGB), first is the default.
    static QList<quint32> presets();
    // For tests: choose a color as the swatches and the custom picker do.
    void setColorForTesting(quint32 argb) { setColor(QColor::fromRgba(argb)); }

private:
    void setColor(const QColor &color);
    void pickCustom();
    void updateEnabled();

    QColor m_color;
    QCheckBox *m_visible = nullptr;
    QCheckBox *m_showTitle = nullptr;
    QLineEdit *m_name = nullptr;
    QLabel *m_preview = nullptr;
    QList<QToolButton *> m_swatches;
    QToolButton *m_custom = nullptr;
};

} // namespace glacier
