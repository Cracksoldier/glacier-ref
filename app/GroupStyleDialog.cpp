#include "GroupStyleDialog.h"

#include <QCheckBox>
#include <QColorDialog>
#include <QDialogButtonBox>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QPainter>
#include <QPixmap>
#include <QToolButton>
#include <QVBoxLayout>

using namespace Qt::StringLiterals;

namespace glacier {

namespace {

QPixmap swatch(const QColor &color, QSize size)
{
    QPixmap pixmap(size);
    pixmap.fill(Qt::transparent);
    QPainter p(&pixmap);
    p.setRenderHint(QPainter::Antialiasing, true);
    QColor background = color;
    background.setAlpha(60);
    const QRectF r = QRectF(pixmap.rect()).adjusted(1, 1, -1, -1);
    p.setBrush(background);
    p.setPen(QPen(color, 2));
    p.drawRoundedRect(r, 3, 3);
    return pixmap;
}

} // namespace

QList<quint32> GroupStyleDialog::presets()
{
    return {DefaultGroupColor, 0xFF3FB6A8u, 0xFF6CBF5Au, 0xFFE3C24Fu,
            0xFFE58A3Au,       0xFFD9534Fu, 0xFF9B6BD3u, 0xFF8A929Cu};
}

GroupStyleDialog::GroupStyleDialog(const GroupFrame &frame, const QString &name, bool singleGroup, QWidget *parent)
    : QDialog(parent)
{
    setWindowTitle(tr("Group Style"));

    m_visible = new QCheckBox(tr("Show frame"), this);
    m_visible->setObjectName(u"showFrame"_s);
    m_visible->setChecked(frame.visible);

    // Color: preset swatches and a custom color.
    auto *colors = new QHBoxLayout;
    colors->setSpacing(4);
    const QStringList names = {tr("Glacier blue"), tr("Teal"),   tr("Green"),  tr("Yellow"),
                               tr("Orange"),       tr("Red"),    tr("Purple"), tr("Gray")};
    const QList<quint32> colorsArgb = presets();
    for (qsizetype i = 0; i < colorsArgb.size(); ++i) {
        const QColor c = QColor::fromRgba(colorsArgb[i]);
        auto *button = new QToolButton(this);
        button->setObjectName(u"swatch%1"_s.arg(i));
        button->setIcon(swatch(c, QSize(22, 22)));
        button->setIconSize(QSize(22, 22));
        button->setAutoRaise(true);
        button->setCheckable(true);
        button->setToolTip(names.value(i));
        connect(button, &QToolButton::clicked, this, [this, c] { setColor(c); });
        colors->addWidget(button);
        m_swatches.append(button);
    }
    m_custom = new QToolButton(this);
    m_custom->setObjectName(u"customColor"_s);
    m_custom->setText(tr("Custom…"));
    connect(m_custom, &QToolButton::clicked, this, &GroupStyleDialog::pickCustom);
    colors->addWidget(m_custom);
    colors->addStretch();

    m_preview = new QLabel(this);
    m_preview->setObjectName(u"colorPreview"_s);

    m_showTitle = new QCheckBox(tr("Show title"), this);
    m_showTitle->setObjectName(u"showTitle"_s);
    m_showTitle->setChecked(frame.showTitle);
    m_name = new QLineEdit(name, this);
    m_name->setObjectName(u"titleText"_s);
    m_name->setMaxLength(256);
    m_name->setEnabled(singleGroup);
    if (!singleGroup)
        m_name->setPlaceholderText(tr("Each group keeps its own name"));

    auto *form = new QFormLayout;
    form->addRow(m_visible);
    form->addRow(tr("Color:"), colors);
    form->addRow(QString(), m_preview);
    form->addRow(m_showTitle);
    form->addRow(tr("Title:"), m_name);

    auto *buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, this);
    connect(buttons, &QDialogButtonBox::accepted, this, &QDialog::accept);
    connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);
    auto *layout = new QVBoxLayout(this);
    layout->addLayout(form);
    layout->addWidget(buttons);

    connect(m_visible, &QCheckBox::toggled, this, &GroupStyleDialog::updateEnabled);
    connect(m_showTitle, &QCheckBox::toggled, this, &GroupStyleDialog::updateEnabled);
    m_name->setProperty("singleGroup", singleGroup);
    setColor(QColor::fromRgba(frame.color));
    updateEnabled();
}

GroupFrame GroupStyleDialog::frame() const
{
    GroupFrame f;
    f.visible = m_visible->isChecked();
    f.color = m_color.rgba() | 0xFF000000u;
    f.showTitle = m_showTitle->isChecked();
    return f;
}

QString GroupStyleDialog::name() const
{
    return m_name->isEnabled() ? m_name->text() : QString();
}

void GroupStyleDialog::setColor(const QColor &color)
{
    m_color = color;
    m_color.setAlpha(255);
    const QList<quint32> colorsArgb = presets();
    for (qsizetype i = 0; i < m_swatches.size(); ++i)
        m_swatches[i]->setChecked(colorsArgb[i] == (m_color.rgba() | 0xFF000000u));
    m_preview->setPixmap(swatch(m_color, QSize(96, 22)));
    m_preview->setToolTip(m_color.name(QColor::HexRgb));
}

void GroupStyleDialog::pickCustom()
{
    const QColor chosen = QColorDialog::getColor(m_color, this, tr("Group Color"));
    if (chosen.isValid())
        setColor(chosen);
}

void GroupStyleDialog::updateEnabled()
{
    const bool visible = m_visible->isChecked();
    for (QToolButton *b : std::as_const(m_swatches))
        b->setEnabled(visible);
    m_custom->setEnabled(visible);
    m_showTitle->setEnabled(visible);
    m_name->setEnabled(visible && m_showTitle->isChecked() && m_name->property("singleGroup").toBool());
}

} // namespace glacier
