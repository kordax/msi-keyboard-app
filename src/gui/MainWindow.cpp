#include "MainWindow.h"

#include "BatteryGauge.h"
#include "DebugWindow.h"
#include "DevicePlinth.h"
#include "TrayIndicator.h"
#include "device/AppPaths.h"
#include "device/BatteryPollPolicy.h"
#include "i18n/LanguageManager.h"

#include <QAction>
#include <QActionGroup>
#include <QApplication>
#include <QCloseEvent>
#include <QCursor>
#include <QEvent>
#include <QFontInfo>
#include <QFontMetrics>
#include <QFrame>
#include <QHBoxLayout>
#include <QKeySequence>
#include <QLabel>
#include <QListWidget>
#include <QMenu>
#include <QMenuBar>
#include <QPainter>
#include <QPixmap>
#include <QSettings>
#include <QSignalBlocker>
#include <QSizePolicy>
#include <QStyle>
#include <QStyleOptionViewItem>
#include <QStyledItemDelegate>
#include <QToolTip>
#include <QVBoxLayout>

#include <algorithm>
#include <utility>

namespace strikepro {
namespace {

constexpr int kBatteryResponseTimeoutMs = 900;
constexpr int kLowBatteryPercent = 15;
constexpr int kLowBatteryRearmPercent = 20;
constexpr qreal kReferenceFontPixels = 13.0;
constexpr int kRoleTitle = Qt::UserRole + 1;
constexpr int kRoleSubtitle = Qt::UserRole + 2;
constexpr int kRoleTone = Qt::UserRole + 3;

bool isLowBattery(const BatteryReading &reading)
{
    return !reading.charging.value_or(false)
           && reading.percent <= kLowBatteryPercent;
}

class DeviceListDelegate final : public QStyledItemDelegate {
  public:
    explicit DeviceListDelegate(QObject *parent = nullptr)
        : QStyledItemDelegate(parent)
    {
    }

    void setTheme(const ResolvedTheme theme)
    {
        m_theme = theme;
    }

    void setTextScale(const qreal scale)
    {
        m_textScale = std::clamp(scale, 1.0, 2.0);
    }

    QSize sizeHint(
        const QStyleOptionViewItem &option,
        const QModelIndex &index) const override
    {
        Q_UNUSED(index)
        QFont titleFont = option.font;
        titleFont.setWeight(QFont::DemiBold);
        QFont subFont = option.font;
        subFont.setPixelSize(std::max(10, qRound(12 * m_textScale)));
        const int height = QFontMetrics(titleFont).height()
                           + QFontMetrics(subFont).height() + 24;
        return {option.rect.width(), height};
    }

    void paint(
        QPainter *painter,
        const QStyleOptionViewItem &option,
        const QModelIndex &index) const override
    {
        const ColorTokens &c = colorsFor(m_theme);
        const MetricsTokens &m = metrics();

        painter->save();
        painter->setRenderHint(QPainter::Antialiasing);

        const QRectF cardRect =
            QRectF(option.rect).adjusted(2.0, 2.0, -2.0, -2.0);
        const bool selected = option.state.testFlag(QStyle::State_Selected);
        const bool hovered = option.state.testFlag(QStyle::State_MouseOver);
        const bool focused = option.state.testFlag(QStyle::State_HasFocus);

        if (selected) {
            painter->setBrush(c.surfaceSelected);
        } else if (hovered) {
            painter->setBrush(c.surfaceHover);
        } else {
            painter->setBrush(Qt::NoBrush);
        }

        if (focused) {
            painter->setPen(QPen(c.focusRing, 2.0));
        } else if (selected) {
            painter->setPen(QPen(c.divider, 1.0));
        } else {
            painter->setPen(Qt::NoPen);
        }
        painter->drawRoundedRect(cardRect, m.controlRadius, m.controlRadius);

        const QString title = index.data(kRoleTitle).toString();
        const QString subtitle = index.data(kRoleSubtitle).toString();
        const QString tone = index.data(kRoleTone).toString();

        QColor dotColor = c.statusMuted;
        QColor subColor = c.textSecondary;
        if (tone == QStringLiteral("ok")) {
            dotColor = c.statusOk;
        } else if (tone == QStringLiteral("charging")) {
            dotColor = c.statusCharging;
            subColor = c.statusCharging;
        } else if (tone == QStringLiteral("warn")) {
            dotColor = c.statusWarn;
            subColor = c.statusWarn;
        } else if (tone == QStringLiteral("problem")) {
            dotColor = c.statusDanger;
            subColor = c.statusDanger;
        } else if (tone == QStringLiteral("cable")) {
            dotColor = c.statusCable;
        }

        QFont titleFont = option.font;
        titleFont.setWeight(QFont::DemiBold);
        QFont subFont = option.font;
        subFont.setPixelSize(std::max(10, qRound(12 * m_textScale)));
        subFont.setWeight(QFont::Normal);

        const QFontMetricsF titleFm(titleFont);
        const QFontMetricsF subFm(subFont);
        const qreal lineGap = 3.0;
        const qreal totalTextH =
            titleFm.height() + lineGap + subFm.height();
        const qreal topY = cardRect.center().y() - totalTextH / 2.0;

        const qreal dotDiameter = 6.0;
        const qreal dotX = cardRect.left() + 12.0;
        const qreal dotY = topY + titleFm.height() / 2.0 - dotDiameter / 2.0;
        painter->setPen(Qt::NoPen);
        painter->setBrush(dotColor);
        painter->drawEllipse(QRectF(dotX, dotY, dotDiameter, dotDiameter));

        const qreal textLeft = dotX + dotDiameter + 9.0;
        const qreal textWidth = std::max(10.0, cardRect.right() - textLeft - 10.0);

        painter->setFont(titleFont);
        painter->setPen(c.textPrimary);
        painter->drawText(
            QRectF(textLeft, topY, textWidth, titleFm.height()),
            Qt::AlignLeft | Qt::AlignVCenter,
            titleFm.elidedText(title, Qt::ElideRight, textWidth));

        painter->setFont(subFont);
        painter->setPen(subColor);
        painter->drawText(
            QRectF(
                textLeft,
                topY + titleFm.height() + lineGap,
                textWidth,
                subFm.height()),
            Qt::AlignLeft | Qt::AlignVCenter,
            subFm.elidedText(subtitle, Qt::ElideRight, textWidth));

        painter->restore();
    }

  private:
    ResolvedTheme m_theme = ResolvedTheme::Dark;
    qreal m_textScale = 1.0;
};

void refreshStyle(QWidget *widget)
{
    if (widget == nullptr) {
        return;
    }
    widget->style()->unpolish(widget);
    widget->style()->polish(widget);
    widget->update();
}

bool hasTransport(const SupportedDevice &device, const quint16 productId)
{
    return productId != 0
           && std::ranges::any_of(
               device.interfaces,
               [productId](const HidInterface &interface) {
                   return interface.productId == productId;
               });
}

} // namespace

MainWindow::MainWindow(LanguageManager *languageManager, QWidget *parent)
    : QMainWindow(parent)
    , m_languageManager(languageManager)
    , m_monitor(new HidMonitor(this))
{
    buildUi();

    m_trayIndicator = new TrayIndicator(this, this);
    connect(
        m_trayIndicator,
        &TrayIndicator::deviceSelected,
        this,
        &MainWindow::selectDeviceFromTray,
        Qt::QueuedConnection);
    setKeepInTray(m_keepInTray, false);
    refreshConnectionUi();

    m_debugWindow = new DebugWindow(m_monitor, this);
    m_debugWindow->setStyleSheet(styleSheet());

    connect(
        m_monitor,
        &HidMonitor::interfacesChanged,
        this,
        &MainWindow::updateInterfaces);
    connect(
        m_monitor,
        &HidMonitor::reportReceived,
        this,
        &MainWindow::recordReport);
    connect(
        m_monitor,
        &HidMonitor::deviceEvent,
        this,
        &MainWindow::handleDeviceEvent);
    connect(
        m_debugWindow,
        &DebugWindow::protocolReloadRequested,
        this,
        &MainWindow::reloadProtocolProfile);

    updateBatteryPollInterval();
    m_batteryPollTimer.setTimerType(Qt::CoarseTimer);
    connect(
        &m_batteryPollTimer,
        &QTimer::timeout,
        this,
        &MainWindow::requestBattery);
    m_batteryPollTimer.start();

    reloadProtocolProfile();
    m_monitor->refresh();
}

void MainWindow::buildUi()
{
    const MetricsTokens &m = metrics();
    setMinimumSize(m.minWindowWidth, m.minWindowHeight);
    resize(m.defaultWindowWidth, m.defaultWindowHeight);

    menuBar()->setNativeMenuBar(false);
    m_settingsMenu = menuBar()->addMenu(QString());

    m_languageMenu = m_settingsMenu->addMenu(QString());
    m_languageActions = new QActionGroup(this);
    m_languageActions->setExclusive(true);
    m_englishAction = m_languageMenu->addAction(QString());
    m_englishAction->setCheckable(true);
    m_languageActions->addAction(m_englishAction);
    m_russianAction = m_languageMenu->addAction(QString());
    m_russianAction->setCheckable(true);
    m_languageActions->addAction(m_russianAction);
    connect(m_englishAction, &QAction::triggered, this, [this] {
        if (m_languageManager != nullptr) {
            m_languageManager->setLanguage(QStringLiteral("en"), true);
        }
    });
    connect(m_russianAction, &QAction::triggered, this, [this] {
        if (m_languageManager != nullptr) {
            m_languageManager->setLanguage(QStringLiteral("ru"), true);
        }
    });
    m_languageMenu->setEnabled(m_languageManager != nullptr);

    m_themeMenu = m_settingsMenu->addMenu(QString());
    m_themeMenu->setObjectName(QStringLiteral("themeMenu"));
    m_themeActions = new QActionGroup(this);
    m_themeActions->setExclusive(true);
    m_systemThemeAction = m_themeMenu->addAction(QString());
    m_systemThemeAction->setObjectName(QStringLiteral("systemThemeAction"));
    m_darkThemeAction = m_themeMenu->addAction(QString());
    m_darkThemeAction->setObjectName(QStringLiteral("darkThemeAction"));
    m_lightThemeAction = m_themeMenu->addAction(QString());
    m_lightThemeAction->setObjectName(QStringLiteral("lightThemeAction"));
    for (QAction *action :
         {m_systemThemeAction, m_darkThemeAction, m_lightThemeAction}) {
        action->setCheckable(true);
        m_themeActions->addAction(action);
    }
    connect(m_systemThemeAction, &QAction::triggered, this, [this] {
        setThemePreference(ThemePreference::System, true);
    });
    connect(m_darkThemeAction, &QAction::triggered, this, [this] {
        setThemePreference(ThemePreference::Dark, true);
    });
    connect(m_lightThemeAction, &QAction::triggered, this, [this] {
        setThemePreference(ThemePreference::Light, true);
    });

    m_themePreference = themePreferenceFromKey(
        QSettings()
            .value(QStringLiteral("ui/theme"), QStringLiteral("system"))
            .toString());

    m_settingsMenu->addSeparator();
    m_keepInTrayAction = m_settingsMenu->addAction(QString());
    m_keepInTrayAction->setObjectName(QStringLiteral("keepInTrayAction"));
    m_keepInTrayAction->setCheckable(true);
    m_keepInTray =
        QSettings().value(QStringLiteral("ui/keepInTray"), false).toBool();
    m_keepInTrayAction->setChecked(m_keepInTray);
    connect(
        m_keepInTrayAction,
        &QAction::toggled,
        this,
        [this](const bool enabled) { setKeepInTray(enabled, true); });

    m_settingsMenu->addSeparator();
    m_quitAction = m_settingsMenu->addAction(QString());
    m_quitAction->setObjectName(QStringLiteral("mainQuitAction"));
    m_quitAction->setShortcut(QKeySequence::Quit);
    m_quitAction->setMenuRole(QAction::QuitRole);
    connect(m_quitAction, &QAction::triggered, qApp, &QCoreApplication::quit);

    m_debugMenu = menuBar()->addMenu(QString());
    m_logsAction = m_debugMenu->addAction(QString());
    m_telemetryAction = m_debugMenu->addAction(QString());
    connect(
        m_logsAction,
        &QAction::triggered,
        this,
        &MainWindow::showDebugLogs);
    connect(
        m_telemetryAction,
        &QAction::triggered,
        this,
        &MainWindow::showDebugTelemetry);

    auto *central = new QWidget(this);
    central->setObjectName(QStringLiteral("surface"));
    central->setAttribute(Qt::WA_StyledBackground);
    auto *shellLayout = new QHBoxLayout(central);
    shellLayout->setContentsMargins(0, 0, 0, 0);
    shellLayout->setSpacing(0);

    // Quiet Cacao-style left rail, shown automatically when 2+ keyboards exist.
    m_deviceRail = new QFrame(central);
    m_deviceRail->setObjectName(QStringLiteral("deviceRail"));
    m_deviceRail->setAttribute(Qt::WA_StyledBackground);
    m_deviceRail->setFixedWidth(m.railWidth);
    auto *railLayout = new QVBoxLayout(m_deviceRail);
    railLayout->setContentsMargins(14, 18, 14, 18);
    railLayout->setSpacing(10);

    m_deviceListCaption = new QLabel(m_deviceRail);
    m_deviceListCaption->setProperty("role", QStringLiteral("railTitle"));
    railLayout->addWidget(m_deviceListCaption);

    m_deviceList = new QListWidget(m_deviceRail);
    m_deviceList->setObjectName(QStringLiteral("deviceList"));
    m_deviceList->setMouseTracking(true);
    m_deviceList->setSpacing(3);
    m_deviceList->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    m_deviceListDelegate = new DeviceListDelegate(m_deviceList);
    m_deviceList->setItemDelegate(m_deviceListDelegate);
    m_deviceListCaption->setBuddy(m_deviceList);
    railLayout->addWidget(m_deviceList, 1);
    connect(
        m_deviceList,
        &QListWidget::currentItemChanged,
        this,
        &MainWindow::selectDevice);
    connect(
        m_deviceList,
        &QListWidget::itemEntered,
        this,
        &MainWindow::showDeviceArtwork);
    m_deviceRail->setVisible(false);
    shellLayout->addWidget(m_deviceRail);

    // Main stage container centers the studio column on wide displays while
    // using the full available width at minimum sizes.
    auto *stageHost = new QWidget(central);
    stageHost->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
    auto *stageHostLayout = new QHBoxLayout(stageHost);
    stageHostLayout->setContentsMargins(0, 0, 0, 0);
    stageHostLayout->setSpacing(0);
    stageHostLayout->setAlignment(Qt::AlignHCenter);

    m_content = new QWidget(stageHost);
    m_content->setObjectName(QStringLiteral("content"));
    m_content->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
    m_content->setMaximumWidth(m.maxContentWidth);
    m_contentLayout = new QVBoxLayout(m_content);
    m_contentLayout->setContentsMargins(
        m.outerMarginX,
        m.outerMarginTop,
        m.outerMarginX,
        m.outerMarginBottom);
    m_contentLayout->setSpacing(m.sectionGap);

    // Calm centered empty state when no supported keyboard is detected.
    m_emptyState = new QWidget(m_content);
    m_emptyState->setObjectName(QStringLiteral("emptyState"));
    auto *emptyLayout = new QVBoxLayout(m_emptyState);
    emptyLayout->setContentsMargins(0, 0, 0, 0);
    emptyLayout->setSpacing(14);
    emptyLayout->addStretch(1);

    m_emptyPlinth = new DevicePlinth(m_emptyState);
    m_emptyPlinth->setObjectName(QStringLiteral("emptyPlinth"));
    m_emptyPlinth->setMinimumHeight(140);
    m_emptyPlinth->setMaximumHeight(175);
    m_emptyPlinth->setFrameless(true);
    m_emptyPlinth->setDimmed(false);
    emptyLayout->addWidget(m_emptyPlinth);

    m_emptyTitle = new QLabel(m_emptyState);
    m_emptyTitle->setObjectName(QStringLiteral("emptyTitle"));
    m_emptyTitle->setAlignment(Qt::AlignCenter);
    m_emptyTitle->setWordWrap(true);
    emptyLayout->addWidget(m_emptyTitle);

    m_emptyDevices = new QLabel(m_emptyState);
    m_emptyDevices->setObjectName(QStringLiteral("emptyDevices"));
    m_emptyDevices->setProperty("role", QStringLiteral("muted"));
    m_emptyDevices->setAlignment(Qt::AlignCenter);
    m_emptyDevices->setWordWrap(true);
    emptyLayout->addWidget(m_emptyDevices);
    emptyLayout->addStretch(1);
    m_contentLayout->addWidget(m_emptyState, 1);

    // Active device view: header row, adaptive plinth, Luminous Beam section.
    m_deviceView = new QWidget(m_content);
    m_deviceView->setObjectName(QStringLiteral("deviceView"));
    auto *deviceViewLayout = new QVBoxLayout(m_deviceView);
    deviceViewLayout->setContentsMargins(0, 0, 0, 0);
    deviceViewLayout->setSpacing(m.sectionGap);

    auto *headerRow = new QHBoxLayout;
    headerRow->setContentsMargins(0, 0, 0, 0);
    headerRow->setSpacing(16);

    m_deviceLabel = new QLabel(m_deviceView);
    m_deviceLabel->setObjectName(QStringLiteral("deviceName"));
    m_deviceLabel->setWordWrap(true);
    m_deviceLabel->setSizePolicy(
        QSizePolicy::Expanding,
        QSizePolicy::Preferred);
    headerRow->addWidget(m_deviceLabel, 1, Qt::AlignVCenter);

    m_statusBadge = new QFrame(m_deviceView);
    m_statusBadge->setObjectName(QStringLiteral("statusBadge"));
    m_statusBadge->setAttribute(Qt::WA_StyledBackground);
    m_statusBadge->setSizePolicy(QSizePolicy::Maximum, QSizePolicy::Fixed);
    auto *badgeLayout = new QHBoxLayout(m_statusBadge);
    badgeLayout->setContentsMargins(12, 6, 14, 6);
    badgeLayout->setSpacing(8);

    m_deviceDot = new QLabel(m_statusBadge);
    m_deviceDot->setProperty("role", QStringLiteral("statusDot"));
    m_deviceDot->setProperty("tone", QStringLiteral("off"));
    m_deviceDot->setFixedSize(m.statusDotSize, m.statusDotSize);

    m_deviceStatus = new QLabel(m_statusBadge);
    m_deviceStatus->setObjectName(QStringLiteral("deviceStatus"));
    m_deviceStatus->setProperty("role", QStringLiteral("statusDetail"));
    m_deviceStatus->setProperty("tone", QStringLiteral("off"));
    m_deviceStatus->setWordWrap(false);

    badgeLayout->addWidget(m_deviceDot, 0, Qt::AlignVCenter);
    badgeLayout->addWidget(m_deviceStatus, 0, Qt::AlignVCenter);
    headerRow->addWidget(m_statusBadge, 0, Qt::AlignVCenter);
    deviceViewLayout->addLayout(headerRow);

    m_devicePlinth = new DevicePlinth(m_deviceView);
    deviceViewLayout->addWidget(m_devicePlinth, 1);

    m_batterySection = new QWidget(m_deviceView);
    m_batterySection->setObjectName(QStringLiteral("batterySection"));
    auto *batteryLayout = new QVBoxLayout(m_batterySection);
    batteryLayout->setContentsMargins(0, 18, 0, 0);
    batteryLayout->setSpacing(6);

    m_batteryGauge = new BatteryGauge(m_batterySection);
    m_batteryGauge->setObjectName(QStringLiteral("batteryGauge"));
    batteryLayout->addWidget(m_batteryGauge);

    m_batteryValue = new QLabel(m_batterySection);
    m_batteryValue->setObjectName(QStringLiteral("batteryHeadline"));
    m_batteryValue->setWordWrap(true);
    batteryLayout->addWidget(m_batteryValue);

    m_batteryState = new QLabel(m_batterySection);
    m_batteryState->setObjectName(QStringLiteral("batteryState"));
    m_batteryState->setProperty("role", QStringLiteral("muted"));
    m_batteryState->setWordWrap(true);
    batteryLayout->addWidget(m_batteryState);

    deviceViewLayout->addWidget(m_batterySection);
    m_contentLayout->addWidget(m_deviceView, 1);

    stageHostLayout->addWidget(m_content, 1);
    shellLayout->addWidget(stageHost, 1);
    setCentralWidget(central);

    applyThemeAndScale();
    retranslateUi();
}

void MainWindow::changeEvent(QEvent *event)
{
    QMainWindow::changeEvent(event);
    if (event->type() == QEvent::LanguageChange && m_deviceLabel != nullptr) {
        retranslateUi();
    }
}

bool MainWindow::event(QEvent *event)
{
    const bool handled = QMainWindow::event(event);
    if (event->type() == QEvent::ApplicationFontChange && m_content != nullptr) {
        // Restyling here would run in the middle of Qt's own font update.
        QTimer::singleShot(0, this, [this] {
            applyThemeAndScale();
            rebuildDeviceList();
        });
    } else if (
        event->type() == QEvent::ApplicationPaletteChange
        && m_content != nullptr
        && m_themePreference == ThemePreference::System) {
        QTimer::singleShot(0, this, [this] { applyThemeAndScale(); });
    }
    return handled;
}

void MainWindow::closeEvent(QCloseEvent *event)
{
    if (m_keepInTray && m_trayIndicator != nullptr
        && m_trayIndicator->isEnabled() && m_trayIndicator->isAvailable()) {
        event->ignore();
        hide();
        return;
    }
    if (m_keepInTray) {
        QApplication::setQuitOnLastWindowClosed(true);
    }
    QMainWindow::closeEvent(event);
}

void MainWindow::retranslateUi()
{
    setWindowTitle(tr("MSI Keyboard"));
    m_settingsMenu->setTitle(tr("Settings"));
    m_languageMenu->setTitle(tr("Language"));
    m_englishAction->setText(tr("English"));
    m_russianAction->setText(tr("Russian"));
    m_themeMenu->setTitle(tr("Theme"));
    m_systemThemeAction->setText(tr("System"));
    m_darkThemeAction->setText(tr("Dark"));
    m_lightThemeAction->setText(tr("Light"));
    m_keepInTrayAction->setText(tr("Close to Tray"));
    m_quitAction->setText(tr("Quit"));
    m_debugMenu->setTitle(tr("Debug"));
    m_logsAction->setText(tr("Logs"));
    m_telemetryAction->setText(tr("Telemetry"));

    const QString language = m_languageManager == nullptr
                                 ? LanguageManager::defaultLanguage()
                                 : m_languageManager->language();
    m_englishAction->setChecked(language == QStringLiteral("en"));
    m_russianAction->setChecked(language == QStringLiteral("ru"));

    m_deviceListCaption->setText(tr("Keyboards"));
    m_emptyTitle->setText(tr("No MSI keyboard detected"));
    m_emptyDevices->setText(
        tr("Connect a supported MSI keyboard or its USB receiver."));
    if (m_trayIndicator != nullptr) {
        m_trayIndicator->retranslateUi();
    }

    rebuildDeviceList();
    refreshConnectionUi();
    m_batteryGauge->update();
}

QString MainWindow::profilePath() const
{
    return defaultProtocolProfilePath();
}

const ProtocolProfile *
MainWindow::profileForDevice(const SupportedDevice &device) const
{
    const auto found =
        m_profiles.constFind(device.definition.batteryProtocolString());
    return found == m_profiles.cend() ? nullptr : &found.value();
}

void MainWindow::setThemePreference(
    const ThemePreference preference, const bool persist)
{
    m_themePreference = preference;
    if (persist) {
        QSettings().setValue(
            QStringLiteral("ui/theme"),
            themePreferenceKey(preference));
    }
    applyThemeAndScale();
}

void MainWindow::setKeepInTray(const bool enabled, const bool persist)
{
    m_keepInTray = enabled;
    if (persist) {
        QSettings().setValue(QStringLiteral("ui/keepInTray"), enabled);
    }
    if (m_keepInTrayAction != nullptr
        && m_keepInTrayAction->isChecked() != enabled) {
        const QSignalBlocker blocker(m_keepInTrayAction);
        m_keepInTrayAction->setChecked(enabled);
    }
    if (m_trayIndicator != nullptr) {
        m_trayIndicator->setEnabled(enabled);
    }
    QApplication::setQuitOnLastWindowClosed(!enabled);
}

void MainWindow::applyThemeAndScale()
{
    const MetricsTokens &m = metrics();
    m_textScale = std::clamp(
        QFontInfo(QApplication::font()).pixelSize() / kReferenceFontPixels,
        1.0,
        2.0);
    m_resolvedTheme = resolveTheme(m_themePreference, QApplication::palette());

    const QString qss =
        buildApplicationStyleSheet(m_resolvedTheme, m_textScale);
    setStyleSheet(qss);
    if (m_debugWindow != nullptr) {
        m_debugWindow->setStyleSheet(qss);
    }

    setMinimumSize(
        std::min(qRound(m.minWindowWidth * m_textScale), 1200),
        std::min(qRound(m.minWindowHeight * m_textScale), 860));

    if (m_deviceRail != nullptr) {
        const int railW =
            std::min(qRound(m.railWidth * m_textScale), 288);
        m_deviceRail->setFixedWidth(railW);
    }
    if (auto *delegate =
            dynamic_cast<DeviceListDelegate *>(m_deviceListDelegate);
        delegate != nullptr) {
        delegate->setTheme(m_resolvedTheme);
        delegate->setTextScale(m_textScale);
        if (m_deviceList != nullptr) {
            m_deviceList->viewport()->update();
        }
    }
    if (m_devicePlinth != nullptr) {
        m_devicePlinth->setTheme(m_resolvedTheme);
    }
    if (m_emptyPlinth != nullptr) {
        m_emptyPlinth->setTheme(m_resolvedTheme);
    }
    if (m_batteryGauge != nullptr) {
        m_batteryGauge->setTheme(m_resolvedTheme);
        m_batteryGauge->setTextScale(m_textScale);
    }

    if (m_systemThemeAction != nullptr) {
        m_systemThemeAction->setChecked(
            m_themePreference == ThemePreference::System);
        m_darkThemeAction->setChecked(
            m_themePreference == ThemePreference::Dark);
        m_lightThemeAction->setChecked(
            m_themePreference == ThemePreference::Light);
    }
}

void MainWindow::updateBatteryPollInterval()
{
    const DeviceRuntime *runtime = selectedDevice();
    const std::chrono::milliseconds interval = batteryPollInterval(
        runtime != nullptr && runtime->battery.has_value(),
        runtime == nullptr ? 0 : runtime->consecutiveFailures);
    if (m_batteryPollTimer.intervalAsDuration() != interval) {
        m_batteryPollTimer.setInterval(interval);
    }
}

bool MainWindow::isBatteryUnavailableOverUsb(const DeviceRuntime &runtime) const
{
    return runtime.connectionState == ConnectionState::Connected
           && !runtime.battery.has_value()
           && runtime.activeProductId == runtime.device.definition.usbProductId
           && !runtime.device.definition.canQueryBatteryOver(
               runtime.activeProductId);
}

bool MainWindow::isReceiverSilent(const DeviceRuntime &runtime) const
{
    return runtime.connectionState == ConnectionState::Unresponsive
           && runtime.failedProductId != 0
           && runtime.failedProductId
                  == runtime.device.definition.dongleProductId;
}

void MainWindow::setStatus(const QString &tone, const QString &text)
{
    m_deviceDot->setProperty("tone", tone);
    m_deviceStatus->setProperty("tone", tone);
    m_deviceStatus->setText(text);
    refreshStyle(m_deviceDot);
    refreshStyle(m_deviceStatus);
}

void MainWindow::logDebug(const QString &message)
{
    if (m_debugWindow != nullptr) {
        m_debugWindow->recordMessage(message);
    }
}

void MainWindow::reloadProtocolProfile()
{
    m_profiles.clear();
    for (const DeviceDefinition &definition : supportedDeviceDefinitions()) {
        if (!definition.supportsBattery()) {
            continue;
        }
        const QString protocolId = definition.batteryProtocolString();
        if (m_profiles.contains(protocolId)) {
            continue;
        }

        QString error;
        std::optional<ProtocolProfile> profile =
            batteryProfileFor(definition, profilePath(), &error);
        if (profile.has_value() && profile->canDecodePercentage()) {
            logDebug(tr("Protocol profile loaded: %1").arg(profile->path));
            m_profiles.insert(protocolId, *profile);
        } else {
            logDebug(
                error.isEmpty() ? tr("Battery profile unavailable")
                                : tr("Profile error: %1").arg(error));
        }
    }
    if (!m_profiles.isEmpty()) {
        QTimer::singleShot(0, this, &MainWindow::requestBattery);
    }
}

MainWindow::DeviceRuntime *MainWindow::selectedDevice()
{
    const auto found = m_devices.find(m_selectedDeviceId);
    return found == m_devices.end() ? nullptr : &found.value();
}

const MainWindow::DeviceRuntime *MainWindow::selectedDevice() const
{
    const auto found = m_devices.constFind(m_selectedDeviceId);
    return found == m_devices.cend() ? nullptr : &found.value();
}

QString MainWindow::deviceName(const SupportedDevice &device) const
{
    const QString configuredName = device.definition.displayNameString();
    if (!configuredName.isEmpty()) {
        return configuredName;
    }
    return device.name.isEmpty() ? tr("Supported MSI keyboard") : device.name;
}

QString MainWindow::receiverName() const
{
    // Keeps the number and its unit on one line.
    return tr("2.4 GHz").replace(QLatin1Char(' '), QChar(QChar::Nbsp));
}

QString MainWindow::transportName(const SupportedDevice &device) const
{
    const bool wired = std::ranges::any_of(
        device.interfaces,
        [&device](const HidInterface &interface) {
            return interface.vendorId == device.definition.vendorId
                   && interface.productId == device.definition.usbProductId;
        });
    const bool wireless = std::ranges::any_of(
        device.interfaces,
        [&device](const HidInterface &interface) {
            return device.definition.dongleProductId != 0
                   && interface.vendorId == device.definition.vendorId
                   && interface.productId == device.definition.dongleProductId;
        });
    if (wired && wireless) {
        return QStringLiteral("%1 + %2").arg(tr("USB"), receiverName());
    }
    return transportName(device, device.productId);
}

QString MainWindow::transportName(
    const SupportedDevice &device, const quint16 productId) const
{
    if (!device.definition.matchesProduct(productId)) {
        return tr("HID");
    }
    return device.definition.transportForProduct(productId)
                   == DeviceTransport::Dongle
               ? receiverName()
               : tr("USB");
}

QString MainWindow::transportName(const quint16 productId) const
{
    const DeviceDefinition *definition =
        findDeviceDefinitionByProductId(productId);
    if (definition == nullptr) {
        return tr("HID");
    }
    return definition->transportForProduct(productId) == DeviceTransport::Dongle
               ? receiverName()
               : tr("USB");
}

QString MainWindow::deviceListStatus(const DeviceRuntime &runtime) const
{
    switch (runtime.connectionState) {
    case ConnectionState::Absent:
        return tr("Disconnected");
    case ConnectionState::Probing:
        return tr("Checking connection");
    case ConnectionState::Connected:
        if (runtime.activeProductId != 0) {
            return transportName(runtime.device, runtime.activeProductId);
        }
        return transportName(runtime.device);
    case ConnectionState::AccessDenied:
        return tr("HID access required");
    case ConnectionState::Unresponsive:
        return tr("Not responding");
    }
    return QString();
}

void MainWindow::rebuildDeviceList()
{
    if (m_deviceList == nullptr || m_deviceRail == nullptr) {
        return;
    }

    QHash<QString, int> nameTotals;
    for (const QString &deviceId : std::as_const(m_deviceOrder)) {
        const auto found = m_devices.constFind(deviceId);
        if (found != m_devices.cend()) {
            ++nameTotals[deviceName(found->device)];
        }
    }

    const QSignalBlocker blocker(m_deviceList);
    m_deviceList->clear();
    m_deviceList->ensurePolished();
    QHash<QString, int> nameOccurrences;
    for (const QString &deviceId : std::as_const(m_deviceOrder)) {
        const auto found = m_devices.constFind(deviceId);
        if (found == m_devices.cend()) {
            continue;
        }
        const DeviceRuntime &runtime = found.value();
        const QString baseName = deviceName(runtime.device);
        QString label = baseName;
        if (nameTotals.value(baseName) > 1) {
            label = QStringLiteral("%1 #%2").arg(baseName).arg(
                ++nameOccurrences[baseName]);
        }
        QString statusLine = deviceListStatus(runtime);
        if (runtime.battery.has_value()) {
            statusLine = QStringLiteral("%1% · %2")
                             .arg(runtime.battery->percent)
                             .arg(statusLine);
        }
        QString itemTone = QStringLiteral("off");
        switch (runtime.connectionState) {
        case ConnectionState::Probing:
            itemTone = QStringLiteral("warn");
            break;
        case ConnectionState::AccessDenied:
            itemTone = QStringLiteral("problem");
            break;
        case ConnectionState::Unresponsive:
            itemTone = isReceiverSilent(runtime) ? QStringLiteral("off")
                                                 : QStringLiteral("problem");
            break;
        case ConnectionState::Connected:
            if (runtime.battery.has_value()) {
                const BatteryReading &br = *runtime.battery;
                if (br.charging.value_or(false)) {
                    itemTone = br.percent >= 100 ? QStringLiteral("ok")
                                                 : QStringLiteral("charging");
                } else if (isLowBattery(br)) {
                    itemTone = QStringLiteral("problem");
                } else if (br.percent <= 30) {
                    itemTone = QStringLiteral("warn");
                } else {
                    itemTone = QStringLiteral("ok");
                }
            } else if (isBatteryUnavailableOverUsb(runtime)) {
                itemTone = QStringLiteral("cable");
            } else {
                itemTone = QStringLiteral("ok");
            }
            break;
        case ConnectionState::Absent:
            break;
        }

        auto *item = new QListWidgetItem(
            QStringLiteral("%1\n%2").arg(label, statusLine),
            m_deviceList);
        item->setData(Qt::UserRole, deviceId);
        item->setData(kRoleTitle, label);
        item->setData(kRoleSubtitle, statusLine);
        item->setData(kRoleTone, itemTone);
        if (deviceId == m_selectedDeviceId) {
            m_deviceList->setCurrentItem(item);
        }
    }

    m_deviceRail->setVisible(m_deviceOrder.size() > 1);
}

void MainWindow::selectDevice(
    QListWidgetItem *current, QListWidgetItem *previous)
{
    Q_UNUSED(previous)
    activateDevice(
        current == nullptr ? QString()
                           : current->data(Qt::UserRole).toString());
}

void MainWindow::selectDeviceFromTray(const QString &deviceId)
{
    activateDevice(deviceId);
}

void MainWindow::activateDevice(const QString &deviceId)
{
    if (deviceId == m_selectedDeviceId
        || (!deviceId.isEmpty() && !m_devices.contains(deviceId))) {
        return;
    }

    ++m_batteryRequestGeneration;
    m_batteryRequestPending = false;
    m_pendingBatteryDeviceId.clear();
    m_selectedDeviceId = deviceId;

    if (DeviceRuntime *runtime = selectedDevice()) {
        if (!runtime->device.supportsBattery()) {
            runtime->connectionState = ConnectionState::Connected;
        } else if (runtime->device.batteryInterface() == nullptr) {
            runtime->connectionState = ConnectionState::Connected;
            runtime->activeProductId = runtime->device.productId;
            runtime->battery.reset();
        } else if (!runtime->device.canQueryBattery()) {
            runtime->connectionState = ConnectionState::AccessDenied;
        } else if (!runtime->battery.has_value()) {
            runtime->connectionState = ConnectionState::Probing;
        }
    }

    rebuildDeviceList();
    refreshConnectionUi();
    QTimer::singleShot(0, this, &MainWindow::requestBattery);
}

void MainWindow::showDeviceArtwork(QListWidgetItem *item)
{
    if (item == nullptr) {
        return;
    }
    const auto found = m_devices.constFind(item->data(Qt::UserRole).toString());
    if (found == m_devices.cend()) {
        return;
    }

    const DeviceRuntime &runtime = found.value();
    const QString artwork =
        runtime.device.definition.artworkResourceString().toHtmlEscaped();
    const QString image =
        artwork.isEmpty()
            ? QString()
            : QStringLiteral("<br/><img src='%1' width='320'/>").arg(artwork);
    const QString popover =
        QStringLiteral("<div style='white-space:nowrap'><b>%1 · %2</b>%3</div>")
            .arg(
                deviceName(runtime.device).toHtmlEscaped(),
                transportName(runtime.device).toHtmlEscaped(),
                image);
    QToolTip::showText(QCursor::pos(), popover, m_deviceList);
}

void MainWindow::clearBattery(DeviceRuntime &runtime)
{
    runtime.battery.reset();
    if (runtime.device.id == m_selectedDeviceId) {
        m_batteryGauge->setValue(std::nullopt);
    }
}

void MainWindow::handleBatteryQueryFailure(
    DeviceRuntime &runtime, const quint16 failedProductId)
{
    runtime.failedProductId = failedProductId;
    ++runtime.consecutiveFailures;
    clearBattery(runtime);

    const quint16 usbProductId = runtime.device.definition.usbProductId;
    if (failedProductId != usbProductId
        && hasTransport(runtime.device, usbProductId)) {
        runtime.activeProductId = usbProductId;
        setConnectionState(runtime, ConnectionState::Connected);
        return;
    }

    runtime.activeProductId = 0;
    setConnectionState(runtime, ConnectionState::Unresponsive);
}

void MainWindow::setConnectionState(
    DeviceRuntime &runtime, const ConnectionState state)
{
    runtime.connectionState = state;
    rebuildDeviceList();
    if (runtime.device.id == m_selectedDeviceId) {
        refreshConnectionUi();
    }
}

void MainWindow::refreshTrayIndicator()
{
    if (m_trayIndicator == nullptr) {
        return;
    }

    QHash<QString, int> nameTotals;
    for (const QString &deviceId : std::as_const(m_deviceOrder)) {
        const auto found = m_devices.constFind(deviceId);
        if (found != m_devices.cend()) {
            ++nameTotals[deviceName(found->device)];
        }
    }

    QHash<QString, int> nameOccurrences;
    QList<TrayIndicator::DeviceEntry> devices;
    devices.reserve(m_deviceOrder.size());
    for (const QString &deviceId : std::as_const(m_deviceOrder)) {
        const auto found = m_devices.constFind(deviceId);
        if (found == m_devices.cend()) {
            continue;
        }
        const DeviceRuntime &deviceRuntime = found.value();
        const QString baseName = deviceName(deviceRuntime.device);
        QString displayName = baseName;
        if (nameTotals.value(baseName) > 1) {
            displayName = QStringLiteral("%1 #%2").arg(baseName).arg(
                ++nameOccurrences[baseName]);
        }
        QString detail = deviceListStatus(deviceRuntime);
        if (deviceRuntime.battery.has_value()) {
            detail = QStringLiteral("%1% · %2")
                         .arg(deviceRuntime.battery->percent)
                         .arg(detail);
        }
        devices.push_back(TrayIndicator::DeviceEntry{
            .id = deviceId,
            .name = displayName,
            .detail = detail,
            .selected = deviceId == m_selectedDeviceId,
        });
    }
    m_trayIndicator->setDevices(devices);

    TrayIndicator::State state;
    const DeviceRuntime *runtime = selectedDevice();
    if (runtime != nullptr) {
        state.deviceName = deviceName(runtime->device);
        if (runtime->battery.has_value()) {
            state.batteryPercent = runtime->battery->percent;
            state.charging = runtime->battery->charging;
        } else if (isBatteryUnavailableOverUsb(*runtime)) {
            state.charging = true;
        }
        switch (runtime->connectionState) {
        case ConnectionState::Absent:
            state.connectionState = TrayIndicator::ConnectionState::Unavailable;
            break;
        case ConnectionState::Probing:
            state.connectionState = TrayIndicator::ConnectionState::Probing;
            break;
        case ConnectionState::Connected:
            state.connectionState = TrayIndicator::ConnectionState::Connected;
            break;
        case ConnectionState::AccessDenied:
            state.connectionState = TrayIndicator::ConnectionState::Problem;
            break;
        case ConnectionState::Unresponsive:
            state.connectionState =
                isReceiverSilent(*runtime)
                    ? TrayIndicator::ConnectionState::Asleep
                    : TrayIndicator::ConnectionState::Problem;
            break;
        }
    }
    m_trayIndicator->setState(state);
}

void MainWindow::refreshConnectionUi()
{
    updateBatteryPollInterval();
    refreshTrayIndicator();
    const ColorTokens &c = colorsFor(m_resolvedTheme);
    const DeviceRuntime *runtime = selectedDevice();
    if (runtime == nullptr) {
        m_emptyState->setVisible(true);
        m_deviceView->setVisible(false);
        m_batterySection->setVisible(false);
        m_batteryGauge->setDeviceConnected(false);
        m_batteryGauge->setCharging(false);
        m_batteryGauge->setValue(std::nullopt);
        setStatus(
            QStringLiteral("off"),
            tr("No supported keyboard detected"));
        return;
    }

    m_emptyState->setVisible(false);
    m_deviceView->setVisible(true);

    const QString baseName = deviceName(runtime->device);
    QString displayTitle = baseName;
    int sameNameCount = 0;
    int selectedIndex = 0;
    for (const QString &deviceId : std::as_const(m_deviceOrder)) {
        const auto found = m_devices.constFind(deviceId);
        if (found != m_devices.cend()
            && deviceName(found->device) == baseName) {
            ++sameNameCount;
            if (deviceId == m_selectedDeviceId) {
                selectedIndex = sameNameCount;
            }
        }
    }
    if (sameNameCount > 1 && selectedIndex > 0) {
        displayTitle = QStringLiteral("%1 #%2").arg(baseName).arg(selectedIndex);
    }
    const QString transport = transportName(runtime->device);
    const QString connectionTransport =
        runtime->activeProductId == 0
            ? transport
            : transportName(runtime->device, runtime->activeProductId);
    m_deviceLabel->setText(displayTitle);

    const QString artworkPath =
        runtime->device.definition.artworkResourceString();
    QPixmap artwork = artworkPath.isEmpty() ? QPixmap() : QPixmap(artworkPath);
    m_devicePlinth->setDeviceName(displayTitle);
    m_devicePlinth->setArtwork(artwork);

    const bool supportsBattery = runtime->device.supportsBattery();
    const bool connected =
        runtime->connectionState == ConnectionState::Connected;
    const bool batteryUnavailableOverUsb =
        isBatteryUnavailableOverUsb(*runtime);
    const bool charging = batteryUnavailableOverUsb
                          || (runtime->battery.has_value()
                              && runtime->battery->charging.value_or(false));
    const bool low =
        runtime->battery.has_value() && isLowBattery(*runtime->battery);
    const bool silent = isReceiverSilent(*runtime);

    m_devicePlinth->setDimmed(silent);
    if (low || runtime->connectionState == ConnectionState::AccessDenied
        || (runtime->connectionState == ConnectionState::Unresponsive
            && !silent)) {
        m_devicePlinth->setGlow(c.statusDanger, true);
    } else if (charging && runtime->battery.has_value()) {
        m_devicePlinth->setGlow(
            runtime->battery->percent >= 100 ? c.statusOk : c.statusCharging,
            true);
    } else if (connected) {
        m_devicePlinth->setGlow(c.accent, true);
    } else {
        m_devicePlinth->setGlow(c.statusMuted, false);
    }

    m_batterySection->setVisible(supportsBattery);
    m_batteryGauge->setDeviceConnected(connected);
    m_batteryGauge->setCharging(charging);

    const bool compactHeadline = batteryUnavailableOverUsb;
    QString headlineTone;
    if (low || runtime->connectionState == ConnectionState::AccessDenied) {
        headlineTone = QStringLiteral("problem");
    } else if (
        runtime->battery.has_value()
        && runtime->battery->charging.value_or(false)) {
        headlineTone = runtime->battery->percent >= 100
                           ? QStringLiteral("full")
                           : QStringLiteral("charging");
    } else if (
        runtime->battery.has_value() && runtime->battery->percent <= 30) {
        headlineTone = QStringLiteral("warn");
    } else if (runtime->connectionState == ConnectionState::Probing) {
        headlineTone = QStringLiteral("warn");
    } else if (runtime->battery.has_value() || batteryUnavailableOverUsb) {
        headlineTone = QStringLiteral("ok");
    }

    if (m_batteryValue->property("compactHeadline").toBool() != compactHeadline
        || m_batteryValue->property("tone").toString() != headlineTone) {
        m_batteryValue->setProperty("compactHeadline", compactHeadline);
        m_batteryValue->setProperty("tone", headlineTone);
        refreshStyle(m_batteryValue);
    }

    QString stateDetail;
    if (supportsBattery) {
        if (runtime->battery.has_value()) {
            const BatteryReading &reading = *runtime->battery;
            m_batteryGauge->setValue(reading.percent);
            if (reading.charging.value_or(false)) {
                m_batteryValue->setText(
                    reading.percent >= 100 ? tr("Fully charged")
                                           : tr("Charging"));
            } else {
                m_batteryValue->setText(
                    low ? tr("Low battery") : tr("On battery"));
            }
            stateDetail =
                low ? tr("Connect the cable to charge the keyboard.")
                    : QString();
        } else {
            m_batteryGauge->setValue(std::nullopt);
            if (batteryUnavailableOverUsb) {
                m_batteryValue->setText(tr("Battery unavailable over USB"));
                stateDetail = tr("Connected by cable.");
            } else {
                switch (runtime->connectionState) {
                case ConnectionState::AccessDenied:
                    m_batteryValue->setText(tr("HID access required"));
                    stateDetail = tr(
                        "Linux denied access to the keyboard. Reinstall the "
                        "application package, then reconnect the keyboard "
                        "or its receiver.");
                    break;
                case ConnectionState::Unresponsive:
                    m_batteryValue->setText(tr("No response"));
                    stateDetail =
                        silent
                            ? tr("The keyboard may be asleep or switched off. "
                                 "Press any key to wake it.")
                            : tr("The USB transport is present, but "
                                 "the keyboard did not answer.");
                    break;
                default:
                    m_batteryValue->setText(tr("Reading battery…"));
                    stateDetail = tr("Waiting for battery data.");
                    break;
                }
            }
        }
    }
    m_batteryState->setText(stateDetail);
    m_batteryState->setVisible(!stateDetail.isEmpty());

    switch (runtime->connectionState) {
    case ConnectionState::Absent:
        setStatus(QStringLiteral("off"), tr("Disconnected"));
        break;
    case ConnectionState::Probing:
        setStatus(QStringLiteral("warn"), tr("Checking connection"));
        break;
    case ConnectionState::Connected:
        setStatus(
            QStringLiteral("ok"),
            tr("Connected via %1").arg(connectionTransport));
        break;
    case ConnectionState::AccessDenied:
        setStatus(QStringLiteral("problem"), tr("Permission problem"));
        break;
    case ConnectionState::Unresponsive:
        setStatus(
            silent ? QStringLiteral("off") : QStringLiteral("problem"),
            tr("Keyboard not responding"));
        break;
    }
}

void MainWindow::updateInterfaces(const QList<HidInterface> &interfaces)
{
    const QList<SupportedDevice> detected = groupSupportedDevices(interfaces);
    QHash<QString, DeviceRuntime> updated;
    QStringList order;
    order.reserve(detected.size());

    for (const SupportedDevice &device : detected) {
        DeviceRuntime runtime;
        const auto previous = m_devices.constFind(device.id);
        if (previous != m_devices.cend()) {
            runtime = previous.value();
        }
        runtime.device = device;
        const bool activeTransportPresent =
            runtime.activeProductId == 0
            || hasTransport(device, runtime.activeProductId);
        const bool readOnlyWiredTransportPresent =
            hasTransport(device, device.definition.usbProductId)
            && !device.definition.canQueryBatteryOver(
                device.definition.usbProductId);
        if (!device.supportsBattery()) {
            runtime.connectionState = ConnectionState::Connected;
            runtime.activeProductId = device.productId;
        } else if (readOnlyWiredTransportPresent) {
            runtime.connectionState = ConnectionState::Connected;
            runtime.activeProductId = device.definition.usbProductId;
            runtime.battery.reset();
        } else if (device.batteryInterface() == nullptr) {
            runtime.connectionState = ConnectionState::Connected;
            runtime.activeProductId = device.productId;
            runtime.battery.reset();
        } else if (!device.canQueryBattery()) {
            runtime.connectionState = ConnectionState::AccessDenied;
            runtime.activeProductId = 0;
            runtime.battery.reset();
        } else if (
            previous == m_devices.cend()
            || previous->connectionState == ConnectionState::AccessDenied
            || !activeTransportPresent) {
            runtime.connectionState = ConnectionState::Probing;
            if (!activeTransportPresent) {
                runtime.activeProductId = 0;
                runtime.battery.reset();
            }
        }
        updated.insert(device.id, runtime);
        order.push_back(device.id);

        if (previous == m_devices.cend()) {
            logDebug(tr("%1 detected via %2")
                         .arg(deviceName(device), transportName(device)));
        }
    }

    for (auto previous = m_devices.cbegin(); previous != m_devices.cend();
         ++previous) {
        if (!updated.contains(previous.key())) {
            logDebug(tr("%1 disconnected").arg(deviceName(previous->device)));
        }
    }

    if (!m_pendingBatteryDeviceId.isEmpty()
        && !updated.contains(m_pendingBatteryDeviceId)) {
        ++m_batteryRequestGeneration;
        m_batteryRequestPending = false;
        m_pendingBatteryDeviceId.clear();
    }

    const QString previousSelection = m_selectedDeviceId;
    m_devices = std::move(updated);
    m_deviceOrder = std::move(order);
    m_selectedDeviceId = retainedDeviceSelection(detected, previousSelection);
    if (m_selectedDeviceId != previousSelection) {
        ++m_batteryRequestGeneration;
        m_batteryRequestPending = false;
        m_pendingBatteryDeviceId.clear();
    }

    rebuildDeviceList();
    refreshConnectionUi();
    if (const DeviceRuntime *runtime = selectedDevice();
        runtime != nullptr
        && runtime->connectionState == ConnectionState::Probing) {
        QTimer::singleShot(0, this, &MainWindow::requestBattery);
    }
}

void MainWindow::handleDeviceEvent()
{
    ++m_batteryRequestGeneration;
    m_batteryRequestPending = false;
    m_pendingBatteryDeviceId.clear();
}

void MainWindow::requestBattery()
{
    DeviceRuntime *runtime = selectedDevice();
    const HidInterface *batteryInterface =
        runtime == nullptr ? nullptr
                           : runtime->device.batteryInterface(
                                 runtime->activeProductId,
                                 runtime->failedProductId);
    const ProtocolProfile *profile =
        runtime == nullptr ? nullptr : profileForDevice(runtime->device);
    if (runtime == nullptr || batteryInterface == nullptr || profile == nullptr
        || !runtime->device.canQueryBattery() || m_batteryRequestPending
        || !profile->canDecodePercentage()
        || (runtime->activeProductId != 0
            && !runtime->device.definition.canQueryBatteryOver(
                runtime->activeProductId))
        || !m_monitor->canRequestBattery(batteryInterface->devNode)) {
        return;
    }

    QString error;
    if (!m_monitor->requestBattery(batteryInterface->devNode, &error)) {
        logDebug(tr("Battery query: %1").arg(error));
        ++m_batteryRequestGeneration;
        m_batteryRequestPending = false;
        m_pendingBatteryDeviceId.clear();
        handleBatteryQueryFailure(*runtime, batteryInterface->productId);
        return;
    }

    m_batteryRequestPending = true;
    m_pendingBatteryDeviceId = runtime->device.id;
    const quint16 productId = batteryInterface->productId;
    const QString deviceId = runtime->device.id;
    const quint64 generation = ++m_batteryRequestGeneration;

    QTimer::singleShot(
        kBatteryResponseTimeoutMs,
        this,
        [this, generation, deviceId, productId] {
            if (!m_batteryRequestPending
                || generation != m_batteryRequestGeneration
                || m_pendingBatteryDeviceId != deviceId) {
                return;
            }
            m_batteryRequestPending = false;
            m_pendingBatteryDeviceId.clear();
            auto found = m_devices.find(deviceId);
            if (found == m_devices.end()) {
                return;
            }
            if (found->consecutiveFailures == 0) {
                logDebug(tr("The keyboard did not answer the battery query"));
            }
            handleBatteryQueryFailure(found.value(), productId);
        });
}

void MainWindow::recordReport(const HidReport &report)
{
    auto runtime = std::ranges::find_if(
        m_devices,
        [&report](const DeviceRuntime &candidate) {
            return std::ranges::any_of(
                candidate.device.interfaces,
                [&report](const HidInterface &interface) {
                    return interface.devNode == report.devNode;
                });
        });
    if (runtime == m_devices.end() && report.devNode.isEmpty()) {
        runtime = std::ranges::find_if(
            m_devices,
            [&report](const DeviceRuntime &candidate) {
                return std::ranges::any_of(
                    candidate.device.interfaces,
                    [&report](const HidInterface &interface) {
                        return interface.vendorId == report.vendorId
                               && interface.productId == report.productId;
                    });
            });
    }
    if (runtime == m_devices.end()) {
        return;
    }

    const ProtocolProfile *profile = profileForDevice(runtime->device);
    if (profile == nullptr) {
        return;
    }
    const auto reading = BatteryDecoder::decode(report, *profile);
    if (!reading.has_value()) {
        return;
    }

    if (m_pendingBatteryDeviceId == runtime->device.id) {
        ++m_batteryRequestGeneration;
        m_batteryRequestPending = false;
        m_pendingBatteryDeviceId.clear();
    }
    if (runtime->connectionState != ConnectionState::Connected) {
        logDebug(tr("%1 answered over %2")
                     .arg(
                         deviceName(runtime->device),
                         transportName(runtime->device, report.productId)));
    }
    runtime->connectionState = ConnectionState::Connected;
    runtime->activeProductId = report.productId;
    runtime->failedProductId = 0;
    runtime->consecutiveFailures = 0;
    setBattery(runtime.value(), *reading);
    rebuildDeviceList();
    if (runtime->device.id == m_selectedDeviceId) {
        refreshConnectionUi();
    }
}

void MainWindow::setBattery(
    DeviceRuntime &runtime, const BatteryReading &reading)
{
    const std::optional<int> previousValue =
        runtime.battery.has_value()
            ? std::optional<int>(runtime.battery->percent)
            : std::nullopt;
    runtime.battery = reading;
    if (!previousValue.has_value() || *previousValue != reading.percent) {
        logDebug(tr("Battery updated: %1%").arg(reading.percent));
    }
    if (isLowBattery(reading)) {
        if (!runtime.lowBatteryNotified && m_trayIndicator != nullptr) {
            m_trayIndicator->notifyLowBattery(
                deviceName(runtime.device),
                reading.percent);
        }
        runtime.lowBatteryNotified = true;
    } else if (
        reading.charging.value_or(false)
        || reading.percent > kLowBatteryRearmPercent) {
        runtime.lowBatteryNotified = false;
    }
    if (runtime.device.id == m_selectedDeviceId) {
        refreshConnectionUi();
    }
}

void MainWindow::showDebugLogs()
{
    m_debugWindow->showTab(DebugWindow::Tab::Logs);
}

void MainWindow::showDebugTelemetry()
{
    m_debugWindow->showTab(DebugWindow::Tab::Telemetry);
}

} // namespace strikepro
