#include "ConnectionStyleDialog.h"

#include "GroupStyleDialog.h"

#include <QButtonGroup>
#include <QColorDialog>
#include <QDialogButtonBox>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QPainter>
#include <QPixmap>
#include <QPlainTextEdit>
#include <QRadioButton>
#include <QSignalBlocker>
#include <QTextCursor>
#include <QToolButton>
#include <QVBoxLayout>

using namespace Qt::StringLiterals;

namespace glacier {

namespace {

QPixmap lineSwatch(const QColor &color, QSize size)
{
    QPixmap pixmap(size);
    pixmap.fill(Qt::transparent);
    QPainter p(&pixmap);
    p.setRenderHint(QPainter::Antialiasing, true);
    p.setPen(QPen(color, 3, Qt::SolidLine, Qt::RoundCap));
    p.drawLine(QPointF(3, size.height() / 2.0), QPointF(size.width() - 3, size.height() / 2.0));
    return pixmap;
}

// A small preview of the arrow style, for the radio buttons.
QPixmap arrowPreview(ConnectorArrows arrows, const QColor &color)
{
    QPixmap pixmap(QSize(44, 14));
    pixmap.fill(Qt::transparent);
    QPainter p(&pixmap);
    p.setRenderHint(QPainter::Antialiasing, true);
    p.setPen(QPen(color, 2));
    p.drawLine(QPointF(3, 7), QPointF(41, 7));
    p.setPen(Qt::NoPen);
    p.setBrush(color);
    auto head = [&p](double tipX, double dir) {
        const QPointF points[] = {{tipX, 7}, {tipX - dir * 8, 2.5}, {tipX - dir * 8, 11.5}};
        p.drawPolygon(points, 3);
    };
    if (arrows != ConnectorArrows::None)
        head(42, 1);
    if (arrows == ConnectorArrows::Both)
        head(2, -1);
    return pixmap;
}

} // namespace

QList<quint32> ConnectionStyleDialog::presets()
{
    QList<quint32> colors{DefaultConnectorColor};
    colors.append(GroupStyleDialog::presets());
    return colors;
}

ConnectionStyleDialog::ConnectionStyleDialog(const ConnectorData &connector, QWidget *parent)
    : QDialog(parent)
{
    setWindowTitle(tr("Connection Style"));
    const QColor previewColor = palette().color(QPalette::WindowText);

    m_none = new QRadioButton(tr("Line only"), this);
    m_forward = new QRadioButton(tr("One direction"), this);
    m_both = new QRadioButton(tr("Both directions"), this);
    m_none->setObjectName(u"arrowsNone"_s);
    m_forward->setObjectName(u"arrowsForward"_s);
    m_both->setObjectName(u"arrowsBoth"_s);
    auto *arrowGroup = new QButtonGroup(this);
    auto *arrowsLayout = new QVBoxLayout;
    for (auto [button, kind] : {std::pair{m_none, ConnectorArrows::None}, std::pair{m_forward, ConnectorArrows::Forward},
                                std::pair{m_both, ConnectorArrows::Both}}) {
        button->setIcon(arrowPreview(kind, previewColor));
        button->setIconSize(QSize(44, 14));
        arrowGroup->addButton(button);
        arrowsLayout->addWidget(button);
    }
    (connector.arrows == ConnectorArrows::None    ? m_none
     : connector.arrows == ConnectorArrows::Both ? m_both
                                             : m_forward)
        ->setChecked(true);

    auto *colors = new QHBoxLayout;
    colors->setSpacing(4);
    const QStringList names = {tr("Light gray"), tr("Glacier blue"), tr("Teal"),   tr("Green"), tr("Yellow"),
                               tr("Orange"),     tr("Red"),          tr("Purple"), tr("Gray")};
    const QList<quint32> argb = presets();
    for (qsizetype i = 0; i < argb.size(); ++i) {
        const QColor c = QColor::fromRgba(argb[i]);
        auto *button = new QToolButton(this);
        button->setObjectName(u"swatch%1"_s.arg(i));
        button->setIcon(lineSwatch(c, QSize(22, 22)));
        button->setIconSize(QSize(22, 22));
        button->setAutoRaise(true);
        button->setCheckable(true);
        button->setToolTip(names.value(i));
        connect(button, &QToolButton::clicked, this, [this, c] { setColor(c); });
        colors->addWidget(button);
        m_swatches.append(button);
    }
    auto *custom = new QToolButton(this);
    custom->setObjectName(u"customColor"_s);
    custom->setText(tr("Custom…"));
    connect(custom, &QToolButton::clicked, this, &ConnectionStyleDialog::pickCustom);
    colors->addWidget(custom);
    colors->addStretch();
    m_preview = new QLabel(this);
    m_preview->setObjectName(u"colorPreview"_s);

    m_label = new QPlainTextEdit(connector.label, this);
    m_label->setObjectName(u"connectionLabel"_s);
    m_label->setPlaceholderText(tr("Optional, e.g. \"inspired by\" or \"variant of\""));
    m_label->setTabChangesFocus(true);
    m_label->setFixedHeight(m_label->fontMetrics().lineSpacing() * 4 + 12);
    m_counter = new QLabel(this);
    m_counter->setObjectName(u"labelCounter"_s);
    m_counter->setAlignment(Qt::AlignRight);
    // The model's limit, enforced while typing (also for pasted text), with
    // a counter, instead of cutting the text when OK is pressed.
    auto limitLabel = [this] {
        const qsizetype max = BoardDocument::MaxConnectorLabelLength;
        QString text = m_label->toPlainText();
        if (text.size() > max) {
            const QSignalBlocker blocker(m_label);
            QTextCursor cursor = m_label->textCursor();
            const int position = std::min<int>(cursor.position(), int(max));
            text.truncate(max);
            m_label->setPlainText(text);
            cursor = m_label->textCursor();
            cursor.setPosition(position);
            m_label->setTextCursor(cursor);
        }
        m_counter->setText(tr("%1 / %2").arg(text.size()).arg(max));
    };
    connect(m_label, &QPlainTextEdit::textChanged, this, limitLabel);
    limitLabel();

    auto *form = new QFormLayout;
    form->addRow(tr("Arrows:"), arrowsLayout);
    form->addRow(tr("Color:"), colors);
    form->addRow(QString(), m_preview);
    form->addRow(tr("Label:"), m_label);
    form->addRow(QString(), m_counter);

    auto *buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, this);
    connect(buttons, &QDialogButtonBox::accepted, this, &QDialog::accept);
    connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);
    auto *layout = new QVBoxLayout(this);
    layout->addLayout(form);
    layout->addWidget(buttons);

    setColor(QColor::fromRgba(connector.color));
}

ConnectorArrows ConnectionStyleDialog::arrows() const
{
    if (m_none->isChecked())
        return ConnectorArrows::None;
    if (m_both->isChecked())
        return ConnectorArrows::Both;
    return ConnectorArrows::Forward;
}

QString ConnectionStyleDialog::label() const
{
    return m_label->toPlainText().trimmed().left(BoardDocument::MaxConnectorLabelLength);
}

void ConnectionStyleDialog::focusLabel()
{
    m_label->setFocus();
    m_label->selectAll();
}

void ConnectionStyleDialog::setColor(const QColor &color)
{
    m_color = color;
    m_color.setAlpha(255);
    const QList<quint32> argb = presets();
    for (qsizetype i = 0; i < m_swatches.size(); ++i)
        m_swatches[i]->setChecked(argb[i] == this->color());
    m_preview->setPixmap(lineSwatch(m_color, QSize(96, 16)));
    m_preview->setToolTip(m_color.name(QColor::HexRgb));
}

void ConnectionStyleDialog::pickCustom()
{
    const QColor chosen = QColorDialog::getColor(m_color, this, tr("Connection Color"));
    if (chosen.isValid())
        setColor(chosen);
}

} // namespace glacier
