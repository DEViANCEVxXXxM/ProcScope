# Windows validation — v0.3.0

Record Windows version, CPU/GPU, GPU driver, resolution/DPI, number of physical disks and NICs. Do not treat Linux mocks as a Windows pass. Use a normal (non-elevated) account. Build with `.\build.ps1` or use release EXE.

- [ ] Overview opens, shows existing CPU/RAM/GPU/VRAM/disk/network/power values, updates for 2+ minutes.
- [ ] Tab switches both ways. Click header link. 0 returns to overview; 1–4 select categories. Keyboard and mouse row selection work, arrow/page boundaries clamp.
- [ ] CPU category shows logical CPU group/index; load one thread or use a normal CPU workload. Individual graph responds, other histories remain distinct. CPU brand shown where CPUID supports it.
- [ ] Disk category: list expected PDH physical disk instances (not just drive letters). Copy a local file between drives; compare independent read/write with Task Manager. Optional product labels appear or fall back to instance names. No elevation requested.
- [ ] Network: compare RX/TX for Ethernet/Wi-Fi with Task Manager. Disconnect/reconnect one interface; missing data should create gaps, not jumps from stale byte baselines. Other device histories remain independent. VPN/virtual interfaces excluded by design.
- [ ] GPU: compare each visible adapter with Task Manager during a real workload. GPU is max observed engine, not sum of all engines. Check adapter label and dedicated capacity; if absent, record counter names/driver. Dedicated usage scale and GPU percent scale are independent. Integrated GPU dedicated memory may be zero or unavailable.
- [ ] Run with multiple GPUs/disks/NICs when available. Verify category list and independent samples. Devices that disappear retain history with gaps. On >128 session identities, registry capacity warning appears.
- [ ] Pause for 10 seconds, navigate while paused, resume; no spike from old rate baselines. History shows gap; UI remains responsive.
- [ ] Resize/minimize/restore, maximize, close repeatedly. At 100%, 125%, 150% DPI note any clipping (DPI not yet implemented). Compare CPU/RAM usage of ProcScope itself while open and minimized, and note any stalled provider or exit delay.
- [ ] Test provider failures on a machine without supported GPU counters or battery. N/A rather than fabricated values. No crashes.

Attach screenshots and Task Manager comparison when reporting. A live pass remains outstanding for v0.3.
