.section .rdata,"dr"
classname: .asciz "ProcScopeNative"
titlebar: .asciz "ProcScope / Device Explorer 0.3"
err_start: .asciz "Could not initialize ProcScope."
mono: .asciz "Consolas"
brand: .asciz "PROC//SCOPE"
tagline: .asciz "SYSTEM TELEMETRY   /   NATIVE X64   /   003"
live_msg: .asciz "LIVE // 1s TICK"
pause_msg: .asciz "PAUSED // HOLD"
space_msg: .asciz "SPACE: PAUSE / RESUME"
footer: .asciz "PS-003  /  120 SAMPLES  /  LOCAL ONLY  /  N/A = NO VALID DATA"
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
name_gpu: .asciz "03 / GRAPHICS"
name_disk: .asciz "04 / STORAGE"
name_net: .asciz "05 / NETWORK"
name_power: .asciz "07 / POWER"
sub_cpu: .asciz "CPU BUSY / SYSTEM TIMES"
sub_ram: .asciz "PHYSICAL MEMORY LOAD"
sub_gpu: .asciz "BUSIEST ENGINE / ALL ADAPTERS"
sub_disk: .asciz "PHYSICAL DISKS / AGGREGATE"
sub_net: .asciz "ACTIVE HARDWARE ETH / WI-FI"
sub_power: .asciz "BATTERY / SYSTEM STATUS"
name_vram: .asciz "06 / VIDEO MEMORY"
sub_vram: .asciz "DEDICATED USAGE / ALL ADAPTERS"
fmt_mem: .asciz "%u.%u / %u.%u GiB"
fmt_vram: .asciz "%u MiB"
axis_vram: .asciz "0-%u MiB / AUTO"
core_label: .asciz "LOGICAL CPU / FIRST 64"
core_missing: .asciz "CORE DATA N/A"
ac_online: .asciz "AC ONLINE"
ac_offline: .asciz "AC OFFLINE"
ac_unknown: .asciz "POWER STATUS UNKNOWN"
gpu_path: .asciz "\\GPU Engine(*)\\Utilization Percentage"
vram_path: .asciz "\\GPU Adapter Memory(*)\\Dedicated Usage"
hex_chars: .ascii "0123456789ABCDEF"
disk_dev_read_path: .asciz "\\PhysicalDisk(*)\\Disk Read Bytes/sec"
disk_dev_write_path: .asciz "\\PhysicalDisk(*)\\Disk Write Bytes/sec"
core_path: .asciz "\\Processor Information(*)\\% Processor Time"
.p2align 3
layout_table: .long 0,0,2, 2,0,1, 0,1,1, 1,1,1, 2,1,1, 0,2,2, 2,2,1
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
.long 8,-1,PINK,0
.quad name_vram,sub_vram,0,0
.long 2,0,0,0
.long 6,-1,YELLOW,0
.quad name_power,sub_power,0,0
.long 0,0,0,0
.p2align 2
iid_factory: .long 0x7b7166ec
.word 0x21c7,0x44ae
.byte 0xb2,0x1a,0xc9,0xae,0x32,0x1a,0xe3,0x69
disk_dev_fmt: .asciz "\\\\.\\PhysicalDrive%u"
.p2align 2
disk_property_query: .long 0,0,0
exp_capacity: .asciz "DEDICATED CAPACITY: %u MiB"
exp_nav_back: .asciz "[TAB] OVERVIEW"
exp_nav: .asciz "[TAB] DEVICE EXPLORER"
exp_count_fmt: .asciz "%u ITEMS / %u TOTAL"
exp_seen: .asciz "DETECTED"
exp_missing: .asciz "NO CURRENT SAMPLE"
exp_keys: .asciz "UP/DOWN / PGUP/PGDN"
exp_limit: .asciz "REGISTRY LIMIT REACHED / RESTART TO RESCAN"
exp_empty: .asciz "NO DEVICES DETECTED FOR THIS CATEGORY"
exp_axis_num: .asciz "%u"
exp_time: .asciz "~120s AGO"
exp_now: .asciz "NOW"
exp_tab1: .asciz "1 CPU"
exp_tab2: .asciz "2 DISK"
exp_tab3: .asciz "3 NET"
exp_tab4: .asciz "4 GPU"
exp_title1: .asciz "01 / LOGICAL PROCESSOR"
exp_title2: .asciz "02 / PHYSICAL DISK"
exp_title3: .asciz "03 / NETWORK INTERFACE"
exp_title4: .asciz "04 / GRAPHICS ADAPTER"
exp_util: .asciz "UTILIZATION / %"
exp_read: .asciz "READ / KiB/s"
exp_write: .asciz "WRITE / KiB/s"
exp_rx: .asciz "RECEIVE / KiB/s"
exp_tx: .asciz "TRANSMIT / KiB/s"
exp_gpu: .asciz "BUSIEST ENGINE / %"
exp_vram: .asciz "DEDICATED USAGE / MiB"
.p2align 3
explorer_tabs: .quad exp_tab1,exp_tab2,exp_tab3,exp_tab4
explorer_titles: .quad exp_title1,exp_title2,exp_title3,exp_title4
explorer_plot_labels: .quad exp_util,exp_util,exp_read,exp_write,exp_rx,exp_tx,exp_gpu,exp_vram
explorer_colors: .long LIME,ORANGE,BLUE,PINK
.data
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
core_values: .zero 256
ram_used_mib: .zero 4
ram_total_mib: .zero 4
ac_state: .zero 4
registry_count: .zero 4
registry_overflow: .zero 4
registry_records: .zero REG_CAP*REG_SIZE
snapshot_end:
.if (snapshot_end-snapshot_begin) != SNAP_BYTES
.error "Snapshot ABI size mismatch"
.endif
.p2align 3
published: .zero SNAP_BYTES
render_snapshot: .zero SNAP_BYTES
.equ render_values,render_snapshot+(values-snapshot_begin)
.equ render_history,render_snapshot+(history-snapshot_begin)
.equ render_next_slot,render_snapshot+(next_slot-snapshot_begin)
.equ render_core_count,render_snapshot+(core_count-snapshot_begin)
.equ render_core_values,render_snapshot+(core_values-snapshot_begin)
.equ render_ram_used,render_snapshot+(ram_used_mib-snapshot_begin)
.equ render_ram_total,render_snapshot+(ram_total_mib-snapshot_begin)
.equ render_registry_count,render_snapshot+(registry_count-snapshot_begin)
.equ render_registry_overflow,render_snapshot+(registry_overflow-snapshot_begin)
.equ render_registry_records,render_snapshot+(registry_records-snapshot_begin)
.equ render_ac,render_snapshot+(ac_state-snapshot_begin)
.p2align 3
snapshot_lock: .zero 8
stop_event: .zero 8
worker_handle: .zero 8
pause_generation: .zero 4
worker_generation: .zero 4
snapshot_ready: .zero 4
published_generation: .zero 4
gpu_handle: .zero 8
vram_handle: .zero 8
core_handle: .zero 8
disk_dev_read: .zero 8
disk_dev_write: .zero 8
registry_key: .zero 96
array_size: .zero 4
array_count: .zero 4
.p2align 3
# Bounded static workspaces; no allocation during collection.
array_buffer: .zero 1048576
gpu_keys: .zero 32768
gpu_sums: .zero 16384
basew: .zero 4
core_i: .zero 4
core_x: .zero 4
core_w: .zero 4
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
valbuf: .zero 64
axisbuf: .zero 64

.p2align 3
explorer_mode: .zero 4
explorer_count_value: .zero 4
explorer_selection: .zero 4
explorer_first: .zero 4
explorer_indices: .zero REG_CAP*4
explorer_row: .zero 4
explorer_accent: .zero 4
explorer_record: .zero 8
explorer_history: .zero 8
explorer_y: .zero 4
explorer_height: .zero 4
explorer_channel: .zero 4
explorer_short: .zero 96

.p2align 3
dxgi_count: .zero 4
.p2align 3
dxgi_desc: .zero 304
dxgi_records: .zero 16*112
cpu_name: .zero 49

disk_dev_pathbuf: .zero 64
.p2align 3
disk_property_buf: .zero 1024
