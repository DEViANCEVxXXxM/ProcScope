# PROC//SCOPE

**Native system telemetry. Built in x86-64 assembly.**

![Windows x64](https://img.shields.io/badge/platform-Windows%20x64-202529?style=flat-square)
![Assembly](https://img.shields.io/badge/language-x86--64%20Assembly-bdff5b?style=flat-square)
![Status](https://img.shields.io/badge/status-0.1.0%20experimental-ffa43c?style=flat-square)

![ProcScope dashboard design concept, with illustrative data](docs/dashboard-concept.svg)

*Design concept with illustrative values, not a screenshot of the executable.*

ProcScope is a small, experimental Windows system monitor with a cyberbrutalist interface: hard-edged panels, high-contrast typography and live history graphs. The application is written in Intel-syntax x86-64 assembly, assembled with LLVM and linked directly against Windows system DLLs. There is no C/C++ runtime, .NET, third-party runtime library, driver, installer or background service.

[Русская документация](docs/README.ru.md) · [Architecture](docs/ARCHITECTURE.md) · [Changelog](CHANGELOG.md)

## Current capabilities

| Subsystem | v0.1.0 |
| --- | --- |
| CPU | Aggregate busy percentage via `GetSystemTimes` |
| Memory | Physical memory load via `GlobalMemoryStatusEx` |
| Storage | Aggregate physical disk read/write throughput via PDH |
| Network | Aggregate receive/transmit throughput of active hardware Ethernet/Wi-Fi interfaces |
| Power | Battery charge, where available |
| GPU / VRAM | Reserved panel, no telemetry yet |
| Processes / sensors | Planned, not implemented |

- Approximately one sample per second, with a 120-sample rolling history.
- Shared auto-scaled axes for read/write and RX/TX; fixed 0–100% axes for percentage metrics.
- Missing samples are displayed as `N/A`, not zero, and produce gaps in history.
- Space pauses or resumes sampling. The dashboard can be resized.
- Local-only operation; the application does not make network requests or require administrator rights by design.

## Download and run

Target: Windows 10/11 x64. Download the Windows ZIP from the repository's **Releases** section once a release has been published, extract it, and run `ProcScope.exe`. Alternatively, build from source below. No installation is needed. The executable is unsigned and may trigger Windows reputation warnings. Do not bypass warnings for downloads you do not trust; verify the checksum and source or build locally.

This is an **experimental pre-release**, not a validated production monitor. The packaged EXE has been cross-built and statically inspected; Windows runtime behavior has not yet been verified. See [known limitations](#known-limitations).

## Build from source

Install [LLVM](https://github.com/llvm/llvm-project/releases) with `clang` and `lld-link` on PATH. The original cross-build used LLVM 17. No Windows SDK import libraries or CRT are required; the build scripts create import libraries from the supplied `.def` files.

Windows (PowerShell, from the repository root):

```powershell
.\build.ps1
```

If your local execution policy blocks the script, review its contents before choosing a process-scoped policy or build it manually.

Linux (x86-64, cross-build):

```sh
sh build.sh
python3 tests/run_linux.py
python3 tests/verify_pe.py ProcScope.exe
```

Output: `ProcScope.exe` in the repository root. Python 3 and a Linux C toolchain are needed only for tests; C is used for API mocks, not for the application. CI runs the Linux cross-build, telemetry tests and PE inspection.

## Project layout

```text
src/main.s          Win32 lifecycle and scheduling
src/telemetry.inc   Sampling and provider routines
src/data.inc        Metric slots, history and descriptors
src/ui.inc          GDI panels and graph rendering
imports/            Windows DLL export definitions
tests/             Linux mock tests and PE validation
docs/              Architecture, Russian notes, visual concept
.github/            CI and issue templates
```

## Known limitations

- Windows GUI, live API behavior, DPI scaling and runtime resource consumption have not been measured or verified. High-DPI awareness and Unicode UI are not implemented.
- Sampling currently runs in the UI thread; slow APIs can stall rendering. GDI backbuffers are allocated during painting.
- CPU totals can be limited to the current processor group on systems with more than 64 logical processors.
- Disk and network metrics are aggregates; VPN/virtual interfaces are not separately included. Network baseline resets use interface count and an XOR of LUIDs; individual adapter resets are not fully handled.
- Rates are integer KiB/s; history uses sample indices rather than absolute timestamps. GPU, VRAM, per-device graphs, process tables and temperatures are not implemented.
- PDH counter availability varies across systems. Missing data is reported as unavailable.

## Roadmap

1. Dynamic device and metric registry, explicit sample validity and timestamps.
2. GPU/VRAM discovery and utilization; CPU per-core, per-disk and per-interface graphs.
3. Independent sampling thread, stable snapshots and improved rendering / DPI support.
4. Process explorer and optional power/temperature providers, subject to hardware and driver support.

## Contributing

Bug reports, reproducible Windows test results and assembly patches are welcome. See [CONTRIBUTING.md](CONTRIBUTING.md). Never include private device identifiers or sensitive process data in public reports.

## License

MIT — see [LICENSE](LICENSE).
