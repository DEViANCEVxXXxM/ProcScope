# PROC//SCOPE

**Native hardware telemetry — x86-64 assembly.**

ProcScope is a compact cyberbrutalist Windows hardware monitor. It collects local system metrics and maintains independent device histories in a single executable. The production application is Intel-syntax assembly with direct system DLL imports; there is no CRT, .NET, bundled third-party runtime, driver or network service.

## v0.6.0 — Sensor & Background Preview

One persistent hardware sidebar connects Overview, processor, memory and individual physical disk, network and GPU pages. No legacy overview/explorer toggle remains. Click a card to open the corresponding detail page. The GPU overview combines utilization and dedicated memory in one module with independent scales. A battery page is present only when a valid charge sample is available; AC status remains in the sidebar.

- CPU: total utilization, CPUID model, observed counters versus active Windows logical processors, physical cores, active SMT, sockets, NUMA nodes, processor groups, total L1/L2/L3 cache sizes, system uptime and reported current/max MHz. Numerically sorted clickable matrix (up to 64 observed logical processors) with individual mini-charts when space permits.
- Memory: physical load, used/total/available capacity, capacity bar, commit total/limit, system cache, paged/nonpaged pools and system process count.
- Graphics: busiest observed engine and dedicated usage per adapter/node; names and capacity matched through DXGI where available. Known software adapters are excluded from the visible hardware list and aggregate GPU metrics. Unclassified adapters are retained. The GPU detail page additionally shows the busiest observed engine by type (3D, Compute, Copy, Encode, Decode, Other); an unobserved type is N/A, not 0.
- Storage: aggregate and independent disk read/write histories; optional product labels, current transfers/sec (IOPS), average transfer latency in microseconds and active time (100 minus idle percent) from optional PDH counters.
- Network: aggregate and independent hardware Ethernet/Wi-Fi RX/TX histories by LUID, reported RX/TX link rates in decimal Mb/s, interface-lifetime received/transmitted MiB, errors and discards. The totals are interface counters, not ProcScope session totals.
- Power: battery charge where available and AC status.
- Self-monitoring: footer shows process CPU as percentage of total active logical-CPU capacity (0.01% resolution), working set and private commit in MiB. These are interval measurements, not benchmarks. First or failed samples show N/A.

The UI uses a dark high-contrast palette, proportional display typography and monospace metadata, filled history graphs, rounded rate scales in detail views, responsive logical layout, and per-monitor DPI-aware rendering with fit-down for small windows. The native Windows caption retains system controls and snapping. The CPU topology uses four compact instrument tiles. Memory uses two or three columns depending on width; at 1450 logical pixels the individual GPU, disk and network plots switch to side-by-side comparison. History is 120 samples, nominally one second apart; provider work adds to the interval. Missing readings appear as N/A or gaps, not fabricated zeroes. Main plots support mouse crosshairs and a nearest-sample tooltip where there is room. Detail channels show valid-sample minimum, integer mean and peak; the tooltip age is measured in sample ticks, not exact seconds. Overlaid overview I/O plots show both values in the tooltip. Mini-charts are not hover-inspectable. Mouse motion is event-driven (WM_MOUSEMOVE / WM_MOUSELEAVE), independent of the 250 ms snapshot check. The base frame is cached and rebuilt only on changed telemetry, navigation, pause, size or DPI changes. A reusable, lazily allocated composition bitmap presents the hover overlay without redrawing all panels. The vertical cursor follows logical mouse X; values still use the nearest sample. This adds persistent GDI bitmap memory proportional to window area; actual latency, frame rate and memory overhead require Windows measurement.

Topology is queried once at startup through `GetLogicalProcessorInformationEx(RelationAll)`; cache sizes are aggregate KiB, including separate instruction/data caches. Zero cache size means not reported. SMT `INACTIVE` means no observed core has multiple active threads; it does not establish whether the CPU supports SMT. `CallNtPowerInformation(ProcessorInformation)` provides the mean reported current MHz and maximum reported MaxMhz on supported single-group systems with at most 64 active logical processors. This is not measured effective clock, boost frequency or a promise of real-time precision. `K32GetPerformanceInfo` provides the additional memory/system counters. System cache overlaps available and in-use categories; these metrics must not be summed. Failed queries show N/A or an explicit topology-unavailable state. Sidebar disk/network values are the sum of both channels only when both are valid. Detailed rate and capacity axes use unit-bearing labels, and shared percentage graphs display numeric ticks.


### New: sensors, background mode and hardware HUD

Press **S** to open the Sensors page. The worker attempts to load NVIDIA `nvml.dll` using `LOAD_LIBRARY_SEARCH_SYSTEM32`; no DLL is bundled, and a missing library does not affect existing telemetry. The provider displays the NVML device count and sensor values for **NVIDIA index 0**, separately from the DXGI list. Temperature, power (whole watts), reported graphics/memory MHz and fan target percentage are queried independently. Unsupported values show N/A; fan percentage is not RPM. A driver installed only in the legacy NVSMI directory is not discovered by this preview. No vendor settings are changed. The library is unloaded during worker shutdown.

Disk temperature is **off by default**. Press **D** in the dashboard to opt in/out. A read-only `IOCTL_STORAGE_QUERY_PROPERTY` query for `StorageDeviceTemperatureProperty` (52) is issued at activation and then nominally every 15 samples for observed physical-disk records. The temperature at index 0 is displayed on each disk page; the driver may expose a composite reading. Unsupported, truncated, negative or out-of-range data is N/A. Polling may wake sleeping disks. This is not SMART health or a full sensor inventory.

A tray icon provides a menu for showing/hiding the dashboard, toggling HUD, cycling its preset, corner and opacity, and exiting the process. Double-click the icon to restore the dashboard. Closing the main window still **exits** the program, rather than silently leaving it running. A hidden or minimized dashboard is not invalidated on each sample, but the worker continues and the HUD can update. If the tray cannot be registered, hiding the dashboard is refused; global shortcut conflicts can be bypassed using the tray menu or O in the dashboard. No startup registration or settings persistence is implemented.

The hardware HUD is a separate click-through, non-activating, layered topmost window. It uses the same UI-owned snapshot, not a second polling worker. It has four presets (CPU/GPU; plus RAM/VRAM; plus NVIDIA sensors; plus disk/network/self memory), four corners and three opacity modes (opaque, translucent, background color-key). It opens on the foreground window's monitor at activation; the tray menu may use the dashboard's monitor instead. Toggle the HUD off/on to reposition after changing monitor. A visible HUD repaints when a snapshot or preset changes. Borderless/windowed game compatibility, actual click-through, DWM latency and performance impact require Windows testing; exclusive fullscreen and anti-cheat compatibility are **not guaranteed**. No game hooks, DLL injection, game memory access, driver or FPS estimates are implemented.

| Input | Action |
| --- | --- |
| S | Sensors page |
| D | Toggle disk temperature polling (session only) |
| O | Toggle hardware HUD when dashboard has focus |
| Ctrl+Shift+O | Global HUD toggle |
| Ctrl+Shift+B | Show / hide dashboard (requires tray to hide) |
| Ctrl+Shift+P | Cycle HUD preset |
| Ctrl+Shift+K | Cycle corner |
| Ctrl+Shift+A | Cycle opacity (including no background) |

## Run / build

Target Windows 10 version 1703 or later / Windows 11 x64. Extract this single package. Run `ProcScope.exe` or build from the included source using LLVM (`clang`, `lld-link`). No Windows SDK or CRT is needed to build.

```powershell
Get-FileHash .\ProcScope.exe -Algorithm SHA256
.\build.ps1
.\ProcScope.exe
```

The provided `SHA256.txt` is for the bundled executable, not a local rebuild. The executable is unsigned. The script detects LLVM in PATH, the standard Program Files directory, or `-LLVMPath`.

| Input | Action |
| --- | --- |
| 0 / Home | Overview |
| 1 | CPU matrix |
| 2 / 3 / 4 | First available disk / network / GPU |
| Mouse | Select sidebar entry, overview card, or CPU tile (click selected tile again to return to total CPU) |
| Up / Down, Tab, mouse wheel | Navigate device entries |
| PgUp / PgDn | Move a visible page |
| Space | Pause / resume collection |
| Hover over a main graph | Inspect the closest history sample; available while paused |

## Linux cross-build and verification

```sh
sh build.sh
python3 tests/run_linux.py
python3 tests/verify_pe.py ProcScope.exe
```

The C code in `tests/` is a test harness only. CI cross-builds and executes the actual assembly procedures with Microsoft ABI mocks. It does not execute the Windows GUI. v0.6.0 was cross-built and tested in this way; live Windows rendering, DPI and counter accuracy remain unverified for this release. See [Windows checklist](docs/WINDOWS-TEST.md).

## Source

- `src/main.s`: window, message loop, input and DPI notifications
- `src/sensors.inc`: optional read-only NVML and storage temperature provider
- `src/sensor_ui.inc`: sensor page in the unified navigation
- `src/background.inc`: tray lifecycle, global shortcuts and independent layered HUD
- `src/telemetry.inc`, `src/registry.inc`, `src/hardware.inc`, `src/worker.inc`: provider and snapshot engine
- `src/topology.inc`: bounded Win64 topology parser and live frequency/memory queries
- `src/instrument.inc`: self CPU/memory, additional disk/network metrics, GPU engine classes, history statistics
- `src/inspection.inc`: summary tiles, graph inspection and self-monitoring footer
- `src/ui.inc`: shared GDI primitives, fonts, graphs, cards and DPI mapping
- `src/explorer.inc`: unified sidebar, overview layout, CPU matrix, detail layouts
- `src/data.inc`: bounded state, descriptors, theme strings
- `imports/`: system DLL import definitions

See [Architecture](docs/ARCHITECTURE.md), [Russian documentation](docs/README.ru.md), and [Changelog](CHANGELOG.md). MIT license (confirm attribution before public distribution).

## Limits

Experimental release. Registry holds 128 session identities; CPU history is limited to 64 observed logical processors. A CPU count mismatch indicates incomplete counters or a topology/configuration difference, not a diagnosis. Device IDs are session-local; PDH disk identifiers do not guarantee stable physical identity across reconfiguration. Hardware APIs may be incomplete on some drivers. GPU classification is available only for matched DXGI adapters. ASCII metadata fallback, no per-process list, CPU/AMD/Intel GPU temperature providers, separate engine histories, shared GPU memory, SMART, disk capacity/health or custom caption. The HUD has no FPS/frame-time data, fixed physical-pixel dimensions, and no saved settings or automatic startup. NVML currently observes NVIDIA index 0 separately from DXGI; no multi-GPU mapping is inferred. Disk temperature polling is opt-in and driver-dependent. Engine classes and additional disk/network metrics are current samples, not additional history channels. The self-monitor measures CPU and memory but has not been benchmarked on real Windows. Topology refresh requires restart; topology buffers are bounded to 128 KiB, and frequency is unavailable for unsupported/multiple processor groups. DPI and GDI geometry are tested with mocks, not real display hardware. Mini-chart rendering cost has not been measured.

## Metric references

- [GetProcessTimes](https://learn.microsoft.com/windows/win32/api/processthreadsapi/nf-processthreadsapi-getprocesstimes) and [GetProcessMemoryInfo](https://learn.microsoft.com/windows/win32/api/psapi/nf-psapi-getprocessmemoryinfo) for self-monitoring.
- [MIB_IF_ROW2](https://learn.microsoft.com/windows/win32/api/netioapi/ns-netioapi-mib_if_row2) for network metadata.
- [Physical disk performance counters](https://learn.microsoft.com/windows-server/storage/storage-spaces/performance-history-for-drives) for disk instrumentation.

- [NVIDIA NVML API reference](https://docs.nvidia.com/deploy/nvml-api/latest/nvml-api-reference.html) and [device queries](https://docs.nvidia.com/deploy/nvml-api/latest/api/group__nvmlDeviceQueries.html).
- [Windows storage temperature descriptor](https://learn.microsoft.com/windows/win32/api/winioctl/ns-winioctl-storage_temperature_data_descriptor).
- [Windows layered windows](https://learn.microsoft.com/windows/win32/winmsg/window-features) and [Shell_NotifyIcon](https://learn.microsoft.com/windows/win32/api/shellapi/nf-shellapi-shell_notifyicona).
