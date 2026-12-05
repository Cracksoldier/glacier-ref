#pragma once

#include "glacier/core/BoardDocument.h"

#include <QColor>
#include <QDialog>
#include <QList>

class QLabel;
class QPlainTextEdit;
class QRadioButton;
class QToolButton;

namespace glacier {

// Style of a connection between groups (spec §3): arrows (none, one
// direction, both), one color from presets or a custom color, and the
// optional label that says what the connection means.
class ConnectionStyleDialog : public QDialog
{
    Q_OBJECT

public:
    ConnectionStyleDialog(const ConnectorData &connector, QWidget *parent = nullptr);

    ConnectorArrows arrows() const;
    quint32 color() const { return m_color.rgba() | 0xFF000000u; }
    QString label() const;

    // Light gray (the default) followed by the group frame presets.
    static QList<quint32> presets();
    // Puts the cursor in the label (double-click on a connection).
    void focusLabel();
    void setColorForTesting(quint32 argb) { setColor(QColor::fromRgba(argb)); }

private:
    void setColor(const QColor &color);
    void pickCustom();

    QColor m_color;
    QRadioButton *m_none = nullptr;
    QRadioButton *m_forward = nullptr;
    QRadioButton *m_both = nullptr;
    QList<QToolButton *> m_swatches;
    QLabel *m_preview = nullptr;
    QPlainTextEdit *m_label = nullptr;
    QLabel *m_counter = nullptr;
};

} // namespace glacier
