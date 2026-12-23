#pragma once

#include "HidTypes.h"

#include <QList>
#include <QString>

namespace strikepro {

class HidDeviceScanner {
  public:
    [[nodiscard]] static QList<HidInterface> scan();
    [[nodiscard]] static bool
    usbDeviceMayBePresent(quint16 vendorId, quint16 productId);
    [[nodiscard]] static bool usbDeviceMayBePresent(
        quint16 vendorId, quint16 productId, const QString &usbDevicesPath);
    // hidraw numbers are reused after a reconnect. Confirms that an open
    // descriptor still belongs to the HID device found by scan().
    [[nodiscard]] static bool openNodeMatches(
        int fd,
        const HidInterface &expected,
        const QString &charDevicesPath = QStringLiteral("/sys/dev/char"));
};

} // namespace strikepro
