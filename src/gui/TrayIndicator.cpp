#include "TrayIndicator.h"

#include "DesignTokens.h"

#include <QAction>
#include <QApplication>
#include <QFont>
#include <QFontMetricsF>
#include <QIcon>
#include <QMenu>
#include <QPainter>
#include <QPainterPath>
#include <QPixmap>
#include <QPolygonF>
#include <QSystemTrayIcon>
#include <QWidget>

#include <algorithm>
#include <utility>

namespace strikepro {
namespace {

QColor statusColor(const TrayIndicator::State &state)
{
    const ColorTokens &c = colorsFor(ResolvedTheme::Dark);
    switch (state.connectionState) {
    case TrayIndicator::ConnectionState::Unavailable:
    case TrayIndicator::ConnectionState::Asleep:
        return c.statusMuted;
    case TrayIndicator::ConnectionState::Probing:
        return c.statusWarn;
    case TrayIndicator::ConnectionState::Connected:
        if (state.charging == true) {
            if (!state.batteryPercent.has_value()) {
                return c.statusCable;
            }
            return *state.batteryPercent >= 100 ? c.statusOk : c.statusCharging;
        }
        if (state.batteryPercent.has_value() && *state.batteryPercent <= 15) {
            return c.statusDanger;
        }
        if (state.batteryPercent.has_value() && *state.batteryPercent <= 30) {
            return c.statusWarn;
        }
        return c.accent;
    case TrayIndicator::ConnectionState::Problem:
        return c.statusDanger;
    }
    return c.statusMuted;
}

QPolygonF makeBolt(const QRectF &box)
{
    const qreal x = box.left();
    const qreal y = box.top();
    const qreal w = box.width();
    const qreal h = box.height();
    return QPolygonF{
        QPointF(x + w * 0.58, y),
        QPointF(x + w * 0.08, y + h * 0.54),
        QPointF(x + w * 0.45, y + h * 0.54),
        QPointF(x + w * 0.30, y + h),
        QPointF(x + w * 0.92, y + h * 0.42),
        QPointF(x + w * 0.54, y + h * 0.42),
    };
}

// Crisp pixel-aligned 100 bitmap for 16px icons where vector font antialiasing
// otherwise collapses three digits into a soft gray blur.
void drawPixel100(QPainter &painter, const int ox, const int oy, const QColor &color)
{
    static constexpr const char *kGlyph[5] = {
        ".#.###.###",
        "##.#.#.#.#",
        ".#.#.#.#.#",
        ".#.#.#.#.#",
        ".#.###.###",
    };
    painter.save();
    painter.setRenderHint(QPainter::Antialiasing, false);
    painter.setPen(Qt::NoPen);
    painter.setBrush(color);
    for (int row = 0; row < 5; ++row) {
        for (int col = 0; col < 10; ++col) {
            if (kGlyph[row][col] == '#') {
                painter.drawRect(ox + col, oy + row, 1, 1);
            }
        }
    }
    painter.restore();
}

// Dedicated tight pixel-aligned renderer for small 16px panels so digits,
// charging cues, probing dots, and the bottom micro-beam stay crisp on both
// dark and light Linux panels.
QPixmap renderCompactTrayPixmap(
    const TrayIndicator::State &state, const int edge)
{
    const ColorTokens &c = colorsFor(ResolvedTheme::Dark);
    const QColor status = statusColor(state);

    QPixmap pixmap(edge, edge);
    pixmap.fill(Qt::transparent);

    QPainter painter(&pixmap);
    painter.setRenderHint(QPainter::Antialiasing, true);

    const QRectF body(0.5, 1.5, edge - 1.0, edge - 3.0);
    painter.setPen(Qt::NoPen);
    painter.setBrush(c.trayBodyBg);
    painter.drawRoundedRect(body, 2.5, 2.5);

    const bool connected =
        state.connectionState == TrayIndicator::ConnectionState::Connected;
    const bool charging = connected && state.charging == true;
    const bool cableOnly = charging && !state.batteryPercent.has_value();

    // Bottom Luminous Beam level indicator separated from text for >18:1 contrast.
    if (connected && state.batteryPercent.has_value()) {
        const int percent = std::clamp(*state.batteryPercent, 0, 100);
        const qreal barLeft = 2.0;
        const qreal barWidth = edge - 4.0;
        const qreal barY = edge - 4.0;
        painter.setBrush(c.trackBg);
        painter.drawRect(QRectF(barLeft, barY, barWidth, 1.5));
        const qreal fillW =
            percent > 0 ? std::max(2.0, barWidth * percent / 100.0) : 0.0;
        if (fillW > 0.0) {
            painter.setBrush(status);
            painter.drawRect(QRectF(barLeft, barY, fillW, 1.5));
        }
    }

    painter.setBrush(Qt::NoBrush);
    painter.setPen(QPen(status, 1.1));
    painter.drawRoundedRect(body, 2.5, 2.5);

    if (cableOnly) {
        painter.setPen(Qt::NoPen);
        painter.setBrush(c.statusCable);
        painter.drawPolygon(
            makeBolt(QRectF(edge * 0.28, 3.0, edge * 0.44, edge - 6.0)));
        return pixmap;
    }

    if (state.connectionState == TrayIndicator::ConnectionState::Probing) {
        painter.setPen(Qt::NoPen);
        painter.setBrush(c.trayTextPrimary);
        const qreal cy = edge / 2.0;
        for (int i = -1; i <= 1; ++i) {
            painter.drawEllipse(QPointF(edge / 2.0 + i * 3.2, cy), 1.15, 1.15);
        }
        return pixmap;
    }

    if (connected && state.batteryPercent.has_value()
        && *state.batteryPercent >= 100 && edge == 16) {
        drawPixel100(painter, 3, 4, c.trayTextPrimary);
        return pixmap;
    }

    QString text = TrayIndicator::iconTextForState(state);
    text.remove(QLatin1Char('%'));
    QFont font = painter.font();
    font.setBold(true);

    QRectF textRect(
        1.0,
        2.0,
        edge - 2.0,
        connected && state.batteryPercent.has_value() ? edge - 6.0
                                                      : edge - 4.0);

    // Compact charging bolt cue at 16px alongside 2-digit percentages.
    if (charging && state.batteryPercent.has_value()
        && *state.batteryPercent < 100) {
        painter.setPen(Qt::NoPen);
        painter.setBrush(status);
        painter.drawPolygon(makeBolt(QRectF(1.8, 3.5, 3.2, 6.2)));
        textRect.setLeft(4.8);
    }

    int px = text.size() >= 3 ? 7 : (charging ? 8 : 9);
    for (; px > 5; --px) {
        font.setPixelSize(px);
        const QFontMetricsF fm(font);
        const qreal w = std::max(
            fm.tightBoundingRect(text).width(),
            fm.horizontalAdvance(text));
        if (w <= textRect.width() - 0.5) {
            break;
        }
    }
    painter.setFont(font);
    const bool danger =
        state.connectionState == TrayIndicator::ConnectionState::Problem
        || (connected && !charging && state.batteryPercent.has_value()
            && *state.batteryPercent <= 15);
    painter.setPen(danger ? c.trayTextDanger : c.trayTextPrimary);
    painter.drawText(textRect, Qt::AlignCenter, text);
    return pixmap;
}

QPixmap renderTrayPixmap(const TrayIndicator::State &state, const int edge)
{
    if (edge <= 18) {
        return renderCompactTrayPixmap(state, edge);
    }

    const ColorTokens &c = colorsFor(ResolvedTheme::Dark);
    const QColor status = statusColor(state);

    QPixmap pixmap(edge, edge);
    pixmap.fill(Qt::transparent);

    QPainter painter(&pixmap);
    painter.setRenderHint(QPainter::Antialiasing);
    painter.scale(edge / 64.0, edge / 64.0);

    const QRectF body(2.0, 10.0, 55.5, 44.0);
    const QRectF terminal(57.5, 22.5, 4.5, 19.0);

    painter.setPen(Qt::NoPen);
    painter.setBrush(c.trayBodyBg);
    painter.drawRoundedRect(body, 8.5, 8.5);
    painter.drawRoundedRect(terminal, 2.0, 2.0);

    const bool connected =
        state.connectionState == TrayIndicator::ConnectionState::Connected;
    const bool charging = connected && state.charging == true;
    const bool chargingWithoutPercentage =
        charging && !state.batteryPercent.has_value();

    // Bottom micro-beam keeps the text backdrop solid #0e0f12 (>18:1 contrast).
    if (connected && state.batteryPercent.has_value()) {
        const int percent = std::clamp(*state.batteryPercent, 0, 100);
        const QRectF barTrack(8.0, 44.0, 43.5, 4.5);
        painter.setBrush(c.trackBg);
        painter.drawRoundedRect(barTrack, 2.25, 2.25);

        const qreal fillW =
            percent > 0 ? std::max(4.5, barTrack.width() * percent / 100.0)
                        : 0.0;
        if (fillW > 0.0) {
            painter.setBrush(status);
            painter.drawRoundedRect(
                QRectF(
                    barTrack.left(),
                    barTrack.top(),
                    fillW,
                    barTrack.height()),
                2.25,
                2.25);
        }
    }

    painter.setBrush(Qt::NoBrush);
    painter.setPen(
        QPen(status, 3.0, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
    painter.drawRoundedRect(body, 8.5, 8.5);
    painter.drawLine(QPointF(58.0, 23.5), QPointF(61.5, 23.5));
    painter.drawLine(QPointF(61.5, 23.5), QPointF(61.5, 40.5));
    painter.drawLine(QPointF(61.5, 40.5), QPointF(58.0, 40.5));

    if (state.connectionState == TrayIndicator::ConnectionState::Probing) {
        painter.setPen(Qt::NoPen);
        painter.setBrush(c.trayTextPrimary);
        const qreal cx = body.center().x();
        const qreal cy = body.center().y();
        for (int i = -1; i <= 1; ++i) {
            painter.drawEllipse(QPointF(cx + i * 11.0, cy), 3.6, 3.6);
        }
        return pixmap;
    }

    QRectF textRect =
        (connected && state.batteryPercent.has_value())
            ? QRectF(4.5, 11.5, 50.5, 31.5)
            : QRectF(4.5, 12.0, 50.5, 39.5);

    if (charging) {
        painter.setPen(Qt::NoPen);
        if (chargingWithoutPercentage) {
            painter.setBrush(c.statusCable);
            painter.drawPolygon(makeBolt(QRectF(19.0, 17.5, 21.5, 29.0)));
        } else {
            painter.setBrush(status);
            painter.drawPolygon(makeBolt(QRectF(6.5, 17.0, 10.5, 19.0)));
            textRect = QRectF(16.0, 11.5, 39.0, 31.5);
        }
    }

    if (!chargingWithoutPercentage) {
        QFont font = painter.font();
        font.setBold(true);
        QString text = TrayIndicator::iconTextForState(state);
        const bool panelSize = edge <= 24;
        if (panelSize) {
            text.remove(QLatin1Char('%'));
        }
        int fontPixelSize = panelSize ? 34 : (text.size() >= 4 ? 21 : 25);
        for (; fontPixelSize > 10; --fontPixelSize) {
            font.setPixelSize(fontPixelSize);
            const QFontMetricsF fm(font);
            const QRectF tight = fm.tightBoundingRect(text);
            const qreal width =
                std::max(tight.width(), fm.horizontalAdvance(text));
            if (width <= textRect.width() - 2.0
                && tight.height() <= textRect.height() - 4.0) {
                break;
            }
        }
        painter.setFont(font);
        const bool danger =
            state.connectionState == TrayIndicator::ConnectionState::Problem
            || (connected && !charging && state.batteryPercent.has_value()
                && *state.batteryPercent <= 15);
        painter.setPen(danger ? c.trayTextDanger : c.trayTextPrimary);
        painter.drawText(textRect, Qt::AlignCenter, text);
    }

    return pixmap;
}

} // namespace

TrayIndicator::TrayIndicator(QWidget *window, QObject *parent)
    : QObject(parent)
    , m_window(window)
    , m_trayIcon(new QSystemTrayIcon(this))
    , m_menu(new QMenu(window))
{
    m_showAction = m_menu->addAction(QString());
    m_devicesMenu = m_menu->addMenu(QString());
    m_devicesMenu->setObjectName(QStringLiteral("trayDevicesMenu"));
    m_menu->addSeparator();
    m_quitAction = m_menu->addAction(QString());
    m_quitAction->setObjectName(QStringLiteral("trayQuitAction"));

    connect(m_showAction, &QAction::triggered, this, [this] { showWindow(); });
    connect(m_quitAction, &QAction::triggered, qApp, &QCoreApplication::quit);
    connect(
        m_trayIcon,
        &QSystemTrayIcon::activated,
        this,
        [this](const QSystemTrayIcon::ActivationReason reason) {
            if (reason == QSystemTrayIcon::Trigger
                || reason == QSystemTrayIcon::DoubleClick) {
                showWindow();
            }
        });

    m_trayIcon->setContextMenu(m_menu);
    m_trayIcon->setIcon(iconForState(m_state));
    retranslateUi();
}

void TrayIndicator::setEnabled(const bool enabled)
{
    m_enabled = enabled;
    if (enabled) {
        m_trayIcon->show();
    } else {
        m_trayIcon->hide();
    }
}

bool TrayIndicator::isEnabled() const
{
    return m_enabled;
}

bool TrayIndicator::isAvailable() const
{
    return QSystemTrayIcon::isSystemTrayAvailable();
}

void TrayIndicator::setState(const State &state)
{
    m_state = state;
    if (m_state.batteryPercent.has_value()) {
        m_state.batteryPercent = std::clamp(*m_state.batteryPercent, 0, 100);
    }
    m_trayIcon->setIcon(iconForState(m_state));
    m_trayIcon->setToolTip(toolTipForState(m_state));
}

void TrayIndicator::setDevices(const QList<DeviceEntry> &devices)
{
    if (m_devices == devices) {
        return;
    }
    m_devices = devices;
    rebuildDeviceMenu();
}

void TrayIndicator::retranslateUi()
{
    m_showAction->setText(tr("Open MSI Keyboard"));
    m_devicesMenu->setTitle(tr("Devices"));
    m_quitAction->setText(tr("Quit"));
    m_trayIcon->setToolTip(toolTipForState(m_state));
    rebuildDeviceMenu();
}

void TrayIndicator::notifyLowBattery(
    const QString &deviceName, const int percent)
{
    if (!m_enabled || !QSystemTrayIcon::supportsMessages()) {
        return;
    }
    m_trayIcon->showMessage(
        tr("Low battery: %1%").arg(percent),
        tr("Connect the cable to charge %1.").arg(deviceName),
        QSystemTrayIcon::Warning);
}

QIcon TrayIndicator::iconForState(const State &state)
{
    QIcon icon;
    for (const int edge : {16, 22, 24, 32, 64, 128}) {
        icon.addPixmap(renderTrayPixmap(state, edge));
    }
    return icon;
}

QString TrayIndicator::iconTextForState(const State &state)
{
    switch (state.connectionState) {
    case ConnectionState::Probing:
        return QStringLiteral("…");
    case ConnectionState::Problem:
        return QStringLiteral("!");
    case ConnectionState::Unavailable:
    case ConnectionState::Asleep:
        return QStringLiteral("—");
    case ConnectionState::Connected:
        if (state.batteryPercent.has_value()) {
            return QStringLiteral("%1%").arg(
                std::clamp(*state.batteryPercent, 0, 100));
        }
        return state.charging == true ? QStringLiteral("⚡")
                                      : QStringLiteral("—");
    }
    return QStringLiteral("—");
}

QString TrayIndicator::toolTipForState(const State &state)
{
    const QString name =
        state.deviceName.isEmpty() ? tr("MSI Keyboard") : state.deviceName;
    QString detail;
    switch (state.connectionState) {
    case ConnectionState::Unavailable:
        detail = tr("No supported keyboard detected");
        break;
    case ConnectionState::Probing:
        detail = tr("Checking connection");
        break;
    case ConnectionState::Asleep:
        detail = tr("Not responding. It may be asleep or switched off.");
        break;
    case ConnectionState::Problem:
        detail = tr("Connection problem");
        break;
    case ConnectionState::Connected:
        if (!state.batteryPercent.has_value()) {
            detail = state.charging == true ? tr("Connected by cable")
                                            : tr("Connected");
        } else if (state.charging == true) {
            detail = tr("Battery: %1% · Charging").arg(*state.batteryPercent);
        } else if (state.charging == false) {
            detail = tr("Battery: %1% · On battery").arg(*state.batteryPercent);
        } else {
            detail = tr("Battery: %1%").arg(*state.batteryPercent);
        }
        break;
    }
    return QStringLiteral("%1\n%2").arg(name, detail);
}

void TrayIndicator::rebuildDeviceMenu()
{
    m_devicesMenu->clear();
    if (m_devices.isEmpty()) {
        QAction *empty =
            m_devicesMenu->addAction(tr("No supported keyboard detected"));
        empty->setEnabled(false);
        return;
    }

    for (const DeviceEntry &device : std::as_const(m_devices)) {
        const QString text =
            device.detail.isEmpty()
                ? device.name
                : QStringLiteral("%1 · %2").arg(device.name, device.detail);
        QAction *action = m_devicesMenu->addAction(text);
        action->setObjectName(QStringLiteral("trayDeviceAction"));
        action->setData(device.id);
        action->setCheckable(true);
        action->setChecked(device.selected);
        connect(action, &QAction::triggered, this, [this, id = device.id] {
            emit deviceSelected(id);
        });
    }
}

void TrayIndicator::showWindow()
{
    if (m_window == nullptr) {
        return;
    }
    if (m_window->isMinimized()) {
        m_window->showNormal();
    } else {
        m_window->show();
    }
    m_window->raise();
    m_window->activateWindow();
}

} // namespace strikepro
