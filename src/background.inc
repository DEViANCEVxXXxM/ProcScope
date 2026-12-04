# UI-thread only. No injection, no hooks. Explicit opt-in HUD and background.
enter init_background
    call profile_load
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
    mov rcx,[rip+instance]
    mov edx,101
    call LoadIconA
    test rax,rax
    jnz 1f
    xor ecx,ecx
    mov edx,32512
    call LoadIconA
1:  mov [rip+tray_data+32],rax
    mov dword ptr [rip+tray_data+40],0x636f7250 # Proc
    mov dword ptr [rip+tray_data+44],0x706f6353 # Scop
    mov byte ptr [rip+tray_data+48],'e'
    call tray_add
    call register_hotkeys
leave
enter register_hotkeys
    mov dword ptr [rip+hotkey_mask],0
    mov dword ptr [rsp+96],0
1:  mov eax,[rsp+96]
    mov ecx,eax
    lea rdx,[rip+hotkey_keys]
    mov r9d,[rdx+rax*4]
    lea edx,[ecx+1]
    cmp edx,6
    jne 8f
    mov edx,7 # ID 6 is tray Exit
8:  mov rcx,[rip+window]
    mov r8d,0x4006 # MOD_NOREPEAT | CONTROL | SHIFT
    call RegisterHotKey
    test eax,eax
    jz 2f
    mov ecx,[rsp+96]
    bts dword ptr [rip+hotkey_mask],ecx
2:  inc dword ptr [rsp+96]
    cmp dword ptr [rsp+96],6
    jb 1b
leave
enter tray_add
    xor ecx,ecx
    lea rdx,[rip+tray_data]
    call Shell_NotifyIconA
    mov [rip+tray_ready],eax
leave
enter release_hotkeys
    mov dword ptr [rsp+96],1
1:  mov rcx,[rip+window]
    mov edx,[rsp+96]
    call UnregisterHotKey
    inc dword ptr [rsp+96]
    cmp dword ptr [rsp+96],6
    jb 1b
    mov rcx,[rip+window]
    mov edx,7
    call UnregisterHotKey
    mov dword ptr [rip+hotkey_mask],0
leave
enter cleanup_background
    call hud_free_buffer
    call release_hotkeys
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
    call IsIconic
    mov edx,5 # show in the current state; do not unmaximize a hidden/visible window
    test eax,eax
    jz 1f
    mov edx,9 # only minimized windows need restore
1:  mov rcx,[rip+window]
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
    call app_state_save
    mov rcx,[rip+window]
    xor edx,edx
    call ShowWindow
    call free_frame_buffers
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
# Enumerate physical desktop monitors on demand; index 0 follows foreground.
monitor_enum:
    mov eax,[rip+monitor_count]
    cmp eax,16
    jae 1f
    lea rdx,[rip+monitor_handles]
    mov [rdx+rax*8],rcx
    inc dword ptr [rip+monitor_count]
1:  mov eax,1
    ret
enter hud_monitor
    mov dword ptr [rip+monitor_count],0
    xor ecx,ecx
    xor edx,edx
    lea r8,[rip+monitor_enum]
    xor r9d,r9d
    call EnumDisplayMonitors
    mov eax,[rip+hud_monitor_index]
    test eax,eax
    jz monitor_foreground
    cmp eax,[rip+monitor_count]
    ja monitor_foreground
    lea rdx,[rip+monitor_handles]
    mov rcx,[rdx+rax*8-8]
    jmp monitor_info
monitor_foreground:
    call GetForegroundWindow
    mov rcx,rax
    mov edx,1
    call MonitorFromWindow
    mov rcx,rax
monitor_info:
    lea rdx,[rip+hud_monitor_info]
    mov dword ptr [rdx],40
    call GetMonitorInfoA
    test eax,eax
    jz 1f
    mov eax,[rip+hud_monitor_info+4]
    mov [rip+hud_left],eax
    mov eax,[rip+hud_monitor_info+8]
    mov [rip+hud_top],eax
    mov eax,[rip+hud_monitor_info+12]
    mov [rip+hud_right],eax
    mov eax,[rip+hud_monitor_info+16]
    mov [rip+hud_bottom],eax
1: leave
enter hud_bounds
    call hud_dimensions
    mov eax,[rip+hud_scale]
    imul eax,[rip+hud_logical_w]
    xor edx,edx
    mov ecx,100
    div ecx
    mov [rip+hud_pixel_w],eax
    mov eax,[rip+hud_scale]
    imul eax,[rip+hud_logical_h]
    xor edx,edx
    div ecx
    mov [rip+hud_pixel_h],eax
    # Clamp dimensions and offsets to the selected monitor rectangle.
    mov eax,[rip+hud_right]
    sub eax,[rip+hud_left]
    cmp eax,[rip+hud_pixel_w]
    jge 1f
    mov [rip+hud_pixel_w],eax
1:  mov eax,[rip+hud_bottom]
    sub eax,[rip+hud_top]
    cmp eax,[rip+hud_pixel_h]
    jge 2f
    mov [rip+hud_pixel_h],eax
2:  mov ecx,[rip+hud_left]
    add ecx,12
    mov edx,[rip+hud_top]
    add edx,12
    test dword ptr [rip+hud_corner],1
    jz 3f
    mov ecx,[rip+hud_right]
    sub ecx,[rip+hud_pixel_w]
    sub ecx,12
3:  test dword ptr [rip+hud_corner],2
    jz 4f
    mov edx,[rip+hud_bottom]
    sub edx,[rip+hud_pixel_h]
    sub edx,12
4:  add ecx,[rip+hud_offset_x]
    add edx,[rip+hud_offset_y]
    mov eax,[rip+hud_right]
    sub eax,[rip+hud_pixel_w]
    cmp ecx,eax
    cmovg ecx,eax
    cmp ecx,[rip+hud_left]
    cmovl ecx,[rip+hud_left]
    mov eax,[rip+hud_bottom]
    sub eax,[rip+hud_pixel_h]
    cmp edx,eax
    cmovg edx,eax
    cmp edx,[rip+hud_top]
    cmovl edx,[rip+hud_top]
    mov [rip+hud_pos_x],ecx
    mov [rip+hud_pos_y],edx
leave
enter hud_layout
    call hud_bounds
    mov r8d,[rip+hud_pos_x]
    mov r9d,[rip+hud_pos_y]
    mov rcx,[rip+hud_window]
    mov rdx,-1
    mov eax,[rip+hud_pixel_w]
    mov [rsp+32],rax
    mov eax,[rip+hud_pixel_h]
    mov [rsp+40],rax
    mov qword ptr [rsp+48],0x10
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
    call hud_free_buffer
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
    cmp dword ptr [rip+hud_preset],4
    jb 2f
    mov dword ptr [rip+hud_preset],0
2:
    call hud_apply_preset
    mov dword ptr [rip+studio_status],0
    cmp dword ptr [rip+hud_visible],0
    je 1f
    call hud_layout
1: leave
enter hud_cycle_corner
    inc dword ptr [rip+hud_corner]
    and dword ptr [rip+hud_corner],3
    mov dword ptr [rip+studio_status],0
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
    call profile_autosave
    jmp 7f
3:  cmp ecx,4
    jne 4f
    call hud_cycle_corner
    call profile_autosave
    jmp 7f
4:  cmp ecx,5
    jne 5f
    call hud_cycle_alpha
    call profile_autosave
    jmp 7f
5:  cmp ecx,6
    jne 6f
    call app_state_save
    mov rcx,[rip+window]
    call DestroyWindow
    jmp 7f
6:  cmp ecx,7
    jne 7f
    call frame_pin_toggle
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
# Same logical renderer as studio preview; GDI mapping scales fonts and geometry.
enter hud_draw
    mov rax,[rip+drawdc]
    mov [rsp+96],rax
    mov rcx,[rip+hud_dc]
    mov [rip+drawdc],rcx
    call SaveDC
    mov [rsp+104],eax
    test eax,eax
    jz hud_restore_globals
    mov rcx,[rip+hud_dc]
    mov edx,8
    call SetMapMode
    mov rcx,[rip+hud_dc]
    mov edx,[rip+hud_logical_w]
    mov r8d,[rip+hud_logical_h]
    xor r9d,r9d
    call SetWindowExtEx
    mov rcx,[rip+hud_dc]
    mov edx,[rip+hud_pixel_w]
    mov r8d,[rip+hud_pixel_h]
    xor r9d,r9d
    call SetViewportExtEx
    mov ecx,18
    call GetStockObject
    mov rdx,rax
    mov rcx,[rip+hud_dc]
    call SelectObject
    mov rcx,[rip+hud_dc]
    mov edx,1
    call SetBkMode
    xor ecx,ecx
    xor edx,edx
    call render_hud_card
    mov rcx,[rip+hud_dc]
    mov edx,[rsp+104]
    call RestoreDC
hud_restore_globals:
    mov rcx,[rsp+96]
    mov [rip+drawdc],rcx
leave
# One small reusable HUD surface, independent from Dashboard surfaces.
enter hud_free_buffer
    lea rcx,[rip+hud_backdc]
    call free_frame_buffer
    mov dword ptr [rip+hud_buffer_w],0
    mov dword ptr [rip+hud_buffer_h],0
leave
# RCX = paint DC. Draw offscreen, then publish with a single pixel copy.
enter hud_paint_frame
    mov [rsp+96],rcx
    mov eax,[rip+hud_pixel_w]
    test eax,eax
    jle hud_paint_done
    mov eax,[rip+hud_pixel_h]
    test eax,eax
    jle hud_paint_done
    cmp eax,[rip+hud_buffer_h]
    jne hud_resize_buffer
    mov eax,[rip+hud_pixel_w]
    cmp eax,[rip+hud_buffer_w]
    je hud_have_size
hud_resize_buffer:
    call hud_free_buffer
hud_have_size:
    cmp qword ptr [rip+hud_backdc],0
    jne hud_buffer_ready
    lea rcx,[rip+hud_backdc]
    mov rdx,[rsp+96]
    mov r8d,[rip+hud_pixel_w]
    mov r9d,[rip+hud_pixel_h]
    call alloc_surface
    test eax,eax
    jz hud_paint_done # do not expose a partially drawn frame on allocation failure
    mov eax,[rip+hud_pixel_w]
    mov [rip+hud_buffer_w],eax
    mov eax,[rip+hud_pixel_h]
    mov [rip+hud_buffer_h],eax
hud_buffer_ready:
    mov rax,[rip+hud_backdc]
    mov [rip+hud_dc],rax
    call hud_draw
    test eax,eax
    jz hud_paint_done
    mov rcx,[rsp+96]
    mov rdx,[rip+hud_backdc]
    mov r8d,[rip+hud_pixel_w]
    mov r9d,[rip+hud_pixel_h]
    call blit_surface
hud_paint_done:
    mov qword ptr [rip+hud_dc],0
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
    mov rcx,rax
    call hud_paint_frame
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
hotkey_keys: .long 'O','B','P','K','A','L'
.data
.p2align 3
hud_wc: .long 80,0
    .quad 0
    .long 0,0
    .quad 0,0,0,0,0,0,0
hud_right: .long 1920
hud_bottom: .long 1080
.bss
.p2align 3
hud_window: .zero 8
hud_dc: .zero 8
hud_backdc: .zero 24 # DC, bitmap, original bitmap
hud_buffer_w: .zero 4
hud_buffer_h: .zero 4
hud_paint: .zero 72
hud_monitor_info: .zero 40
hud_line: .zero 128
hud_visible: .zero 4
hud_class_ready: .zero 4
hud_left: .zero 4
hud_top: .zero 4
hotkey_mask: .zero 4
tray_ready: .zero 4
taskbar_message: .zero 4
.p2align 3
tray_data: .zero 528 # x64 ANSI NOTIFYICONDATA, buffer padded
.text
