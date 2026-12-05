#include "Icons.h"

#include <oclero/qlementine/icons/QlementineIcons.hpp>

#include <QApplication>
#include <QIconEngine>
#include <QPainter>
#include <QPalette>
#include <QPixmap>
#include <QPixmapCache>
#include <QSvgRenderer>

#include <cmath>
#include <mutex>
#include <optional>

using namespace Qt::StringLiterals;

namespace glacier::icons {

namespace {

void ensureResources()
{
    // Registers the icon resources (static library) once.
    static std::once_flag once;
    std::call_once(once, [] { oclero::qlementine::icons::initializeIconTheme(); });
}

class TintedSvgEngine final : public QIconEngine
{
public:
    TintedSvgEngine(QString path, std::optional<QColor> fixedColor)
        : m_path(std::move(path))
        , m_fixed(std::move(fixedColor))
    {
    }

    QIconEngine *clone() const override { return new TintedSvgEngine(m_path, m_fixed); }
    QString key() const override { return u"glacier.tintedsvg"_s; }
    QSize actualSize(const QSize &size, QIcon::Mode, QIcon::State) override { return size; }
    bool isNull() override { return m_path.isEmpty(); }

    QPixmap pixmap(const QSize &size, QIcon::Mode mode, QIcon::State state) override
    {
        return scaledPixmap(size, mode, state, 1.0);
    }

    QPixmap scaledPixmap(const QSize &size, QIcon::Mode mode, QIcon::State, qreal scale) override
    {
        if (size.isEmpty())
            return {};
        const QSize device(std::max(1, int(std::lround(size.width() * scale))),
                           std::max(1, int(std::lround(size.height() * scale))));
        const QColor color = colorFor(mode);
        const QString cacheKey = u"glacier-icon:%1:%2x%3:%4"_s.arg(m_path)
                                     .arg(device.width())
                                     .arg(device.height())
                                     .arg(color.rgba(), 8, 16, u'0');
        QPixmap result;
        if (!QPixmapCache::find(cacheKey, &result)) {
            QImage image(device, QImage::Format_ARGB32_Premultiplied);
            image.fill(Qt::transparent);
            {
                QPainter painter(&image);
                QSvgRenderer renderer(m_path);
                renderer.render(&painter, QRectF(QPointF(0, 0), QSizeF(device)));
                // Keep the shape's coverage, replace its color.
                painter.setCompositionMode(QPainter::CompositionMode_SourceIn);
                painter.fillRect(image.rect(), color);
            }
            result = QPixmap::fromImage(std::move(image));
            QPixmapCache::insert(cacheKey, result);
        }
        result.setDevicePixelRatio(scale);
        return result;
    }

    void paint(QPainter *painter, const QRect &rect, QIcon::Mode mode, QIcon::State state) override
    {
        const qreal scale = painter->device() ? painter->device()->devicePixelRatioF() : 1.0;
        painter->drawPixmap(rect, scaledPixmap(rect.size(), mode, state, scale));
    }

private:
    QColor colorFor(QIcon::Mode mode) const
    {
        if (!m_fixed)
            return themedColor(mode);
        QColor color = *m_fixed;
        if (mode == QIcon::Disabled)
            color.setAlphaF(0.4f);
        return color;
    }

    QString m_path;
    std::optional<QColor> m_fixed;
};

} // namespace

QColor themedColor(QIcon::Mode mode)
{
    const QPalette palette = QApplication::palette();
    switch (mode) {
    case QIcon::Disabled:
        return palette.color(QPalette::Disabled, QPalette::WindowText);
    case QIcon::Active:
    case QIcon::Selected:
        return palette.color(QPalette::Active, QPalette::HighlightedText);
    case QIcon::Normal:
        break;
    }
    return palette.color(QPalette::Active, QPalette::WindowText);
}

QIcon themed(const QString &svgPath)
{
    ensureResources();
    return QIcon(new TintedSvgEngine(svgPath, std::nullopt));
}

QIcon fixed(const QString &svgPath, const QColor &color)
{
    ensureResources();
    return QIcon(new TintedSvgEngine(svgPath, color));
}

} // namespace glacier::icons
