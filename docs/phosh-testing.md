# Phosh tablet testing

Initial target: SM-T575, Nura edge, aarch64, Phosh/Wayland. Stock TreeSheets 2.24.6 is installed as a system Flatpak using org.freedesktop.Platform 26.08. Reuse that runtime; keep the experimental app separate.

## Manual keyboard workaround

Stevia documents per-app automatic activation suppression:
https://manpages.debian.org/unstable/phosh-osk-stevia/phosh-osk-stevia.1.en.html

Inspect current settings first:

```sh
gsettings get mobi.phosh.osk ignore-activation
```

On the initial device the existing list was ['org.gnome.Calculator']. For that specific starting state, test:

```sh
gsettings set mobi.phosh.osk ignore-activation "['org.gnome.Calculator', 'com.strlen.TreeSheets', 'io.github.Forenzo.TreeSheetsTouch']"
```

On other devices preserve all existing entries. Verify actual compositor app IDs with foreign-toplevel if available, rather than assuming the Flatpak ID is the window ID. Manual activation remains available through the Phosh OSK button; do not disable OSK globally.

Restore the original list on the initial device with:

```sh
gsettings set mobi.phosh.osk ignore-activation "['org.gnome.Calculator']"
```

The installed Stevia exports sm.puri.OSK0. Inspect the interface with:

```sh
busctl --user introspect sm.puri.OSK0 /sm/puri/OSK0
```

Its documented SetVisible boolean method can support a later explicit keyboard toggle. An app inside Flatpak would need narrowly scoped D-Bus access and a platform-specific implementation with graceful fallback. Do not assume access from inside the sandbox.

## Input diagnostics

The initial pasted /proc/bus/input/devices output ended before the actual device list. Stylus capability and Wayland event delivery remain unverified. Inspect /sys/class/input/event*/device/name and use libinput or evtest if available. A fixed-width mouse/stylus drawing prototype does not depend on pressure data.

## Status

Keyboard workaround is proposed, not yet device-tested. Independent Flatpak build has been submitted to CI, not yet validated.

## Confirmed follow-up diagnostics

The tablet exposes Himax Touchscreen on event2 and Wacom W9019 Digitizer on event3 (separate kernel input devices). Neither libinput CLI nor evtest is installed. Kernel enumeration alone does not prove event delivery through Phoc/wxGTK. Stevia introspection confirmed SetVisible(b) and Visible (boolean). The user ran the ignore-activation setting, but its behavioral result has not yet been reported.

The initial GTK-only View > Toggle on-screen keyboard implementation queries Visible then calls SetVisible with its inverse. The development Flatpak grants only sm.puri.OSK0 access. Compilation and physical tablet testing are pending. No other platforms are affected.

## Confirmed keyboard workaround — 2026-11-28

On the SM-T575, WAYLAND_DEBUG showed xdg_toplevel.set_app_id("TreeSheets"), even though the sandbox ID is io.github.Forenzo.TreeSheetsTouch. Adding the exact case-sensitive legacy window ID to Stevia's ignore-activation list resolved automatic keyboard activation according to the physical tablet test.

For the original starting list on this device:

```sh
gsettings set mobi.phosh.osk ignore-activation "['org.gnome.Calculator', 'com.strlen.TreeSheets', 'io.github.Forenzo.TreeSheetsTouch', 'TreeSheets']"
```

Preserve other existing entries on different installations. Commit 13bb89c attempts to align the GTK program name with the Flatpak ID; its actual Wayland identity still needs verification on the tablet. The old ID exception may also affect stock TreeSheets. No global keyboard disabling is required.
