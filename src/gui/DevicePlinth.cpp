#include "DevicePlinth.h"

#include <QImage>
#include <QPainter>
#include <QPainterPath>
#include <QRadialGradient>
#include <QSizePolicy>

#include <algorithm>
#include <cmath>

namespace strikepro {
namespace {

// Removes empty transparent margins around device cutouts so keyboards with
// different asset padding fill the plinth at a consistent visual scale.
QPixmap trimTransparentMargins(const QPixmap &source)
{
    if (source.isNull()) {
        return source;
    }
    const QImage image = source.toImage().convertToFormat(QImage::Format_ARGB32);
    int left = image.width();
    int top = image.height();
    int right = -1;
    int bottom = -1;
    for (int y = 0; y < image.height(); ++y) {
        const auto *row = reinterpret_cast<const QRgb *>(image.constScanLine(y));
        for (int x = 0; x < image.width(); ++x) {
            if (qAlpha(row[x]) > 8) {
                left = std::min(left, x);
                top = std::min(top, y);
                right = std::max(right, x);
                bottom = std::max(bottom, y);
            }
        }
    }
    if (right < left || bottom < top) {
        return source;
    }
    const QRect tight(left, top, right - left + 1, bottom - top + 1);
    return source.copy(tight);
}

} // namespace

DevicePlinth::DevicePlinth(QWidget *parent)
    : QWidget(parent)
{
    setObjectName(QStringLiteral("devicePlinth"));
    setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
    setMinimumHeight(170);
}

void DevicePlinth::setTheme(const ResolvedTheme theme)
{
    if (m_theme == theme) {
        return;
    }
    m_theme = theme;
    update();
}

void DevicePlinth::setArtwork(const QPixmap &pixmap)
{
    const qint64 key = pixmap.isNull() ? 0 : pixmap.cacheKey();
    if (key == m_sourceCacheKey
        && m_sourcePixmap.isNull() == pixmap.isNull()) {
        return;
    }
    m_sourceCacheKey = key;
    m_sourcePixmap = trimTransparentMargins(pixmap);
    invalidateCache();
    update();
}

void DevicePlinth::setDeviceName(const QString &name)
{
    if (m_deviceName == name) {
        return;
    }
    m_deviceName = name;
    setAccessibleName(name);
    update();
}

void DevicePlinth::setDimmed(const bool dimmed)
{
    if (m_dimmed == dimmed) {
        return;
    }
    m_dimmed = dimmed;
    update();
}

void DevicePlinth::setFrameless(const bool frameless)
{
    if (m_frameless == frameless) {
        return;
    }
    m_frameless = frameless;
    update();
}

void DevicePlinth::setGlow(const QColor &color, const bool enabled)
{
    if (m_glowColor == color && m_glowEnabled == enabled) {
        return;
    }
    m_glowColor = color;
    m_glowEnabled = enabled;
    update();
}

QSize DevicePlinth::sizeHint() const
{
    return {680, 290};
}

QSize DevicePlinth::minimumSizeHint() const
{
    return {280, 170};
}

void DevicePlinth::invalidateCache()
{
    m_scaledCache = QPixmap();
    m_cachedPixelSize = QSize();
}

void DevicePlinth::paintEvent(QPaintEvent *event)
{
    Q_UNUSED(event)

    const ColorTokens &c = colorsFor(m_theme);
    const MetricsTokens &m = metrics();

    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing);
    painter.setRenderHint(QPainter::SmoothPixmapTransform);

    const QRectF bounds = QRectF(rect()).adjusted(0.5, 0.5, -0.5, -0.5);
    if (!m_frameless) {
        QPainterPath clipPath;
        clipPath.addRoundedRect(bounds, m.plinthRadius, m.plinthRadius);
        painter.setClipPath(clipPath);
        painter.fillRect(bounds, c.surfacePlinth);

        if (m_theme == ResolvedTheme::Dark && m_glowEnabled && !m_dimmed) {
            QColor glow = m_glowColor.isValid() ? m_glowColor : c.accent;
            glow.setAlpha(26);
            QColor midGlow = glow;
            midGlow.setAlpha(10);
            QColor clearGlow = glow;
            clearGlow.setAlpha(0);

            const QPointF center(bounds.center().x(), bounds.bottom() * 0.92);
            const qreal radius = std::max(bounds.width() * 0.48, bounds.height());
            QRadialGradient radial(center, radius);
            radial.setColorAt(0.0, glow);
            radial.setColorAt(0.45, midGlow);
            radial.setColorAt(1.0, clearGlow);
            painter.fillRect(bounds, radial);
        }
    }

    const qreal padX = std::clamp(bounds.width() * 0.08, 20.0, 56.0);
    const qreal padY = std::clamp(bounds.height() * 0.10, 18.0, 40.0);
    const QRectF contentRect = bounds.adjusted(padX, padY, -padX, -padY);

    if (m_dimmed) {
        painter.setOpacity(0.44);
    }

    if (!m_sourcePixmap.isNull() && contentRect.width() > 16.0
        && contentRect.height() > 16.0) {
        const qreal dpr = std::max(1.0, devicePixelRatioF());
        const QSize targetLogical = contentRect.size().toSize();
        const QSize targetPixels(
            std::max(1, qRound(targetLogical.width() * dpr)),
            std::max(1, qRound(targetLogical.height() * dpr)));
        if (m_scaledCache.isNull() || m_cachedPixelSize != targetPixels) {
            m_scaledCache = m_sourcePixmap.scaled(
                targetPixels,
                Qt::KeepAspectRatio,
                Qt::SmoothTransformation);
            m_scaledCache.setDevicePixelRatio(dpr);
            m_cachedPixelSize = targetPixels;
        }
        const QSizeF drawnSize = m_scaledCache.deviceIndependentSize();
        const QPointF origin(
            contentRect.center().x() - drawnSize.width() / 2.0,
            contentRect.center().y() - drawnSize.height() / 2.0);
        painter.drawPixmap(origin, m_scaledCache);
    } else {
        // Crisp minimalist keyboard outline when a model has no photo or none is attached.
        const qreal deckW = std::min(contentRect.width() * 0.56, 300.0);
        const qreal deckH = std::min(contentRect.height() * 0.68, deckW * 0.36);
        const qreal verticalShift = m_deviceName.isEmpty() ? 0.0 : -14.0;
        const QRectF deck(
            contentRect.center().x() - deckW / 2.0,
            contentRect.center().y() - deckH / 2.0 + verticalShift,
            deckW,
            deckH);
        const QColor outlineColor =
            m_frameless ? c.textMuted : c.borderStrong;
        painter.setPen(QPen(outlineColor, 1.5));
        painter.setBrush(m_frameless ? c.surfacePlinth : Qt::NoBrush);
        painter.drawRoundedRect(deck, 10.0, 10.0);

        const qreal innerPad = std::max(9.0, deckH * 0.14);
        const qreal rowGap = std::max(4.0, deckH * 0.08);
        const qreal keyH =
            std::max(5.0, (deckH - innerPad * 2.0 - rowGap * 3.0) / 4.0);
        const int cols = 12;
        const qreal colGap = std::max(3.0, deckW * 0.015);
        const qreal keyW =
            (deckW - innerPad * 2.0 - colGap * (cols - 1)) / cols;
        painter.setPen(Qt::NoPen);
        QColor keyFill = m_frameless ? c.borderStrong : c.borderStrong;
        keyFill.setAlpha(m_frameless ? 210 : 175);
        painter.setBrush(keyFill);
        for (int row = 0; row < 4; ++row) {
            const qreal y = deck.top() + innerPad + row * (keyH + rowGap);
            if (row == 3) {
                painter.drawRoundedRect(
                    QRectF(deck.left() + innerPad, y, keyW * 2.2, keyH),
                    2.0,
                    2.0);
                painter.drawRoundedRect(
                    QRectF(
                        deck.left() + innerPad + keyW * 2.6,
                        y,
                        deckW - innerPad * 2.0 - keyW * 5.2,
                        keyH),
                    2.0,
                    2.0);
                painter.drawRoundedRect(
                    QRectF(
                        deck.right() - innerPad - keyW * 2.2,
                        y,
                        keyW * 2.2,
                        keyH),
                    2.0,
                    2.0);
            } else {
                for (int col = 0; col < cols; ++col) {
                    const qreal x =
                        deck.left() + innerPad + col * (keyW + colGap);
                    painter.drawRoundedRect(
                        QRectF(x, y, keyW, keyH),
                        2.0,
                        2.0);
                }
            }
        }

        if (!m_deviceName.isEmpty()) {
            painter.setPen(c.textSecondary);
            QFont labelFont = font();
            labelFont.setWeight(QFont::Medium);
            painter.setFont(labelFont);
            painter.drawText(
                QRectF(
                    contentRect.left(),
                    deck.bottom() + 12.0,
                    contentRect.width(),
                    28.0),
                Qt::AlignHCenter | Qt::AlignTop,
                m_deviceName);
        }
    }

    painter.setOpacity(1.0);
    if (!m_frameless) {
        painter.setClipping(false);
        QColor rim = c.divider;
        rim.setAlpha(m_theme == ResolvedTheme::Dark ? 140 : 180);
        painter.setPen(QPen(rim, 1.0));
        painter.setBrush(Qt::NoBrush);
        painter.drawRoundedRect(bounds, m.plinthRadius, m.plinthRadius);
    }
}

} // namespace strikepro
