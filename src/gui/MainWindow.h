#pragma once

#include "DesignTokens.h"
#include "device/BatteryProtocol.h"
#include "device/DeviceCatalog.h"
#include "device/HidMonitor.h"

#include <QHash>
#include <QMainWindow>
#include <QStringList>
#include <QTimer>
#include <optional>

class QAction;
class QActionGroup;
class QCloseEvent;
class QEvent;
class QFrame;
class QLabel;
class QListWidget;
class QListWidgetItem;
class QMenu;
class QStyledItemDelegate;
class QVBoxLayout;
class QWidget;

namespace strikepro {

class BatteryGauge;
class DebugWindow;
class DevicePlinth;
class LanguageManager;
class TrayIndicator;

class MainWindow final : public QMainWindow {
    Q_OBJECT

  public:
    explicit MainWindow(
        LanguageManager *languageManager = nullptr, QWidget *parent = nullptr);

  protected:
    bool event(QEvent *event) override;
    void changeEvent(QEvent *event) override;
    void closeEvent(QCloseEvent *event) override;

  private slots:
    void updateInterfaces(const QList<strikepro::HidInterface> &interfaces);
    void handleDeviceEvent();
    void recordReport(const strikepro::HidReport &report);
    void reloadProtocolProfile();
    void requestBattery();
    void selectDevice(QListWidgetItem *current, QListWidgetItem *previous);
    void selectDeviceFromTray(const QString &deviceId);
    void showDeviceArtwork(QListWidgetItem *item);
    void showDebugLogs();
    void showDebugTelemetry();

  private:
    enum class ConnectionState {
        Absent,
        Probing,
        Connected,
        AccessDenied,
        Unresponsive,
    };

    struct DeviceRuntime {
        SupportedDevice device;
        ConnectionState connectionState = ConnectionState::Probing;
        quint16 activeProductId = 0;
        quint16 failedProductId = 0;
        int consecutiveFailures = 0;
        bool lowBatteryNotified = false;
        std::optional<BatteryReading> battery;
    };

    void buildUi();
    void retranslateUi();
    void rebuildDeviceList();
    void refreshConnectionUi();
    void refreshTrayIndicator();
    void clearBattery(DeviceRuntime &runtime);
    void
    handleBatteryQueryFailure(DeviceRuntime &runtime, quint16 failedProductId);
    void setConnectionState(DeviceRuntime &runtime, ConnectionState state);
    void setBattery(DeviceRuntime &runtime, const BatteryReading &reading);
    void setStatus(const QString &tone, const QString &text);
    void logDebug(const QString &message);
    void activateDevice(const QString &deviceId);
    void setKeepInTray(bool enabled, bool persist);
    void setThemePreference(ThemePreference preference, bool persist);
    void applyThemeAndScale();
    void updateBatteryPollInterval();
    [[nodiscard]] bool
    isBatteryUnavailableOverUsb(const DeviceRuntime &runtime) const;
    [[nodiscard]] bool isReceiverSilent(const DeviceRuntime &runtime) const;
    [[nodiscard]] QString receiverName() const;
    [[nodiscard]] QString profilePath() const;
    [[nodiscard]] const ProtocolProfile *
    profileForDevice(const SupportedDevice &device) const;
    [[nodiscard]] QString deviceName(const SupportedDevice &device) const;
    [[nodiscard]] QString transportName(const SupportedDevice &device) const;
    [[nodiscard]] QString
    transportName(const SupportedDevice &device, quint16 productId) const;
    [[nodiscard]] QString transportName(quint16 productId) const;
    [[nodiscard]] QString deviceListStatus(const DeviceRuntime &runtime) const;
    [[nodiscard]] DeviceRuntime *selectedDevice();
    [[nodiscard]] const DeviceRuntime *selectedDevice() const;

    LanguageManager *m_languageManager = nullptr;
    HidMonitor *m_monitor = nullptr;
    DebugWindow *m_debugWindow = nullptr;
    TrayIndicator *m_trayIndicator = nullptr;
    QHash<QString, ProtocolProfile> m_profiles;
    QHash<QString, DeviceRuntime> m_devices;
    QStringList m_deviceOrder;
    QString m_selectedDeviceId;
    QString m_pendingBatteryDeviceId;
    QTimer m_batteryPollTimer;
    quint64 m_batteryRequestGeneration = 0;
    bool m_batteryRequestPending = false;
    bool m_keepInTray = false;
    ThemePreference m_themePreference = ThemePreference::System;
    ResolvedTheme m_resolvedTheme = ResolvedTheme::Dark;
    qreal m_textScale = 1.0;

    QMenu *m_settingsMenu = nullptr;
    QMenu *m_languageMenu = nullptr;
    QMenu *m_themeMenu = nullptr;
    QMenu *m_debugMenu = nullptr;
    QActionGroup *m_languageActions = nullptr;
    QActionGroup *m_themeActions = nullptr;
    QAction *m_englishAction = nullptr;
    QAction *m_russianAction = nullptr;
    QAction *m_systemThemeAction = nullptr;
    QAction *m_darkThemeAction = nullptr;
    QAction *m_lightThemeAction = nullptr;
    QAction *m_keepInTrayAction = nullptr;
    QAction *m_quitAction = nullptr;
    QAction *m_logsAction = nullptr;
    QAction *m_telemetryAction = nullptr;

    QFrame *m_deviceRail = nullptr;
    QLabel *m_deviceListCaption = nullptr;
    QListWidget *m_deviceList = nullptr;
    QStyledItemDelegate *m_deviceListDelegate = nullptr;

    QWidget *m_content = nullptr;
    QVBoxLayout *m_contentLayout = nullptr;
    QWidget *m_emptyState = nullptr;
    DevicePlinth *m_emptyPlinth = nullptr;
    QLabel *m_emptyTitle = nullptr;
    QLabel *m_emptyDevices = nullptr;

    QWidget *m_deviceView = nullptr;
    QLabel *m_deviceLabel = nullptr;
    QFrame *m_statusBadge = nullptr;
    QLabel *m_deviceDot = nullptr;
    QLabel *m_deviceStatus = nullptr;
    DevicePlinth *m_devicePlinth = nullptr;

    QWidget *m_batterySection = nullptr;
    BatteryGauge *m_batteryGauge = nullptr;
    QLabel *m_batteryValue = nullptr;
    QLabel *m_batteryState = nullptr;
};

} // namespace strikepro
