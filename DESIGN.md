---
name: MSI Keyboard
description: Borderless studio hardware monitor for Linux with dual OLED dark and warm porcelain light themes and a luminous linear charge beam.
colors:
  dark-window-bg: "#09090b"
  dark-rail-bg: "#0f0f12"
  dark-plinth: "#121216"
  dark-elevated: "#1a1a20"
  dark-selected: "#232227"
  dark-hover: "#1e1e24"
  dark-divider: "#23232a"
  dark-border-strong: "#353540"
  dark-text-primary: "#f5f2eb"
  dark-text-secondary: "#b5b0a6"
  dark-text-muted: "#8f8a81"
  dark-accent: "#f0c66b"
  dark-accent-soft: "#b89242"
  dark-status-ok: "#5cd996"
  dark-status-charging: "#6cc4ff"
  dark-status-cable: "#f5cc60"
  dark-status-warn: "#f09448"
  dark-status-danger: "#ff7e75"
  dark-focus: "#7cc7ff"
  dark-track: "#22222a"
  light-window-bg: "#faf8f2"
  light-rail-bg: "#f2eee4"
  light-plinth: "#efebe0"
  light-elevated: "#ffffff"
  light-selected: "#e5decd"
  light-hover: "#ebe5d7"
  light-divider: "#dcd5c5"
  light-border-strong: "#c5bca8"
  light-text-primary: "#1e1d1a"
  light-text-secondary: "#4c483f"
  light-text-muted: "#615c51"
  light-accent: "#7a5318"
  light-accent-soft: "#b5893d"
  light-status-ok: "#1b6e44"
  light-status-charging: "#1a5a9e"
  light-status-cable: "#855810"
  light-status-warn: "#a8500b"
  light-status-danger: "#b82e28"
  light-focus: "#1a64b8"
  light-track: "#dcd5c4"
  tray-body: "#0e0f12"
typography:
  display:
    fontFamily: "Inter, Noto Sans, sans-serif"
    fontSize: "44px"
    fontWeight: 600
    lineHeight: 1.0
    letterSpacing: "-0.03em"
  headline:
    fontFamily: "Inter, Noto Sans, sans-serif"
    fontSize: "26px"
    fontWeight: 600
    lineHeight: 1.2
    letterSpacing: "-0.02em"
  title:
    fontFamily: "Inter, Noto Sans, sans-serif"
    fontSize: "16px"
    fontWeight: 600
    lineHeight: 1.3
  body:
    fontFamily: "Inter, Noto Sans, sans-serif"
    fontSize: "13px"
    fontWeight: 400
    lineHeight: 1.45
  label:
    fontFamily: "Inter, Noto Sans, sans-serif"
    fontSize: "11px"
    fontWeight: 600
    lineHeight: 1.3
rounded:
  control: "8px"
  card: "12px"
  plinth: "18px"
  pill: "999px"
spacing:
  gap: "18px"
  plinth-pad: "24px"
  margin-x: "32px"
  margin-top: "22px"
  margin-bottom: "26px"
components:
  plinth-dark:
    backgroundColor: "{colors.dark-plinth}"
    textColor: "{colors.dark-text-primary}"
    rounded: "{rounded.plinth}"
    padding: "{spacing.plinth-pad}"
  plinth-light:
    backgroundColor: "{colors.light-plinth}"
    textColor: "{colors.light-text-primary}"
    rounded: "{rounded.plinth}"
    padding: "{spacing.plinth-pad}"
  button-quiet-dark:
    backgroundColor: "{colors.dark-elevated}"
    textColor: "{colors.dark-text-primary}"
    rounded: "{rounded.control}"
    padding: "7px 14px"
  button-quiet-light:
    backgroundColor: "{colors.light-elevated}"
    textColor: "{colors.light-text-primary}"
    rounded: "{rounded.control}"
    padding: "7px 14px"
  device-item-selected-dark:
    backgroundColor: "{colors.dark-selected}"
    textColor: "{colors.dark-text-primary}"
    rounded: "{rounded.control}"
    padding: "10px 12px"
  device-item-selected-light:
    backgroundColor: "{colors.light-selected}"
    textColor: "{colors.light-text-primary}"
    rounded: "{rounded.control}"
    padding: "10px 12px"
---

# Design System: MSI Keyboard

## Overview

**Creative North Star: "Luminous Plinth"**

MSI Keyboard is a quiet, native Linux Operate utility opened for a few seconds at a time while living most of the day in the system tray. Its visual system removes the heavy gaming-utility chrome (nested bordered cards, thick red selection bars, circular speedometer gauges, and uppercase eyebrow kickers) in favor of a borderless studio stage inspired by Cacao Player's calm OLED and warm porcelain restraint.

Every connected keyboard model rests on a generous tonal plinth that adapts cleanly to different keyboard dimensions, missing artwork, or battery-less models. Directly beneath the hardware sits the single signature element: a precision horizontal Luminous Beam paired with a large tabular readout. When only one keyboard is present, the device list rail stays hidden so the entire window breathes; when two or more keyboards are connected, a quiet left rail slides into place for instant switching.

**Key Characteristics:**
- Dual-polarity studio palette: OLED Obsidian dark mode and Warm Porcelain light mode, selectable automatically from the desktop palette or manually in Settings.
- Single source of truth for all colors, dimensions, radii, and scaled typography in `src/gui/DesignTokens.h` and `src/gui/DesignTokens.cpp`.
- Adaptive multi-keyboard layout: zero wasted chrome for one keyboard, clean left rail for multiple keyboards, and graceful scaling for arbitrary keyboard artwork ratios or battery-less models.
- Consistent tray and window state language: high-contrast dark capsule with a bottom micro-beam so 16 px and 24 px tray icons stay readable on both dark and light Linux panels.

## Colors

A restrained studio palette pairing warm low-chroma neutrals with a single honey-gold / burnished-bronze accent and strictly functional semantic states.

### Primary
- **Honey Gold (Dark Accent)** (`#f0c66b`): Warm highlight for the active Luminous Beam, cable lightning indicator, active tab rule, and normal battery headline on OLED dark surfaces.
- **Burnished Bronze (Light Accent)** (`#7a5318`): Deep warm accent for the Luminous Beam, active tab rule, and normal battery headline on warm porcelain surfaces (6.6:1 contrast).

### Neutral
- **OLED Obsidian / Warm Porcelain (`windowBg`)** (`#09090b` dark / `#faf8f2` light): Primary window canvas.
- **Studio Rail (`railBg`)** (`#0f0f12` dark / `#f2eee4` light): Menu bar, multi-device left rail, and telemetry table headers.
- **Plinth Surface (`surfacePlinth`)** (`#121216` dark / `#efebe0` light): Tonal hardware stage, status capsule, and Debug tab pane.
- **Elevated Surface (`surfaceElevated`)** (`#1a1a20` dark / `#ffffff` light): Popup menus, buttons, and log/telemetry text areas.
- **Selected Surface (`surfaceSelected`)** (`#232227` dark / `#e5decd` light): Selected device row in the multi-device rail and active menu item.
- **Hairline Divider (`divider`)** (`#23232a` dark / `#dcd5c5` light): 1 px structural separations without heavy frames.
- **Warm Ivory / Charcoal Ink (`textPrimary`)** (`#f5f2eb` dark / `#1e1d1a` light): Primary device titles, tabular battery numbers, and active labels (>15:1 contrast).
- **Stone Neutral (`textSecondary`)** (`#b5b0a6` dark / `#4c483f` light): Supporting status details, inactive labels, and menu text (>7.5:1 contrast).
- **Muted Neutral (`textMuted`)** (`#8f8a81` dark / `#615c51` light): Scale ticks, disabled controls, and quiet metadata (>=4.8:1 contrast).

### Semantic States
- **Connected Emerald (`statusOk`)** (`#5cd996` dark / `#1b6e44` light): Live connection dot and full-charge state.
- **Charging Sky (`statusCharging`)** (`#6cc4ff` dark / `#1a5a9e` light): Active charging below 100% across `BatteryGauge`, headline, plinth glow, and tray icon.
- **Caution Amber (`statusWarn`)** (`#f09448` dark / `#a8500b` light): Moderate battery range (16% to 30%) and connection probing across window and tray.
- **Critical Coral (`statusDanger`)** (`#ff7e75` dark / `#b82e28` light): Low battery (15% and below) and HID permission errors.
- **Focus Azure (`focusRing`)** (`#7cc7ff` dark / `#1a64b8` light): Unmistakable 2 px keyboard focus outline across all interactive controls.

### Named Rules
**The Honest Signal Rule.** Semantic red is reserved strictly for low battery (<=15%) and actionable permission/hardware failures. Sleeping over 2.4 GHz uses calm muted neutral; direct USB cable without firmware battery telemetry uses warm gold lightning and never claims charging.

**The Single-Tone Tray Floor Rule.** Tray digits always sit on a solid `#0e0f12` capsule so white numerals keep >18:1 contrast; battery level is drawn as a separate bottom micro-beam rather than a split fill behind the text.

## Typography

**Primary Font:** Inter (with Noto Sans and system sans-serif fallback)
**Monospace Font:** System fixed-width font (used strictly for Debug logs and HEX HID telemetry tables)

**Character:** Clean geometric-humanist sans-serif with tabular numerals for battery percentages and telemetry timestamps. Every font pixel size scales dynamically with the desktop font scale factor (1.0x to 2.0x) via `buildApplicationStyleSheet`.

### Hierarchy
- **Display Metric** (DemiBold 600, 44 px base, tabular): Primary battery percentage (`99%`) or cable lightning slot inside `BatteryGauge`.
- **Headline** (SemiBold 600, 26 px base): Selected keyboard name in the stage header (never prefixed by an eyebrow label).
- **Title** (SemiBold 600, 16-18 px base): Battery state headline (`On battery`, `Low battery`, `Charging`, `HID access required`) and Debug section headers.
- **Body** (Regular 400, 13 px base): Connection details, actionable recovery notes, menu items, and device list entries.
- **Label** (SemiBold 600, 10-11 px base): Luminous Beam scale ticks (`0`, `50`, `100%` with quarter ticks at 25% and 75%), packet counter badge, and table column headers.

### Named Rules
**The Zero-Eyebrow Rule.** Never place uppercase micro-labels above headings (`SELECTED DEVICE`, `BATTERY`, `DEVICES`). Let the model name, status capsule, and large battery readout establish hierarchy by scale and spatial grouping alone.

## Layout

Single adaptive layout replacing all legacy `Balanced` / `Compact` / `Showcase` presets.

- **Window bounds:** Default 1080 x 680 px; minimum 820 x 580 px (scaled proportionally with desktop text scale so Russian labels never clip or elide).
- **Content column:** Centered stage up to 1040 px maximum width, outer padding 32 px horizontal, 22 px top, 26 px bottom, 18 px vertical section rhythm.
- **Adaptive multi-keyboard rail:** Hidden when 0 or 1 keyboard is connected. When 2 or more keyboards are detected, a 248 px left rail (`deviceRail`, separated by a 1 px hairline divider) appears with each keyboard's model name, live charge/status summary, and hover artwork preview.
- **Adaptive hardware plinth (`DevicePlinth`):** Expands vertically to hold any keyboard's artwork with aspect-ratio preservation and HiDPI crispness. Models without artwork display a clean minimalist vector keyboard outline and model caption; models without battery support collapse the battery section and let the plinth center naturally.
- **Empty state:** When no keyboard is detected, the stage presents a calm centered message with connection instructions instead of an empty bordered frame.

## Elevation & Depth

Depth is conveyed through tonal surface stepping rather than drop shadows. Window background (`windowBg`), rail (`railBg`), plinth (`surfacePlinth`), and elevated overlays (`surfaceElevated`) step cleanly apart in lightness. Zero-offset neon drop-shadow effects on status dots are banned. The single intentional luminance moment is the subtle bottom glow along the active `Luminous Beam` and a faint warm under-glow on the dark plinth.

## Shapes

- **Plinth container:** Generous soft radius (18 px).
- **Dialog panes and panels:** Calm medium radius (12 px).
- **Buttons, inputs, list items, menus, tables:** Consistent control radius (8 px).
- **Status capsule and badges:** Pill radius (14 px / 999 px).
- **Hairline rules:** 1 px solid dividers; 2 px solid rings strictly for keyboard focus states.

## Components

### Luminous Beam (`BatteryGauge`)
- **Shape:** Full-width horizontal instrument (minimum 260 x 74 px, preferred 560 x 86 px).
- **Structure:** Large tabular percentage (or gold lightning bolt when connected over direct USB without percentage, or calm geometric dash when unknown) on the left; 6 px rounded track on the right with gradient fill, subtle luminous endpoint knob, quarter ticks (0 / 25 / 50 / 75 / 100), and quiet `0`, `50`, `100%` labels below. Direct USB without percentage tints the track uniformly without a position marker so it never reads as 0%.
- **States:** Smooth cubic ease animation (350-900 ms) between numeric values; distinct semantic colors for healthy, moderate, low (<=15%), charging, cable, and silent/disconnected; full screen-reader `accessibleName`.

### Adaptive Hardware Plinth (`DevicePlinth`)
- **Shape:** Borderless tonal rectangle (18 px radius) with HiDPI-aware aspect-fit rendering for any keyboard photo.
- **States:** Full crisp presence when connected; dimmed 45% opacity when the wireless keyboard is asleep/unresponsive; minimal drawn keyboard outline fallback when a model ships without artwork.

### Device List Rail (`deviceList`)
- **Visibility:** Shown automatically only when two or more keyboards are connected.
- **Style:** Flat items (8 px radius, 10 px 12 px padding) with tonal selection background (never thick colored left-borders), showing model name on line 1 and `percent% · transport` or live status on line 2, plus hover artwork tooltip.

### Status Capsule (`statusBadge`)
- **Style:** Compact rounded capsule in the stage header pairing an 8 px solid status dot (no neon halo) with the live transport/connection label.

### Buttons & Debug Tabs
- **Buttons:** Quiet tonal buttons (8 px radius, 7 px 14 px padding) with clear hover background shift and 2 px focus border.
- **Debug Tabs:** Flat tabs with a 2 px bottom accent line over a borderless transparent pane and a single 1 px hairline divider, housing monospace Logs and HID Telemetry tables with alternating row shading and full-packet HEX tooltips.

### System Tray Icon (`TrayIndicator`)
- **Geometry:** Solid `#0e0f12` capsule with crisp pixel-aligned status border and bottom micro-beam level bar; dedicated tight pixel geometry at 16 px so digits and symbols stay legible on both dark and light desktop panels.

## Do's and Don'ts

### Do:
- **Do** read every color, radius, spacing value, and font size from `src/gui/DesignTokens.h` and `DesignTokens.cpp`.
- **Do** verify every new or modified state in both Dark and Light themes, both English and Russian, and at minimum window size (820 x 580).
- **Do** keep window status, `BatteryGauge`, device rail rows, and `TrayIndicator` synchronized from the same `DeviceRuntime` truth.
- **Do** hide the device list rail when zero or one keyboard is connected and reveal it cleanly when two or more keyboards are present.

### Don't:
- **Don't** add eyebrow kickers above headings, nested bordered cards, or thick colored `border-left` strips on list items.
- **Don't** hardcode hex colors, pixel font sizes, or model-specific image dimensions inside `MainWindow.cpp`, `BatteryGauge.cpp`, `TrayIndicator.cpp`, or `DebugWindow.cpp`.
- **Don't** claim "Charging" over direct USB when firmware does not report charging status, and don't style a sleeping 2.4 GHz keyboard as a red error.
- **Don't** draw text over a split-color battery fill in the system tray icon.
