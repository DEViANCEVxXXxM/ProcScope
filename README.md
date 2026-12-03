# PROC//SCOPE

**Native system telemetry. Built in x86-64 assembly.**

![Windows x64](https://img.shields.io/badge/platform-Windows%20x64-202529?style=flat-square)
![Assembly](https://img.shields.io/badge/language-x86--64%20Assembly-bdff5b?style=flat-square)
![Status](https://img.shields.io/badge/status-0.2.0%20experimental-ffa43c?style=flat-square)

ProcScope is a small Windows system monitor with a cyberbrutalist interface: hard-edged panels, high-contrast typography and live history graphs. The application is Intel-syntax x86-64 assembly, assembled with LLVM and linked directly against Windows system DLLs. No C/C++ runtime, .NET, third-party runtime, driver, installer or background service is required.

[Русская документация](docs/README.ru.md) · [Architecture](docs/ARCHITECTURE.md) · [Changelog](CHANGELOG.md) · [Windows test checklist](docs/WINDOWS-TEST.md)

## Current capabilities (0.2.0)

| Subsystem | Telemetry |
| --- | --- |
| CPU | Aggregate busy percentage; activity bars for up to 64 logical processors in PDH enumeration order |
| Memory | Physical memory load, used / total GiB |
| GPU | Busiest observed physical engine across all adapters, aggregating valid per-process engine samples |
| Video memory | Sum of valid dedicated GPU memory usage counters across adapters, MiB and independent graph |
| Storage | Aggregate physical disk read/write throughput |
| Network | Aggregate receive/transmit throughput of active hardware Ethernet/Wi-Fi |
| Power | Battery charge, when available; AC status when charge is unavailable |

- Seven panels arranged in an asymmetric three-row dashboard; CPU and VRAM span two columns.
- 120-sample rolling history for nine metrics. Approximately one sample per second (collection time adds to the interval). No synthetic data.
- Missing values are `N/A`, not zero; graphs break at invalid samples. Space pauses/resumes with an explicit gap and fresh rate baselines.
- A dedicated worker owns telemetry; the UI refreshes immutable local copies of published snapshots. The lock is held only while copying snapshots, never during provider calls.
- Dark native caption on Windows versions supporting the relevant DWM attributes; standard window controls retained.
- Local-only operation; the application makes no external network requests and does not require administrator privileges by design.

## Download and run

Target: Windows 10/11 x64. Extract the Windows release ZIP and run `ProcScope.exe`. LLVM is needed only to build from source. The executable is unsigned; verify its SHA-256 or build locally.

**Experimental pre-release.** Version 0.1 was observed running on Windows. Version 0.2 has been cross-built and tested using Linux ABI-compatible API mocks; its new GPU/VRAM providers, worker lifecycle and GUI still require live Windows verification. See the test checklist.

## Build

Install [LLVM](https://github.com/llvm/llvm-project/releases). The build requires `clang` and `lld-link`, not Windows SDK import libraries or CRT. Import libraries are generated from the supplied `.def` files.

Windows PowerShell, from the repository root:

```powershell
.\build.ps1
.\ProcScope.exe
```

The script checks PATH, the standard LLVM installation directory, and an optional explicit location. For a custom installation:

```powershell
.\build.ps1 -LLVMPath 'C:\Program Files\LLVM\bin'
```

Linux x86-64 cross-build and tests:

```sh
sh build.sh
python3 tests/run_linux.py
python3 tests/verify_pe.py ProcScope.exe
```

C is used only for the Linux API mocks and is not part of the EXE. CI performs these same checks. Output is `ProcScope.exe` at the repository root.

## Layout

```text
src/main.s          Window lifetime, input and UI timer
src/worker.inc      Worker lifetime, synchronized snapshots
src/telemetry.inc   CPU / RAM / PDH / network / power providers
src/data.inc        Metric slots, snapshot ABI, panel/layout descriptors
src/ui.inc          GDI dashboard and graph rendering
imports/            Windows DLL export definitions
tests/             Mock tests and PE validation
docs/              Architecture, Russian notes, Windows checklist
.github/           CI and issue templates
```

## Known limitations

- GPU engine names and availability depend on Windows/WDDM counters. GPU results are a maximum of valid grouped samples, not a guarantee of parity with Task Manager; VRAM is the total observed dedicated usage, not a percentage of physical capacity. Missing counters or oversized arrays return `N/A`. Dedicated usage may not be meaningful on integrated graphics.
- GPU, disk and network panels are aggregates; individual adapter, disk and NIC histories and device names are not implemented. CPU bars are the first 64 enumerated logical processors, not stable sorted physical core identities or per-core history. CPU total uses `GetSystemTimes`, which can be limited to one processor group on systems with more than 64 logical processors.
- Fixed history/registry capacity, 1 MiB PDH array workspace and 4096 GPU engine groups. The app is not yet a dynamic device registry.
- Temperature, process explorer, detailed power, shared GPU memory, DPI awareness, Unicode text and resource overhead measurement remain planned.
- Collection is approximately one second plus API execution time, not a precisely timestamped timeline. A stuck provider can delay shutdown (the UI joins the worker on exit) and leave the last snapshot displayed. No stale indicator yet.
- GDI backbuffers are recreated per paint. No benchmark on real Windows for version 0.2 yet.

## Roadmap

1. Live Windows validation of v0.2 GPU/VRAM, CPU core and worker behavior; profile overhead.
2. Stable device identities, adapter names, per-GPU/per-disk/per-interface histories, monotonic timestamps and explicit validity states.
3. Detail navigation, process table, DPI-aware sizing and chart interaction.
4. Sensors and power providers where safely supported; no mandatory drivers or third-party runtimes.

## Contributing / license

Bug reports, reproducible Windows test results and assembly patches are welcome. See [CONTRIBUTING.md](CONTRIBUTING.md). Never include private device identifiers or sensitive process data in public reports. MIT — see [LICENSE](LICENSE).
