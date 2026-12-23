#pragma once

#include <QColor>
#include <QPalette>
#include <QString>

namespace strikepro {

enum class ThemePreference {
    System,
    Dark,
    Light,
};

enum class ResolvedTheme {
    Dark,
    Light,
};

struct ColorTokens {
    QColor windowBg;
    QColor railBg;
    QColor surfacePlinth;
    QColor plinthGlow;
    QColor surfaceElevated;
    QColor surfaceSelected;
    QColor surfaceHover;
    QColor divider;
    QColor borderStrong;
    QColor textPrimary;
    QColor textSecondary;
    QColor textMuted;
    QColor accent;
    QColor accentSoft;
    QColor statusOk;
    QColor statusCharging;
    QColor statusCable;
    QColor statusWarn;
    QColor statusDanger;
    QColor statusMuted;
    QColor focusRing;
    QColor trackBg;
    QColor gaugeMidColor;
    QColor beamKnobCore;
    QColor beamKnobDangerCore;
    QColor tableAltBg;
    QColor selectionBg;
    QColor selectionText;
    QColor scrollbarHandle;
    QColor tooltipBg;
    QColor tooltipBorder;
    QColor trayBodyBg;
    QColor trayTextPrimary;
    QColor trayTextDanger;
};

struct MetricsTokens {
    int minWindowWidth = 820;
    int minWindowHeight = 580;
    int defaultWindowWidth = 1080;
    int defaultWindowHeight = 680;
    int maxContentWidth = 1040;
    int railWidth = 248;
    int railMinWidth = 220;
    int outerMarginX = 32;
    int outerMarginTop = 22;
    int outerMarginBottom = 26;
    int sectionGap = 18;
    int plinthPadding = 24;
    int plinthRadius = 18;
    int cardRadius = 12;
    int controlRadius = 8;
    int chipRadius = 999;
    int focusBorderWidth = 2;
    int statusDotSize = 8;
    int gaugePreferredWidth = 560;
    int gaugePreferredHeight = 86;
    int gaugeMinWidth = 260;
    int gaugeMinHeight = 74;
    int beamHeight = 6;
    int beamKnobRadius = 6;
    int debugMinWidth = 820;
    int debugMinHeight = 520;
    int debugDefaultWidth = 1040;
    int debugDefaultHeight = 680;
    int fontBasePx = 13;
    int fontSmallPx = 11;
    int fontBodyPx = 13;
    int fontDeviceNamePx = 26;
    int fontSectionTitlePx = 18;
    int fontBatteryHeadlinePx = 16;
    int fontBatteryHeadlineCompactPx = 15;
    int fontMetricPx = 44;
    int fontScaleTickPx = 10;
    int fontEmptyTitlePx = 22;
};

[[nodiscard]] ThemePreference themePreferenceFromKey(const QString &key);
[[nodiscard]] QString themePreferenceKey(ThemePreference preference);
[[nodiscard]] ResolvedTheme
resolveTheme(ThemePreference preference, const QPalette &palette);
[[nodiscard]] const ColorTokens &colorsFor(ResolvedTheme theme);
[[nodiscard]] const MetricsTokens &metrics();
[[nodiscard]] QString
buildApplicationStyleSheet(ResolvedTheme theme, qreal textScale);

} // namespace strikepro
