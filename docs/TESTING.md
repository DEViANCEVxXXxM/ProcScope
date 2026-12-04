# Testing

## Automated checks

Build first with `sh build.sh` (Linux) or `./build.ps1` (Windows). Run:

```sh
python3 tests/verify_asm.py
python3 tests/run_linux.py
python3 tests/verify_pe.py ProcScope.exe
```

On Windows, use `./tests/run_windows.ps1` instead of `run_linux.py`. It requires existing LLVM, MSVC/Windows SDK, Python and Git for Windows' libiconv for testing only. Override its tool paths if needed. The Windows SDK compile-time layout checks can also be run from an x64 developer command prompt:

```cmd
cl /nologo /std:c11 /Zs tests\etw_abi.c
```

The GitHub workflow cross-builds and tests on Linux and separately checks native Windows SDK layouts. A mock pass is not a visual, hardware or live ETW pass. To check reproducibility, compare two clean builds using the same toolchain and input resources.

## Runtime checklist

Record the executable SHA-256, Windows build, relevant hardware and driver versions. Use a trusted local executable; do not disable system security features. Report each scenario as passed, failed or not run.

| Area | Expected behavior |
|---|---|
| Startup and tray | Normal startup without elevation, duplicate launch restores the first window where permitted, maximization survives hide/show, tray Exit terminates the process. |
| UAC | Capture prompts only after explicit retry on access denied. Cancellation preserves the original instance; acceptance transfers the validated configuration and does not create a duplicate session. |
| Configuration | Changed profile and window placement persist; ordinary launch starts with HUD, capture and disk temperature polling off. |
| Dashboard | All pages fit minimum and maximized sizes; Unicode names, graph axes, hover units, missing samples and mouse hit-testing remain consistent. |
| DPI | Test 100/125/150/200%, mixed monitors and disconnect/reconnect; saved windows remain reachable. |
| Studio | All four presets, scale/opacity sliders, metric selection, source selection, position map, save/reset and preview agree with the actual HUD. |
| HUD | Test windowed/borderless game, bright/dark scenes, opacity, click-through, no flicker, preset changes and global hotkeys. |
| Capture | AUTO and forced KERNEL, target pin/Alt+Tab, pause, warm-up, stale/lost data and normal session cleanup. |
| Hardware | Compare like-for-like CPU, RAM, GPU, NVML, disk and network metrics; check missing devices and optional sensor behavior. |
| Resources | Measure CPU, working set, private commit, handles, threads and GDI objects over time in dashboard, background and HUD modes, with and without capture. |

## Frame capture diagnosis

Maximize Studio (at least 810 logical pixels high), start capture and focus a DirectX game for 20–30 seconds. Return directly to ProcScope to inspect counters. Repeat in forced KERNEL mode. The counters `RAW / TYPE / PID / INTERVALS` report delivered events, recognized descriptors, matching PID and accepted history intervals. They are cumulative session diagnostics, not FPS. Restart capture for a clean trial. At 60 Present/s allow at least about 17 seconds of uninterrupted intervals before expecting 0.1% Low. Compare against the same metric and time window; displayed FPS and frame generation are not supported.

Check that stale or lost data appears as N/A rather than zero. Stop capture, exit normally and check that the owned `ProcScope-Frames-Session-<id>` session is gone using `logman query -ets` from an appropriate console. Do not stop unrelated sessions. Legacy PID-named sessions from development builds are not automatically removed.

## Loader and resource checks

For a loader smoke test, use a disposable directory containing the trusted EXE and a harmless non-executable text file named `pdh.dll`. Run without elevation and inspect loaded module paths; the Windows PDH module should come from System32. Remove the scratch directory after exit. Never run an untrusted DLL or elevate the scratch copy. PE flags alone are not proof of loader behavior across all Windows builds.

For resource testing, compare repeated transitions and a longer steady-state run. Keep CPU normalization and sampling interval consistent; working set and private commit must not be added together. A short run or a single resource reading cannot rule out a long-term leak.
