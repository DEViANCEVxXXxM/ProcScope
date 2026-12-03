# PROC//SCOPE

**Native system telemetry. Built in x86-64 assembly.**

![Windows x64](https://img.shields.io/badge/platform-Windows%20x64-202529?style=flat-square)
![Assembly](https://img.shields.io/badge/language-x86--64%20Assembly-bdff5b?style=flat-square)
![Status](https://img.shields.io/badge/status-0.3.0%20experimental-ffa43c?style=flat-square)

ProcScope is a compact native Windows hardware monitor with a cyberbrutalist interface. The executable is Intel-syntax x86-64 assembly, assembled with LLVM and linked directly to Windows system DLLs. No CRT, .NET, third-party runtime, service or driver is required. Local-only; no external network requests.

[Русская документация](docs/README.ru.md) · [Architecture](docs/ARCHITECTURE.md) · [Changelog](CHANGELOG.md) · [Windows test checklist](docs/WINDOWS-TEST.md)

## 0.3.0 — Device Explorer

The existing seven-panel overview now has a second, interactive device-centric view. Each discovered CPU thread, physical-disk counter instance, hardware network interface and observed GPU adapter/physical node has its own history and selection. GPU utilization and dedicated memory use separate axes. Device names and capacity are queried where supported.

| Subsystem | Overview | Explorer |
| --- | --- | --- |
| CPU | Aggregate busy percentage, first 64 logical processor bars | First 64 observed logical CPU instances, history by group/index, CPUID brand |
| Memory | Physical load, used / total GiB | Overview only |
| GPU | Busiest observed engine across adapters | Busiest observed engine per PDH adapter/node, DXGI name when matched |
| VRAM | Sum of observed dedicated usage | Dedicated usage per adapter/node; DXGI capacity where applicable |
| Storage | Aggregate physical disk read/write | Independent read/write per numbered PDH disk instance; optional product name |
| Network | Active hardware Ethernet/Wi-Fi totals | Independent RX/TX by LUID, including disconnected hardware interfaces; alias/description |
| Power | Battery charge or AC status | Overview only |

### Controls

| Input | Action |
| --- | --- |
| Tab / click the header link | Toggle Overview and Device Explorer |
| 0 | Overview |
| 1 / 2 / 3 / 4 | CPU / Disk / Network / GPU in Explorer |
| Up / Down | Select device |
| Page Up / Page Down | Move by a page (15 rows) |
| Mouse | Click category or device row |
| Space | Pause / resume collection; insert a gap on resume |

Graphs use 120 chronological samples, roughly one second apart (collection time adds to the interval). An invalid or missing sample is N/A, never fabricated zero. Device histories are retained when a device disappears. Registry slots are session-local and bounded to 128 total devices; an overflow message appears if capacity is exceeded. The UI uses a copied snapshot from the telemetry worker, never querying hardware while drawing.

## Download and run

Target: Windows 10/11 x64. Extract the release ZIP and run `ProcScope.exe`. LLVM is needed only to build from source. The executable is unsigned; verify its SHA-256 or build locally.

**Experimental pre-release.** Versions 0.1 and 0.2 were observed running on a user's Windows system; this confirms the previous UI and counters returned values, not their independent accuracy. Version 0.3 has been cross-built and tested with ABI-compatible API/GDI mocks; the new live device explorer, DXGI and storage metadata calls have not yet been run on Windows. See the checklist before publishing a stable release.

## Build

Install [LLVM](https://github.com/llvm/llvm-project/releases). Requires `clang` and `lld-link`, no Windows SDK import libraries or CRT. Import libraries are generated from supplied `.def` files.

```powershell
.\build.ps1
.\ProcScope.exe
```

The script checks PATH, the standard LLVM directory and an explicit override (`-LLVMPath 'C:\Program Files\LLVM\bin'`).

Linux cross-build and tests:

```sh
sh build.sh
python3 tests/run_linux.py
python3 tests/verify_pe.py ProcScope.exe
```

C is used only for tests. CI builds the Windows executable and runs these tests; it does not currently execute the Windows GUI.

## Source layout

```text
src/main.s          Window, events, UI timer
src/worker.inc      Worker and synchronized snapshot exchange
src/telemetry.inc   Aggregate providers, PDH collection
src/registry.inc    Device keys, two-channel histories, per-device providers
src/hardware.inc    CPUID, DXGI and optional read-only storage metadata
src/ui.inc          GDI overview and shared graph renderer
src/explorer.inc    Category/device navigation and independent plots
src/data.inc        Snapshot ABI, strings and state
imports/            System DLL export definitions
tests/              ABI-compatible mocks and PE checks
docs/               Architecture and live Windows test checklist
.github/            CI and issue templates
```

## Known limitations

- CPU aggregate uses `GetSystemTimes`, which may report one processor group on systems with more than 64 logical processors. Only the first 64 enumerated PDH logical CPU instances are recorded; group/index keys are stable within the session, not physical-core topology.
- GPU results depend on WDDM counters and names. The registry uses the observed PDH LUID/physical-node key, not a complete DXGI inventory. Numeric LUID matching supplies DXGI metadata for `phys_0`; on multi-node adapters DXGI capacity is adapter-level and not a per-node budget. Unmatched GPUs retain their system key. Shared memory, temperature and frequency are not yet implemented.
- Disk keys are full numbered PDH instance names (including volume labels). They are session identities, not hardware serial numbers; a reused or renamed disk instance may not represent the same hardware. Optional storage property query uses access mask zero, never reads/writes sectors, and may fail without elevation. No elevation is requested. It is attempted once per instance; the PDH label remains if unavailable.
- NIC keys use full LUID, not enumeration order; alias/description text is ASCII with replacement for non-ASCII characters. GPU and disk metadata are also ASCII display strings. Network graphs include Ethernet/Wi-Fi hardware only; no virtual/VPN adapters. Disconnected hardware shows unavailable rates.
- Fixed 128 registry slots, 120 samples/channel, 1 MiB PDH array buffer, 4096 GPU engine groups, 16 DXGI metadata entries. Old identities remain until restart; registry slots are never reused during the session. Very long keys are rejected. PDH provider failures produce gaps.
- Time axis is approximate, not timestamped. No stale-time watchdog. A stuck provider can delay exit because the UI joins the worker. GDI backbuffer is recreated per paint. DPI scaling, process monitor, sensors, accurate self-overhead measurements, custom icon and detailed power remain planned.
- Overview remains the v0.2 layout; new numeric axes and device navigation are in Explorer. See the historical overview concept SVG in docs (not a live screenshot).

## Roadmap

Validate on Windows (multi-GPU, multiple disks and NICs, pause/resume, resize, load comparison); improve dynamic topology/identity and Unicode, DPI, process telemetry, sensor availability and rendering overhead. Keep the application compact without sacrificing correctness.

## License

MIT — see [LICENSE](LICENSE).
