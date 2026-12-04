# Architecture

ProcScope is written in Intel-syntax x86-64 assembly using the Windows x64 ABI and SEH unwind metadata. LLVM is a build-time requirement; the application has no CRT or bundled runtime. The native PE imports Windows system DLLs. Optional NVIDIA NVML is resolved dynamically from System32.

## Ownership and execution

- `main.s`, `lifecycle.inc`, `elevation.inc`: process entry, window dispatch, instance ownership and optional elevation.
- `worker.inc`, `telemetry.inc`, `registry.inc`: worker lifetime, hardware polling, bounded device registry and snapshot publication.
- `hardware.inc`, `topology.inc`, `instrument.inc`, `sensors.inc`: device metadata, CPU topology, supplemental counters and optional sensors.
- `ui.inc`, `explorer.inc`, `inspection.inc`, `sensor_ui.inc`, `unicode.inc`, `window_layout.inc`: dashboard rendering, navigation, graph inspection and DPI/Unicode handling.
- `background.inc`, `studio.inc`, `app_state.inc`: tray, HUD, configuration and window placement.
- `frames.inc`: opt-in ETW consumer and frame interval statistics.
- `data.inc`, `loadcfg.s`: shared constants/storage and PE loader configuration.

The hardware worker owns its provider handles, live counters, baselines and histories. It publishes a contiguous snapshot under an exclusive SRW lock. The UI thread attempts a non-blocking copy, then renders independently; no drawing or provider queries take place while holding the shared snapshot lock. The worker waits for the remaining part of a one-second QPC budget; a failed clock or an overrun uses a full interruptible one-second wait, without a catch-up loop. Pause/resume resets rate baselines and inserts a gap.

The UI thread owns the windows, fonts, GDI bitmaps, profiles and navigation. The separate ETW consumer thread exists only during frame capture. A second SRW lock protects the frame history and target state.

## Device registry and measurements

The device registry is bounded at 128 records of 1216 bytes. A record contains a kind, session identity, display name, two current channels and their 120-entry histories, baselines and metadata. Processor keys use group/index, disks use numeric PDH instances, adapters use LUID/node and network interfaces use LUID. Signed `-1` denotes missing data. At capacity, a non-CPU slot that has been absent for at least 120 published samples and is not currently observed may be reused. Reuse clears histories, metadata and sensor cache; a selected slot whose identity changes returns to Overview.

CPU topology is collected once using `GetLogicalProcessorInformationEx`; the active logical CPU count is independent of the number of observed PDH instances. CPU load uses system time deltas. Reported current/maximum clocks are OS values, not effective clock measurements. Supplemental memory information comes from `K32GetPerformanceInfo`; its page counts are converted using the returned page size. Self CPU is normalized to the total active logical CPU capacity; working set and private commit measure different properties.

PDH GPU engine data is grouped by physical engine and adapter; the displayed load is the busiest observed engine, not vendor GPU utilization. Dedicated and shared memory are kept separate. Known software adapters are excluded. The PDH array buffer starts at 1 MiB and can grow to at most 8 MiB; failed allocation/retry produces missing data. Disk IOPS, latency and active time come from optional PDH counters. Network byte deltas use one QPC timestamp per interface table, cover hardware Ethernet/Wi-Fi, and require a valid baseline.

Optional NVML readings refer to device index 0, with no automatic NVML/DXGI join. Temperature and power have their own history and units. Disk temperature polling is opt-in and uses bounded, read-only storage queries with cached readings; it can wake sleeping drives.

## Rendering and configuration

The dashboard uses a common navigation model with static pages and dynamic device identities. Sensors and Overlay Studio remain pinned below the independently scrolling device list. CPU matrix selection and chart inspection refer to the current immutable UI snapshot. Graphs split lines and fills at missing samples; min/mean/peak exclude missing values. History labels are nominal sample ages, not exact timestamps.

The dashboard caches its base bitmap and lazily allocates a second composition bitmap for mouse hover overlays. A hover redraw does not collect telemetry. Hidden/minimized windows release their large buffers. The HUD is a separate non-activating, click-through layered HWND with its own reusable bitmap; it shares drawing and dimensions with the Studio preview. Four presets and a selectable metric mask determine its layout. No game process is injected into.

Per-monitor DPI awareness and `WM_DPICHANGED` control physical window dimensions and logical rendering coordinates. Small windows can scale down to preserve layout. UTF-16 names from the system are retained as bounded UTF-8 in registry records, converted to UTF-16 for GDI output, and clipped at scalar boundaries. Font coverage and complex text shaping depend on Windows.

`HKCU\Software\ProcScope` stores validated HUD profile V2 (40 bytes, with read fallback to V1) and AppStateV1 (32 bytes). Changed configuration is saved at completed user actions, not during telemetry ticks. The app state saves normal window placement, maximized state, static page and ETW source policy. Dynamic device selection, capture, target pin, HUD visibility and disk sensor polling remain session state. No autostart registration is created.

## Frame capture

`AUTO` prefers DXGI PresentStart events for a selected swapchain and can fall back to DxgKrnl Present_Info events for a selected thread. The forced kernel mode uses the latter source. Provider, event descriptor, payload and target identity are checked before accepting events. The consumer stores a bounded 2048-interval ring using QPC timestamps. The UI copies a consistent ring before calculating statistics. AVG uses the available history; 1% and 0.1% Low use the reciprocal mean of the slowest rounded-up subset, after 100 or 1000 intervals respectively. A source/target change resets history; stale or lost capture invalidates the readings. The plot shows the latest 120 intervals with a 33 ms display clip. These are Present statistics, not scanout or generated-frame counts.

The session-local instance mutex prevents normal duplicate instances. The ETW session has a stable name/GUID associated with the Windows session; on name collision, recovery is bounded and checks the expected GUID before attempting to stop the prior session. No unrelated or legacy PID-named sessions are automatically removed.

Capture first attempts to run without elevation. If access is denied, explicit user retry may invoke the same executable through `ShellExecuteW(runas)`. The validated command-line payload carries HUD profile and session flags to the new instance. The elevated child can wait up to 15 seconds for instance ownership. Cancellation leaves the original process running. Cross-account elevation may use a different HKCU profile.

## Build and verification

The executable embeds an `asInvoker` / `PerMonitorV2` manifest, uses ASLR/NX and a System32-dependent-load flag. The build links with `/brepro` and uses the checked-in icon/manifest resource. `python resources/make_icon.py --resources-only` refreshes that resource without changing the icon. These settings do not authenticate an unsigned binary. Use trusted release downloads and verify hashes.

The regression suite executes production assembly routines against mock Win32 calls. The SDK layout test, direct-call unwind checker and PE verifier cover distinct contracts. See [testing](TESTING.md) for live runtime checks; automated tests do not replace them.
