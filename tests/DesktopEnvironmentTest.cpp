#include "gui/BatteryGauge.h"
#include "gui/MainWindow.h"

#include <QAction>
#include <QApplication>
#include <QEventLoop>
#include <QGuiApplication>
#include <QKeySequence>
#include <QLabel>
#include <QListWidget>
#include <QMenu>
#include <QPalette>
#include <QPixmap>
#include <QSettings>
#include <QSystemTrayIcon>
#include <QWidget>
#include <QtTest>

#include <algorithm>

namespace {

QPixmap renderWindow(strikepro::MainWindow &window)
{
    window.show();
    QCoreApplication::processEvents(QEventLoop::AllEvents, 100);
    QTest::qWait(50);
    return window.grab();
}

QPalette lightPalette()
{
    QPalette palette;
    palette.setColor(QPalette::Window, QColor(QStringLiteral("#f3f3f3")));
    palette.setColor(QPalette::WindowText, QColor(QStringLiteral("#202020")));
    palette.setColor(QPalette::Base, QColor(QStringLiteral("#ffffff")));
    palette.setColor(
        QPalette::AlternateBase,
        QColor(QStringLiteral("#ececec")));
    palette.setColor(QPalette::Text, QColor(QStringLiteral("#202020")));
    palette.setColor(QPalette::Button, QColor(QStringLiteral("#e6e6e6")));
    palette.setColor(QPalette::ButtonText, QColor(QStringLiteral("#202020")));
    palette.setColor(QPalette::Highlight, QColor(QStringLiteral("#b62f49")));
    palette.setColor(
        QPalette::HighlightedText,
        QColor(QStringLiteral("#ffffff")));
    palette.setColor(QPalette::ToolTipBase, QColor(QStringLiteral("#ffffff")));
    palette.setColor(QPalette::ToolTipText, QColor(QStringLiteral("#202020")));
    return palette;
}

void connectReceiver(strikepro::MainWindow &window)
{
    QList<strikepro::HidInterface> interfaces;
    for (const int number : {1, 4}) {
        strikepro::HidInterface interface;
        interface.devNode =
            QStringLiteral("/dev/hidraw-receiver-test-%1").arg(number);
        interface.uniqueId = QStringLiteral("receiver-test");
        interface.sysfsPath =
            QStringLiteral("/sys/devices/receiver-test:1.%1").arg(number);
        interface.vendorId = strikepro::kMsiVendorId;
        interface.productId = strikepro::kStrikeProWirelessProductId;
        interface.interfaceNumber = number;
        interface.readable = true;
        interface.writable = true;
        interfaces.push_back(interface);
    }
    QVERIFY(QMetaObject::invokeMethod(
        &window,
        "updateInterfaces",
        Qt::DirectConnection,
        Q_ARG(QList<strikepro::HidInterface>, interfaces)));
}

// Feeds a level change the way the keyboard publishes it, on interface 4.
void sendLevel(strikepro::MainWindow &window, const int percent)
{
    strikepro::HidReport report;
    report.devNode = QStringLiteral("/dev/hidraw-receiver-test-4");
    report.interfaceNumber = 4;
    report.vendorId = strikepro::kMsiVendorId;
    report.productId = strikepro::kStrikeProWirelessProductId;
    report.data = QByteArray::fromHex("0db0010000000502");
    report.data.append(static_cast<char>(percent));
    report.data.append(static_cast<char>(0x02));
    report.data.append(QByteArray(54, '\0'));
    QVERIFY(QMetaObject::invokeMethod(
        &window,
        "recordReport",
        Qt::DirectConnection,
        Q_ARG(strikepro::HidReport, report)));
}

} // namespace

class DesktopEnvironmentTest final : public QObject {
    Q_OBJECT

  private slots:
    void rendersWithLightTheme()
    {
        const QPalette original = qApp->palette();
        qApp->setPalette(lightPalette());
        QVERIFY(qApp->palette().color(QPalette::Window).lightness() > 128);

        strikepro::MainWindow window;
        const QPixmap capture = renderWindow(window);
        QVERIFY(window.isVisible());
        QVERIFY(window.centralWidget() != nullptr);
        QVERIFY(window.centralWidget()->size().isValid());
        QVERIFY(!capture.isNull());

        qApp->setPalette(original);
    }

    void rendersAtHighDpi()
    {
        strikepro::MainWindow window;
        const QPixmap capture = renderWindow(window);

        QVERIFY(window.devicePixelRatioF() >= 1.9);
        QVERIFY(capture.devicePixelRatio() >= 1.9);
        QCOMPARE(capture.deviceIndependentSize().toSize(), window.size());
    }

    void rendersDesignVariants_data()
    {
        QTest::addColumn<QString>("design");
        QTest::addColumn<int>("maximumWidth");
        QTest::addColumn<QSize>("minimumWindowSize");
        QTest::addColumn<int>("maximumGaugeSize");
        QTest::newRow("balanced")
            << QStringLiteral("balanced") << 1280 << QSize(840, 620) << 240;
        QTest::newRow("compact")
            << QStringLiteral("compact") << 1060 << QSize(760, 540) << 210;
        QTest::newRow("showcase")
            << QStringLiteral("showcase") << 1440 << QSize(920, 680) << 280;
    }

    void rendersDesignVariants()
    {
        QFETCH(QString, design);
        QFETCH(int, maximumWidth);
        QFETCH(QSize, minimumWindowSize);
        QFETCH(int, maximumGaugeSize);

        QSettings settings;
        const QVariant previous = settings.value(QStringLiteral("ui/design"));
        settings.setValue(QStringLiteral("ui/design"), design);

        strikepro::MainWindow window;
        QCOMPARE(window.minimumSize(), minimumWindowSize);
        window.resize(window.minimumSize());
        QWidget *content =
            window.findChild<QWidget *>(QStringLiteral("content"));
        QWidget *batterySection =
            window.findChild<QWidget *>(QStringLiteral("batterySection"));
        QWidget *batteryGauge =
            window.findChild<QWidget *>(QStringLiteral("batteryGauge"));
        QMenu *designMenu =
            window.findChild<QMenu *>(QStringLiteral("designMenu"));
        QVERIFY(content != nullptr);
        QVERIFY(batterySection != nullptr);
        QVERIFY(batteryGauge != nullptr);
        QVERIFY(designMenu != nullptr);
        batterySection->show();
        batteryGauge->show();
        const QPixmap capture = renderWindow(window);
        QVERIFY(!designMenu->menuAction()->isVisible());
        QCOMPARE(content->maximumWidth(), maximumWidth);
        QVERIFY(batterySection->rect().contains(batteryGauge->geometry()));
        QVERIFY(batteryGauge->width() <= maximumGaugeSize);
        QVERIFY(batteryGauge->height() <= maximumGaugeSize);
        QVERIFY(std::min(batteryGauge->width(), batteryGauge->height()) >= 120);
        QVERIFY(!capture.isNull());

        if (previous.isValid()) {
            settings.setValue(QStringLiteral("ui/design"), previous);
        } else {
            settings.remove(QStringLiteral("ui/design"));
        }
    }

    void showsChargingWithoutPercentageOverDirectUsb()
    {
        strikepro::MainWindow window;
        const QList<strikepro::HidInterface> interfaces{
            strikepro::HidInterface{
                .devNode = QStringLiteral("/dev/hidraw-direct-usb-test"),
                .sysfsPath = QStringLiteral("/sys/devices/direct-usb-test"),
                .name = QStringLiteral("MSI Strike Pro"),
                .uniqueId = QStringLiteral("direct-usb-test"),
                .vendorId = strikepro::kMsiVendorId,
                .productId = strikepro::kStrikeProWiredProductId,
                .interfaceNumber = 1,
                .readable = true,
                .writable = true,
                .reportDescriptor = QByteArray(),
            },
            strikepro::HidInterface{
                .devNode = QStringLiteral("/dev/hidraw-receiver-test"),
                .sysfsPath = QStringLiteral("/sys/devices/receiver-test"),
                .name = QStringLiteral("MSI Strike Pro receiver"),
                .uniqueId = QStringLiteral("receiver-test"),
                .vendorId = strikepro::kMsiVendorId,
                .productId = strikepro::kStrikeProWirelessProductId,
                .interfaceNumber = 1,
                .readable = true,
                .writable = true,
                .reportDescriptor = QByteArray(),
            },
        };

        QVERIFY(QMetaObject::invokeMethod(
            &window,
            "updateInterfaces",
            Qt::DirectConnection,
            Q_ARG(QList<strikepro::HidInterface>, interfaces)));

        QWidget *batterySection =
            window.findChild<QWidget *>(QStringLiteral("batterySection"));
        QLabel *batteryHeadline =
            window.findChild<QLabel *>(QStringLiteral("batteryHeadline"));
        QLabel *batteryState =
            window.findChild<QLabel *>(QStringLiteral("batteryState"));
        QVERIFY(batterySection != nullptr);
        QVERIFY(batteryHeadline != nullptr);
        QVERIFY(batteryState != nullptr);
        if (batterySection == nullptr || batteryHeadline == nullptr
            || batteryState == nullptr) {
            return;
        }
        QVERIFY(!batterySection->isHidden());
        QCOMPARE(
            batteryHeadline->text(),
            QStringLiteral("Battery unavailable over USB"));
        QCOMPARE(
            batteryState->text(),
            QStringLiteral("Connected by cable."));
        QCOMPARE(batteryHeadline->property("compactHeadline").toBool(), true);
        auto *batteryGauge = window.findChild<strikepro::BatteryGauge *>(
            QStringLiteral("batteryGauge"));
        QVERIFY(batteryGauge != nullptr);
        QVERIFY(batteryGauge->isCharging());
        QSystemTrayIcon *trayIcon = window.findChild<QSystemTrayIcon *>();
        QVERIFY(trayIcon != nullptr);
        QCOMPARE(
            trayIcon->toolTip(),
            QStringLiteral("MSI Strike Pro\nConnected by cable"));
    }

    void showsUnsolicitedLowBattery()
    {
        strikepro::MainWindow window;
        connectReceiver(window);
        sendLevel(window, 62);
        QLabel *headline =
            window.findChild<QLabel *>(QStringLiteral("batteryHeadline"));
        auto *gauge = window.findChild<strikepro::BatteryGauge *>(
            QStringLiteral("batteryGauge"));
        QVERIFY(headline != nullptr);
        QVERIFY(gauge != nullptr);
        QCOMPARE(gauge->value(), std::optional<int>(62));
        QCOMPARE(headline->text(), QStringLiteral("On battery"));

        sendLevel(window, 12);
        QCOMPARE(gauge->value(), std::optional<int>(12));
        QCOMPARE(headline->text(), QStringLiteral("Low battery"));
        QCOMPARE(
            gauge->accessibleName(),
            QStringLiteral("Battery level: 12%"));
    }

    void showsKeyboardFocus()
    {
        strikepro::MainWindow window;
        connectReceiver(window);
        window.show();
        QApplication::setActiveWindow(&window);
        auto *list =
            window.findChild<QListWidget *>(QStringLiteral("deviceList"));
        QVERIFY(list != nullptr);
        window.setFocus();
        QTRY_VERIFY(!list->hasFocus());
        const QImage unfocused = list->grab().toImage();
        list->setFocus();
        QTRY_VERIFY(list->hasFocus());
        QVERIFY(list->grab().toImage() != unfocused);
    }

    void followsDesktopFontSize()
    {
        const QFont original = QApplication::font();
        strikepro::MainWindow window;
        connectReceiver(window);
        sendLevel(window, 62);
        QLabel *headline =
            window.findChild<QLabel *>(QStringLiteral("batteryHeadline"));
        QVERIFY(headline != nullptr);
        window.show();
        headline->ensurePolished();
        const int before = headline->fontMetrics().height();

        QFont larger = original;
        larger.setPixelSize(20);
        QApplication::setFont(larger);
        QTRY_VERIFY(headline->fontMetrics().height() > before);
        QApplication::setFont(original);
    }

    void persistsTrayPreference()
    {
        QSettings settings;
        const QVariant previous =
            settings.value(QStringLiteral("ui/keepInTray"));
        settings.setValue(QStringLiteral("ui/keepInTray"), false);

        {
            strikepro::MainWindow window;
            QAction *closeToTray =
                window.findChild<QAction *>(QStringLiteral("keepInTrayAction"));
            QSystemTrayIcon *trayIcon = window.findChild<QSystemTrayIcon *>();
            QAction *mainQuitAction =
                window.findChild<QAction *>(QStringLiteral("mainQuitAction"));
            QAction *trayQuitAction =
                window.findChild<QAction *>(QStringLiteral("trayQuitAction"));
            QVERIFY(closeToTray != nullptr);
            QVERIFY(trayIcon != nullptr);
            QVERIFY(mainQuitAction != nullptr);
            QVERIFY(trayQuitAction != nullptr);
            QVERIFY(mainQuitAction != trayQuitAction);
            QCOMPARE(closeToTray->text(), QStringLiteral("Close to Tray"));
            QCOMPARE(mainQuitAction->text(), QStringLiteral("Quit"));
            QCOMPARE(trayQuitAction->text(), QStringLiteral("Quit"));
            QCOMPARE(
                mainQuitAction->shortcut(),
                QKeySequence(QKeySequence::Quit));
            QCOMPARE(mainQuitAction->menuRole(), QAction::QuitRole);
            QVERIFY(!closeToTray->isChecked());
            QVERIFY(QApplication::quitOnLastWindowClosed());

            closeToTray->setChecked(true);
            QCOMPARE(
                settings.value(QStringLiteral("ui/keepInTray")).toBool(),
                true);
            QVERIFY(!QApplication::quitOnLastWindowClosed());
            QVERIFY(trayIcon->isVisible());

            if (QSystemTrayIcon::isSystemTrayAvailable()) {
                window.show();
                QTRY_VERIFY(window.isVisible());
                QVERIFY(!window.close());
                QCoreApplication::processEvents(QEventLoop::AllEvents, 100);
                QVERIFY(!window.isVisible());
                QVERIFY(trayIcon->isVisible());
                QCOMPARE(trayQuitAction->text(), QStringLiteral("Quit"));
            }

            closeToTray->setChecked(false);
            QVERIFY(QApplication::quitOnLastWindowClosed());
            QVERIFY(!trayIcon->isVisible());
        }

        if (previous.isValid()) {
            settings.setValue(QStringLiteral("ui/keepInTray"), previous);
        } else {
            settings.remove(QStringLiteral("ui/keepInTray"));
        }
        QApplication::setQuitOnLastWindowClosed(true);
    }

    void rendersOnWayland()
    {
        QCOMPARE(QGuiApplication::platformName(), QStringLiteral("wayland"));

        strikepro::MainWindow window;
        const QPixmap capture = renderWindow(window);
        QVERIFY(window.isVisible());
        QVERIFY(!capture.isNull());
    }
};

QTEST_MAIN(DesktopEnvironmentTest)

#include "DesktopEnvironmentTest.moc"
