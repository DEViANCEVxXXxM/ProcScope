# Architecture — 0.3.0

## Ownership and flow

```
WinAPI / PDH / DXGI -> telemetry worker -> aggregate metrics + device registry
                                          -> chronological history
                                          -> published snapshot (SRW lock)
                                              -> UI private copy (try-lock)
                                              -> Overview / Device Explorer
```

Worker collection is approximately every 1000 ms plus API execution time. UI polls for changed snapshots every 250 ms, paints only on changes/input/OS requests. The lock protects snapshot copying only. Stop is an event plus worker join. Pause generation prevents publishing data across pause/resume and inserts an explicit gap. No hardware call is made by the renderer. CPU brand is queried once by CPUID at startup.

## Snapshot ABI

The v0.2 aggregate block (4,636 bytes) is preserved: chronological index, sample count, nine current metrics and 9 x 120 signed 32-bit samples, current CPU bars, RAM amounts and AC state. v0.3 appends 8 bytes for registry count/overflow, then 128 records of 1,216 bytes. Total: 160,292 bytes (checked at assembly time). Worker, published and UI each have a copy. Values >= 0 are valid, -1 is missing. Ring slot is shared; each channel writes at the same chronological slot. New records start with all historical samples missing. All existing current values are invalidated before each collection; disconnected records receive gaps instead of being overwritten by another device.

| Record offset | Field |
| ---: | --- |
| 0 | kind: 1 CPU, 2 disk, 3 network, 4 GPU |
| 4, 8 | channel 1, channel 2 (signed 32-bit) |
| 12 | seen in current provider collection (not necessarily valid data) |
| 16 | bounded key, 96 bytes including NUL |
| 112, 592 | history channels, 120 x int32 each |
| 1072, 1080, 1088 | prior NIC RX bytes, TX bytes, monotonic ms |
| 1096 | previous NIC sample sequence |
| 1104 | display label, 96 bytes |
| 1200 | optional DXGI dedicated capacity in MiB (-1 missing for GPU) |
| 1204 | disk metadata attempt flag |

Registry keys: exact PDH `group,processor`, numbered PhysicalDisk instance, hexadecimal full NIC LUID, GPU suffix through `_phys_N` (excluding engine). Keys are session-scoped; no persistent hardware identity is claimed. Append-only registry preserves selection and history through enumeration-order changes; no slot recycling. Capacity warning is sticky. Missing counters/oversize arrays are not replaced with fabricated values.

## Providers

- Aggregate CPU uses deltas of GetSystemTimes; core samples from Processor Information wildcard (first 64 logical CPU instances).
- RAM uses GlobalMemoryStatusEx. Battery and AC use GetSystemPowerStatus.
- PDH English paths for disk total and wildcard read/write, GPU Engine utilization, GPU Adapter Memory dedicated usage. Array workspace 1 MiB. Per-process engine rates are grouped by full engine identity, summed and capped to 100%, then max per GPU key and across all adapters. VRAM units MiB.
- DXGI 1.0 factory/adapter enumeration every 15 published sample indices, bounded 16; COM interfaces released. DXGI_ADAPTER_DESC x64 offsets: description 0, dedicated bytes 272, LUID 296. Match numeric high/low LUID for phys_0 only. Adapter-level capacity is not a budget. No D3D device is created.
- Physical disk metadata is queried once per observed instance using CreateFileA access=0 and IOCTL_STORAGE_QUERY_PROPERTY (StorageDeviceProperty, standard query). Bounded response, validated ProductIdOffset; no data-sector access or elevation. Failure leaves original PDH label.
- NIC uses GetIfTable2; hardware Ethernet/Wi-Fi, excludes filter interfaces. MIB_IF_ROW2 stride 1352, table offset 8, flags 1152, operational status 1156, type 1128, RX 1208, TX 1280. Individual baselines keyed by LUID; require consecutive up samples and monotonic counters. Rates use actual elapsed milliseconds. Aggregate resets on topology changes. FreeMibTable on success.

## UI

Overview is unchanged from v0.2 apart from navigation. Device Explorer uses four category tabs and 15 rows/page; arrow/page keys and mouse selection. Independent channel scales avoid mixing GPU percent with memory MiB. Rate graphs scale to history maximum (minimum 64 KiB/s); dedicated memory scale includes available DXGI capacity. Invalid points split lines. Fixed percentages 0–100. GDI double buffering and system caption buttons. Min tested client 1020 x 750 (mocked geometry); no DPI scaling yet.

## Verification

`tests/run_linux.py` assembles actual routines for Linux, omitting COFF unwind directives, and links Microsoft x64 ABI mocks. It checks numeric telemetry, registry identity and bounds, reorder/removal, DXGI LUID matching, disk metadata, snapshot/control flow, Explorer hit testing and GDI call geometry. This is not a Windows execution test, concurrency stress test, real sensor validation or visual snapshot. `tests/verify_pe.py` checks PE32+ AMD64 GUI, ASLR/NX and system DLL imports. See WINDOWS-TEST.md.

API references: [PDH wildcard arrays](https://learn.microsoft.com/windows/win32/api/pdh/nf-pdh-pdhgetformattedcounterarrayw), [DXGI adapter descriptor](https://learn.microsoft.com/windows/win32/api/dxgi/ns-dxgi-dxgi_adapter_desc), [storage descriptor](https://learn.microsoft.com/windows-hardware/drivers/ddi/ntddstor/ns-ntddstor-_storage_device_descriptor).
