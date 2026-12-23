#include "device/BatteryPollPolicy.h"
#include "device/BatteryQueryGuard.h"
#include "device/HidDeviceScanner.h"

#include <QDir>
#include <QFile>
#include <QTemporaryDir>
#include <QtTest>

#include <chrono>
#include <fcntl.h>
#include <sys/stat.h>
#include <sys/sysmacros.h>
#include <unistd.h>

using strikepro::BatteryQueryBlockReason;
using strikepro::BatteryQueryGuard;
using strikepro::HidDeviceScanner;
using namespace std::chrono_literals;

namespace {

bool writeAttribute(const QString &path, const QByteArray &value)
{
    QFile file(path);
    return file.open(QIODevice::WriteOnly | QIODevice::Truncate)
           && file.write(value) == value.size();
}

} // namespace

class BatteryQueryGuardTest final : public QObject {
    Q_OBJECT

  private slots:
    void waitsForStableTopology()
    {
        const BatteryQueryGuard::TimePoint start{};
        BatteryQueryGuard guard(1s, start);

        QVERIFY(
            guard.blockReason(
                strikepro::kStrikeProDeviceDefinition,
                strikepro::kStrikeProWirelessProductId,
                false,
                start + 999ms)
            == BatteryQueryBlockReason::TopologySettling);
        QVERIFY(
            guard.blockReason(
                strikepro::kStrikeProDeviceDefinition,
                strikepro::kStrikeProWirelessProductId,
                false,
                start + 1s)
            == BatteryQueryBlockReason::None);

        guard.observeTopologyEvent(start + 2s);
        QVERIFY(
            guard.blockReason(
                strikepro::kStrikeProDeviceDefinition,
                strikepro::kStrikeProWirelessProductId,
                false,
                start + 2500ms)
            == BatteryQueryBlockReason::TopologySettling);
        QVERIFY(
            guard.blockReason(
                strikepro::kStrikeProDeviceDefinition,
                strikepro::kStrikeProWirelessProductId,
                false,
                start + 3s)
            == BatteryQueryBlockReason::None);
    }

    void reportsRemainingSettleTime()
    {
        const BatteryQueryGuard::TimePoint start{};
        BatteryQueryGuard guard(1s, start);

        QVERIFY(guard.remainingSettleTime(start) == 1000ms);
        QVERIFY(guard.remainingSettleTime(start + 400ms) == 600ms);
        QVERIFY(guard.remainingSettleTime(start + 5s) == 0ms);

        guard.observeTopologyEvent(start + 5s);
        QVERIFY(guard.remainingSettleTime(start + 5s) == 1000ms);
    }

    void limitsQueryRate()
    {
        const BatteryQueryGuard::TimePoint start{};
        BatteryQueryGuard guard(1s, start);
        const auto reasonAt = [&guard](const BatteryQueryGuard::TimePoint now) {
            return guard.blockReason(
                strikepro::kStrikeProDeviceDefinition,
                strikepro::kStrikeProWirelessProductId,
                false,
                now);
        };

        guard.observeQuery(start + 2s);
        QVERIFY(
            reasonAt(start + 2999ms) == BatteryQueryBlockReason::RateLimited);
        QVERIFY(reasonAt(start + 3s) == BatteryQueryBlockReason::None);
    }

    void slowsPollingDown()
    {
        QVERIFY(strikepro::batteryPollInterval(true, 0) == 60s);
        QVERIFY(strikepro::batteryPollInterval(false, 0) == 2s);
        QVERIFY(strikepro::batteryPollInterval(false, 2) == 2s);
        QVERIFY(strikepro::batteryPollInterval(false, 3) == 10s);
    }

    void rejectsReusedDeviceNode()
    {
        // /dev/null stands in for a hidraw node: only its device number and
        // the matching sysfs link matter here.
        const int fd = ::open("/dev/null", O_RDONLY | O_CLOEXEC);
        QVERIFY(fd >= 0);
        struct stat status{};
        QCOMPARE(::fstat(fd, &status), 0);

        QTemporaryDir sysfs;
        QVERIFY(sysfs.isValid());
        const QDir root(QFileInfo(sysfs.path()).canonicalFilePath());
        const QString number = QStringLiteral("char/%1:%2")
                                   .arg(major(status.st_rdev))
                                   .arg(minor(status.st_rdev));
        QVERIFY(root.mkpath(number));
        QVERIFY(root.mkpath(QStringLiteral("keyboard")));
        QVERIFY(root.mkpath(QStringLiteral("other")));
        QVERIFY(QFile::link(
            root.filePath(QStringLiteral("keyboard")),
            root.filePath(number + QStringLiteral("/device"))));

        strikepro::HidInterface expected;
        const QString charDevices = root.filePath(QStringLiteral("char"));
        expected.sysfsPath = root.filePath(QStringLiteral("keyboard"));
        QVERIFY(HidDeviceScanner::openNodeMatches(fd, expected, charDevices));
        expected.sysfsPath = root.filePath(QStringLiteral("other"));
        QVERIFY(!HidDeviceScanner::openNodeMatches(fd, expected, charDevices));
        expected.sysfsPath.clear();
        QVERIFY(!HidDeviceScanner::openNodeMatches(fd, expected, charDevices));
        ::close(fd);
    }

    void blocksDongleWhileWiredUsbMayBePresent()
    {
        const BatteryQueryGuard::TimePoint start{};
        const BatteryQueryGuard guard(1s, start);

        QVERIFY(
            guard.blockReason(
                strikepro::kStrikeProDeviceDefinition,
                strikepro::kStrikeProWirelessProductId,
                true,
                start + 2s)
            == BatteryQueryBlockReason::WiredUsbMayBePresent);
    }

    void preservesPerTransportWritePolicy()
    {
        const BatteryQueryGuard::TimePoint start{};
        const BatteryQueryGuard guard(1s, start);

        QVERIFY(
            guard.blockReason(
                strikepro::kStrikeProDeviceDefinition,
                strikepro::kStrikeProWiredProductId,
                false,
                start + 2s)
            == BatteryQueryBlockReason::TransportDisabled);
    }

    void detectsWiredUsbBeforeHidrawExists()
    {
        QTemporaryDir usbDevices;
        QVERIFY(usbDevices.isValid());
        QDir root(usbDevices.path());
        QVERIFY(root.mkpath(QStringLiteral("1-2")));
        QVERIFY(writeAttribute(
            root.filePath(QStringLiteral("1-2/idVendor")),
            QByteArray("0db0\n")));
        QVERIFY(writeAttribute(
            root.filePath(QStringLiteral("1-2/idProduct")),
            QByteArray("b231\n")));

        QVERIFY(HidDeviceScanner::usbDeviceMayBePresent(
            strikepro::kStrikeProDeviceDefinition.vendorId,
            strikepro::kStrikeProWiredProductId,
            usbDevices.path()));
    }

    void ignoresOtherUsbProducts()
    {
        QTemporaryDir usbDevices;
        QVERIFY(usbDevices.isValid());
        QDir root(usbDevices.path());
        QVERIFY(root.mkpath(QStringLiteral("1-2")));
        QVERIFY(writeAttribute(
            root.filePath(QStringLiteral("1-2/idVendor")),
            QByteArray("0db0\n")));
        QVERIFY(writeAttribute(
            root.filePath(QStringLiteral("1-2/idProduct")),
            QByteArray("1620\n")));

        QVERIFY(!HidDeviceScanner::usbDeviceMayBePresent(
            strikepro::kStrikeProDeviceDefinition.vendorId,
            strikepro::kStrikeProWiredProductId,
            usbDevices.path()));
    }

    void failsClosedWhenUsbTopologyIsUnavailable()
    {
        QTemporaryDir usbDevices;
        QVERIFY(usbDevices.isValid());

        QVERIFY(HidDeviceScanner::usbDeviceMayBePresent(
            strikepro::kStrikeProDeviceDefinition.vendorId,
            strikepro::kStrikeProWiredProductId,
            usbDevices.filePath(QStringLiteral("missing"))));
    }
};

QTEST_GUILESS_MAIN(BatteryQueryGuardTest)

#include "BatteryQueryGuardTest.moc"
