# PROC//SCOPE

**Native hardware telemetry — x86-64 assembly.**

A compact Windows hardware monitor with a cyberbrutalist dashboard, background telemetry and configurable click-through HUD. The application is one native executable: no CRT, .NET, bundled third-party runtime, driver, game injection or network service.

## v0.10.0 — HUD preview (development build)

- MINIMAL is a genuine one-line overlay (360×24 logical pixels), showing estimated present FPS and selectable CPU/GPU. COMPACT has four hardware metrics, ADVANCED six, FULL all twelve, DENSE the same full selection in a compact three-column layout. Choosing additional hardware on MINIMAL switches to COMPACT. Fan and Self WS are removed from the HUD selection only; dashboard readings are retained. Old 40-byte profiles keep their bit identities; retired bits are cleared, empty masks recover to CPU/GPU.
- `FPS~` is a present-cadence estimate, never displayed FPS. Current is the reciprocal of the mean of newest intervals covering about one second (or all available if shorter); AVG is the reciprocal of the mean of the last up to 2048 intervals. 1% LOW and 0.1% LOW are reciprocals of means of slowest ceil(N/100) and ceil(N/1000) intervals, requiring 100 and 1000 samples respectively. The plot still holds 120 intervals. FG is N/A because the providers cannot classify generated frames. No new ETW provider or fake values.
- HUD profile changes autosave to the current account's HKCU only after user input completion, not every paint or slider movement. Save Now is a manual retry. No automatic write on UAC handoff or launch, no automatic capture, disk polling or HUD on launch. Window geometry, last tab and capture-source persistence are not included. A different administrative account has its own HKCU.
- This is a new development build, not a replacement stable RC or a public release. Native visual/ETW/UAC/autosave regression tests on Windows remain pending. The dashboard and Studio composition are still the prior RC layout.

## v0.9.9.1 — RC audit follow-up

The pre-release audit corrected the Win64 unwind boundary of the mouse-coordinate helper. Its calculations and the existing UI are unchanged. Added regression checks, broader real Windows SDK layout assertions, and a native Windows runner for the same assembly/mock suite. The original icon and 40-byte profiles are preserved.

Two clean native builds are byte-identical. Automated checks and a limited unelevated Windows launch/loader/exit smoke test passed; **game ETW, UAC handoff, mixed-DPI visual correctness and long-run accuracy/performance are not validated for this candidate**. See [audit and handback](docs/RC-AUDIT.md). No public release or v1.0 declaration.

## v0.9.9 — Release Candidate (baseline)

- The worker targets a one-second start-to-start period by subtracting elapsed QPC collection/publication time from its interruptible wait. Fractional milliseconds round up. Invalid clocks or collection overruns retain a full one-second wait to avoid catch-up bursts. This is not a real-time scheduling guarantee; history remains sample-count based.
- The 128-slot registry retains identities until capacity is reached. Only non-CPU records absent for 120 consecutive published samples (including an explicit resume gap) and not yet observed in the current collection are eligible for reuse. Reuse resets both histories, metadata, baselines, instrument values and disk temperature cache; the UI resets selection if the selected slot's identity changes. If no eligible record exists, new identities are still rejected and the overflow marker is shown for that collection. No extra snapshot memory, provider or thread.
- Feature freeze for the first release. Existing dashboard, HUD, frame statistics, icon, profiles, security settings and network scope remain unchanged. VPN/WWAN accounting, richer PDH diagnostics, one-line HUD and signing are deferred; see [Windows acceptance](docs/WINDOWS-TEST.md) for release blockers. The candidate is cross-built and mock-tested, **not yet Windows-validated**.

## v0.9.8 — Reliability & UX

- UTF-16 network aliases and DXGI names are converted to bounded UTF-8 metadata without splitting code points, then rendered via `TextOutW`; clipped labels use measured GDI text widths and preserve surrogate pairs. Storage vendor/product descriptors remain ASCII. Temperature uses a Unicode degree sign. English UI, existing fonts, registry record size and HUD profile are preserved. Long metadata still truncates at 95 UTF-8 bytes; glyph availability, shaping and real DPI rendering need Windows tests.
- Main window starts with 1180×940 logical outer dimensions scaled for its monitor and capped to its work area; minimum tracking size similarly scales from 900×700. Existing logical layout fit-down and independent HUD scale remain. Wheel navigation is restricted to the sidebar. A duplicate launch attempts to restore the original window, falling back to the existing message when blocked; a failed elevated handoff remains an error. UIPI is not weakened.
- Network rates use one QPC timestamp per interface table and its frequency, shared by aggregate and per-device rates. Clock failure produces a gap and rebaselines; still physical Ethernet/Wi-Fi only, now labeled explicitly. Worker wait cadence is unchanged.
- PDH arrays use the original 1 MiB buffer until `PDH_MORE_DATA`; one retry after growing to the returned size, capped at 8 MiB. The worker owns the allocation, retains it until replacement or shutdown, and returns missing data for failure/oversize/repeated growth. Existing 32,768-item and 4,096-engine limits remain. No new runtime DLL or thread.
- ETW collision query uses `WNODE_FLAG_TRACED_GUID`; common resource/session errors have short readable labels with numeric codes retained. Studio monitor/transparency labels and section numbering clarified. Old PID-named sessions are not automatically removed; see Windows acceptance.

For v0.9.8, cross-build, mocked Win32 regression tests and PE validation passed. Registry recycling and worker cadence were subsequently addressed in v0.9.9. VPN/WWAN coverage, a true one-line HUD, detailed PDH error reporting and signing remain deferred. Real Windows acceptance remains mandatory. Close older versions before updating.

## v0.9.7 — Hardening

- Embedded `asInvoker` / `PerMonitorV2` manifest; normal monitoring remains unelevated. PE Load Config sets `DependentLoadFlags=0x800` to restrict static DLL search to System32 on supported Windows. Optional NVML retains its existing System32-only loading. Verify actual loader behavior on Windows before treating this as a validated security mitigation.
- One instance per Windows logon session, using a session-local named mutex. A validated elevated restart may wait up to 15 seconds for the previous process to finish cleanup; ordinary duplicate launches report that ProcScope is already running. Same-account UAC handoff is the target; alternate administrator credentials and actual cross-integrity behavior need Windows testing. Cancellation retains the original instance.
- ETW uses a stable name `ProcScope-Frames-Session-<session ID>` and matching deterministic session GUID. On collision, query and compare the GUID before one stop/retry; do not stop a mismatched session. The instance mutex prevents two current-version instances from racing over this name. Older PID-named sessions are not automatically removed.
- Build uses `/brepro`; two clean builds with the same LLVM version/configuration are byte-identical in the tested environment. Verify the EXE hash against the independently published release hash; the ZIP's internal checksum alone is not authentication. No Authenticode signature yet. Use a trusted installation directory, particularly when elevating, and never run a copy received from an untrusted source.
- Existing footer shows live/paused, ETW status and optional disk sensor status. Local shortcuts ignore Ctrl/Alt combinations. No extra panels or mandatory dependencies; icon, HUD presets, sampling and frame statistics unchanged.

Windows verification of loader restrictions, manifest/DPI behavior, UAC handoff and orphan recovery is still pending. Close all older ProcScope versions before updating. Unicode, DPI sizing, PDH capacity, registry reuse and input/UX refinements remain future work. See [Windows acceptance](docs/WINDOWS-TEST.md).

## v0.9.6 — Telemetry Accuracy

The PDH GPU metric remains the busiest observed hardware engine; the HUD labels it GPU ENGINE. The Sensors page replaces the NVML device-count tile with optional NVML GPU utilization and shows driver-reported framebuffer usage in the existing identity line. These are independent measurements with different sampling windows and definitions; NVML index 0 is not automatically matched to DXGI. No substitution, summing or averaging between providers. The GPU detail header displays optional per-adapter PDH Shared Usage separately from dedicated usage/capacity. Missing shared or NVML readings remain N/A. NVML framebuffer reporting is driver-dependent, particularly under WDDM.

RAM rejects inconsistent physical capacity values instead of displaying a valid load beside invalid capacity. Self-monitoring explicitly invalidates each sample before querying the OS. Commit Peak (since system boot) is displayed in the existing RAM capacity header. No new screens, tiles, threads or mandatory dependencies. The frame statistics formula is unchanged: reciprocal of the mean of the slowest ceil(N/100) valid intervals, N >= 100, within the last 512 intervals; not a displayed-FPS metric. Added boundary and failure tests. Actual comparison against Steam/Task Manager/NVML on Windows is pending.

## v0.9.5 — UI Polish

Sensor charts explicitly register Celsius and watts for axes, hover samples and min/avg/peak. Unavailable values remain N/A; history offsets are sample counts, not measured wall-clock time. The temperature scale starts at 100 °C and expands if needed (not a thermal limit); the power scale starts at 50 W and expands in 50 W steps. Footer, topology labels and used/available RAM labels are clarified. Temperature originally used the ANSI GDI path; v0.9.8 uses Unicode. Verify the glyph on Windows. HUD buffering, ETW, elevation, icon and profile format are unchanged.

## Buffered HUD

The live HUD draws into one reusable offscreen GDI bitmap and presents the completed frame with a single BitBlt. Its buffer is independent from Dashboard buffers, recreated only when dimensions change or resources are unavailable, and freed on hide/exit. On allocation failure the paint is skipped rather than exposing a partially drawn frame. Mock tests verify drawing order, 120 repeated paints, resize, failure and cleanup; actual flicker reduction in Windows games has not yet been verified. Sampling and ETW are unchanged.

## On-demand elevation

Start normally. In Overlay Studio press F or click the capture control. If ETW denies access and the process token is not elevated, the control becomes `RESTART AS ADMIN / F`. Click it or press F again to request Windows UAC consent. The same executable restarts with the current profile (including unsaved settings), HUD visibility, and AUTO/KERNEL selection, and starts capture once. No settings are implicitly saved to the registry. Cancelling or failing the launch leaves the original monitor running and the button available for retry. Already-elevated failures remain diagnostic errors, not restart loops. Each new ordinary process may still require a new consent for ETW. No policy changes, persistent elevation, new executable or service.

The v0.9.2 user gameplay screenshots show both DXGI and KERNEL reporting 60 events/s and 16.7 ms in Dark Souls Remastered, matching Steam 60 FPS at those moments. That is not validation of displayed FPS or native Vulkan. The v0.9.3 restart flow is cross-built and mock-tested; actual Windows UAC behavior remains to be checked. The original icon, HUD presets and frame event/statistics logic are retained.

## Run / build

Use the included `ProcScope.exe` on Windows 10/11 x64 (Windows 10 version 1703+ for the DPI APIs). Verify the executable with `Get-FileHash .\ProcScope.exe -Algorithm SHA256` against `SHA256.txt`.

To build from source, install LLVM (`winget install --id LLVM.LLVM --exact`), reopen the terminal and run `./build.ps1`. The script also detects LLVM's standard install directory or accepts `-LLVMPath`. On Linux: `sh build.sh` (clang and lld). No Windows SDK is needed for the production build; the SDK is used only by the independent ABI test.

## Features and interpretation

- CPU: total busy time, model, topology, reported OS clock (not measured effective/boost clock), cache totals, uptime and a clickable matrix of up to 64 observed logical CPUs.
- RAM: load, capacity, available, commit, commit peak, cache, kernel pools, process count. Cache overlaps other memory categories; do not add them together.
- GPU: busiest observed PDH engine overall/per adapter and by class, dedicated and shared usage, DXGI names and capacity where available. Known software adapters excluded. Aggregate sums/maxima come from valid observed registry entries; not vendor GPU utilization. Missing metrics show N/A.
- Disk: individual and aggregate read/write, IOPS, average transfer latency, active time. Optional read-only temperature polling (off by default; may wake disks).
- Network: RX/TX, reported link speeds, interface-lifetime counters, errors and discards.
- Sensors: optional NVIDIA NVML loaded from System32, device index 0 only (not joined to DXGI); temperature, watts, reported clocks, fan target percentage. No NVML required to run.
- Dashboard: 120 nominal one-second samples; gaps represent missing data. Hover main charts for nearest sample and statistics. Mouse interaction is event-driven. The hidden/minimized dashboard releases its large GDI buffers.
- HUD: five presets (including one-line MINIMAL and DENSE), 12 selectable hardware metrics, shared live preview, scale/opacity/position/monitor, changed-input autosave to HKCU and manual Save Now. No automatic startup. HUD is off at launch. Close-to-tray is opt-in. Exclusive fullscreen and anti-cheat compatibility are not guaranteed.

## Controls

| Key | Action |
| --- | --- |
| 0 / Tab / arrows | Overview / navigation |
| Space | Pause / resume |
| S | Sensors |
| D | Toggle disk temperature polling |
| H | Overlay Studio |
| F | Start / stop experimental ETW capture |
| G | AUTO / KERNEL ONLY |
| O or Ctrl+Shift+O | Toggle HUD |
| Ctrl+Shift+B | Hide / restore dashboard |
| Ctrl+Shift+P / K / A | Cycle HUD preset / corner / opacity |

Tray menu provides alternatives for global hotkey conflicts. Exit from the tray to terminate a close-to-tray session. Save Profile preserves the configuration, not active capture or HUD visibility.

## Frame Analyzer — experimental

Capture is explicit opt-in. `AUTO` prefers DXGI PresentStart for one swapchain and falls back to DxgKrnl Present_Info (one thread) after a gap. `G` forces kernel mode. Neither source guarantees displayed FPS, Vulkan/OpenGL compatibility or frame-generation identification. The HUD places estimated present FPS, rolling AVG, 1% and 0.1% lows, mean interval and FG N/A above hardware when capture is active (MINIMAL only shows current). The ring holds 2048 intervals; the plot displays the latest 120, clipped at 33 ms. Source or target change resets history. Loss invalidates readings; restart with F twice. No fabricated zero FPS.

Normal hardware monitoring does not require elevation. If initial capture returns error 5, use the highlighted restart control described above; UAC consent is still required unless the current token already has sufficient permissions. Do not change UAC or system security policy. Maximize Studio, press F, leave AUTO enabled, focus a DirectX game for 20–30 seconds, then return directly to ProcScope. The PID is retained when ProcScope itself is foreground. Capture diagnostic rows show cumulative session counters while unpaused:

`DX / K: RAW / TYPE / PID / INTERVALS`

RAW = provider delivered; TYPE = expected descriptor; PID = matched target; INTERVALS = written history samples. These are event counters, not FPS, and may be read at slightly different instants. They reset on F restart, not on target/source change. Provider return codes are shown separately. Diagnostics require at least 810 logical pixels of height. ETW stage numbers for startup/consumer errors: 0 QPC/session identity, 1 StartTrace, 2 OpenTrace, 3 EnableTraceEx2, 4 CreateThread, 5 ProcessTrace. 0 on successful start. See [Windows validation](docs/WINDOWS-TEST.md) for the acceptance test.

## Development

- `src/`: production assembly. `imports/`: system DLL export definitions. `resources/`: original v0.7 icon and generator.
- `tests/run_linux.py`: compiles the actual assembly into a Linux test executable using Win64 ABI mocks.
- `tests/run_windows.ps1`: runs the same assembly and mocks on Windows using existing LLVM, MSVC/SDK and Git for Windows' libiconv (test-only). Paths can be overridden with its parameters; it does not install tools or change execution policy.
- `tests/verify_asm.py`: rejects direct calls into another function's unwind region.
- `tests/etw_abi.c`: independent real SDK structure checks (Windows x64 CI); portable layout model also tested on Linux.
- `tests/verify_pe.py`: PE32+ subsystem, import allowlist, ASLR/NX and icon checks.

Run `python3 tests/verify_asm.py`, `python3 tests/run_linux.py` (or `.\tests\run_windows.ps1` on Windows) and `python3 tests/verify_pe.py ProcScope.exe` after building. These do not prove actual Windows event delivery, rendered output or game overhead. See [architecture](docs/ARCHITECTURE.md), [validation results](docs/VALIDATION.txt), [Russian quick start](docs/README.ru.md), and [changelog](CHANGELOG.md).

MIT license. See CONTRIBUTING.md and SECURITY.md.
