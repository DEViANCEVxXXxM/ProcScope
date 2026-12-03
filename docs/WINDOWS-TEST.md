# v0.9.0 Windows acceptance — two frame sources

- Close the previous ProcScope instance before testing. As a standard user verify hardware monitoring remains available on ETW access denied. If needed, start the bundled EXE elevated. Press H, then F; capture must be off at launch.
- For a DX11/12 game, use AUTO and verify source DXGI, correct foreground PID, event counts and plausible rate. Toggle G to KERNEL ONLY: history resets and the source must become KERNEL if matching events are delivered. If it stays waiting, record provider return codes and counters in Studio (maximize), OS/driver, game, API and display mode.
- Repeat in a native Vulkan game and optionally OpenGL, D3D9 and DXVK. Compare in a stable scene against Steam or a separate PresentMon measurement. Do not assume the kernel count equals Displayed FPS; record discrepancies and which source was active. Verify no double counting when both providers deliver events.
- Try 60/120/240 FPS caps where supported, menu transitions, Alt+Tab, paused telemetry and two games/processes. Verify target/source change clears history and missing data is not presented as 0 FPS. Check F stop/restart, tray exit and no remaining owned session after normal exit.
- Record self CPU/RAM with capture disabled/enabled and HUD only; compare game performance with independent tools. No live performance guarantee.

# v0.8.0 Windows acceptance additions

- Verify F and Studio capture button start/stop and status; check ETW permission failures do not affect hardware telemetry. Start capture only explicitly; verify no automatic start after restart.
- Focus a DXGI game in borderless mode; inspect PID, call cadence, mean interval and 1% low after warm-up. Compare with a separate PresentMon measurement of CPU present cadence on the same swapchain; do not compare blindly against Displayed FPS. Check target switch, alt-tab, pause/resume, stale data, close-to-tray and exit. Check that stopping capture removes the HUD timing strip and the owned ETW session.
- Verify slider dragging at both ends; alpha 0 uses color key, other values change entire HUD opacity. Drag HUD on monitor map, test secondary monitor and compact window with Full preset and capture active. Original icon must remain.
- Measure game performance, 240 Hz input latency, self CPU and memory with capture off/on; no performance guarantees yet.
- If error 5 appears, ETW permissions are insufficient. Normal hardware operation must remain available.

# Windows validation — v0.8.0

Run as a normal non-elevated user. Use the bundled EXE or build locally. Record Windows version, screen resolution, DPI, hardware and driver. Linux mock tests are not live Windows validation.

- [ ] Overview opens with the same permanent sidebar used in every detail page. CPU, RAM, GPU/VRAM, Disk, Network update; no separate legacy mode. Click each overview card and return using Overview/0.
- [ ] CPU matrix shows numerically ordered IDs (0,2 before 0,10). Compare observed counters / active logical processors with Task Manager. Select a tile, check individual graph, click again to return to total. On Ryzen 3950X, compare 16 vs 32 logical CPUs with Windows; don't infer SMT state from model alone.
- [ ] Compare CPU physical cores, logical processors, SMT, cache totals, NUMA and socket counts against OS tools; on the known SMT-disabled 3950X configuration expect 16/16 and INACTIVE. Check reported clock and uptime against Windows; clock values need not match effective/boost measurements. Test a machine with SMT enabled and failure/unavailable paths.
- [ ] Memory page shows available capacity, commit total/limit, system cache, paged/nonpaged pool and process count; compare with Windows Task Manager with differing definitions in mind. Resize and check capacity bar, labels, mini-charts, title/subtitle gap and percentage ticks. Sidebar disk/network sum must reflect write-only/TX-only activity.
- [ ] Physical GPU list excludes confirmed software adapters (e.g. Microsoft Basic Render Driver). RTX 3090 label, usage, capacity and history are consistent with Task Manager to the extent of differing metric definitions. Two GPU overview plots use different scales.
- [ ] Disk and network names, read/write and RX/TX histories remain independent. Transfer a file and compare to Task Manager. Check rounded rate axes, missing gaps, selected colors and clipping.
- [ ] No battery: no battery page, AC status visible. On a laptop with a valid charge sample, page appears and graphs charge. Unknown states are not shown as zero.
- [ ] Sidebar navigation, Tab, wheel, arrows and page keys work. Resize, minimize, restore, maximize. Try 100/125/150/200% DPI, including moving between displays; inspect fonts, hitboxes, title bar and chart edges.
- [ ] Pause/resume; missing samples break fills/lines, no artificial spike. Disconnect/reconnect a network interface. Check UI responsiveness and measure own CPU/RAM overhead.
- [ ] Confirm no external network activity, no admin prompt and no crash on unsupported counters. Close repeatedly. Record results before marking release stable.

## New in 0.5

- [ ] Hover near beginning, middle, end and on a missing section of a graph. Check crosshair, sample values, min/avg/peak; pause and inspect again; leave chart to dismiss. Paired overview plots show both values. At very small plot sizes hover is intentionally disabled.
- [ ] Resize around 1450 logical pixels and maximize. GPU/disk/network graphs switch between stacked and side-by-side without losing histories; memory tiles change columns. Check typography and CPU topology cards.
- [ ] Disk: sustained read/write and idle; compare IOPS, active time and average latency (us) against PerfMon counters. Unsupported extras must show N/A; do not compare to a different physical disk.
- [ ] Network: compare link speeds with adapter Status, cumulative byte counters with Get-NetAdapterStatistics; unplug/reconnect. Unavailable link speed should not show a fabricated zero.
- [ ] GPU: render 3D and test video playback; compare the observed engine classes against the Task Manager engine graphs. Unobserved types show N/A. Individual engine histories and shared memory are not included.
- [ ] Self CPU/WS/private commit: compare with Task Manager or Process Explorer, observing normal window, maximized, hover, pause/resume. Values can be N/A initially; CPU is normalized across active logical processors. No performance target has yet been verified.

## Responsive inspector hotfix (0.5.1)

- [ ] Sweep mouse rapidly across CPU, RAM, GPU and both paired overview I/O graphs in normal and maximized windows. Crosshair should follow logical X without the old 250 ms polling lag; values use nearest samples.
- [ ] Move outside the chart/window, switch pages, pause, resume and resize with hover active. No stale crosshair, tooltip or flicker. Repeat at different DPI scales.
- [ ] Measure CPU and memory during sustained hover vs idle, and observe GDI object count over repeated resize/hover. The persistent composition bitmap trades additional memory for lower redraw cost; live frame rate and latency are not yet measured.


## Sensor and Background Preview (0.6.0)

- [ ] Launch as non-admin. Press S. On RTX 3090 compare NVML #0 temperature, power, graphics/memory clock and fan target with NVIDIA tools. On systems without NVML, ensure N/A and uninterrupted existing metrics. No FPS data is expected.
- [ ] Disk temperature initially N/A. Press D; check Sensors status and individual NVMe/SSD/HDD pages. Compare to a known tool and accept N/A on unsupported devices. Disable with D and confirm N/A; test pause/resume. Avoid polling disks that must stay asleep.
- [ ] Open tray menu; test show/hide, double-click restore, HUD toggle, presets, corners, opacity, exit. Test global shortcut conflicts via tray alternatives. Closing main window must terminate process by default; test opt-in close-to-tray separately. Restart Explorer and verify icon recovery or dashboard restored.
- [ ] HUD disabled at launch. Enable via Ctrl+Shift+O while a window/game is foreground. It should not steal focus or intercept clicks. Test all four presets and three opacity modes including background color-key. Test secondary monitor including negative coordinates. Toggle off/on to move between monitors.
- [ ] Test in windowed/borderless game, compare actual FPS/1% low with overlay off/on using an independent frame measuring tool. Exclusive fullscreen and anti-cheat compatibility are not guaranteed. No injection or game modifications should be present.
- [ ] Compare self CPU/WS/private commit with dashboard shown, hidden and HUD visible. Check no repeated rendering of hidden main window, mouse inspector at 240 Hz and GDI resource cleanup. Actual frame latency and GPU overhead have not been measured.

## Overlay Studio (0.7.0)

- [ ] Press H. Switch presets and toggle each metric; at least one remains enabled. Compare preview and actual HUD content and typography. Advanced/Full mini-charts reflect actual CPU/GPU history.
- [ ] Cycle scale 75–200%, alpha and corner. Click map at each corner and center, change monitor and offsets; check clamping, negative display coordinates, resolution changes and 100/125/150/200% monitor DPI. Preview remains logical 100%; check real HUD manually.
- [ ] Save, exit, restart. Settings should persist but HUD must be off. Reset, save, restart. Test a denied registry write and ensure failure is explicit.
- [ ] Enable close-to-tray, close window, restore through tray and exit via menu. If tray is unavailable ensure exit remains possible. Check native app/tray icon.
- [ ] Compare working set/private commit with dashboard and HUD, then HUD only, then both hidden; wait for next valid self sample. Compare GDI object counts after repeated hide/restore and minimize/restore. Windows may retain memory; no target is guaranteed.
- [ ] Compare GPU temperature and power history with NVIDIA tools. Pause/resume must break the traces. GPU page link opens Sensors; NVML #0 is not mapped to selected DXGI GPU.
- [ ] Test 240 Hz inspector responsiveness and game performance using external measurement; no measured FPS/latency claims for this release.
