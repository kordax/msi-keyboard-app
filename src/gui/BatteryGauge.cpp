#include "BatteryGauge.h"

#include <QFontMetricsF>
#include <QLinearGradient>
#include <QPainter>
#include <QPainterPath>
#include <QPropertyAnimation>
#include <QRadialGradient>
#include <QSizePolicy>

#include <algorithm>
#include <cmath>

namespace strikepro {
namespace {

constexpr int kLowBatteryThreshold = 15;
constexpr int kWarnBatteryThreshold = 30;

QPainterPath boltPath(const QRectF &box)
{
    const qreal w = box.width();
    const qreal h = box.height();
    const qreal x = box.left();
    const qreal y = box.top();
    QPainterPath path;
    path.moveTo(x + w * 0.58, y);
    path.lineTo(x + w * 0.08, y + h * 0.54);
    path.lineTo(x + w * 0.45, y + h * 0.54);
    path.lineTo(x + w * 0.30, y + h);
    path.lineTo(x + w * 0.92, y + h * 0.42);
    path.lineTo(x + w * 0.54, y + h * 0.42);
    path.closeSubpath();
    return path;
}

QColor mixColor(const QColor &a, const QColor &b, const qreal t)
{
    const qreal k = std::clamp(t, 0.0, 1.0);
    return QColor::fromRgbF(
        a.redF() + (b.redF() - a.redF()) * k,
        a.greenF() + (b.greenF() - a.greenF()) * k,
        a.blueF() + (b.blueF() - a.blueF()) * k);
}

} // namespace

BatteryGauge::BatteryGauge(QWidget *parent)
    : QWidget(parent)
    , m_animation(new QPropertyAnimation(this, "displayedValue", this))
{
    setAttribute(Qt::WA_TranslucentBackground);
    setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
    m_animation->setDuration(600);
    m_animation->setEasingCurve(QEasingCurve::OutCubic);
    updateAccessibleName();
}

QColor BatteryGauge::colorForValue(const qreal value, const ResolvedTheme theme)
{
    const qreal bounded = std::clamp(value, 0.0, 100.0);
    const ColorTokens &c = colorsFor(theme);
    if (bounded <= 50.0) {
        return mixColor(c.statusDanger, c.gaugeMidColor, bounded / 50.0);
    }
    return mixColor(c.gaugeMidColor, c.statusOk, (bounded - 50.0) / 50.0);
}

void BatteryGauge::setValue(std::optional<int> value)
{
    if (!value.has_value()) {
        m_animation->stop();
        m_value.reset();
        m_displayedValue = 0.0;
        updateAccessibleName();
        update();
        return;
    }

    const int bounded = std::clamp(*value, 0, 100);
    const bool hadValue = m_value.has_value();
    const qreal previous = hadValue ? m_displayedValue : bounded;
    m_value = bounded;
    updateAccessibleName();
    m_animation->stop();
    if (!hadValue || qAbs(previous - bounded) < 0.5) {
        m_displayedValue = bounded;
        update();
        return;
    }

    const int duration = std::clamp(
        480 + static_cast<int>(qAbs(previous - bounded) * 5.0),
        480,
        920);
    m_animation->setDuration(duration);
    m_animation->setStartValue(previous);
    m_animation->setEndValue(bounded);
    m_animation->start();
}

void BatteryGauge::setCharging(const bool charging)
{
    if (m_charging == charging) {
        return;
    }
    m_charging = charging;
    updateAccessibleName();
    update();
}

void BatteryGauge::setDeviceConnected(const bool connected)
{
    if (m_deviceConnected == connected) {
        return;
    }
    m_deviceConnected = connected;
    update();
}

void BatteryGauge::setTheme(const ResolvedTheme theme)
{
    if (m_theme == theme) {
        return;
    }
    m_theme = theme;
    update();
}

void BatteryGauge::setTextScale(const qreal scale)
{
    const qreal bounded = std::clamp(scale, 1.0, 2.0);
    if (qFuzzyCompare(m_textScale, bounded)) {
        return;
    }
    m_textScale = bounded;
    updateGeometry();
    update();
}

void BatteryGauge::updateAccessibleName()
{
    setAccessibleName(
        m_value.has_value() ? tr("Battery level: %1%").arg(*m_value)
                            : tr("Battery level unknown"));
}

QSize BatteryGauge::sizeHint() const
{
    const MetricsTokens &m = metrics();
    return {
        m.gaugePreferredWidth,
        std::max(m.gaugeMinHeight, qRound(m.gaugePreferredHeight * m_textScale))};
}

QSize BatteryGauge::minimumSizeHint() const
{
    const MetricsTokens &m = metrics();
    return {
        m.gaugeMinWidth,
        std::max(m.gaugeMinHeight, qRound(m.gaugeMinHeight * m_textScale))};
}

void BatteryGauge::setDisplayedValue(const qreal value)
{
    m_displayedValue = value;
    update();
}

QColor BatteryGauge::beamColor(const ColorTokens &tokens) const
{
    if (m_charging && m_value.has_value()) {
        return *m_value >= 100 ? tokens.statusOk : tokens.statusCharging;
    }
    if (!m_value.has_value()) {
        return m_charging ? tokens.statusCable : tokens.statusMuted;
    }
    if (m_displayedValue <= kLowBatteryThreshold) {
        return tokens.statusDanger;
    }
    if (m_displayedValue <= kWarnBatteryThreshold) {
        return tokens.statusWarn;
    }
    return tokens.accent;
}

void BatteryGauge::paintEvent(QPaintEvent *event)
{
    Q_UNUSED(event)

    const ColorTokens &c = colorsFor(m_theme);
    const MetricsTokens &m = metrics();

    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing);

    const qreal w = width();
    const qreal h = height();
    if (w < 60.0 || h < 40.0) {
        return;
    }

    const int metricPx = std::clamp(
        qRound(m.fontMetricPx * m_textScale),
        26,
        static_cast<int>(h * 0.62));
    QFont metricFont = font();
    metricFont.setPixelSize(metricPx);
    metricFont.setWeight(QFont::DemiBold);
#if QT_VERSION >= QT_VERSION_CHECK(6, 7, 0)
    metricFont.setFeature(QFont::Tag("tnum"), 1);
#endif
    const QFontMetricsF metricFm(metricFont);

    const bool hasPercent = m_value.has_value();
    const bool cableOnly = !hasPercent && m_charging;
    const bool lowDanger =
        hasPercent && !m_charging && *m_value <= kLowBatteryThreshold;
    const QColor activeColor = beamColor(c);

    // Reserve stable width for the left readout so 100% never shifts the beam.
    const qreal sampleWidth =
        metricFm.horizontalAdvance(QStringLiteral("100%"));
    const qreal boltInlineW =
        (hasPercent && m_charging) ? metricPx * 0.44 : 0.0;
    const qreal metricSlotW = std::min(
        w * 0.46,
        std::max(sampleWidth + boltInlineW + 10.0, 96.0));
    const qreal centerY = h * 0.45;

    if (cableOnly) {
        const qreal boltH = std::min(h * 0.56, metricPx * 0.92);
        const qreal boltW = boltH * 0.72;
        const QRectF boltRect(4.0, centerY - boltH / 2.0, boltW, boltH);
        const QPainterPath bolt = boltPath(boltRect);
        const QColor boltColor = c.statusCable;
        if (m_theme == ResolvedTheme::Dark) {
            QColor halo = boltColor;
            halo.setAlpha(44);
            painter.setPen(
                QPen(halo, 6.0, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
            painter.setBrush(Qt::NoBrush);
            painter.drawPath(bolt);
        }
        painter.setPen(Qt::NoPen);
        painter.setBrush(boltColor);
        painter.drawPath(bolt);
    } else if (hasPercent) {
        qreal textX = 0.0;
        if (m_charging) {
            const qreal boltH = metricPx * 0.56;
            const qreal boltW = boltH * 0.68;
            const QRectF boltRect(0.0, centerY - boltH / 2.0, boltW, boltH);
            painter.setPen(Qt::NoPen);
            painter.setBrush(activeColor);
            painter.drawPath(boltPath(boltRect));
            textX = boltW + 6.0;
        }
        painter.setFont(metricFont);
        painter.setPen(
            lowDanger ? c.statusDanger
                      : (m_deviceConnected ? c.textPrimary : c.textMuted));
        const QString text =
            QStringLiteral("%1%").arg(qRound(m_displayedValue));
        painter.drawText(
            QRectF(textX, 0.0, metricSlotW - textX, h * 0.88),
            Qt::AlignLeft | Qt::AlignVCenter,
            text);
    } else {
        // Calm geometric dash when battery reading is unavailable.
        const qreal dashW = std::min(34.0, metricSlotW * 0.36);
        const qreal dashH = 3.5;
        painter.setPen(Qt::NoPen);
        painter.setBrush(c.textMuted);
        painter.drawRoundedRect(
            QRectF(4.0, centerY - dashH / 2.0, dashW, dashH),
            dashH / 2.0,
            dashH / 2.0);
    }

    // Horizontal Luminous Beam to the right of the metric readout.
    const qreal beamGap = std::max(18.0, w * 0.032);
    const qreal beamLeft = metricSlotW + beamGap;
    const qreal beamRightPad = 14.0;
    const qreal beamWidth = w - beamLeft - beamRightPad;
    if (beamWidth < 48.0) {
        return;
    }

    const qreal trackH = static_cast<qreal>(m.beamHeight);
    const qreal trackY = centerY - trackH / 2.0;
    const QRectF trackRect(beamLeft, trackY, beamWidth, trackH);

    painter.setPen(Qt::NoPen);
    painter.setBrush(c.trackBg);
    painter.drawRoundedRect(trackRect, trackH / 2.0, trackH / 2.0);

    if (hasPercent) {
        const qreal progress = std::clamp(m_displayedValue / 100.0, 0.0, 1.0);
        const qreal fillW =
            progress > 0.0 ? std::max(trackH, beamWidth * progress) : 0.0;
        if (fillW > 0.0) {
            const QRectF fillRect(beamLeft, trackY, fillW, trackH);

            if (m_theme == ResolvedTheme::Dark) {
                QColor outerGlow = activeColor;
                outerGlow.setAlpha(28);
                painter.setBrush(outerGlow);
                painter.drawRoundedRect(
                    fillRect.adjusted(-2.0, -4.5, 2.0, 4.5),
                    trackH,
                    trackH);

                QColor innerGlow = activeColor;
                innerGlow.setAlpha(56);
                painter.setBrush(innerGlow);
                painter.drawRoundedRect(
                    fillRect.adjusted(-1.0, -2.0, 1.0, 2.0),
                    trackH * 0.75,
                    trackH * 0.75);
            }

            const QColor startTone =
                (activeColor == c.accent)
                    ? c.accentSoft
                    : (m_theme == ResolvedTheme::Dark
                           ? activeColor.darker(135)
                           : activeColor.lighter(120));
            QLinearGradient beamGrad(fillRect.topLeft(), fillRect.topRight());
            beamGrad.setColorAt(0.0, startTone);
            beamGrad.setColorAt(1.0, activeColor);
            painter.setBrush(beamGrad);
            painter.drawRoundedRect(fillRect, trackH / 2.0, trackH / 2.0);

            const QPointF knobCenter(beamLeft + fillW, centerY);
            const qreal knobR = static_cast<qreal>(m.beamKnobRadius);
            if (m_theme == ResolvedTheme::Dark) {
                QRadialGradient halo(knobCenter, knobR * 2.4);
                QColor haloStart = activeColor;
                haloStart.setAlpha(155);
                QColor haloEnd = activeColor;
                haloEnd.setAlpha(0);
                halo.setColorAt(0.0, haloStart);
                halo.setColorAt(1.0, haloEnd);
                painter.setBrush(halo);
                painter.drawEllipse(knobCenter, knobR * 2.4, knobR * 2.4);

                painter.setBrush(
                    lowDanger ? c.beamKnobDangerCore : c.beamKnobCore);
                painter.drawEllipse(knobCenter, knobR, knobR);
            } else {
                QColor ring = activeColor;
                ring.setAlpha(46);
                painter.setBrush(ring);
                painter.drawEllipse(knobCenter, knobR * 1.75, knobR * 1.75);

                painter.setBrush(activeColor);
                painter.drawEllipse(knobCenter, knobR * 0.9, knobR * 0.9);
            }
        }
    } else if (cableOnly) {
        // Subtle uniform warm wash along the dormant track without a position
        // marker, so direct USB never reads as 0% battery.
        QColor cableWash = c.statusCable;
        cableWash.setAlpha(m_theme == ResolvedTheme::Dark ? 55 : 65);
        painter.setBrush(cableWash);
        painter.drawRoundedRect(trackRect, trackH / 2.0, trackH / 2.0);
    }

    // Precision tick marks (0 / 25 / 50 / 75 / 100) and quiet scale labels.
    const qreal tickTop = trackRect.bottom() + 9.0;
    const qreal tickBottom = tickTop + 4.0;
    painter.setPen(QPen(c.divider, 1.0));
    for (int step = 0; step <= 4; ++step) {
        const qreal x = beamLeft + beamWidth * (step / 4.0);
        painter.drawLine(QPointF(x, tickTop), QPointF(x, tickBottom));
    }

    if (beamWidth >= 180.0 && h >= 68.0) {
        QFont tickFont = font();
        tickFont.setPixelSize(
            std::clamp(qRound(m.fontScaleTickPx * m_textScale), 9, 14));
        tickFont.setWeight(QFont::Medium);
        painter.setFont(tickFont);
        painter.setPen(c.textMuted);
        const qreal labelTop = tickBottom + 2.0;
        const qreal labelH = std::max(12.0, h - labelTop);
        painter.drawText(
            QRectF(beamLeft, labelTop, 36.0, labelH),
            Qt::AlignLeft | Qt::AlignTop,
            QStringLiteral("0"));
        painter.drawText(
            QRectF(beamLeft + beamWidth / 2.0 - 20.0, labelTop, 40.0, labelH),
            Qt::AlignHCenter | Qt::AlignTop,
            QStringLiteral("50"));
        painter.drawText(
            QRectF(beamLeft + beamWidth - 46.0, labelTop, 46.0, labelH),
            Qt::AlignRight | Qt::AlignTop,
            QStringLiteral("100%"));
    }
}

} // namespace strikepro
