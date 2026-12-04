.section .rdata,"dr"
gpu_sensor_link: .asciz "S / SENSORS"
classname: .asciz "ProcScopeNative"
titlebar: .asciz "ProcScope / Hardware Telemetry 0.10.0"
err_start: .asciz "Could not initialize ProcScope."
mono: .asciz "Consolas"
displayface: .asciz "Segoe UI"
brand: .asciz "PROC//SCOPE"
tagline: .asciz "SYSTEM TELEMETRY   /   NATIVE X64   /   010.0"
live_msg: .asciz "LIVE // 1s TICK"
pause_msg: .asciz "PAUSED // HOLD"
space_msg: .asciz "SPACE: PAUSE / RESUME"
footer: .asciz "V0.10.0 / %s / %s%s"
footer_live: .asciz "LIVE"
footer_paused: .asciz "PAUSED"
footer_etw_off: .asciz "ETW OFF"
footer_etw_on: .asciz "ETW ON"
footer_etw_error: .asciz "ETW ERROR"
footer_disk_on: .asciz " / DISK TEMP ON"
footer_empty: .asciz ""
small_msg: .asciz "Increase window size to see the dashboard."
axis_pct: .asciz "0-100% / ~120s .. NOW"
axis_fmt: .asciz "0-%u KiB/s / AUTO"
fmt_pct: .asciz "%u%%"
fmt_kib: .asciz "%u KiB/s"
fmt_mib: .asciz "%u.%u MiB/s"
disk_read_path: .asciz "\\PhysicalDisk(_Total)\\Disk Read Bytes/sec"
disk_write_path: .asciz "\\PhysicalDisk(_Total)\\Disk Write Bytes/sec"
name_cpu: .asciz "01 / PROCESSOR"
name_ram: .asciz "02 / MEMORY"
name_gpu: .asciz "03 / GRAPHICS + VRAM"
name_disk: .asciz "04 / STORAGE"
name_net: .asciz "05 / NETWORK"
name_power: .asciz "POWER / BATTERY"
sub_cpu: .asciz "TOTAL LOAD / SYSTEM TIMES"
sub_ram: .asciz "PHYSICAL MEMORY LOAD"
sub_gpu: .asciz "BUSIEST HARDWARE ENGINE"
sub_disk: .asciz "ALL PHYSICAL DISKS"
sub_net: .asciz "HARDWARE ETHERNET / WI-FI"
sub_power: .asciz "BATTERY / SYSTEM STATUS"
fmt_mem: .asciz "%u.%u / %u.%u GiB"
fmt_vram: .asciz "%u MiB"
axis_vram: .asciz "0-%u MiB / AUTO"
ac_online: .asciz "AC ONLINE"
ac_offline: .asciz "AC OFFLINE"
ac_unknown: .asciz "POWER STATUS UNKNOWN"
gpu_path: .asciz "\\GPU Engine(*)\\Utilization Percentage"
vram_path: .asciz "\\GPU Adapter Memory(*)\\Dedicated Usage"
shared_gpu_path: .asciz "\\GPU Adapter Memory(*)\\Shared Usage"
hex_chars: .ascii "0123456789ABCDEF"
disk_dev_read_path: .asciz "\\PhysicalDisk(*)\\Disk Read Bytes/sec"
disk_dev_write_path: .asciz "\\PhysicalDisk(*)\\Disk Write Bytes/sec"
core_path: .asciz "\\Processor Information(*)\\% Processor Time"
.p2align 3
label_read: .asciz "READ"
label_write: .asciz "WRITE"
label_rx: .asciz "RECEIVE"
label_tx: .asciz "TRANSMIT"
.p2align 3
panels:
.long 0,-1,LIME,0
.quad name_cpu,sub_cpu,0,0
.long 0,0,0,0
.long 1,-1,CYAN,0
.quad name_ram,sub_ram,0,0
.long 0,0,0,0
.long 7,-1,PINK,0
.quad name_gpu,sub_gpu,0,0
.long 0,0,0,0
.long 2,3,ORANGE,YELLOW
.quad name_disk,sub_disk,label_read,label_write
.long 1,0,0,0
.long 4,5,BLUE,PURPLE
.quad name_net,sub_net,label_rx,label_tx
.long 1,0,0,0
.zero 64 # reserved descriptor slot
.long 6,-1,YELLOW,0
.quad name_power,sub_power,0,0
.long 0,0,0,0
.p2align 2
iid_factory: .long 0x770aae78
.word 0xf26f,0x4dba
.byte 0xa8,0x29,0x25,0x3c,0x83,0xd1,0xb3,0x87
disk_dev_fmt: .asciz "\\\\.\\PhysicalDrive%u"
.p2align 2
disk_property_query: .long 0,0,0
exp_capacity: .asciz "DEDICATED CAPACITY: %u MiB"
exp_seen: .asciz "DETECTED"
exp_missing: .asciz "NO CURRENT SAMPLE"
exp_limit: .asciz "REGISTRY LIMIT REACHED / RESTART TO RESCAN"
exp_axis_num: .asciz "%u"
exp_time: .asciz "~120s AGO"
exp_now: .asciz "NOW"
exp_title1: .asciz "01 / LOGICAL PROCESSOR"
exp_title2: .asciz "04 / PHYSICAL DISK"
exp_title3: .asciz "05 / NETWORK INTERFACE"
exp_title4: .asciz "03 / GRAPHICS ADAPTER"
exp_util: .asciz "UTILIZATION / %"
exp_read: .asciz "READ / THROUGHPUT"
exp_write: .asciz "WRITE / THROUGHPUT"
exp_rx: .asciz "RECEIVE / THROUGHPUT"
exp_tx: .asciz "TRANSMIT / THROUGHPUT"
exp_gpu: .asciz "BUSIEST ENGINE / %"
exp_vram: .asciz "DEDICATED USAGE"
.p2align 3
explorer_titles: .quad exp_title1,exp_title2,exp_title3,exp_title4
explorer_plot_labels: .quad exp_util,exp_util,exp_read,exp_write,exp_rx,exp_tx,exp_gpu,exp_vram
explorer_colors: .long LIME,ORANGE,BLUE,PINK
gpu_overview_load_axis: .asciz "0-100% / ~120s"
gpu_overview_mem_label: .asciz "DEDICATED VRAM"
nav_overview: .asciz "00 / OVERVIEW"
nav_cpu: .asciz "01 / PROCESSOR"
nav_ram: .asciz "02 / MEMORY"
nav_power: .asciz "POWER / BATTERY"
nav_index: .asciz "SYSTEM / DEVICE INDEX"
nav_cpu_title: .asciz "CPU / LOGICAL PROCESSOR MATRIX"
nav_cpu_hint: .asciz "SELECT A THREAD TO INSPECT / CLICK AGAIN TO RESET"
nav_core_fmt: .asciz "THREAD %s"
nav_cpu_count: .asciz "%u / %u LOGICAL CPU COUNTERS"
nav_total: .asciz "SYSTEM / TOTAL LOAD"
nav_thread: .asciz "THREAD / INDIVIDUAL LOAD"
nav_no_data: .asciz "NO DATA / WAITING FOR PROVIDER"
nav_scroll: .asciz "UP / DOWN   PGUP / PGDN"
nav_page: .asciz "%u / %u DEVICES"
nav_reg_limit: .asciz "REGISTRY LIMIT"
nav_battery: .asciz "BATTERY"
nav_power_fmt: .asciz "BATTERY %u%%"
nav_vram_fmt: .asciz "%u / %u MiB"
fmt_gib: .asciz "%u.%u GiB"
topo_fmt: .asciz "CORES %u / LOGICAL %u / SMT %s / SOCKETS %u"
smt_on: .asciz "ACTIVE"
smt_off: .asciz "INACTIVE"
topo_cache_fmt: .asciz "CACHE TOTAL KiB / L1 %u / L2 %u / L3 %u (0=UNREPORTED)"
topo_numa_fmt: .asciz "NUMA %u / GROUPS %u"
topo_numa_uptime_fmt: .asciz "NUMA %u / GROUPS %u / UP %uh"
str_fmt: .asciz "%s"
capacity_pair_fmt: .asciz "%s / %s"
shared_gpu_fmt: .asciz "SHARED %s"
capacity_axis_fmt: .asciz "0 - %s / CAPACITY OR PEAK"
rate_axis_fmt: .asciz "0 - %s / AUTO"
tick_100: .asciz "100"
tick_50: .asciz "50"
tick_0: .asciz "0"
topo_freq_fmt: .asciz "OS MHz %u / MAX %u"
topo_freq_only_fmt: .asciz "OS CLOCK %u MHz"
topo_freq_na: .asciz "CLOCK N/A"
topo_unknown: .asciz "TOPOLOGY UNAVAILABLE"
mem_capacity_title: .asciz "PHYSICAL CAPACITY / USED VS AVAILABLE"
mem_available: .asciz "AVAILABLE"
mem_used: .asciz "USED"
mem_commit: .asciz "COMMITTED"
mem_peak_fmt: .asciz "COMMIT PEAK %s"
mem_limit: .asciz "COMMIT LIMIT"
mem_cache: .asciz "SYSTEM CACHE"
mem_paged: .asciz "PAGED POOL"
mem_nonpaged: .asciz "NONPAGED POOL"
mem_processes: .asciz "SYSTEM PROCESSES"
.p2align 3
mem_tile_labels: .quad mem_commit,mem_limit,mem_cache,mem_paged,mem_nonpaged,mem_processes
perf_offsets: .byte 8,16,48,64,72
.p2align 3
one_million: .double 1000000.0
one_hundred: .double 100.0
disk_iops_path: .asciz "\\PhysicalDisk(*)\\Disk Transfers/sec"
disk_latency_path: .asciz "\\PhysicalDisk(*)\\Avg. Disk sec/Transfer"
disk_idle_path: .asciz "\\PhysicalDisk(*)\\% Idle Time"
ins_tick_fmt: .asciz "-%u samples"
ins_sample_fmt: .asciz "-%u samples / %s"
ins_min: .asciz "MIN"
ins_avg: .asciz "AVG"
ins_peak: .asciz "PEAK"
self_cpu_fmt: .asciz "%u.%u%u%%"
self_fmt: .asciz "SELF CPU %s / WS %s / PRIVATE %s"
num_fmt: .asciz "%u"
latency_fmt: .asciz "%u us"
link_fmt: .asciz "%u Mb/s"
disk_iops_label: .asciz "TRANSFERS / SEC"
disk_latency_label: .asciz "AVG LATENCY"
disk_active_label: .asciz "ACTIVE TIME"
net_link_label: .asciz "LINK RX / TX"
net_total_label: .asciz "TOTAL RX / TX"
net_errors_label: .asciz "ERRORS RX / TX"
net_discards_label: .asciz "DROPS RX / TX"
gpu_load_label: .asciz "BUSIEST ENGINE"
gpu_used_label: .asciz "DEDICATED USED"
gpu_total_label: .asciz "DEDICATED TOTAL"
.p2align 3
disk_summary_labels: .quad disk_iops_label,disk_latency_label,disk_active_label,disk_temp_label
net_summary_labels: .quad net_link_label,net_total_label,net_errors_label,net_discards_label
gpu_summary_labels: .quad gpu_load_label,gpu_used_label,gpu_total_label
engine_marker: .asciz "_engtype_"
engine_3d: .asciz "3D"
engine_compute: .asciz "Compute"
engine_copy: .asciz "Copy"
engine_encode: .asciz "VideoEncode"
engine_decode: .asciz "VideoDecode"
eng_l0: .asciz "3D"
eng_l1: .asciz "COMPUTE"
eng_l2: .asciz "COPY"
eng_l3: .asciz "ENCODE"
eng_l4: .asciz "DECODE"
eng_l5: .asciz "OTHER"
.p2align 3
engine_types: .quad engine_3d,engine_compute,engine_copy,engine_encode,engine_decode
engine_labels: .quad eng_l0,eng_l1,eng_l2,eng_l3,eng_l4,eng_l5
stat_labels: .quad ins_min,ins_avg,ins_peak
topo_core_label: .asciz "CORES / LOGICAL"
topo_pair_fmt: .asciz "%u / %u"
topo_smt_active: .asciz "SMT ACTIVE"
topo_smt_inactive: .asciz "SMT INACTIVE"
topo_cache_line: .asciz "L%u %u KiB"
topo_cache_na_line: .asciz "L%u N/A"
topo_socket_line: .asciz "SOCKETS %u"
topo_numa_line: .asciz "NUMA NODES %u"
topo_group_line: .asciz "CPU GROUPS %u"
topo_unknown_short: .asciz "N/A"
topo_clock_label: .asciz "OS REPORTED CLOCK"
topo_clock_line: .asciz "%u MHz"
topo_clock_max_line: .asciz "MAX %u MHz"
topo_clock_max_na_text: .asciz "MAX N/A"
topo_up_line: .asciz "UP %uh %um"
tick_75: .asciz "75"
tick_25: .asciz "25"
.data
inspect_x: .long -1
inspect_y: .long -1
nav_selected: .long -1
ui_dpi: .long 96
area_enabled: .long 1
nav_thread_id: .long -1
explorer_category: .long 1
.p2align 3
wc: .long 80,3
    .quad 0
    .long 0,0
    .quad 0,0,0,0,0,0,0
.bss
.p2align 3
instance: .zero 8
window: .zero 8
message: .zero 48
paintstruct: .zero 72
clientrect: .zero 16
paintdc: .zero 8
backdc: .zero 8
backbmp: .zero 8
oldbmp: .zero 8
drawdc: .zero 8
font_small: .zero 8
font_medium: .zero 8
font_big: .zero 8
pdh_query: .zero 8
disk_read_handle: .zero 8
disk_write_handle: .zero 8
pdh_value: .zero 16
idle_time: .zero 8
kernel_time: .zero 8
user_time: .zero 8
prev_total: .zero 8
prev_idle: .zero 8
memstatus: .zero 64
powerstatus: .zero 12
.p2align 3
iftable: .zero 8
net_prev_rx: .zero 8
net_prev_tx: .zero 8
net_prev_tick: .zero 8
net_qpc: .zero 8
net_freq: .zero 8
net_hash: .zero 8
net_count: .zero 8
cpu_ready: .zero 4
net_ready: .zero 4
pdh_ready: .zero 4
paused: .zero 4
# Worker-owned contiguous snapshot. UI uses a distinct copy.
.p2align 3
snapshot_begin:
next_slot: .zero 4
sample_count: .zero 4
values: .zero 36
history: .zero 4320
core_count: .zero 4
ram_used_mib: .zero 4
ram_total_mib: .zero 4
ac_state: .zero 4
registry_count: .zero 4
registry_overflow: .zero 4
registry_records: .zero REG_CAP*REG_SIZE
cpu_mhz: .zero 4
cpu_max_mhz: .zero 4
uptime_min: .zero 4
mem_extra: .zero 36
self_cpu_bp: .zero 4
self_ws_mib: .zero 4
self_private_mib: .zero 4
instrument_records: .zero REG_CAP*32
sensor_values: .zero 32
sensor_history: .zero 960 # temperature C, power W; same ring slot
snapshot_end:
.equ SNAP_BYTES,snapshot_end-snapshot_begin
.equ SNAP_DWORDS,SNAP_BYTES/4
.if SNAP_BYTES % 4
.error "Snapshot must be DWORD aligned"
.endif
.p2align 3
published: .zero SNAP_BYTES
render_snapshot: .zero SNAP_BYTES
.equ render_values,render_snapshot+(values-snapshot_begin)
.equ render_history,render_snapshot+(history-snapshot_begin)
.equ render_next_slot,render_snapshot+(next_slot-snapshot_begin)
.equ render_core_count,render_snapshot+(core_count-snapshot_begin)
.equ render_ram_used,render_snapshot+(ram_used_mib-snapshot_begin)
.equ render_ram_total,render_snapshot+(ram_total_mib-snapshot_begin)
.equ render_registry_count,render_snapshot+(registry_count-snapshot_begin)
.equ render_registry_overflow,render_snapshot+(registry_overflow-snapshot_begin)
.equ render_registry_records,render_snapshot+(registry_records-snapshot_begin)
.equ published_registry_records,published+(registry_records-snapshot_begin)
.equ render_cpu_mhz,render_snapshot+(cpu_mhz-snapshot_begin)
.equ render_cpu_max_mhz,render_snapshot+(cpu_max_mhz-snapshot_begin)
.equ render_uptime_min,render_snapshot+(uptime_min-snapshot_begin)
.equ render_mem_extra,render_snapshot+(mem_extra-snapshot_begin)
.equ render_ac,render_snapshot+(ac_state-snapshot_begin)
.p2align 3
.equ render_self_cpu,render_snapshot+(self_cpu_bp-snapshot_begin)
.equ render_self_ws,render_snapshot+(self_ws_mib-snapshot_begin)
.equ render_self_private,render_snapshot+(self_private_mib-snapshot_begin)
.equ render_instrument,render_snapshot+(instrument_records-snapshot_begin)
.equ render_sensors,render_snapshot+(sensor_values-snapshot_begin)
.equ render_sensor_history,render_snapshot+(sensor_history-snapshot_begin)
snapshot_lock: .zero 8
stop_event: .zero 8
worker_handle: .zero 8
pause_generation: .zero 4
worker_generation: .zero 4
snapshot_ready: .zero 4
published_generation: .zero 4
gpu_handle: .zero 8
vram_handle: .zero 8
shared_gpu_handle: .zero 8
core_handle: .zero 8
disk_dev_read: .zero 8
disk_dev_write: .zero 8
registry_key: .zero 96
array_size: .zero 4
array_count: .zero 4
.p2align 3
# Bounded static workspaces; no allocation during collection.
array_buffer: .zero 1048576
.p2align 3
array_ptr: .zero 8
array_capacity: .zero 4
gpu_keys: .zero 32768
gpu_sums: .zero 16384
basew: .zero 4
winw: .zero 4
winh: .zero 4
saved_dc: .zero 4
cardw: .zero 4
cardh: .zero 4
panel_no: .zero 4
card_x: .zero 4
cy: .zero 4
ix: .zero 4
iy: .zero 4
iw: .zero 4
ih: .zero 4
hx: .zero 4
fy: .zero 4
tempw: .zero 4
tx: .zero 4
ty: .zero 4
tx2: .zero 4
gx: .zero 4
gy: .zero 4
gw: .zero 4
gh: .zero 4
grid_x: .zero 4
grid_y: .zero 4
grid_i: .zero 4
scale: .zero 4
metric1: .zero 4
metric2: .zero 4
color1: .zero 4
color2: .zero 4
rateflag: .zero 4
.p2align 3
panel: .zero 8
ptitle: .zero 8
psub: .zero 8
label1: .zero 8
label2: .zero 8
valbuf: .zero 128
axisbuf: .zero 64

.p2align 3
explorer_accent: .zero 4
explorer_record: .zero 8
explorer_history: .zero 8
explorer_y: .zero 4
explorer_height: .zero 4
explorer_channel: .zero 4

.p2align 3
dxgi_count: .zero 4
.p2align 3
dxgi_desc: .zero 312
dxgi_records: .zero 16*112
cpu_name: .zero 49

disk_dev_pathbuf: .zero 64
.p2align 3
disk_property_buf: .zero 1024

.p2align 3
nav_ids: .zero 134*4
nav_count: .zero 4
nav_pos: .zero 4
nav_first: .zero 4
nav_rows: .zero 4
physical_w: .zero 4
physical_h: .zero 4
window_dpi: .zero 4
nav_i: .zero 4
nav_id: .zero 4
nav_col: .zero 4
nav_value: .zero 4
nav_name: .zero 8
nav_rec: .zero 8
nav_x: .zero 4
nav_y: .zero 4
nav_w: .zero 4
nav_h: .zero 4
nav_matrix_count: .zero 4
nav_matrix_ids: .zero 64*4
nav_matrix_keys: .zero 64*4
nav_matrix_top: .zero 4
nav_cellw: .zero 4
nav_cellh: .zero 4
nav_matrix_rows: .zero 4
nav_core_total: .zero 4
area_points: .zero 122*8
area_n: .zero 4
area_i: .zero 4
area_color: .zero 4

.p2align 3
topo_valid: .zero 4
topo_len: .zero 4
topo_counts:
topo_cores: .zero 4
topo_smt: .zero 4
topo_packages: .zero 4
topo_numa_count: .zero 4
topo_groups: .zero 4
topo_dies: .zero 4
topo_cache_kib: .zero 12
.p2align 3
topo_nodes: .zero 8192
topo_buffer: .zero 131072
power_cpu_buffer: .zero 1536
perf_info: .zero 104

mem_page_w: .zero 4
mem_page_y: .zero 4
mem_tile_i: .zero 4
mem_tile_x: .zero 4
mem_tile_y: .zero 4
mem_tile_w: .zero 4

capacity_text: .zero 32

.p2align 3
self_create: .zero 8
self_exit: .zero 8
self_kernel: .zero 8
self_user: .zero 8
self_prev: .zero 8
self_tick: .zero 8
self_ready: .zero 4
.p2align 3
self_memory: .zero 80
disk_iops_handle: .zero 8
disk_latency_handle: .zero 8
disk_idle_handle: .zero 8

inspect_enabled: .zero 4
inspect_stats: .zero 16
ins_box_x: .zero 4
ins_box_y: .zero 4
ins_line: .zero 128

self_cpu_text: .zero 32
self_ws_text: .zero 32
summary_ptr: .zero 8
summary_count: .zero 4
summary_stride: .zero 4
summary_i: .zero 4
summary_x: .zero 4
plot_x: .zero 4
plot_w: .zero 4
plot_split: .zero 4

engine_columns: .zero 4
engine_row_y: .zero 4
mem_columns: .zero 4
mem_rows: .zero 4
mem_tile_h: .zero 4
stats_x: .zero 4
stats_y: .zero 4
stats_values: .zero 16
stats_i: .zero 4
inspect_region_count: .zero 4
inspect_regions: .zero 16*64

.p2align 3
inspect_pair_ptr: .zero 8

.p2align 3
compose_dc: .zero 8
compose_bmp: .zero 8
compose_old: .zero 8
frame_valid: .zero 4
buffer_w: .zero 4
buffer_h: .zero 4
mouse_tracking: .zero 4
mouse_raw_x: .zero 4
mouse_raw_y: .zero 4
mouse_present: .zero 4
