# Product

<!-- impeccable:product-schema 1 -->

## Platform

desktop

## Users

Linux desktop users with supported MSI keyboards (currently MSI Strike Pro over its 2.4 GHz USB receiver `0db0:1620` or direct USB cable `0db0:b231`), where the vendor's MSI Center utility is Windows-only.

## Product Purpose

Provide immediate visibility into keyboard connection state, active transport, and battery level on Linux. Most of the time the application lives in the system tray; users open the main window for a few seconds to confirm exact charge, verify cable or wireless status, or troubleshoot why a keyboard is silent or inaccessible.

## Positioning

A native, lightweight, open-source Qt 6 Widgets desktop utility built on verified read-only HID discovery and the confirmed battery query protocol. It merges USB and 2.4 GHz sightings into one logical device, keeps window and tray states strictly synchronized, and never sends unverified commands to hardware.

## Operating Context

- **Runtime and stack:** Linux desktop (X11 and Wayland, including Cinnamon, GNOME, and KDE), C++20 and Qt 6 Widgets (not QML, not web), HiDPI displays, dark and light desktop themes and panels.
- **Surfaces:** Main window, custom-painted battery gauge, system tray icon/menu/tooltip, optional Debug dialog (Logs and HID Telemetry tabs with JSON export), and companion CLI (`--cli`, `--battery`, `--logs`, `upgrade`).
- **Languages:** English (default; never auto-switched from system locale) and Russian (selectable in Settings and via `--language ru`). Russian labels are longer and set layout width/wrapping requirements.
- **Required hardware states (synchronized across window and tray):**
  1. No supported keyboard detected.
  2. Checking connection (probing).
  3. Connected over 2.4 GHz with known battery percentage.
  4. Low battery (15% or lower) with a single tray warning notification (rearmed above 20% or while charging).
  5. Charging with known percentage, and fully charged (100%).
  6. Connected by direct USB cable without known percentage: lightning symbol without a number, never claiming "charging" because firmware does not confirm it.
  7. Unresponsive over 2.4 GHz: keyboard may be asleep or switched off (informational, not a critical error).
  8. HID access denied: clear permission error with actionable instructions to reinstall the package / udev rules and reconnect.
  9. Multiple supported keyboards connected and selectable.

## Capabilities and Constraints

- **Light and dark themes:** The application must support both light and dark themes cleanly across all windows and controls.
- **Single adaptive layout:** Remove the legacy hidden `UiDesign` presets (`Balanced`, `Compact`, `Showcase`) and update corresponding tests in `tests/DesktopEnvironmentTest.cpp`.
- **Adaptive device list:** Hide or collapse the device list panel when only one keyboard is connected; show or expand it cleanly when multiple devices are connected so single-keyboard use stays focused.
- **Keyboard artwork:** Keep the keyboard image (`assets/keyboard/strike_pro.png`) prominent on the main screen to leave room for future live key visualization (Roadmap 0.7).
- **Hard boundaries:** Do not modify `src/device/`, `src/cli/`, or `config/`. Do not send new HID writes or add unimplemented features (RGB lighting, macros, profile switching, battery push to keyboard). Preserve the intentional +1% wired battery offset behavior. Do not change the application version or publish releases.
- **Test maintenance:** Keep object names and test expectations in `tests/` synchronized whenever UI structure or English labels change intentionally.

## Brand Commitments

- **Name and identity:** `MSI Keyboard` (package and binary `msi-keyboard-app`).
- **Preserved assets:** Keep `assets/icons/io.github.kordax.MsiKeyboard.svg` and `assets/icons/io.github.kordax.MsiKeyboard-cinnamon.svg` unchanged. Keep `assets/keyboard/strike_pro.png` as a key element of the main view.
- **Color freedom:** No mandatory tie to MSI crimson/red brand colors.
- **Craft bar reference:** Sleek, modern native desktop polish comparable to Cacao Player's default presentation, with crisp hierarchy and both dark and light themes, while remaining visually original and tailored to a hardware utility.

## Evidence on Hand

- `assets/keyboard/strike_pro.png` (and `.webp`): 1000x800 top-down transparent cutout of the MSI Strike Pro keyboard.
- `assets/icons/io.github.kordax.MsiKeyboard.svg` and `io.github.kordax.MsiKeyboard-cinnamon.svg`: application icons.
- `assets/screenshots/msi-keyboard.png`: 2304x1440 README and AppStream screenshot (to be updated after redesign completion).
- `config/devices.json` and `docs/protocol.md`: verified device definitions and battery protocol.
- **Absences not to fabricate:** Do not invent charging confirmation over direct USB, estimated time remaining, battery history charts without real stored history, RGB controls, or macro panels.

## Product Principles

- **Glanceable truth first:** Users open the window for seconds; connection status, transport, and battery level must read instantly without visual noise.
- **Honest states:** Sleep over 2.4 GHz looks calm, USB cable without percentage never guesses "charging", and permission failures explain the exact recovery step.
- **One truth across window and tray:** Tray icon, tooltip, menu, and main window always reflect the same hardware state.
- **Single-device calm, multi-device clarity:** Optimize the default view for one keyboard while handling multiple keyboards seamlessly.
- **Diagnostics out of the way:** Logs, raw HID telemetry, snapshots, and JSON export stay cleanly separated in the Debug window.

## Accessibility & Inclusion

- Visible keyboard focus indicators on every interactive element (WCAG 2.4.7).
- Meaningful accessible names for custom and data widgets (`BatteryGauge`, telemetry table, log view).
- Typography scales with the desktop system font size (1x to 2x multiplier) without clipping or elision at minimum window size, verified in both English and Russian.
- Text contrast of at least 4.5:1 across both light and dark themes.
- System tray icons remain legible at both 16 px and 24 px on dark and light desktop panels.
