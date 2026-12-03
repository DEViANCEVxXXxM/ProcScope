# UI-thread only. No injection, no hooks. Explicit opt-in HUD and background.
enter init_background
    mov dword ptr [rip+hotkey_mask],0
    lea rcx,[rip+taskbar_message_name]
    call RegisterWindowMessageA
    mov [rip+taskbar_message],eax
    mov dword ptr [rip+tray_data],528
    mov rax,[rip+window]
    mov [rip+tray_data+8],rax
    mov dword ptr [rip+tray_data+16],1
    mov dword ptr [rip+tray_data+20],7
    mov dword ptr [rip+tray_data+24],0x8001
    xor ecx,ecx
    mov edx,32512
    call LoadIconA
    mov [rip+tray_data+32],rax
    mov dword ptr [rip+tray_data+40],0x636f7250 # Proc
    mov dword ptr [rip+tray_data+44],0x706f6353 # Scop
    mov byte ptr [rip+tray_data+48],'e'
    call tray_add
    mov dword ptr [rsp+96],0
1:  mov eax,[rsp+96]
    mov ecx,eax
    lea rdx,[rip+hotkey_keys]
    mov r9d,[rdx+rax*4]
    lea edx,[ecx+1]
    mov rcx,[rip+window]
    mov r8d,0x4006 # MOD_NOREPEAT | CONTROL | SHIFT
    call RegisterHotKey
    test eax,eax
    jz 2f
    mov ecx,[rsp+96]
    bts dword ptr [rip+hotkey_mask],ecx
2:  inc dword ptr [rsp+96]
    cmp dword ptr [rsp+96],5
    jb 1b
leave
enter tray_add
    xor ecx,ecx
    lea rdx,[rip+tray_data]
    call Shell_NotifyIconA
    mov [rip+tray_ready],eax
leave
enter cleanup_background
    mov dword ptr [rsp+96],1
1:  mov rcx,[rip+window]
    mov edx,[rsp+96]
    call UnregisterHotKey
    inc dword ptr [rsp+96]
    cmp dword ptr [rsp+96],6
    jb 1b
    mov ecx,2
    lea rdx,[rip+tray_data]
    call Shell_NotifyIconA
    mov dword ptr [rip+tray_ready],0
    mov rcx,[rip+hud_window]
    test rcx,rcx
    jz 2f
    call DestroyWindow
    mov qword ptr [rip+hud_window],0
2: leave
enter show_main
    mov rcx,[rip+window]
    mov edx,9 # restore
    call ShowWindow
    mov rcx,[rip+window]
    call SetForegroundWindow
    mov dword ptr [rip+frame_valid],0
    mov rcx,[rip+window]
    xor edx,edx
    xor r8d,r8d
    call InvalidateRect
leave
enter toggle_background
    mov rcx,[rip+window]
    call IsWindowVisible
    test eax,eax
    jz 1f
    cmp dword ptr [rip+tray_ready],0
    je 1f # never hide without a recovery path
    mov rcx,[rip+window]
    xor edx,edx
    call ShowWindow
    jmp 2f
1:  call show_main
2: leave
enter hud_create
    cmp dword ptr [rip+hud_class_ready],0
    jne hud_class_ok
    mov rax,[rip+instance]
    mov [rip+hud_wc+24],rax
    lea rax,[rip+hud_proc]
    mov [rip+hud_wc+8],rax
    lea rax,[rip+hud_class]
    mov [rip+hud_wc+64],rax
    lea rcx,[rip+hud_wc]
    call RegisterClassExA
    test ax,ax
    jz hud_create_end
    mov dword ptr [rip+hud_class_ready],1
hud_class_ok:
    mov ecx,0x080800a8 # NOACTIVATE LAYERED TOOLWINDOW TRANSPARENT TOPMOST
    lea rdx,[rip+hud_class]
    lea r8,[rip+hud_title]
    mov r9d,0x80000000 # WS_POPUP
    mov qword ptr [rsp+32],0
    mov qword ptr [rsp+40],0
    mov qword ptr [rsp+48],420
    mov qword ptr [rsp+56],196
    mov qword ptr [rsp+64],0
    mov qword ptr [rsp+72],0
    mov rax,[rip+instance]
    mov [rsp+80],rax
    mov qword ptr [rsp+88],0
    call CreateWindowExA
    mov [rip+hud_window],rax
hud_create_end:
leave
# Choose monitor of current foreground window when enabling; hold position until toggle.
enter hud_monitor
    call GetForegroundWindow
    mov rcx,rax
    mov edx,1 # nearest/primary if none
    call MonitorFromWindow
    mov rcx,rax
    lea rdx,[rip+hud_monitor_info]
    mov dword ptr [rdx],40
    call GetMonitorInfoA
    test eax,eax
    jz 1f
    mov eax,[rip+hud_monitor_info+20]
    mov [rip+hud_left],eax
    mov eax,[rip+hud_monitor_info+24]
    mov [rip+hud_top],eax
    mov eax,[rip+hud_monitor_info+28]
    mov [rip+hud_right],eax
    mov eax,[rip+hud_monitor_info+32]
    mov [rip+hud_bottom],eax
1: leave
enter hud_layout
    mov eax,[rip+hud_preset]
    lea rdx,[rip+hud_heights]
    mov eax,[rdx+rax*4]
    mov [rsp+96],eax
    mov ecx,[rip+hud_left]
    add ecx,12
    mov edx,[rip+hud_top]
    add edx,12
    test dword ptr [rip+hud_corner],1
    jz 1f
    mov ecx,[rip+hud_right]
    sub ecx,432
1:  test dword ptr [rip+hud_corner],2
    jz 2f
    mov edx,[rip+hud_bottom]
    sub edx,[rsp+96]
    sub edx,12
2:  mov r8d,ecx
    mov r9d,edx
    mov rcx,[rip+hud_window]
    mov rdx,-1
    mov qword ptr [rsp+32],420
    mov eax,[rsp+96]
    mov [rsp+40],rax
    mov qword ptr [rsp+48],0x10 # NOACTIVATE
    call SetWindowPos
    call hud_apply_alpha
    mov rcx,[rip+hud_window]
    xor edx,edx
    xor r8d,r8d
    call InvalidateRect
leave
enter hud_apply_alpha
    mov rcx,[rip+hud_window]
    mov edx,0x00101210 # BG color key
    mov r8d,255
    mov r9d,1 # transparent background, opaque text
    cmp dword ptr [rip+hud_alpha],0
    je 1f
    mov r8d,[rip+hud_alpha]
    mov r9d,2 # uniform alpha
1:  call SetLayeredWindowAttributes
leave
enter toggle_hud
    cmp qword ptr [rip+hud_window],0
    jne 1f
    call hud_create
    cmp qword ptr [rip+hud_window],0
    je 3f
1:  cmp dword ptr [rip+hud_visible],0
    je 2f
    mov dword ptr [rip+hud_visible],0
    mov rcx,[rip+hud_window]
    xor edx,edx
    call ShowWindow
    jmp 3f
2:  call hud_monitor
    call hud_layout
    mov rcx,[rip+hud_window]
    mov edx,4 # SW_SHOWNOACTIVATE
    call ShowWindow
    mov dword ptr [rip+hud_visible],1
3: leave
enter hud_cycle_preset
    inc dword ptr [rip+hud_preset]
    and dword ptr [rip+hud_preset],3
    cmp dword ptr [rip+hud_visible],0
    je 1f
    call hud_layout
1: leave
enter hud_cycle_corner
    inc dword ptr [rip+hud_corner]
    and dword ptr [rip+hud_corner],3
    cmp dword ptr [rip+hud_visible],0
    je 1f
    call hud_layout
1: leave
enter hud_cycle_alpha
    mov eax,[rip+hud_alpha]
    cmp eax,0
    jne 1f
    mov eax,255
    jmp 3f
1:  cmp eax,255
    jne 2f
    mov eax,210
    jmp 3f
2:  xor eax,eax
3:  mov [rip+hud_alpha],eax
    cmp dword ptr [rip+hud_visible],0
    je 4f
    call hud_layout
4: leave
# ECX command id: 1 toggle HUD, 2 dashboard, 3 preset, 4 corner, 5 opacity, 6 exit.
enter background_command
    cmp ecx,1
    jne 1f
    call toggle_hud
    jmp 7f
1:  cmp ecx,2
    jne 2f
    call toggle_background
    jmp 7f
2:  cmp ecx,3
    jne 3f
    call hud_cycle_preset
    jmp 7f
3:  cmp ecx,4
    jne 4f
    call hud_cycle_corner
    jmp 7f
4:  cmp ecx,5
    jne 5f
    call hud_cycle_alpha
    jmp 7f
5:  cmp ecx,6
    jne 7f
    mov rcx,[rip+window]
    call DestroyWindow
7: leave
enter tray_menu
    call CreatePopupMenu
    test rax,rax
    jz menu_done
    mov [rsp+96],rax
    mov dword ptr [rsp+104],0
menu_loop:
    mov eax,[rsp+104]
    lea rdx,[rip+menu_names]
    mov r9,[rdx+rax*8]
    lea r8d,[eax+1]
    xor edx,edx
    mov rcx,[rsp+96]
    call AppendMenuA
    inc dword ptr [rsp+104]
    cmp dword ptr [rsp+104],6
    jb menu_loop
    lea rcx,[rsp+112]
    call GetCursorPos
    test eax,eax
    jz menu_cleanup
    mov rcx,[rip+window]
    call SetForegroundWindow
    mov rcx,[rsp+96]
    mov edx,0x102 # RETURNCMD RIGHTBUTTON
    mov r8d,[rsp+112]
    mov r9d,[rsp+116]
    mov qword ptr [rsp+32],0
    mov rax,[rip+window]
    mov [rsp+40],rax
    mov qword ptr [rsp+48],0
    call TrackPopupMenu
    mov [rsp+120],eax
    mov rcx,[rip+window]
    xor edx,edx
    xor r8d,r8d
    xor r9d,r9d
    call PostMessageA
    mov ecx,[rsp+120]
    call background_command
menu_cleanup:
    mov rcx,[rsp+96]
    call DestroyMenu
menu_done:
leave
# HUD drawing uses a separate paint DC and stock fixed font. No main render globals.
# ECX row index, RDX NUL text, R8D color.
enter hud_text
    mov [rsp+96],ecx
    mov [rsp+104],rdx
    mov rcx,[rip+hud_dc]
    mov edx,r8d
    call SetTextColor
    mov rcx,[rsp+104]
    call lstrlenA
    mov [rsp+32],rax
    mov rcx,[rip+hud_dc]
    mov edx,12
    mov r8d,[rsp+96]
    imul r8d,20
    add r8d,6
    mov r9,[rsp+104]
    call TextOutA
leave
# ECX metric value, EDX row, R8 label, R9 format (one unsigned). -1 is N/A.
enter hud_metric
    mov [rsp+96],edx
    mov r10d,ecx
    cmp edx,6
    jne 2f
    test ecx,ecx
    js 2f
    mov eax,ecx
    xor edx,edx
    mov ecx,1000
    div ecx
    mov r10d,eax
2:  mov [rsp+104],r8
    mov [rsp+112],r9
    lea rcx,[rip+hud_line]
    mov rdx,r9
    mov r9d,r10d
    test r10d,r10d
    jns 1f
    lea rdx,[rip+hud_na_fmt]
1:  call wsprintfA
    mov ecx,[rsp+96]
    lea rdx,[rip+hud_line]
    lea rax,[rip+hud_colors]
    mov r8d,[rax+rcx*4]
    call hud_text
leave
.macro HM value,row,label,fmt
    mov ecx,dword ptr [rip+\value]
    mov edx,\row
    lea r8,[rip+\label]
    lea r9,[rip+\fmt]
    call hud_metric
.endm
enter hud_draw
    # GetStockObject only takes index in ECX
    mov ecx,18
    call GetStockObject
    mov rdx,rax
    mov rcx,[rip+hud_dc]
    call SelectObject
    mov rcx,[rip+hud_dc]
    mov edx,BG
    call SetDCBrushColor
    mov rcx,[rip+hud_dc]
    xor edx,edx
    xor r8d,r8d
    mov r9d,420
    mov eax,[rip+hud_preset]
    lea rdx,[rip+hud_heights]
    mov eax,[rdx+rax*4]
    xor edx,edx
    mov [rsp+32],rax
    mov qword ptr [rsp+40],0xf00021
    call PatBlt
    mov rcx,[rip+hud_dc]
    mov edx,LIME
    call SetDCBrushColor
    mov rcx,[rip+hud_dc]
    xor edx,edx
    xor r8d,r8d
    mov r9d,4
    mov eax,[rip+hud_preset]
    lea rdx,[rip+hud_heights]
    mov eax,[rdx+rax*4]
    xor edx,edx
    mov [rsp+32],rax
    mov qword ptr [rsp+40],0xf00021
    call PatBlt
    mov ecx,16 # SYSTEM_FIXED_FONT
    call GetStockObject
    mov rdx,rax
    mov rcx,[rip+hud_dc]
    call SelectObject
    mov rcx,[rip+hud_dc]
    mov edx,1
    call SetBkMode
    xor ecx,ecx
    lea rdx,[rip+hud_live]
    cmp dword ptr [rip+paused],0
    je 1f
    lea rdx,[rip+hud_paused]
1:  mov r8d,LIME
    call hud_text
    HM render_values,1,hud_cpu,hud_pct_fmt
    HM render_values+28,2,hud_gpu,hud_pct_fmt
    cmp dword ptr [rip+hud_preset],0
    je hud_draw_done
    HM render_values+4,3,hud_ram,hud_pct_fmt
    HM render_values+32,4,hud_vram,hud_mib_fmt
    cmp dword ptr [rip+hud_preset],1
    je hud_draw_done
    HM render_sensors+4,5,hud_temp,hud_c_fmt
    HM render_sensors+8,6,hud_power,hud_mw_fmt
    HM render_sensors+12,7,hud_clock,hud_mhz_fmt
    HM render_sensors+16,8,hud_memclock,hud_mhz_fmt
    HM render_sensors+20,9,hud_fan,hud_pct_fmt
    cmp dword ptr [rip+hud_preset],2
    je hud_draw_done
    HM render_values+8,10,hud_read,hud_kib_fmt
    HM render_values+12,11,hud_write,hud_kib_fmt
    HM render_values+16,12,hud_rx,hud_kib_fmt
    HM render_values+20,13,hud_tx,hud_kib_fmt
    HM render_self_ws,14,hud_self,hud_mib_fmt
hud_draw_done:
leave
enter hud_proc
    mov [rsp+96],rcx
    mov [rsp+104],rdx
    mov [rsp+112],r8
    mov [rsp+120],r9
    cmp edx,0x84 # HTTRANSPARENT
    jne 1f
    mov rax,-1
    jmp 5f
1:  cmp edx,0x21 # MA_NOACTIVATE
    jne 2f
    mov eax,3
    jmp 5f
2:  cmp edx,0x14
    jne 3f
    mov eax,1
    jmp 5f
3:  cmp edx,0xf
    jne 4f
    lea rdx,[rip+hud_paint]
    call BeginPaint
    test rax,rax
    jz 6f
    mov [rip+hud_dc],rax
    call hud_draw
    mov rcx,[rsp+96]
    lea rdx,[rip+hud_paint]
    call EndPaint
6:  xor eax,eax
    jmp 5f
4:  mov rcx,[rsp+96]
    mov rdx,[rsp+104]
    mov r8,[rsp+112]
    mov r9,[rsp+120]
    call DefWindowProcA
5: leave
.section .rdata,"dr"
hud_class: .asciz "ProcScopeHUD"
hud_title: .asciz "ProcScope hardware HUD"
taskbar_message_name: .asciz "TaskbarCreated"
menu1: .asciz "Toggle hardware HUD"
menu2: .asciz "Show / hide dashboard"
menu3: .asciz "Cycle HUD preset"
menu4: .asciz "Cycle HUD corner"
menu5: .asciz "Cycle HUD opacity"
menu6: .asciz "Exit ProcScope"
.p2align 3
menu_names: .quad menu1,menu2,menu3,menu4,menu5,menu6
hotkey_keys: .long 'O','B','P','K','A'
hud_heights: .long 66,106,206,306
hud_colors: .long LIME,LIME,PINK,CYAN,PINK,PINK,PINK,PINK,PINK,PINK,ORANGE,ORANGE,BLUE,BLUE,MUTED
hud_live: .asciz "PROC//SCOPE   HARDWARE / LIVE"
hud_paused: .asciz "PROC//SCOPE   HARDWARE / PAUSED"
hud_cpu: .asciz "CPU total"
hud_gpu: .asciz "GPU busiest"
hud_ram: .asciz "RAM"
hud_vram: .asciz "VRAM total used"
hud_temp: .asciz "NVIDIA #0 temp"
hud_power: .asciz "NVIDIA #0 power"
hud_clock: .asciz "NVIDIA #0 graphics"
hud_memclock: .asciz "NVIDIA #0 memory"
hud_fan: .asciz "NVIDIA #0 fan"
hud_read: .asciz "Disk read"
hud_write: .asciz "Disk write"
hud_rx: .asciz "Network RX"
hud_tx: .asciz "Network TX"
hud_self: .asciz "ProcScope WS"
hud_na_fmt: .asciz "%s  N/A"
hud_pct_fmt: .asciz "%s  %u%%"
hud_mib_fmt: .asciz "%s  %u MiB"
hud_c_fmt: .asciz "%s  %u C"
hud_mw_fmt: .asciz "%s  %u W"
hud_mhz_fmt: .asciz "%s  %u MHz"
hud_kib_fmt: .asciz "%s  %u KiB/s"
.data
.p2align 3
hud_wc: .long 80,0
    .quad 0
    .long 0,0
    .quad 0,0,0,0,0,0,0
hud_alpha: .long 210
hud_preset: .long 2
hud_right: .long 1920
hud_bottom: .long 1080
.bss
.p2align 3
hud_window: .zero 8
hud_dc: .zero 8
hud_paint: .zero 72
hud_monitor_info: .zero 40
hud_line: .zero 128
hud_visible: .zero 4
hud_class_ready: .zero 4
hud_corner: .zero 4
hud_left: .zero 4
hud_top: .zero 4
hotkey_mask: .zero 4
tray_ready: .zero 4
taskbar_message: .zero 4
.p2align 3
tray_data: .zero 528 # x64 ANSI NOTIFYICONDATA, buffer padded
.text
