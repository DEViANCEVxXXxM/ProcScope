# Changelog

## 0.9.0 — Multi-source Frame Analyzer Preview

- Add independent modern DxgKrnl Present_Info provider alongside DXGI. Kernel completion cadence is a candidate signal for Vulkan/OpenGL/D3D9/DXVK, not validated FPS.
- AUTO policy prefers DXGI; G toggles KERNEL ONLY. Source switches clear interval history. Kernel stream uses one PID/thread; no cross-source mixing.
- Provider-specific errors, selected-PID event counters, clearer ETW access-denied and loss states. Include LogBuffersLost in loss detection.
- Preserve the v0.7 icon and existing hardware/HUD/profile functionality. Cross-build and ABI mock tests pass; real Windows Vulkan/DirectX capture and performance remain untested.

## 0.8.0 — Frame Analyzer Preview

- Opt-in DXGI ETW PresentStart observation for foreground PID and one swapchain. 512-interval history, mean cadence/interval and 1% low; latest 120 interval sparkline. Not Displayed FPS.
- Bounded parsing, permission errors, stale data, pause/reset and reported event loss handling. Separate consumer thread; no injection.
- Studio scale and opacity sliders, percentage display, aspect-correct monitor canvas and mouse drag positioning. Wide canvas uses a second column; compact windows stack it below the preview.
- Frame statistics refresh independently of hardware metrics; non-Studio Dashboard pages retain cached frame rendering. Original v0.7 icon retained.
- Mock ETW and new Studio regression tests pass. Real Windows ETW capture, compositor and performance not validated.

## 0.7.0 — Overlay Studio

- Shared instrument-tile HUD and live Studio preview; custom metric mask, four presets, proportional bars and CPU/GPU mini-sparklines.
- Clickable controls for scale, opacity, monitor, placement map, offsets and optional close-to-tray; explicit validated per-user profile save/load/reset.
- Dashboard GDI buffers released on hide/minimize, lazily recreated on restore.
- NVIDIA #0 temperature and power histories; GPU page links to independent Sensors source without assuming DXGI mapping.
- Native app/tray icon resource; reproducible generator included.
- Extended mocks for settings validation and failures, custom metrics, monitor position, geometry and sensor history. No live Windows or gaming validation yet.

## 0.6.0 — Sensor & Background Preview

- Optional System32 NVML provider; independently labeled NVIDIA index 0 temperature, power, graphics/memory clocks and fan percentage.
- Opt-in storage temperature via read-only documented IOCTL, with validated descriptor and bounded caching.
- Unified Sensors page and temperature on individual disk detail pages.
- Tray controls, global shortcuts, hidden dashboard lifecycle, independent non-activating click-through hardware HUD with four presets, four corners, three opacity modes. No FPS or game injection.
- Skip telemetry-triggered dashboard invalidation while hidden/minimized. Retain event-driven inspector and cached main frame.
- Extended MS ABI mocks for vendor API failures, storage bounds, opt-in cache, HUD lifecycle and tray fallback. Live Windows validation remains pending.

## 0.5.1 — Responsive Inspector

- Replaced 250 ms pointer polling with WM_MOUSEMOVE/WM_MOUSELEAVE; retained the independent snapshot timer.
- Cached the base frame and reused GDI surfaces; hover-only painting composites the inspector over the cached scene.
- Crosshair follows logical pointer X instead of jumping between samples; sample lookup remains nearest-neighbor. Fixed registration of paired overview I/O graph inspectors.
- Added mock tests for repeated hover without rebuilding or reallocating the frame, DPI, resize, cleanup and allocation failure. Real Windows latency/FPS and memory overhead remain unmeasured.

## 0.5.0 — Instrumentation Engine

- Introduced mouse history inspection (crosshair and closest sample, both channels on paired overview plots) and gap-aware min/mean/peak calculations. Detail device plots show statistics even without hover.
- Added per-disk transfers/sec, average latency and active time; per-NIC link speeds, cumulative byte counts, errors and discards.
- Classified GPU engine types from existing PDH samples; use busiest observed engine per class, never sum independent engines.
- Added self CPU utilization (normalized to all active logical CPUs), working set and private commit in the footer.
- Reworked CPU topology into four blocks, adaptive memory tiles, side-by-side wide device charts, and denser detail instrumentation.
- Extended ABI mocks for new providers, missing data, ring statistics, paired hover, GPU classes and compact/wide UI. Windows v0.5.0 runtime not yet executed.

## 0.4.0 — CPU topology & hardware detail

- Added documented startup topology parsing (cores, SMT activity, sockets, NUMA, groups, L1/L2/L3 aggregate sizes); reported clock, uptime and additional RAM/system statistics from system APIs.
- Redesigned CPU matrix with individual mini-charts where space permits and a more compact total history; memory page now includes capacity bar and six measured metrics.
- Improved header spacing, percentage ticks, unit-bearing axes, capacity display, category numbering, and sidebar I/O sums.
- Extended tests for topology parsing, duplicate NUMA IDs, missing/failing providers, SMT states, frequency group guard, memory page and dense CPU layouts. Native EXE cross-build and mocks pass; Windows runtime not tested for this version.

## 0.3.1 — Unified interface

- Replaced separate overview/explorer modes with a persistent device sidebar and one selection model.
- Asymmetric overview, combined GPU/VRAM, conditional battery page, CPU activity matrix and individual history.
- Proportional headings, area charts with gaps, rounded rate scales, clipping and DPI-aware logical layout.
- Numeric CPU ordering, active Windows logical CPU count, DXGI software-adapter exclusion.
- Cross-build and ABI/GDI mock tests pass; live Windows validation pending.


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
