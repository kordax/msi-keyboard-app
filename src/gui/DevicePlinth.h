#pragma once

#include "DesignTokens.h"

#include <QColor>
#include <QPixmap>
#include <QSize>
#include <QString>
#include <QWidget>

namespace strikepro {

class DevicePlinth final : public QWidget {
    Q_OBJECT

  public:
    explicit DevicePlinth(QWidget *parent = nullptr);

    void setTheme(ResolvedTheme theme);
    void setArtwork(const QPixmap &pixmap);
    void setDeviceName(const QString &name);
    void setDimmed(bool dimmed);
    void setFrameless(bool frameless);
    void setGlow(const QColor &color, bool enabled);

    [[nodiscard]] QSize sizeHint() const override;
    [[nodiscard]] QSize minimumSizeHint() const override;

  protected:
    void paintEvent(QPaintEvent *event) override;

  private:
    void invalidateCache();

    ResolvedTheme m_theme = ResolvedTheme::Dark;
    qint64 m_sourceCacheKey = 0;
    QPixmap m_sourcePixmap;
    QPixmap m_scaledCache;
    QSize m_cachedPixelSize;
    QString m_deviceName;
    QColor m_glowColor;
    bool m_glowEnabled = false;
    bool m_dimmed = false;
    bool m_frameless = false;
};

} // namespace strikepro
