---
version: 1
slug: "src-gui-mainwindow-cpp"
primary_target: "src/gui/MainWindow.cpp"
related_targets: ["src/gui/BatteryGauge.cpp","src/gui/TrayIndicator.cpp","src/gui/DebugWindow.cpp"]
---

# Surface Brief: MSI Keyboard Desktop UI

- **Scope:** MainWindow, BatteryGauge, TrayIndicator, DebugWindow (C++20 / Qt 6 Widgets, English and Russian).
- **Visitor mode:** Operate.
- **Audience & job:** Linux users with one or multiple supported MSI keyboards checking connection transport and exact charge in a few seconds, while living primarily with the system tray icon.
- **Constraints:** Light and dark theme support (System / Dark / Light); single adaptive layout removing legacy Balanced/Compact/Showcase presets; device list rail hidden for 1 keyboard and shown cleanly for 2+ keyboards; dynamic keyboard plinth supporting varied keyboard models, aspect ratios, missing artwork, and battery-less models; WCAG AA contrast >= 4.5:1; system font scale 1x-2x; visible keyboard focus; no changes to `src/device/`, `src/cli/`, or `config/`.

## Direction contract

- **THESIS:** Replace the bordered dark gaming dashboard and circular speedometer with a calm, borderless studio plinth (OLED Obsidian in dark mode, Warm Porcelain in light mode) where any connected MSI keyboard rests on a soft tonal stage above a luminous linear charge beam.
- **OWN-WORLD:** Dual-polarity studio restraint: Dark uses true OLED `#09090B`, plinth `#121216`, elevated `#1A1A20`, warm ivory ink `#F5F2EB`, and honey gold `#F0C66B`; Light uses warm porcelain `#FAF8F2`, plinth `#EFEBE0`, white `#FFFFFF`, charcoal ink `#1E1D1A`, and burnished bronze `#7A5318`. Semantic colors (emerald ok, sky charging, coral danger, calm slate sleep) stay strictly functional. Zero eyebrow kickers, zero nested cards, zero thick colored left-borders, crisp 2px focus rings.
- **STORY:** On open, the user immediately identifies the active keyboard, its transport and connection status, and exact battery percentage or honest cable/sleep/permission state in under two seconds, mirrored identically in the 16 px and 24 px tray icon. When two or more keyboards are attached, a quiet Cacao-style left rail appears so switching between models is effortless.
- **FIRST VIEWPORT:** Slim native menu bar (Settings with Language, Theme [System/Dark/Light], Close to Tray, Quit; Debug with Logs, Telemetry). Optional left device rail (visible only when 2+ keyboards are present). Main stage: top header row with model name on the left and live status dot + connection label on the right; central generous adaptive keyboard plinth (`DevicePlinth`) scaling any model artwork cleanly; bottom battery band with `BatteryGauge` (large tabular readout or gold lightning left + full-width `Luminous Beam` with soft glowing endpoint and scale ticks right) above full-width status headline and actionable detail text.
- **FORM:** Luminous Plinth (grounded candidate #5, IMPECCABLE'S PICK in the 10-design direction round, chosen by the user with multi-keyboard adaptation), seed:84b4799a88e6aa7d.
- **FINISH:** unreviewed and undocumented is unfinished; this build ends with the finish review, the verdict, DESIGN.md, and every shipping raster carrying its provenance.
