# Windows acceptance — v0.10.0 HUD preview

## New HUD acceptance (pending on Windows)

- Verify MINIMAL is one 360×24 logical row and FULL/DENSE show 12 metrics (no FAN or SELF WS). Check custom selection, profile migration, 75–200% scale and preview/overlay correspondence.
- Change a preset, scale, opacity, offsets, metric selection and close-to-tray; restart normally and verify restored values. Verify no automatic activation of capture/HUD/disk polling. Check Save Now retry after a failed write; verify alternate-admin account scope.
- With opt-in ETW compare estimated FPS against presents, AVG and 1%/0.1% warm-up and source/target/loss resets; 0.1% N/A until 1000 intervals. FG always N/A in this build. Verify no stale value after loss.
- Confirm full HUD at compact window size with capture active and at high DPI; compare real HUD to preview and test for flicker/overhead. Previous RC evidence below is historical.

Record OS/driver, game/API, display mode, monitor/DPI and permissions. This checklist is not a claim of completed Windows testing.

## v0.9.9.1 audit evidence

See `RC-AUDIT.md` for exact hashes, toolchain and scope. A limited real unelevated Windows 11 smoke/loader/exit test is separate from the assembly/mock suite and SDK checks. The historical sections below remain checklists, not new PASS claims. Recheck click/drag hit-testing and mixed DPI on this candidate; earlier owner-reported v0.9.9 results do not automatically transfer.

## v0.9.9 release gate (not yet run)

- P0: launch/elevation/cancellation/instance restore; System32-only loader test; ETW collision recovery/cleanup; actual hardware and HUD/ETW behavior in games; Unicode and mixed-DPI rendering. A failure blocks v1.0. Record exact EXE hash and OS/driver details.
- Observe worker collection intervals during idle and load (e.g. external trace). Normal iterations target ~1 s, overruns must not generate a burst; pause/resume and exit remain interruptible between provider calls. History remains sample-count based.
- Reconnect devices and repeat with long absences. At registry capacity a non-CPU device absent for 120 published samples can be replaced. Verify no inherited history, rates, sensor metadata or selected device; active/recent records remain intact. If all records are active/recent, overflow is expected. Synthetic capacity/expiry tested automatically, actual hot-plug stress remains pending.
- Run the four-state resource test below, including a multi-hour/overnight session; record CPU, working set, private bytes, GDI objects and process handles at start/end. No leak or performance conclusion is valid without measurements.
- Other GPU vendors, native Vulkan and anti-cheat compatibility are not established; record tested configurations and explicitly document untested ones before public release.

## v0.9.8 acceptance (not yet run)

- Rename a test network adapter using Cyrillic/CJK or a supplementary-plane character (restore name afterwards); verify sidebar/detail labels, ellipses and degree glyph in Sensors/HUD on different system code pages. Fonts may lack individual glyphs.
- Start and resize at 100/125/150/175/200% including a smaller work area and mixed-DPI displays; verify the entire initial window is visible, hit-testing stays aligned, and HUD scale does not change. Test wheel over sidebar vs graphs.
- Repeat duplicate launch with normal, minimized, tray-hidden and elevated instance; UIPI-blocked restore and failed elevated handoff must not be reported as successful takeover.
- Compare aggregate/per-device rates on steady transfers, reconnect/pause, and note physical Ethernet/Wi-Fi scope. Stress many PDH instances if available; monitor memory and missing readings; dynamic growth is capped at 8 MiB and freed on exit. Do not infer real PDH behavior from mocks.
- Old PID-named ProcScope ETW sessions: inspect `logman query -ets` in an administrator terminal. Only after confirming the exact session is a leftover from an exited old ProcScope instance, stop that individual session with `logman stop <exact-name> -ets`. Never stop an unrelated or active session.

## P0: hardening acceptance (not yet run)

- Close previous versions. Launch normally; confirm no elevation prompt, hardware telemetry works, and the second launch restores the existing instance when permitted, otherwise reports the existing instance. Exit via tray, relaunch, verify no duplicate tray icons/hotkeys. Try same-account UAC cancel and accept, including unsaved HUD settings, close-to-tray and capture restoration. The elevated replacement should wait for old cleanup, then start; no duplicate processes. If it cannot acquire the mutex in 15 s, it reports failure. Alternate administrator credentials are not validated; the new user's HKCU differs.
- With the trusted current candidate running elevated and capture active, inspect `logman query -ets`. Confirm `ProcScope-Frames-Session-<id>`. End only that ProcScope process using Task Manager, reopen elevated and enable capture; the existing owned session should be reclaimed once, not multiplied. Exit normally and confirm that session is gone. Never stop unrelated ETW sessions; legacy PID-named sessions from prior releases are not reclaimed automatically.
- In a disposable test folder, copy the trusted EXE and create a harmless invalid (non-executable) `pdh.dll` text file next to it. Start the EXE without elevation, confirm successful startup and inspect loaded module paths (e.g. Task Manager/Process Explorer or PowerShell process Modules). System PDH must load from System32, not the invalid local file. Delete the scratch folder after exiting. Repeat only with harmless invalid placeholders for other non-KnownDLL imports if necessary. Do not execute an untrusted DLL or elevate the scratch copy. A failing launch requires investigation before release.
- Verify 100/150/200% DPI and movement between displays; verify scaled start/minimum dimensions and work-area cap. Test Ctrl+F/Ctrl+D and Alt combinations: they must not toggle capture or disk polling. Global Ctrl+Shift hotkeys must still work. Verify footer changes for pause/capture/disk polling and no overlap at minimum width.
- Record the exact independently distributed SHA-256 of the tested EXE. The unsigned binary and the test environment must be trusted before elevation.

## UI polish

- From Overview (hover a paired disk/network plot), open Sensors and hover temperature and power. Verify current, MIN/AVG/PEAK values have °C and W, no throughput suffix, and missing samples display N/A. Check degree glyph in current Windows locale, compact/wide layout and switching back to GPU/disk/network plots.
- Check footer and RAM used/available labels at 100–200% DPI; no clipping or overlap with self-monitoring. The nominal sensor scale is not a safety threshold.

## P0: HUD flicker

- In a game on the 240 Hz display, compare visible flicker with hardware-only HUD and ETW enabled, including bright and dark scenes, alpha/color-key modes, preset/scale changes, and hide/show. Watch for brief blank or partially painted frames. Check GDI object count across repeated HUD hide/show and resize. Actual compositor behavior is not covered by mock tests.

## P0: actual ETW delivery

Baseline: v0.9.1 delivered 60 DXGI Present/s in the Dark Souls Remastered menu, matching Steam 60 FPS in a user screenshot. Repeat in actual gameplay. Check Alt+Tab to the dashboard (retains target), another app (resets target), and back to the game (reacquires).

- Close all previous instances. Start non-elevated; hardware works and capture is off. Press H/F. If access denied, record the stage/code. Click RESTART AS ADMIN or press F again. Cancel UAC: old window, HUD and hotkeys should remain active and retry should be available. Change unsaved profile and source, enable HUD, then retry and accept UAC: new instance should restore profile, HUD visibility and capture, and old process should terminate even with close-to-tray enabled. Verify no duplicate tray icon or lost hotkeys. Repeat when already elevated: no redundant UAC. Check ordinary subsequent launch does not start capture automatically.
- Maximize Studio (at least 810 logical pixels high). Use AUTO, enable HUD, focus a DX11/12 game for 20–30 s. Record HUD with Steam/PresentMon reference; return directly to Studio, record target PID and DX/K RAW / TYPE / PID / INTERVALS and provider return codes. Capture source-labelled cadence, not displayed FPS.
- Repeat with G (KERNEL ONLY), optionally a native Vulkan game. Do not infer API support from mock tests. If RAW=0, investigate subscription/delivery; RAW>0 but TYPE=0, descriptor; TYPE>0 but PID=0, target; PID>0 but INTERVALS=0, payload/stream/timestamp. Cumulative counters include previous targets in the session; restart F/F for a clean trial.
- Compare stable scenes and 60/120/240 caps if supported; verify source changes, pause/resume and stale values. Report event loss, no fake zero and no double counting across sources. Stop F, exit normally, verify no owned ProcScope-Frames session remains (e.g. logman query -ets).

## Regression

- Compare CPU topology, per-core matrix, RAM and GPU/VRAM with Windows tools, noting metric definitions. Confirm software GPU exclusion; test unavailable data. Check individual disks/network, write-only and TX-only sidebar sums, network reconnect, IOPS/latency and temperature opt-in (may wake drives).
- Compare NVML #0 sensor readings with NVIDIA tools; absent NVML must not affect other telemetry. Check histories, pause gaps and disk polling off/on.
- Overview/device navigation, resize/minimize/restore, 100–200% DPI, rapid mouse crosshair on 240 Hz, graph gaps, labels and tooltips. Dashboard layout and controls are retained; labels and sensor formatting are updated.
- Studio: all five presets, DENSE with custom and all 12 metrics, frame headline at top and missing/loss states, metric toggles, sliders, drag map, monitor selection, save/reset and restart. HUD stays off at restart. Compare preview and actual HUD, transparency, click-through, hotkeys, close-to-tray, tray exit and icon.
- Measure CPU, working set, private commit and GDI objects in four states: dashboard only, dashboard+HUD, HUD only, both hidden. Repeat with ETW disabled/enabled. Compare game performance independently; exclusive fullscreen/anti-cheat not guaranteed.

## Telemetry accuracy

- Compare PDH busiest engine against Task Manager GPU on a steady workload; compare NVML LOAD/FB USED with `nvidia-smi --query-gpu=utilization.gpu,memory.used --format=csv`. Do not expect exact synchronization or equality between PDH and NVML. Check shared usage separately against Task Manager; on non-NVIDIA hardware optional NVML fields must be N/A.
- Check RAM used/available and commit peak, including resume. Check 1% low under changing frame cadence against a reference trace using the same sample window and definition. No actual Windows execution in this build environment.
