# Changelog

## v0.10.0 — HUD preview / development
- True 24-logical-pixel one-line minimal HUD; distinguish compact, advanced, full and dense presets. Retire Fan and Self WS HUD bits while preserving profile layout and other dashboard sensors.
- Source-labelled estimated FPS, rolling average and 0.1% low; chronological 2048 interval ring/copy, warm-up thresholds, loss invalidation. FG is explicitly unavailable, not measured.
- Save changed HUD profile after input/drag completion; no background writes or automatic capture. Keep explicit Save Now fallback.
- Preserve v0.9.9.1 as the stable candidate. Native Windows visual and capture acceptance pending; no Dashboard redesign in this build.

## 0.9.9.1 — RC audit follow-up

- Move the mouse-coordinate leaf helper outside `wndproc`'s unwind region and pass packed coordinates explicitly. Nested direct calls must not inherit the caller's Win64 unwind description.
- Add a source-boundary regression check and signed-coordinate/DPI tests using the real helper. Extend independent Windows SDK layout assertions to network, PDH, memory, DXGI, storage and UI structures.
- Run the existing assembly/mock suite natively on Windows using installed LLVM/MSVC/SDK and Git's test-only libiconv; Linux remains supported. Verify embedded icon payloads and manifest identity against source. Preserve the original ICO when regenerating manifest resources.
- No telemetry, profile, rendering/layout or feature changes. See `docs/RC-AUDIT.md` for measured verification and remaining Windows gates; this is not v1.0 or a public release.

## 0.9.9 — Release Candidate

- Budget worker wait using QPC elapsed time, retaining a full interruptible wait on timing failure/overrun; no catch-up loops.
- Reclaim a non-CPU registry slot only at capacity, after 120 missing publications and only if not observed in the current collection. Reset all per-device history, metadata, baseline, instrument and temperature-cache state. Guard UI selected identity across snapshots. Overflow status reflects the current collection.
- Add regression tests for wait arithmetic, actual mocked wait budget, registry expiry, reset, CPU/current-device protection and selection changes. Maintain feature freeze; real Windows acceptance remains outstanding.

## 0.9.8 — Reliability & UX

- Preserve Unicode network/DXGI names as bounded UTF-8; render via UTF-16 GDI and measure clipped labels without splitting surrogate pairs.
- Scale initial/minimum window dimensions for DPI and cap to monitor work area. Restrict wheel navigation to sidebar; best-effort duplicate-window restore without relaxing UIPI or masking failed elevated handoffs.
- Share one QPC timestamp and frequency for network rate calculations; label Ethernet/Wi-Fi scope explicitly.
- Grow PDH wildcard buffer only on MORE_DATA (1 MiB initial, 8 MiB cap, one retry), free heap allocation on replacement/shutdown.
- Initialize ETW query flag; clarify common ETW errors and Studio text. Preserve profile, icon, layout, no extra panels or threads.
- Mocked Unicode/geometry/rate/buffer tests and existing regressions pass; Windows acceptance pending. Registry reuse, worker cadence, VPN/WWAN and one-line HUD deferred.

## 0.9.7 — Hardening

- Embed asInvoker/PerMonitorV2 manifest and System32-only dependent-load flag; independently inspect PE and add SDK layout assertions.
- Use deterministic linking (`/brepro`) in both build scripts and compare two clean CI builds.
- Enforce one instance per Windows session; bounded 15 s wait only for a validated elevated restart, release after cleanup.
- Stable per-session ETW name and GUID; query collision, refuse foreign GUID, stop/retry once. No sweeping old sessions.
- Show live/pause/capture/disk-sensor state in the existing footer; ignore Ctrl/Alt local shortcuts and correct outdated Studio text.
- Mock regression and PE tests pass. Actual Windows loader, UAC, DPI and ETW recovery pending. No signature, no new runtime dependency, no change to existing telemetry/statistics or original icon.

## 0.9.6 — Telemetry Accuracy

- Preserve PDH busiest-engine semantics; clarify HUD label.
- Optional NVML utilization and framebuffer usage on existing Sensors page; independent index and no substitution for PDH.
- Optional PDH shared GPU memory per adapter, separate from dedicated usage.
- Commit Peak in existing RAM header; reject inconsistent physical memory capacity and clear self-monitoring values explicitly before each query.
- Extend tests for invalid/missing provider values, shared versus dedicated memory, and 1% low boundary cases. Frame capture and HUD layout unchanged. Windows verification pending.

## 0.9.5 — UI Polish

- Fix stale inspector units for sensor histories; explicitly register temperature and power, clear paired-channel state and enable inspection.
- Share the unit formatter across sensor axes and hover statistics; use consistent sensor suffixes in HUD and dashboard.
- Improve sensor scale, footer, CPU topology and memory labels; identify history offsets as sample counts.
- Test actual tooltip strings for both sensors, transitions from paired plots, missing data, compact and wide layouts.
- Preserve sampling, ETW, UAC, HUD buffering, profile and icon. Windows visual validation remains pending.

## 0.9.4 — Buffered HUD

- Render the live HUD to a reusable offscreen GDI surface and publish with one BitBlt instead of drawing intermediate stages into the window DC.
- Share the existing allocation, release and copy helpers with the dashboard; keep HUD dimensions and resources independent.
- Free the HUD surface on hide/exit; skip incomplete paints on allocation failure. Keep transparency, presets, ETW, on-demand elevation and icon unchanged.
- Add mock tests for draw destination, presentation order, 120 paints without allocation, resize, SaveDC/bitmap failure and resource release. Actual Windows compositor behavior still requires testing.

## 0.9.3 — On-demand elevation

- On actual ETW access denial, offer an in-app elevated restart for a non-elevated token, using Unicode ShellExecuteW/runas. Cancellation or launch failure keeps the current monitor and restores hotkeys. No automatic elevation loop.
- Transfer the validated current 40-byte HUD profile, visibility and source mode in a fixed command-line argument; start capture once in the replacement process. No implicit registry writes.
- Preserve the icon, provider filters and statistics, no new runtime dependency or thread. Mock tests cover success, refusal, invalid arguments, hotkey recovery and capture/HUD restoration; live UAC not tested.

## 0.9.2 — Compact HUD

- Move source-labelled frame cadence, mean interval in ms and 1% low above hardware metrics. Preserve N/A and loss states.
- Add STRIP, a compact three-column preset using the existing renderer and 14-bit mask, default CPU/GPU/RAM; no additional provider or thread. Preserve old profiles and icon.
- Test profile round-trip, headline ordering, full custom mask and foreground/Alt+Tab target reacquisition with mocked Win32. Live DXGI confirmed in v0.9.1 menu; v0.9.2 runtime and kernel/Vulkan validation pending.

## 0.9.1 — Stabilization

- Correct the ETW x64 consumer layout (448 bytes; BufferCallback 400, EventRecordCallback 424). Replace offset-mirroring mocks with typed field checks and add a real SDK ABI compile check to Windows CI.
- Add minimal per-provider session counters for raw events, descriptor matches, target PID matches and stored intervals; report failing ETW stage.
- Read QPC after taking the frame history snapshot; test interleaved event delivery.
- Remove unused core array and duplicate GPU/VRAM aggregate calculations; derive snapshot size from labels.
- Consolidate current instructions. No new runtime dependencies or UI modes; original icon retained. Live Windows ETW verification remains required.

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
