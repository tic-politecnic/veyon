# qtermwidget for Veyon (Cluster SSH plugin)

Copy of the `lib/` directory of [qtermwidget](https://github.com/lxqt/qtermwidget)
(LXQt, upstream commit `a4b64fc`, 2026-12-15) used by `plugins/clusterssh`.
It is built as a static library by `plugins/clusterssh/CMakeLists.txt`
(no lxqt-build-tools required, translations not included).

Licenses: see `LICENSE`, `LICENSE.LGPL2+` and `LICENSE.BSD-3-clause`.

## Local changes

- `lib/TerminalDisplay.cpp`: on macOS the font hinting preference is ignored, so
  character advances are fractional while the terminal grid uses whole pixels.
  Letter spacing is added so that every character advances by a whole number of
  pixels (otherwise characters overlap and the cursor covers text).
- `lib/Vt102Emulation.cpp`: on macOS the Option key composes characters
  (e.g. Option+2 = `@` on Spanish keyboards), so it must not act as Meta key
  prefixing the character with ESC.
- `lib/qtermwidget.h`: no `Q_PLUGIN_METADATA` when built as static library
  (`QTERMWIDGET_STATIC_DEFINE`), otherwise it clashes with the plugin metadata of
  the Veyon plugin which links it.
