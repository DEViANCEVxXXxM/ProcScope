# PROC//SCOPE

**Native hardware telemetry — x86-64 assembly.**

A compact Windows hardware monitor with a cyberbrutalist dashboard, background telemetry and configurable click-through HUD. The application is one native executable: no CRT, .NET, bundled third-party runtime, driver, game injection or network service.

[Русская версия](docs/README.ru.md) · [Architecture](docs/ARCHITECTURE.md) · [License](LICENSE)

## Download and run

Download `ProcScope-v1.0.0-windows-x64.zip` from the repository's **Releases** page, extract it, and run `ProcScope.exe`. Requires Windows 10 version 1703 or later, or Windows 11, on x64. No installation or additional runtime is required. The executable is unsigned; compare `Get-FileHash .\ProcScope.exe -Algorithm SHA256` with the SHA-256 published with the release. Windows may request a security scan.

Start normally; elevation is only offered if opt-in frame capture needs it. Exit an earlier instance, including the tray icon, before updating.

## Build from source

Install LLVM (`winget install --id LLVM.LLVM --exact`), reopen the terminal and run `./build.ps1`. The script detects LLVM's standard install directory or accepts `-LLVMPath`. On Linux, use `sh build.sh` with clang and lld. The output is `ProcScope.exe` in the repository root. No Windows SDK is required for production builds; the SDK is used for independent ABI tests. Clean builds with the same toolchain and inputs use `/brepro` for reproducibility.

## Features and interpretation

- CPU: total busy time, model, topology, reported OS clock (not measured effective/boost clock), cache totals, uptime and a clickable matrix of up to 64 observed logical CPUs.
- RAM: load, capacity, available, commit, commit peak, cache, kernel pools, process count. Cache overlaps other memory categories; do not add them together.
- GPU: busiest observed PDH engine overall/per adapter and by class, dedicated and shared usage, DXGI names and capacity where available. Known software adapters excluded. Aggregate sums/maxima come from valid observed registry entries; not vendor GPU utilization. Missing metrics show N/A.
- Disk: individual and aggregate read/write, IOPS, average transfer latency, active time. Optional read-only temperature polling (off by default; may wake disks).
- Network: RX/TX, reported link speeds, interface-lifetime counters, errors and discards for observed hardware Ethernet/Wi-Fi interfaces. VPN and WWAN are outside scope.
- Sensors: optional NVIDIA NVML loaded from System32, device index 0 only (not joined to DXGI); temperature, watts, reported clocks, fan target percentage. No NVML required to run.
- Dashboard: 120 nominal one-second samples; gaps represent missing data. Hover main charts for nearest sample and statistics. Mouse interaction is event-driven. The hidden/minimized dashboard releases its large GDI buffers.
- HUD: four flat presets (including one-line MINIMAL), 12 selectable hardware metrics, shared live preview, scale/opacity/position/monitor, changed-input autosave to HKCU and manual Save Now. Main window placement, maximization, last permanent page and AUTO/KERNEL policy are saved separately. No automatic startup. Capture, disk polling and HUD are off at launch. Close-to-tray is opt-in. Exclusive fullscreen and anti-cheat compatibility are not guaranteed.

## Controls

| Key | Action |
| --- | --- |
| 0 / Tab / arrows | Overview / navigation |
| Space | Pause / resume |
| S | Sensors |
| D | Toggle disk temperature polling |
| H | Overlay Studio |
| F | Start / stop opt-in ETW capture |
| G | AUTO / KERNEL ONLY |
| O or Ctrl+Shift+O | Toggle HUD |
| Ctrl+Shift+B | Hide / restore dashboard |
| Ctrl+Shift+P / K / A | Cycle HUD preset / corner / opacity |
| Ctrl+Shift+L | Lock / release current valid frame target |

Tray menu provides alternatives for global hotkey conflicts. Exit from the tray to terminate a close-to-tray session. Autosave / Save Now preserves the configuration, not active capture or HUD visibility.

## Frame Analyzer — Present cadence

Capture is explicit opt-in. `AUTO` prefers DXGI PresentStart for one swapchain and falls back to DxgKrnl Present_Info (one thread) after a gap. `G` forces kernel mode. Neither source guarantees displayed FPS, Vulkan/OpenGL compatibility or frame-generation identification. The HUD places estimated Present FPS (`FPS~`), rolling AVG, 1% and 0.1% lows above hardware when capture is active (MINIMAL only shows current). Advanced/Full also show the mean frame interval and timing plot. AVG uses the available ring history. The low statistics are reciprocals of the mean slowest ceil(N/100) or ceil(N/1000) intervals, with minimum counts 100 and 1000. The ring holds 2048 intervals; the plot displays the latest 120, clipped at 33 ms. Source or target change resets history. Loss invalidates readings; restart with F twice. No fabricated zero FPS.

Normal hardware monitoring does not require elevation. If initial capture returns error 5, click the highlighted RESTART AS ADMIN control or press F again; UAC consent is still required unless the current token already has sufficient permissions. Do not change UAC or system security policy. Maximize Studio, press F, leave AUTO enabled, focus a DirectX game for 20–30 seconds, then return directly to ProcScope. The PID is retained when ProcScope itself is foreground. Capture diagnostic rows show cumulative session counters while unpaused:

`DX / K: RAW / TYPE / PID / INTERVALS`

RAW = provider delivered; TYPE = expected descriptor; PID = matched target; INTERVALS = written history samples. These are event counters, not FPS, and may be read at slightly different instants. They reset on F restart, not on target/source change. Provider return codes are shown separately. Diagnostics require at least 810 logical pixels of height. ETW stage numbers for startup/consumer errors: 0 QPC/session identity, 1 StartTrace, 2 OpenTrace, 3 EnableTraceEx2, 4 CreateThread, 5 ProcessTrace. 0 on successful start. See [testing guide](docs/TESTING.md) for runtime checks.

## Development

- `src/`: production assembly. `imports/`: system DLL export definitions. `resources/`: native icon and resource generator.
- `tests/run_linux.py`: compiles the actual assembly into a Linux test executable using Win64 ABI mocks.
- `tests/run_windows.ps1`: runs the same assembly and mocks on Windows using existing LLVM, MSVC/SDK and Git for Windows' libiconv (test-only). Paths can be overridden with its parameters; it does not install tools or change execution policy.
- `tests/verify_asm.py`: rejects direct calls into another function's unwind region.
- `tests/etw_abi.c`: independent real SDK structure checks (Windows x64 CI); portable layout model also tested on Linux.
- `tests/verify_pe.py`: PE32+ subsystem, import allowlist, ASLR/NX and icon checks.

Run `python3 tests/verify_asm.py`, `python3 tests/run_linux.py` (or `.\tests\run_windows.ps1` on Windows) and `python3 tests/verify_pe.py ProcScope.exe` after building. These do not prove actual Windows event delivery, rendered output or game overhead. See [architecture](docs/ARCHITECTURE.md), [testing guide](docs/TESTING.md), [Russian quick start](docs/README.ru.md), and [changelog](CHANGELOG.md).

## Compatibility and limitations

The frame counter measures Present cadence, not display scanout. Display FPS and frame generation are not supported. Optional NVML sensors are limited to device index 0; no automatic DXGI/NVML identity mapping is performed. Disk temperature polling may wake sleeping drives. Windowed and borderless modes are the intended HUD targets. Exclusive fullscreen, anti-cheat, other graphics APIs, mixed-DPI setups and all hardware combinations are not guaranteed.

Automated assembly/ABI/PE checks and bounded Windows smoke/resource tests were completed during development. Full game/ETW/UAC, loader, extended soak and hardware accuracy testing of the release executable remain incomplete. The application is provided as-is; report reproducible issues with the exact version and Windows build.

MIT license. See [Contributing](CONTRIBUTING.md) and [Security](SECURITY.md).
