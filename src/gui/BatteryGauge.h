#pragma once

#include "DesignTokens.h"

#include <QColor>
#include <QWidget>
#include <optional>

class QPropertyAnimation;

namespace strikepro {

class BatteryGauge final : public QWidget {
    Q_OBJECT
    Q_PROPERTY(qreal displayedValue READ displayedValue WRITE setDisplayedValue)

  public:
    explicit BatteryGauge(QWidget *parent = nullptr);

    void setValue(std::optional<int> value);
    void setCharging(bool charging);
    void setDeviceConnected(bool connected);
    void setTheme(ResolvedTheme theme);
    void setTextScale(qreal scale);

    [[nodiscard]] static QColor colorForValue(
        qreal value, ResolvedTheme theme = ResolvedTheme::Dark);
    [[nodiscard]] std::optional<int> value() const
    {
        return m_value;
    }
    [[nodiscard]] bool isCharging() const
    {
        return m_charging;
    }
    [[nodiscard]] QSize sizeHint() const override;
    [[nodiscard]] QSize minimumSizeHint() const override;

  protected:
    void paintEvent(QPaintEvent *event) override;

  private:
    [[nodiscard]] qreal displayedValue() const
    {
        return m_displayedValue;
    }
    void setDisplayedValue(qreal value);
    void updateAccessibleName();
    [[nodiscard]] QColor beamColor(const ColorTokens &tokens) const;

    std::optional<int> m_value;
    ResolvedTheme m_theme = ResolvedTheme::Dark;
    qreal m_textScale = 1.0;
    qreal m_displayedValue = 0.0;
    bool m_charging = false;
    bool m_deviceConnected = false;
    QPropertyAnimation *m_animation = nullptr;
};

} // namespace strikepro
