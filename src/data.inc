.section .rdata,"dr"
classname: .asciz "ProcScopeNative"
titlebar: .asciz "ProcScope / Native Telemetry 0.1"
err_start: .asciz "Could not initialize ProcScope."
mono: .asciz "Consolas"
brand: .asciz "PROC//SCOPE"
tagline: .asciz "SYSTEM TELEMETRY   /   NATIVE X64   /   001"
live_msg: .asciz "LIVE // 1s TICK"
pause_msg: .asciz "PAUSED // HOLD"
space_msg: .asciz "SPACE: PAUSE / RESUME"
footer: .asciz "PS-001  /  120 SAMPLES  /  LOCAL ONLY  /  N/A = NO VALID DATA"
small_msg: .asciz "Increase window size to see the dashboard."
axis_pct: .asciz "0-100%  /  120 samples"
axis_fmt: .asciz "0-%u KiB/s  /  AUTO"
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
name_power: .asciz "06 / POWER"
sub_cpu: .asciz "CPU BUSY / SYSTEM TIMES"
sub_ram: .asciz "PHYSICAL MEMORY LOAD"
sub_gpu: .asciz "GPU + VRAM / PROVIDER PENDING"
sub_disk: .asciz "PHYSICAL DISKS / AGGREGATE"
sub_net: .asciz "ACTIVE HARDWARE ETH / WI-FI"
sub_power: .asciz "BATTERY / SYSTEM STATUS"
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
.long 6,-1,YELLOW,0
.quad name_power,sub_power,0,0
.long 0,0,0,0
.data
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
next_slot: .zero 4
sample_count: .zero 4
values: .zero 32
history: .zero 3840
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
