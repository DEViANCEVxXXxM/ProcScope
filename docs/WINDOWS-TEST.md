# Windows validation — v0.6.0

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
- [ ] Open tray menu; test show/hide, double-click restore, HUD toggle, presets, corners, opacity, exit. Test global shortcut conflicts via tray alternatives. Closing main window must terminate process, not hide it. Restart Explorer and verify icon recovery or dashboard restored.
- [ ] HUD disabled at launch. Enable via Ctrl+Shift+O while a window/game is foreground. It should not steal focus or intercept clicks. Test all four presets and three opacity modes including background color-key. Test secondary monitor including negative coordinates. Toggle off/on to move between monitors.
- [ ] Test in windowed/borderless game, compare actual FPS/1% low with overlay off/on using an independent frame measuring tool. Exclusive fullscreen and anti-cheat compatibility are not guaranteed. No injection or game modifications should be present.
- [ ] Compare self CPU/WS/private commit with dashboard shown, hidden and HUD visible. Check no repeated rendering of hidden main window, mouse inspector at 240 Hz and GDI resource cleanup. Actual frame latency and GPU overhead have not been measured.
