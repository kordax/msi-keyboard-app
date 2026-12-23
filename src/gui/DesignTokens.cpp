#include "DesignTokens.h"

#include <QFontDatabase>

#include <algorithm>

namespace strikepro {
namespace {

int scaledPx(const int basePx, const qreal textScale)
{
    return std::max(8, qRound(basePx * std::clamp(textScale, 1.0, 2.0)));
}

QString hex(const QColor &color)
{
    return color.name(QColor::HexRgb);
}

QString escapedFontFamily(const QString &family)
{
    QString escaped = family;
    escaped.replace(QLatin1Char('\\'), QStringLiteral("\\\\"));
    escaped.replace(QLatin1Char('"'), QStringLiteral("\\\""));
    return escaped;
}

const ColorTokens kDarkTokens{
    .windowBg = QColor(QStringLiteral("#09090b")),
    .railBg = QColor(QStringLiteral("#0f0f12")),
    .surfacePlinth = QColor(QStringLiteral("#121216")),
    .plinthGlow = QColor(240, 198, 107, 26),
    .surfaceElevated = QColor(QStringLiteral("#1a1a20")),
    .surfaceSelected = QColor(QStringLiteral("#232227")),
    .surfaceHover = QColor(QStringLiteral("#1e1e24")),
    .divider = QColor(QStringLiteral("#23232a")),
    .borderStrong = QColor(QStringLiteral("#353540")),
    .textPrimary = QColor(QStringLiteral("#f5f2eb")),
    .textSecondary = QColor(QStringLiteral("#b5b0a6")),
    .textMuted = QColor(QStringLiteral("#8f8a81")),
    .accent = QColor(QStringLiteral("#f0c66b")),
    .accentSoft = QColor(QStringLiteral("#b89242")),
    .statusOk = QColor(QStringLiteral("#5cd996")),
    .statusCharging = QColor(QStringLiteral("#6cc4ff")),
    .statusCable = QColor(QStringLiteral("#f5cc60")),
    .statusWarn = QColor(QStringLiteral("#f09448")),
    .statusDanger = QColor(QStringLiteral("#ff7e75")),
    .statusMuted = QColor(QStringLiteral("#8f8a81")),
    .focusRing = QColor(QStringLiteral("#7cc7ff")),
    .trackBg = QColor(QStringLiteral("#22222a")),
    .gaugeMidColor = QColor(QStringLiteral("#f2ce5c")),
    .beamKnobCore = QColor(QStringLiteral("#fff6dc")),
    .beamKnobDangerCore = QColor(QStringLiteral("#ffd7d4")),
    .tableAltBg = QColor(QStringLiteral("#16161b")),
    .selectionBg = QColor(QStringLiteral("#2e271a")),
    .selectionText = QColor(QStringLiteral("#faf6ee")),
    .scrollbarHandle = QColor(QStringLiteral("#383842")),
    .tooltipBg = QColor(QStringLiteral("#18181e")),
    .tooltipBorder = QColor(QStringLiteral("#34343f")),
    .trayBodyBg = QColor(QStringLiteral("#0e0f12")),
    .trayTextPrimary = QColor(QStringLiteral("#ffffff")),
    .trayTextDanger = QColor(QStringLiteral("#ff9a94")),
};

const ColorTokens kLightTokens{
    .windowBg = QColor(QStringLiteral("#faf8f2")),
    .railBg = QColor(QStringLiteral("#f2eee4")),
    .surfacePlinth = QColor(QStringLiteral("#efebe0")),
    .plinthGlow = QColor(122, 83, 24, 14),
    .surfaceElevated = QColor(QStringLiteral("#ffffff")),
    .surfaceSelected = QColor(QStringLiteral("#e5decd")),
    .surfaceHover = QColor(QStringLiteral("#ebe5d7")),
    .divider = QColor(QStringLiteral("#dcd5c5")),
    .borderStrong = QColor(QStringLiteral("#c5bca8")),
    .textPrimary = QColor(QStringLiteral("#1e1d1a")),
    .textSecondary = QColor(QStringLiteral("#4c483f")),
    .textMuted = QColor(QStringLiteral("#615c51")),
    .accent = QColor(QStringLiteral("#7a5318")),
    .accentSoft = QColor(QStringLiteral("#b5893d")),
    .statusOk = QColor(QStringLiteral("#1b6e44")),
    .statusCharging = QColor(QStringLiteral("#1a5a9e")),
    .statusCable = QColor(QStringLiteral("#855810")),
    .statusWarn = QColor(QStringLiteral("#a8500b")),
    .statusDanger = QColor(QStringLiteral("#b82e28")),
    .statusMuted = QColor(QStringLiteral("#615c51")),
    .focusRing = QColor(QStringLiteral("#1a64b8")),
    .trackBg = QColor(QStringLiteral("#dcd5c4")),
    .gaugeMidColor = QColor(QStringLiteral("#8c5a08")),
    .beamKnobCore = QColor(QStringLiteral("#7a5318")),
    .beamKnobDangerCore = QColor(QStringLiteral("#b82e28")),
    .tableAltBg = QColor(QStringLiteral("#f5f1e7")),
    .selectionBg = QColor(QStringLiteral("#e6dbc3")),
    .selectionText = QColor(QStringLiteral("#1e1d1a")),
    .scrollbarHandle = QColor(QStringLiteral("#c0b8a6")),
    .tooltipBg = QColor(QStringLiteral("#ffffff")),
    .tooltipBorder = QColor(QStringLiteral("#cfc7b5")),
    .trayBodyBg = QColor(QStringLiteral("#0e0f12")),
    .trayTextPrimary = QColor(QStringLiteral("#ffffff")),
    .trayTextDanger = QColor(QStringLiteral("#ff9a94")),
};

const MetricsTokens kMetrics{};

} // namespace

ThemePreference themePreferenceFromKey(const QString &key)
{
    if (key == QStringLiteral("dark")) {
        return ThemePreference::Dark;
    }
    if (key == QStringLiteral("light")) {
        return ThemePreference::Light;
    }
    return ThemePreference::System;
}

QString themePreferenceKey(const ThemePreference preference)
{
    switch (preference) {
    case ThemePreference::System:
        return QStringLiteral("system");
    case ThemePreference::Dark:
        return QStringLiteral("dark");
    case ThemePreference::Light:
        return QStringLiteral("light");
    }
    return QStringLiteral("system");
}

ResolvedTheme
resolveTheme(const ThemePreference preference, const QPalette &palette)
{
    if (preference == ThemePreference::Dark) {
        return ResolvedTheme::Dark;
    }
    if (preference == ThemePreference::Light) {
        return ResolvedTheme::Light;
    }
    return palette.color(QPalette::Window).lightness() >= 128
               ? ResolvedTheme::Light
               : ResolvedTheme::Dark;
}

const ColorTokens &colorsFor(const ResolvedTheme theme)
{
    return theme == ResolvedTheme::Light ? kLightTokens : kDarkTokens;
}

const MetricsTokens &metrics()
{
    return kMetrics;
}

QString
buildApplicationStyleSheet(const ResolvedTheme theme, const qreal textScale)
{
    const ColorTokens &c = colorsFor(theme);
    const MetricsTokens &m = metrics();

    const int basePx = scaledPx(m.fontBasePx, textScale);
    const int smallPx = scaledPx(m.fontSmallPx, textScale);
    const int monoPx = scaledPx(m.fontBasePx - 1, textScale);
    const int devicePx = scaledPx(m.fontDeviceNamePx, textScale);
    const int sectionPx = scaledPx(m.fontSectionTitlePx, textScale);
    const int headlinePx = scaledPx(m.fontBatteryHeadlinePx, textScale);
    const int headlineCompactPx =
        scaledPx(m.fontBatteryHeadlineCompactPx, textScale);
    const int emptyTitlePx = scaledPx(m.fontEmptyTitlePx, textScale);
    const QString fixedFontFamily = escapedFontFamily(
        QFontDatabase::systemFont(QFontDatabase::FixedFont).family());

    QString qss = QStringLiteral(R"(
        QMainWindow, QDialog#debugWindow {
            background: @windowBg;
        }
        QWidget {
            color: @textPrimary;
            font-family: "Inter", "Noto Sans", sans-serif;
            font-size: @basePxpx;
        }
        QWidget#surface {
            background: @windowBg;
        }
        QWidget#content {
            background: transparent;
        }
        QMenuBar {
            background: @railBg;
            color: @textSecondary;
            border-bottom: 1px solid @divider;
            padding: 3px 10px;
        }
        QMenuBar::item {
            background: transparent;
            padding: 6px 11px;
            border-radius: 6px;
        }
        QMenuBar::item:selected {
            background: @surfaceHover;
            color: @textPrimary;
        }
        QMenu {
            background: @surfaceElevated;
            color: @textPrimary;
            border: 1px solid @borderStrong;
            border-radius: 8px;
            padding: 5px;
        }
        QMenu::item {
            padding: 7px 26px 7px 26px;
            border-radius: 5px;
        }
        QMenu::item:selected {
            background: @surfaceSelected;
            color: @textPrimary;
        }
        QMenu::item:disabled {
            color: @textMuted;
            background: transparent;
        }
        QMenu::indicator {
            width: 10px;
            height: 10px;
            margin-left: 8px;
            border: 1px solid @borderStrong;
            border-radius: 3px;
            background: transparent;
        }
        QMenu::indicator:exclusive {
            border-radius: 5px;
        }
        QMenu::indicator:checked {
            background: @accent;
            border-color: @accent;
        }
        QMenu::separator {
            height: 1px;
            background: @divider;
            margin: 5px 8px;
        }
        QFrame#deviceRail {
            background: @railBg;
            border: none;
            border-right: 1px solid @divider;
        }
        QListWidget#deviceList {
            background: transparent;
            border: none;
            outline: none;
            color: @textSecondary;
        }
        QListWidget#deviceList:focus {
            outline: none;
        }
        QLabel#deviceName {
            color: @textPrimary;
            font-size: @devicePxpx;
            font-weight: 600;
        }
        QLabel#emptyTitle {
            color: @textPrimary;
            font-size: @emptyTitlePxpx;
            font-weight: 600;
        }
        QLabel#emptyDevices {
            color: @textSecondary;
            padding: 4px 16px;
        }
        QLabel[role="muted"] {
            color: @textSecondary;
        }
        QLabel[role="railTitle"] {
            color: @textMuted;
            font-size: @smallPxpx;
            font-weight: 600;
            padding: 0 4px;
        }
        QFrame#statusBadge {
            background: @surfacePlinth;
            border: 1px solid @divider;
            border-radius: 14px;
        }
        QLabel[role="statusDot"] {
            border-radius: 4px;
            background: @statusMuted;
        }
        QLabel[role="statusDot"][tone="off"] {
            background: @statusMuted;
        }
        QLabel[role="statusDot"][tone="ok"] {
            background: @statusOk;
        }
        QLabel[role="statusDot"][tone="charging"] {
            background: @statusCharging;
        }
        QLabel[role="statusDot"][tone="warn"] {
            background: @statusWarn;
        }
        QLabel[role="statusDot"][tone="problem"] {
            background: @statusDanger;
        }
        QLabel[role="statusDetail"] {
            color: @textSecondary;
            font-weight: 500;
        }
        QLabel[role="statusDetail"][tone="ok"] {
            color: @statusOk;
        }
        QLabel[role="statusDetail"][tone="charging"] {
            color: @statusCharging;
        }
        QLabel[role="statusDetail"][tone="warn"] {
            color: @statusWarn;
        }
        QLabel[role="statusDetail"][tone="problem"] {
            color: @statusDanger;
        }
        QWidget#batterySection {
            background: transparent;
            border-top: 1px solid @divider;
        }
        QLabel#batteryHeadline {
            color: @textPrimary;
            font-size: @headlinePxpx;
            font-weight: 600;
        }
        QLabel#batteryHeadline[compactHeadline="true"] {
            font-size: @headlineCompactPxpx;
        }
        QLabel#batteryHeadline[tone="ok"] {
            color: @accent;
        }
        QLabel#batteryHeadline[tone="full"] {
            color: @statusOk;
        }
        QLabel#batteryHeadline[tone="charging"] {
            color: @statusCharging;
        }
        QLabel#batteryHeadline[tone="warn"] {
            color: @statusWarn;
        }
        QLabel#batteryHeadline[tone="problem"] {
            color: @statusDanger;
        }
        QLabel#batteryState {
            color: @textSecondary;
        }
        QLabel#sectionTitle {
            color: @textPrimary;
            font-size: @sectionPxpx;
            font-weight: 600;
        }
        QLabel[role="counter"] {
            background: @surfaceElevated;
            color: @textSecondary;
            border: 1px solid @divider;
            border-radius: 10px;
            padding: 4px 10px;
            font-size: @smallPxpx;
            font-weight: 600;
        }
        QPushButton {
            min-height: 20px;
            padding: 7px 14px;
            border: 1px solid @borderStrong;
            border-radius: @controlRadiuspx;
            font-weight: 600;
            background: @surfaceElevated;
            color: @textPrimary;
        }
        QPushButton:hover {
            background: @surfaceHover;
        }
        QPushButton[role="quiet"] {
            background: @surfaceElevated;
            color: @textPrimary;
            border: 1px solid @borderStrong;
        }
        QPushButton[role="quiet"]:hover {
            background: @surfaceHover;
            border-color: @borderStrong;
        }
        QPushButton:disabled {
            background: @surfacePlinth;
            color: @textMuted;
            border-color: @divider;
        }
        QPushButton:focus {
            border: 2px solid @focusRing;
            padding: 6px 13px;
        }
        QTabWidget::pane {
            background: transparent;
            border: none;
            border-top: 1px solid @divider;
        }
        QTabWidget::tab-bar {
            alignment: left;
        }
        QTabBar::tab {
            background: transparent;
            color: @textSecondary;
            border: none;
            border-bottom: 2px solid transparent;
            padding: 8px 16px;
            margin-right: 4px;
            font-weight: 600;
        }
        QTabBar::tab:hover {
            color: @textPrimary;
        }
        QTabBar::tab:selected {
            color: @textPrimary;
            border-bottom: 2px solid @accent;
        }
        QTabBar::tab:focus {
            border: 2px solid @focusRing;
            border-radius: 6px;
            padding: 6px 14px;
        }
        QPlainTextEdit#logView,
        QTableWidget#reportTable {
            background: @surfaceElevated;
            alternate-background-color: @tableAltBg;
            color: @textPrimary;
            border: 1px solid @divider;
            border-radius: @controlRadiuspx;
            selection-background-color: @selectionBg;
            selection-color: @selectionText;
            font-family: "@fixedFont", "JetBrains Mono", "DejaVu Sans Mono", monospace;
            font-size: @monoPxpx;
        }
        QTableWidget#reportTable::item {
            padding: 4px 8px;
        }
        QPlainTextEdit#logView:focus,
        QTableWidget#reportTable:focus {
            border: 2px solid @focusRing;
        }
        QHeaderView::section {
            background: @railBg;
            color: @textSecondary;
            border: none;
            border-bottom: 1px solid @divider;
            padding: 8px 10px;
            font-family: "Inter", "Noto Sans", sans-serif;
            font-size: @smallPxpx;
            font-weight: 600;
        }
        QTableCornerButton::section {
            background: @railBg;
            border: none;
        }
        QScrollBar:vertical {
            background: transparent;
            width: 10px;
            margin: 3px;
        }
        QScrollBar::handle:vertical {
            background: @scrollbarHandle;
            border-radius: 4px;
            min-height: 24px;
        }
        QScrollBar::add-line:vertical,
        QScrollBar::sub-line:vertical {
            height: 0;
        }
        QToolTip {
            background: @tooltipBg;
            color: @textPrimary;
            border: 1px solid @tooltipBorder;
            border-radius: 8px;
            padding: 6px 8px;
        }
    )");

    const std::pair<QString, QString> replacements[] = {
        {QStringLiteral("@windowBg"), hex(c.windowBg)},
        {QStringLiteral("@railBg"), hex(c.railBg)},
        {QStringLiteral("@surfacePlinth"), hex(c.surfacePlinth)},
        {QStringLiteral("@surfaceElevated"), hex(c.surfaceElevated)},
        {QStringLiteral("@surfaceSelected"), hex(c.surfaceSelected)},
        {QStringLiteral("@surfaceHover"), hex(c.surfaceHover)},
        {QStringLiteral("@divider"), hex(c.divider)},
        {QStringLiteral("@borderStrong"), hex(c.borderStrong)},
        {QStringLiteral("@textPrimary"), hex(c.textPrimary)},
        {QStringLiteral("@textSecondary"), hex(c.textSecondary)},
        {QStringLiteral("@textMuted"), hex(c.textMuted)},
        {QStringLiteral("@accent"), hex(c.accent)},
        {QStringLiteral("@statusOk"), hex(c.statusOk)},
        {QStringLiteral("@statusCharging"), hex(c.statusCharging)},
        {QStringLiteral("@statusWarn"), hex(c.statusWarn)},
        {QStringLiteral("@statusDanger"), hex(c.statusDanger)},
        {QStringLiteral("@statusMuted"), hex(c.statusMuted)},
        {QStringLiteral("@focusRing"), hex(c.focusRing)},
        {QStringLiteral("@tableAltBg"), hex(c.tableAltBg)},
        {QStringLiteral("@selectionBg"), hex(c.selectionBg)},
        {QStringLiteral("@selectionText"), hex(c.selectionText)},
        {QStringLiteral("@scrollbarHandle"), hex(c.scrollbarHandle)},
        {QStringLiteral("@tooltipBg"), hex(c.tooltipBg)},
        {QStringLiteral("@tooltipBorder"), hex(c.tooltipBorder)},
        {QStringLiteral("@fixedFont"), fixedFontFamily},
        {QStringLiteral("@basePx"), QString::number(basePx)},
        {QStringLiteral("@smallPx"), QString::number(smallPx)},
        {QStringLiteral("@monoPx"), QString::number(monoPx)},
        {QStringLiteral("@devicePx"), QString::number(devicePx)},
        {QStringLiteral("@sectionPx"), QString::number(sectionPx)},
        {QStringLiteral("@headlinePx"), QString::number(headlinePx)},
        {QStringLiteral("@headlineCompactPx"),
         QString::number(headlineCompactPx)},
        {QStringLiteral("@emptyTitlePx"), QString::number(emptyTitlePx)},
        {QStringLiteral("@controlRadius"), QString::number(m.controlRadius)},
    };
    for (const auto &[placeholder, value] : replacements) {
        qss.replace(placeholder, value);
    }
    return qss;
}

} // namespace strikepro
