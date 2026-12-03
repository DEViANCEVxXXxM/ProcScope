# Architecture / 0.1.0

## Current implementation

```mermaid
flowchart TD
    W[Win32 message loop] --> T[Timer / sample_all]
    T --> P[CPU / RAM / PDH / network / power]
    P --> V[8 metric slots]
    V --> H[120-sample ring history]
    W --> R[WM_PAINT / GDI backbuffer]
    V --> R
    H --> R
    R --> D[Descriptor-driven dashboard]
```

`main.s` owns window lifetime and schedules sampling on the UI thread. `telemetry.inc` performs API calls and publishes values to fixed slots. `data.inc` holds panel descriptors and a 3,840-byte history array (8 × 120 × int32), with -1 marking missing/warming-up values. `ui.inc` draws the dashboard using GDI double buffering. All application code is assembly; tests use C mocks with the Microsoft x64 ABI.

| Metric ID | Meaning | Unit |
|---|---|---|
| 0 | CPU busy | percent |
| 1 | RAM load | percent |
| 2 | Disk read | KiB/s |
| 3 | Disk write | KiB/s |
| 4 | Network RX | KiB/s |
| 5 | Network TX | KiB/s |
| 6 | Battery charge | percent |
| 7 | GPU placeholder | unavailable |

CPU uses delta(kernel + user - idle) / delta(kernel + user). Network uses cumulative 64-bit octet counters and elapsed milliseconds. PDH provides disk rate counters. Pause/resume invalidates rate baselines.

## Next design boundary (proposed, not implemented)

Separate device discovery, sampling, publication, history and rendering. Each device has a stable identity and capabilities; metric descriptors carry units, scaling and provider IDs. Samples carry monotonic timestamps and explicit valid/warming-up/unsupported/stale/error states. A worker thread owns provider state; the UI reads consistent snapshots without blocking on hardware queries. A shared graph renderer consumes descriptors and time series rather than device-specific code. Device enumeration and sample capacity must be bounded and handle hotplug gracefully.

## Windows API references

- [GetSystemTimes](https://learn.microsoft.com/en-us/windows/win32/api/processthreadsapi/nf-processthreadsapi-getsystemtimes)
- [MIB_IF_ROW2](https://learn.microsoft.com/en-us/windows-hardware/drivers/network/mib-if-row2)
- [PdhAddEnglishCounterA](https://learn.microsoft.com/en-us/windows/win32/api/pdh/nf-pdh-pdhaddenglishcountera)
- [PdhGetFormattedCounterValue](https://learn.microsoft.com/en-us/windows/win32/api/pdh/nf-pdh-pdhgetformattedcountervalue)
