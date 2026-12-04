# Same shell, separate source identity. NVML index != DXGI adapter index.
enter render_sensor_page
    mov eax,[rip+winw]
    sub eax,320
    mov [rsp+96],eax
    R 300,96,eax,34,SURFACE
    R 300,96,3,34,YELLOW
    F medium
    T 312,102,sensor_title,YELLOW
    F small
    # Same snapshot, independent providers: no adapter identity inference.
    mov eax,[rip+render_values+28]
    xor edx,edx
    call format_value_raw
    lea rcx,[rip+axisbuf]
    lea rdx,[rip+sensor_sub]
    lea r8,[rip+valbuf]
    call wsprintfA
    T 312,140,axisbuf,MUTED
    mov eax,[rip+render_sensors+28]
    call format_capacity
    lea rcx,[rip+axisbuf]
    lea rdx,[rip+sensor_identity_fmt]
    lea r8,[rip+valbuf]
    call wsprintfA
    T 312,160,axisbuf,MUTED
    mov eax,[rsp+96]
    sub eax,24
    xor edx,edx
    mov ecx,3
    div ecx
    mov [rsp+104],eax
    mov dword ptr [rsp+112],0
 sensor_tile_loop:
    mov eax,[rsp+112]
    xor edx,edx
    mov ecx,3
    div ecx
    mov ecx,edx
    mov edx,[rsp+104]
    add edx,12
    imul ecx,edx
    add ecx,300
    mov [rsp+116],ecx
    imul eax,84
    add eax,190
    mov [rsp+120],eax
    R [rsp+116],[rsp+120],[rsp+104],76,SURFACE
    R [rsp+116],[rsp+120],4,76,PINK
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
    test eax,eax
    jnz 1f
    mov r8d,[rdx+24]
1:  test r8d,r8d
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
    F medium
    mov ecx,[rsp+116]
    add ecx,12
    mov edx,[rsp+120]
    add edx,37
    T ecx,edx,valbuf,PINK
    inc dword ptr [rsp+112]
    cmp dword ptr [rsp+112],6
    jb sensor_tile_loop
    mov eax,[rip+winh]
    sub eax,750
    xor ecx,ecx
    test eax,eax
    cmovs eax,ecx
    mov ecx,140
    cmp eax,ecx
    cmovg eax,ecx
    mov [rip+sensor_extra_h],eax
    call render_sensor_histories
    mov edx,[rip+sensor_extra_h]
    add edx,566
    R 300,edx,[rsp+96],82,SURFACE
    F medium
    mov edx,[rip+sensor_extra_h]
    add edx,574
    T 312,edx,disk_sensor_label,ORANGE
    F small
    lea r8,[rip+disk_sensor_off_text]
    cmp dword ptr [rip+disk_sensor_on],0
    je 1f
    lea r8,[rip+disk_sensor_on_text]
1:  mov ecx,312
    mov edx,[rip+sensor_extra_h]
    add edx,600
    mov r9d,WHITE
    call draw_text
    mov edx,[rip+sensor_extra_h]
    add edx,620
    T 312,edx,disk_sensor_note,MUTED
    mov edx,[rip+sensor_extra_h]
    add edx,660
    T 312,edx,sensor_studio_hint,MUTED
leave
# Compact sensor history panels. Independent #0 identity, no fake join to DXGI.
enter render_sensor_histories
    mov eax,[rip+winw]
    sub eax,332
    shr eax,1
    mov [rsp+96],eax
    mov dword ptr [rsp+104],0
sensor_hist_plot:
    mov eax,[rsp+96]
    add eax,12
    imul eax,[rsp+104]
    add eax,300
    mov [rsp+108],eax
    mov r9d,[rip+sensor_extra_h]
    add r9d,194
    R [rsp+108],360,[rsp+96],r9d,SURFACE
    F small
    mov ecx,[rsp+108]
    add ecx,10
    mov edx,368
    lea r8,[rip+sensor_hist_temp]
    cmp dword ptr [rsp+104],0
    je 1f
    lea r8,[rip+sensor_hist_power]
1:  mov r9d,PINK
    call draw_text
    mov eax,[rsp+108]
    add eax,62
    mov [rip+gx],eax
    mov dword ptr [rip+gy],400
    mov eax,[rsp+96]
    sub eax,72
    mov [rip+gw],eax
    mov eax,[rip+sensor_extra_h]
    add eax,122
    mov [rip+gh],eax
    R [rip+gx],[rip+gy],[rip+gw],[rip+gh],BG
    mov eax,[rsp+104]
    imul eax,480
    lea rdx,[rip+render_sensor_history]
    add rax,rdx
    mov [rsp+112],rax
    # Explicit unit and series identity; never inherit a previous page's metadata.
    mov dword ptr [rip+inspect_enabled],1
    mov qword ptr [rip+inspect_pair_ptr],0
    mov dword ptr [rip+rateflag],UNIT_CELSIUS
    mov dword ptr [rip+scale],100
    cmp dword ptr [rsp+104],0
    je 1f
    mov dword ptr [rip+rateflag],UNIT_WATTS
    mov dword ptr [rip+scale],50
1:  mov rcx,rax
    call find_scale_ptr
    # Round up in 50-unit steps; avoid overflowing on invalid extreme values.
    mov eax,[rip+scale]
    cmp eax,2147483599
    ja sensor_hist_grid
    add eax,49
    xor edx,edx
    mov ecx,50
    div ecx
    imul eax,50
    mov [rip+scale],eax
sensor_hist_grid:
    mov dword ptr [rsp+120],0
sensor_hist_axis:
    mov eax,[rip+gh]
    sub eax,2
    imul eax,[rsp+120]
    shr eax,1
    add eax,400
    mov [rsp+124],eax
    R [rip+gx],[rsp+124],[rip+gw],1,GRID
    mov eax,2
    sub eax,[rsp+120]
    mov ecx,[rip+scale]
    mul rcx
    shr rax,1
    mov edx,[rip+rateflag]
    call format_value_raw
    mov ecx,[rsp+108]
    add ecx,10
    mov edx,[rsp+124]
    sub edx,6
    T ecx,edx,valbuf,MUTED
    inc dword ptr [rsp+120]
    cmp dword ptr [rsp+120],3
    jb sensor_hist_axis
    mov dword ptr [rip+area_enabled],1
    mov rcx,[rsp+112]
    mov edx,PINK
    call graph_series_ptr
    mov edx,[rip+sensor_extra_h]
    add edx,532
    T [rip+gx],edx,sensor_hist_time,MUTED
    inc dword ptr [rsp+104]
    cmp dword ptr [rsp+104],2
    jb sensor_hist_plot
leave
.section .rdata,"dr"
nav_sensors: .asciz "Sensors"
sensor_hist_temp: .asciz "GPU TEMP #0 / HISTORY"
sensor_hist_power: .asciz "GPU POWER #0 / HISTORY"
sensor_hist_time: .asciz "~120s AGO / NOW"
sensor_studio_hint: .asciz "H: OVERLAY STUDIO / O: TOGGLE HUD"
sensor_title: .asciz "Hardware sensors"
sensor_sub: .asciz "PDH ENGINE (SYSTEM) %s / NVML #0 BELOW"
sensor_identity_fmt: .asciz "NVML #0 / FB USED %s / INDEPENDENT DEVICE INDEX"
sensor_count_label: .asciz "GPU #0 / NVML LOAD"
sensor_temperature_label: .asciz "GPU #0 / TEMPERATURE"
sensor_power_label: .asciz "GPU #0 / POWER"
sensor_graphics_label: .asciz "GPU #0 / GRAPHICS CLOCK"
sensor_memory_label: .asciz "GPU #0 / MEMORY CLOCK"
sensor_fan_label: .asciz "GPU #0 / FAN"
sensor_power_fmt: .asciz "%u W"
sensor_mhz_fmt: .asciz "%u MHz"
disk_temp_fmt: .asciz "%u \302\260C"
disk_temp_label: .asciz "TEMP / 15 TICKS"
disk_sensor_label: .asciz "STORAGE / TEMPERATURE"
disk_sensor_off_text: .asciz "OFF / PRESS D TO ENABLE"
disk_sensor_on_text: .asciz "ON / PRESS D TO DISABLE / SEE DISK PAGE"
disk_sensor_note: .asciz "Driver-dependent. Polling may wake sleeping disks."
hud_keys_hint: .asciz "O: HUD / CTRL+SHIFT+B: BACKGROUND / TRAY MENU"
hud_keys_hint2: .asciz "CTRL+SHIFT+P: PRESET / K: CORNER / A: ALPHA (SAME MODIFIERS)"
.p2align 3
sensor_labels: .quad sensor_count_label,sensor_temperature_label,sensor_power_label,sensor_graphics_label,sensor_memory_label,sensor_fan_label
sensor_formats: .quad fmt_pct,disk_temp_fmt,sensor_power_fmt,sensor_mhz_fmt,sensor_mhz_fmt,fmt_pct
.text

.bss
.p2align 2
sensor_extra_h: .zero 4
.text
