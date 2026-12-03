# Changelog

## [0.3.0] — Device Explorer (experimental)

- Added a session-local 128-record device registry with independent two-channel ring histories and explicit missing samples.
- Added mouse/keyboard Device Explorer for individual logical CPUs, physical disk instances, hardware NICs and observed GPU adapters/nodes.
- Added CPUID CPU model, DXGI LUID matching and dedicated capacity, optional read-only disk product query and network alias labels.
- Added independent graph axes, current values in device list, keyboard paging and category navigation.
- Extended tests for registry bounds, device reorder/removal, independent network rates, DXGI metadata matching, disk metadata, UI hit testing and mocked GDI geometry.
- Preserved v0.2 overview and worker snapshot ownership. Native executable is 24 KiB; live Windows verification pending.


## 0.2.0 — experimental pre-release

- Optional GPU busiest-engine and dedicated VRAM PDH telemetry, nine history slots and a separate VRAM panel.
- Logical CPU activity bars (up to 64), RAM used/total, AC status.
- Independent worker and synchronized UI snapshots, pause-generation checks and explicit resume gap.
- Asymmetric seven-panel dashboard, thicker graphs and dark DWM caption where supported.
- Automatic LLVM discovery, custom LLVM path and missing-tool diagnostics.
- Expanded deterministic mock tests and PE checks. The v0.2 UI and counters were subsequently observed running on Windows; accuracy and performance were not independently verified.

## 0.1.0 — experimental pre-release

- Initial native Windows x64 assembly application (internal version 0.1 / PS-001).
- CPU, RAM, storage, network and battery providers; GPU placeholder.
- 120-sample history and custom double-buffered GDI dashboard.
- Pause/resume, missing-data gaps and throughput scaling.
- LLVM build scripts for Windows and Linux; deterministic mock tests.
- Publication package: English documentation, CI and PE validation.

The original publication package did not change the application instructions. Version 0.1 was subsequently observed running on Windows.
