# PROC//SCOPE

**Native hardware telemetry — x86-64 assembly.**

ProcScope is a compact cyberbrutalist Windows hardware monitor. It collects local system metrics and maintains independent device histories in a single executable. The production application is Intel-syntax assembly with direct system DLL imports; there is no CRT, .NET, bundled third-party runtime, driver or network service.

## v0.4.0 — CPU topology & hardware detail

One persistent hardware sidebar connects Overview, processor, memory and individual physical disk, network and GPU pages. No legacy overview/explorer toggle remains. Click a card to open the corresponding detail page. The GPU overview combines utilization and dedicated memory in one module with independent scales. A battery page is present only when a valid charge sample is available; AC status remains in the sidebar.

- CPU: total utilization, CPUID model, observed counters versus active Windows logical processors, physical cores, active SMT, sockets, NUMA nodes, processor groups, total L1/L2/L3 cache sizes, system uptime and reported current/max MHz. Numerically sorted clickable matrix (up to 64 observed logical processors) with individual mini-charts when space permits.
- Memory: physical load, used/total/available capacity, capacity bar, commit total/limit, system cache, paged/nonpaged pools and system process count.
- Graphics: busiest observed engine and dedicated usage per adapter/node; names and capacity matched through DXGI where available. Known software adapters are excluded from the visible hardware list and aggregate GPU metrics. Unclassified adapters are retained.
- Storage: aggregate and independent disk read/write rate histories; optional product labels.
- Network: aggregate and independent hardware Ethernet/Wi-Fi RX/TX histories by LUID.
- Power: battery charge where available and AC status.

The UI uses a dark high-contrast palette, proportional display typography and monospace metadata, filled history graphs, rounded rate scales in detail views, responsive logical layout, and per-monitor DPI-aware rendering with fit-down for small windows. The native Windows caption retains system controls and snapping. History is 120 samples, nominally one second apart; provider work adds to the interval. Missing readings appear as N/A or gaps, not fabricated zeroes.

Topology is queried once at startup through `GetLogicalProcessorInformationEx(RelationAll)`; cache sizes are aggregate KiB, including separate instruction/data caches. Zero cache size means not reported. SMT `INACTIVE` means no observed core has multiple active threads; it does not establish whether the CPU supports SMT. `CallNtPowerInformation(ProcessorInformation)` provides the mean reported current MHz and maximum reported MaxMhz on supported single-group systems with at most 64 active logical processors. This is not measured effective clock, boost frequency or a promise of real-time precision. `K32GetPerformanceInfo` provides the additional memory/system counters. System cache overlaps available and in-use categories; these metrics must not be summed. Failed queries show N/A or an explicit topology-unavailable state. Sidebar disk/network values are the sum of both channels only when both are valid. Detailed rate and capacity axes use unit-bearing labels, and shared percentage graphs display numeric ticks.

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

## Linux cross-build and verification

```sh
sh build.sh
python3 tests/run_linux.py
python3 tests/verify_pe.py ProcScope.exe
```

The C code in `tests/` is a test harness only. CI cross-builds and executes the actual assembly procedures with Microsoft ABI mocks. It does not execute the Windows GUI. v0.4.0 was cross-built and tested in this way; live Windows rendering, DPI and counter accuracy remain unverified for this release. See [Windows checklist](docs/WINDOWS-TEST.md).

## Source

- `src/main.s`: window, message loop, input and DPI notifications
- `src/telemetry.inc`, `src/registry.inc`, `src/hardware.inc`, `src/worker.inc`: provider and snapshot engine
- `src/topology.inc`: bounded Win64 topology parser and live frequency/memory queries
- `src/ui.inc`: shared GDI primitives, fonts, graphs, cards and DPI mapping
- `src/explorer.inc`: unified sidebar, overview layout, CPU matrix, detail layouts
- `src/data.inc`: bounded state, descriptors, theme strings
- `imports/`: system DLL import definitions

See [Architecture](docs/ARCHITECTURE.md), [Russian documentation](docs/README.ru.md), and [Changelog](CHANGELOG.md). MIT license (confirm attribution before public distribution).

## Limits

Experimental release. Registry holds 128 session identities; CPU history is limited to 64 observed logical processors. A CPU count mismatch indicates incomplete counters or a topology/configuration difference, not a diagnosis. Device IDs are session-local; PDH disk identifiers do not guarantee stable physical identity across reconfiguration. Hardware APIs may be incomplete on some drivers. GPU classification is available only for matched DXGI adapters. ASCII metadata fallback, no per-process list, temperatures, detailed engine breakdown, custom caption, tray or measured resource overhead yet. Topology refresh requires restart; topology buffers are bounded to 128 KiB, and frequency is unavailable for unsupported/multiple processor groups. DPI and GDI geometry are tested with mocks, not real display hardware. Mini-chart rendering cost has not been measured.
