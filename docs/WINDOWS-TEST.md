# Windows validation — v0.4.0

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
