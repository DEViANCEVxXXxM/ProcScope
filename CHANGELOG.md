# Changelog

## 0.2.0 — experimental pre-release

- Optional GPU busiest-engine and dedicated VRAM PDH telemetry, nine history slots and a separate VRAM panel.
- Logical CPU activity bars (up to 64), RAM used/total, AC status.
- Independent worker and synchronized UI snapshots, pause-generation checks and explicit resume gap.
- Asymmetric seven-panel dashboard, thicker graphs and dark DWM caption where supported.
- Automatic LLVM discovery, custom LLVM path and missing-tool diagnostics.
- Expanded deterministic mock tests and PE checks. Windows runtime validation remains pending.

## 0.1.0 — experimental pre-release

- Initial native Windows x64 assembly application (internal version 0.1 / PS-001).
- CPU, RAM, storage, network and battery providers; GPU placeholder.
- 120-sample history and custom double-buffered GDI dashboard.
- Pause/resume, missing-data gaps and throughput scaling.
- LLVM build scripts for Windows and Linux; deterministic mock tests.
- Publication package: English documentation, CI and PE validation.

The original publication package did not change the application instructions. Version 0.1 was subsequently observed running on Windows.
