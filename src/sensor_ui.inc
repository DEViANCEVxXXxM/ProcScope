# Same shell, separate source identity. NVML index != DXGI adapter index.
enter render_sensor_page
    mov eax,[rip+winw]
    sub eax,320
    mov [rsp+96],eax
    R 300,96,eax,34,YELLOW
    F medium
    T 312,102,sensor_title,INK
    F small
    T 312,140,sensor_sub,MUTED
    T 312,160,sensor_identity,MUTED
    mov eax,[rsp+96]
    sub eax,12
    shr eax,1
    mov [rsp+104],eax
    mov dword ptr [rsp+112],0
 sensor_tile_loop:
    mov eax,[rsp+112]
    mov ecx,eax
    and ecx,1
    mov edx,[rsp+104]
    add edx,12
    imul ecx,edx
    add ecx,300
    mov [rsp+116],ecx
    shr eax,1
    imul eax,108
    add eax,190
    mov [rsp+120],eax
    R [rsp+116],[rsp+120],[rsp+104],96,SURFACE
    R [rsp+116],[rsp+120],4,96,PINK
    F small
    mov eax,[rsp+112]
    lea rdx,[rip+sensor_labels]
    mov r8,[rdx+rax*8]
    mov ecx,[rsp+116]
    add ecx,12
    mov edx,[rsp+120]
    add edx,12
    mov r9d,MUTED
    call draw_text
    mov eax,[rsp+112]
    lea rdx,[rip+render_sensors]
    mov r8d,[rdx+rax*4]
    test r8d,r8d
    js sensor_tile_na
    cmp eax,2
    jne 2f
    mov eax,r8d
    xor edx,edx
    mov ecx,1000
    div ecx
    mov r8d,eax
    mov eax,[rsp+112]
2:  lea rdx,[rip+sensor_formats]
    mov rdx,[rdx+rax*8]
    lea rcx,[rip+valbuf]
    call wsprintfA
    jmp sensor_tile_draw
 sensor_tile_na:
    mov dword ptr [rip+valbuf],0x00412f4e
 sensor_tile_draw:
    F big
    mov ecx,[rsp+116]
    add ecx,12
    mov edx,[rsp+120]
    add edx,38
    T ecx,edx,valbuf,PINK
    inc dword ptr [rsp+112]
    cmp dword ptr [rsp+112],6
    jb sensor_tile_loop
    R 300,526,[rsp+96],84,SURFACE
    F medium
    T 312,534,disk_sensor_label,ORANGE
    F small
    lea r8,[rip+disk_sensor_off_text]
    cmp dword ptr [rip+disk_sensor_on],0
    je 1f
    lea r8,[rip+disk_sensor_on_text]
1:  mov ecx,312
    mov edx,560
    mov r9d,WHITE
    call draw_text
    T 312,580,disk_sensor_note,MUTED
    F small
    T 312,628,hud_keys_hint,MUTED
    T 312,648,hud_keys_hint2,MUTED
leave
.section .rdata,"dr"
nav_sensors: .asciz "06 / SENSORS + HUD"
sensor_title: .asciz "06 / HARDWARE SENSORS"
sensor_sub: .asciz "NVML / OPTIONAL NVIDIA DRIVER TELEMETRY"
sensor_identity: .asciz "NVIDIA INDEX 0 / NOT MAPPED TO THE DXGI DEVICE LIST"
sensor_count_label: .asciz "NVML DEVICE COUNT"
sensor_temperature_label: .asciz "NVIDIA #0 / TEMPERATURE"
sensor_power_label: .asciz "NVIDIA #0 / POWER"
sensor_graphics_label: .asciz "NVIDIA #0 / GRAPHICS CLOCK"
sensor_memory_label: .asciz "NVIDIA #0 / MEMORY CLOCK"
sensor_fan_label: .asciz "NVIDIA #0 / FAN"
sensor_power_fmt: .asciz "%u W"
sensor_mhz_fmt: .asciz "%u MHz"
disk_temp_fmt: .asciz "%u C"
disk_temp_label: .asciz "TEMP / 15 TICKS"
disk_sensor_label: .asciz "STORAGE / TEMPERATURE"
disk_sensor_off_text: .asciz "OFF / D ENABLES OPTIONAL POLLING"
disk_sensor_on_text: .asciz "ON / D DISABLES / SEE INDIVIDUAL DISK PAGE"
disk_sensor_note: .asciz "Read-only, driver-dependent. Polling may wake sleeping disks."
hud_keys_hint: .asciz "O: HUD / CTRL+SHIFT+B: BACKGROUND / TRAY MENU"
hud_keys_hint2: .asciz "CTRL+SHIFT+P: PRESET / K: CORNER / A: ALPHA (SAME MODIFIERS)"
.p2align 3
sensor_labels: .quad sensor_count_label,sensor_temperature_label,sensor_power_label,sensor_graphics_label,sensor_memory_label,sensor_fan_label
sensor_formats: .quad num_fmt,disk_temp_fmt,sensor_power_fmt,sensor_mhz_fmt,sensor_mhz_fmt,fmt_pct
.text
