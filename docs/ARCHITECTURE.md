# Architecture / 0.2.0

```mermaid
flowchart LR
    W[Win32 message loop] --> U[UI timer 250 ms]
    P[Worker: CPU / RAM / PDH / network / power] --> H[Worker-owned 9 x 120 history]
    H --> S[Published snapshot under SRW lock]
    U --> C[Try-lock and copy changed snapshot]
    S --> C
    C --> R[WM_PAINT / GDI / seven panel descriptors]
    W -->|Pause generation / stop event| P
```

The worker exclusively owns provider handles, rate baselines, current values and history. It collects approximately once per second plus API latency. A bounded 4,636-byte snapshot is copied under an SRW exclusive lock, which is never held over OS collection calls. The UI tries the lock and skips refresh on contention. Paint only reads its private copy. The UI timer invalidates only when a new sample is received. The generation counter rejects publications from before pause/resume and inserts an invalid history slot on resume. Shutdown signals the worker, joins it, then releases handles. An indefinitely blocked system provider could delay shutdown; no timeout/forced termination is used.

| ID | Metric | Unit |
|---|---|---|
| 0 | CPU busy | percent |
| 1 | Physical memory load | percent |
| 2 / 3 | Disk read / write | KiB/s |
| 4 / 5 | Network receive / transmit | KiB/s |
| 6 | Battery charge | percent |
| 7 | Busiest observed physical GPU engine | percent |
| 8 | Observed dedicated GPU memory usage | MiB |

Every history row is a 120-entry int32 ring; -1 is missing. GPU uses `GPU Engine(*)` wildcard PDH values, validates CStatus, parses the PID prefix, groups by the complete adapter/physical/engine suffix and sums hundredths of a percent per engine, capped at 100%. The maximum group is reported, rather than summing different parallel engines. A bounded 4096-entry open-addressed hash table uses string comparison to resolve collisions. VRAM sums valid `GPU Adapter Memory(*)` dedicated usage byte values and converts to MiB. CPU bars filter numeric group/processor names from `Processor Information(*)` (no `_Total` entries) and retain up to 64 entries in PDH enumeration order. RAM adds used and total MiB; AC status is distinct from battery charge. All optional wildcard reads use an aligned 1 MiB workspace; an oversized response is missing, not a partial sample.

CPU totals use delta(kernel + user - idle) / delta(kernel + user). Network uses cumulative 64-bit octet counters and elapsed milliseconds. PDH provides disk rates. The existing topology fingerprint is not a full per-interface reset tracker. Layout uses a three-column span table and reusable panel/graph rendering. Metric slots and descriptors remain fixed for this version; independent per-device histories are a future design boundary.

## Windows API references

- [PdhAddEnglishCounterA](https://learn.microsoft.com/en-us/windows/win32/api/pdh/nf-pdh-pdhaddenglishcountera)
- [PdhGetFormattedCounterArrayA](https://learn.microsoft.com/en-us/windows/win32/api/pdh/nf-pdh-pdhgetformattedcounterarraya)
- [PDH_FMT_COUNTERVALUE_ITEM_A](https://learn.microsoft.com/en-us/windows/win32/api/pdh/ns-pdh-pdh_fmt_countervalue_item_a)
- [DwmSetWindowAttribute](https://learn.microsoft.com/en-us/windows/win32/api/dwmapi/nf-dwmapi-dwmsetwindowattribute)
- [GetSystemTimes](https://learn.microsoft.com/en-us/windows/win32/api/processthreadsapi/nf-processthreadsapi-getsystemtimes)
