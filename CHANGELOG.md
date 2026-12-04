# Changelog

## 1.0.0 — Initial public release

- Native x64 hardware dashboard with CPU topology and per-core history, memory accounting, GPU/VRAM, disk and network telemetry.
- Device navigation, Unicode labels, DPI-aware layout, graph inspection and optional NVIDIA/disk sensors.
- Configurable click-through HUD with Minimal, Compact, Advanced and Full presets; shared preview, position, scale, opacity and selectable metrics.
- Opt-in DXGI/DxgKrnl Present cadence capture, rolling average, 1% and 0.1% lows, mean interval and frame target pinning.
- Background/tray mode, automatic profile and window-state persistence, single-instance restoration that preserves maximization, and explicit on-demand elevation.
- Native system DLL loading safeguards, reproducible build configuration, automated regression and PE checks.

The frame counter estimates Present cadence; Display FPS and Frame Generation are not supported. The executable is unsigned. See the README for compatibility and validation limitations.
