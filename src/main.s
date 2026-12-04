.intel_syntax noprefix
.text
.equ REG_CAP,128
.equ REG_SIZE,1216
.globl start
# Every non-leaf reserves aligned Win64 shadow space and unwind metadata.
.macro enter name
.seh_proc \name
\name:
    sub rsp, 136
    .seh_stackalloc 136
    .seh_endprologue
.endm
.macro leave
    add rsp, 136
    ret
.seh_endproc
.endm
enter start
    call instance_acquire
    test eax,eax
    jz instance_busy
    call init_cpu_name
    mov ecx,0xffff
    call GetActiveProcessorCount
    mov [rip+nav_core_total],eax
    call init_topology
    mov rcx,-4
    call SetProcessDpiAwarenessContext
    # INVOKE GetModuleHandleA | 0
    mov rcx, 0
    call GetModuleHandleA
    mov [rip+instance], rax
    mov [rip+wc+24], rax
    lea rax, [rip+wndproc]
    mov [rip+wc+8], rax
    lea rax, [rip+classname]
    mov [rip+wc+64], rax
    # INVOKE LoadCursorA | 0 | 32512
    mov rcx, 0
    mov rdx, 32512
    call LoadCursorA
    mov [rip+wc+40], rax
    mov rcx,[rip+instance]
    mov edx,101
    call LoadIconA
    mov [rip+wc+32],rax
    mov [rip+wc+72],rax
    # INVOKE RegisterClassExA | @wc
    lea rcx, [rip+wc]
    call RegisterClassExA
    test ax, ax
    jz startup_fail
    # INVOKE CreateWindowExA | 0 | @classname | @titlebar | 0x00cf0000 | 0x80000000 | 0x80000000 | 1180 | 760 | 0 | 0 | Q:instance | 0
    mov rcx, 0
    lea rdx, [rip+classname]
    lea r8, [rip+titlebar]
    mov r9, 0x00cf0000
    mov rax, 0x80000000
    mov qword ptr [rsp+32], rax
    mov rax, 0x80000000
    mov qword ptr [rsp+40], rax
    mov rax, 1180
    mov qword ptr [rsp+48], rax
    mov rax, 940
    mov qword ptr [rsp+56], rax
    mov rax, 0
    mov qword ptr [rsp+64], rax
    mov rax, 0
    mov qword ptr [rsp+72], rax
    mov rax, qword ptr [rip+instance]
    mov qword ptr [rsp+80], rax
    mov rax, 0
    mov qword ptr [rsp+88], rax
    call CreateWindowExA
    test rax,rax
    jz startup_fail
    mov [rip+window],rax
    call fit_start_window
    call app_state_load
    call init_background
    call restart_resume
    call profile_mark_clean
    mov rax,[rip+window]
    # Keep system caption buttons and snapping; customize supported DWM attributes.
    mov dword ptr [rsp+96],1
    mov rcx,rax
    mov edx,20
    lea r8,[rsp+96]
    mov r9d,4
    call DwmSetWindowAttribute
    mov dword ptr [rsp+96],0x00141411
    mov rcx,[rip+window]
    mov edx,35
    lea r8,[rsp+96]
    mov r9d,4
    call DwmSetWindowAttribute
    mov dword ptr [rsp+96],0x00e9efed
    mov rcx,[rip+window]
    mov edx,36
    lea r8,[rsp+96]
    mov r9d,4
    call DwmSetWindowAttribute
    call app_state_restore
    call app_state_begin
    # INVOKE UpdateWindow | Q:window
    mov rcx, qword ptr [rip+window]
    call UpdateWindow
msg_loop:
    # INVOKE GetMessageA | @message | 0 | 0 | 0
    lea rcx, [rip+message]
    mov rdx, 0
    mov r8, 0
    mov r9, 0
    call GetMessageA
    test eax,eax
    jz exit_app
    js message_error
    # INVOKE TranslateMessage | @message
    lea rcx, [rip+message]
    call TranslateMessage
    # INVOKE DispatchMessageA | @message
    lea rcx, [rip+message]
    call DispatchMessageA
    jmp msg_loop
instance_busy:
    call instance_restore
    test eax,eax
    jz instance_busy_dialog
    xor ecx,ecx
    call ExitProcess
instance_busy_dialog:
    xor ecx,ecx
    lea rdx,[rip+instance_busy_text]
    lea r8,[rip+titlebar]
    mov r9d,0x40
    call MessageBoxA
    mov ecx,1
    call ExitProcess
startup_fail:
    call instance_release
    # INVOKE MessageBoxA | 0 | @err_start | @titlebar | 0x10
    mov rcx, 0
    lea rdx, [rip+err_start]
    lea r8, [rip+titlebar]
    mov r9, 0x10
    call MessageBoxA
    # INVOKE ExitProcess | 1
    mov rcx, 1
    call ExitProcess
message_error:
    # Unexpected message-loop failure: ask for normal cleanup before exit.
    mov rcx,[rip+window]
    call DestroyWindow
    # If cleanup failed, retain mutex until process termination.
    mov ecx,1
    call ExitProcess
exit_app:
    call instance_release
    # INVOKE ExitProcess | 0
    mov rcx, 0
    call ExitProcess
leave

enter wndproc
    mov [rsp+96],rcx
    mov [rsp+104],rdx
    mov [rsp+112],r8
    mov [rsp+120],r9
    cmp edx,0x312
    je wm_hotkey
    cmp edx,0x8001
    je wm_tray
    cmp edx,0x8002
    je wm_restore_main
    cmp edx,[rip+taskbar_message]
    jne 1f
    test edx,edx
    jnz wm_taskbar
1:  cmp edx,1
    je wm_create
    cmp edx,0x7e
    je wm_display
    cmp edx,0x10
    je wm_close
    cmp edx,5
    je wm_size
    cmp edx,2
    je wm_destroy
    cmp edx,0x113
    je wm_timer
    cmp edx,0x0f
    je wm_paint
    cmp edx,0x14
    je wm_erase
    cmp edx,0x24
    je wm_minmax
    cmp edx,0x100
    je wm_key
    cmp edx,0x200
    je wm_move
    cmp edx,0x2a3
    je wm_leave
    cmp edx,0x201
    je wm_click
    cmp edx,0x202
    je wm_release
    cmp edx,0x232 # WM_EXITSIZEMOVE
    je wm_save_placement
    cmp edx,0x215
    je wm_capture_changed
    cmp edx,0x02e0
    je wm_dpi
    cmp edx,0x20a
    je wm_wheel
    # INVOKE DefWindowProcA | L:96 | L:104 | L:112 | L:120
    mov rcx, qword ptr [rsp+96]
    mov rdx, qword ptr [rsp+104]
    mov r8, qword ptr [rsp+112]
    mov r9, qword ptr [rsp+120]
    call DefWindowProcA
    jmp wp_return
wm_create:
    call init_fonts
    call start_worker
    test eax,eax
    jz timer_fail
    # INVOKE SetTimer | L:96 | 1 | 250 | 0
    mov rcx, qword ptr [rsp+96]
    mov rdx, 1
    mov r8, 250
    mov r9, 0
    call SetTimer
    test rax,rax
    jz timer_fail
    jmp wp_zero
timer_fail:
    call stop_worker
    call free_fonts
    mov rax,-1
    jmp wp_return
wm_timer:
    cmp qword ptr [rsp+112],1
    jne wp_zero
    cmp dword ptr [rip+paused],0
    jne wp_zero
    call frame_refresh
    mov [rsp+128],eax
    call refresh_snapshot
    mov [rsp+124],eax
    or eax,[rsp+128]
    jz wp_zero
    cmp dword ptr [rip+hud_visible],0
    je timer_main
    mov rcx,[rip+hud_window]
    xor edx,edx
    xor r8d,r8d
    call InvalidateRect
timer_main:
    cmp dword ptr [rsp+124],0
    jne 1f
    cmp dword ptr [rip+nav_selected],-6 # only Studio consumes frame metrics
    jne wp_zero
1:  mov rcx,[rsp+96]
    call IsWindowVisible
    test eax,eax
    jz wp_zero
    mov rcx,[rsp+96]
    call IsIconic
    test eax,eax
    jnz wp_zero
    jmp key_redraw
wm_hotkey:
    mov ecx,[rsp+112]
    call background_command
    jmp key_redraw
wm_tray:
    cmp dword ptr [rsp+120],0x205
    je tray_context
    cmp dword ptr [rsp+120],0x203
    je wm_restore_main
    jmp wp_zero
tray_context:
    call tray_menu
    jmp key_redraw
wm_restore_main:
    call show_main
    jmp wp_zero
wm_taskbar:
    call tray_add
    cmp dword ptr [rip+tray_ready],0
    jne wp_zero
    call show_main
    jmp wp_zero
wm_move:
    cmp dword ptr [rip+studio_dragging],0
    jne wm_drag
    # Track leave once per entry. 24-byte TRACKMOUSEEVENT (Win64).
    cmp dword ptr [rip+mouse_tracking],0
    jne mouse_coords
    mov dword ptr [rsp+32],24
    mov dword ptr [rsp+36],2
    mov rax,[rsp+96]
    mov [rsp+40],rax
    mov dword ptr [rsp+48],0
    lea rcx,[rsp+32]
    call TrackMouseEvent
    mov [rip+mouse_tracking],eax
mouse_coords:
    mov eax,[rsp+120]
    movsx ecx,ax
    sar eax,16
    mov edx,eax
    call inspect_mouse
    test eax,eax
    jnz hover_redraw
    jmp wp_zero
wm_leave:
    mov dword ptr [rip+mouse_tracking],0
    mov ecx,-1
    mov edx,-1
    call inspect_mouse
    test eax,eax
    jnz hover_redraw
    jmp wp_zero
wm_dpi:
    mov rax,[rsp+120]
    mov rcx,[rsp+96]
    xor edx,edx
    mov r8d,[rax]
    mov r9d,[rax+4]
    mov r10d,[rax+8]
    sub r10d,r8d
    mov [rsp+32],r10
    mov r10d,[rax+12]
    sub r10d,r9d
    mov [rsp+40],r10
    mov qword ptr [rsp+48],0x14
    call SetWindowPos
    jmp key_redraw
wm_wheel:
    mov rcx,[rsp+96]
    mov edx,[rsp+120]
    call wheel_nav_hit
    test eax,eax
    jz wp_zero
    mov eax,[rsp+112]
    sar eax,16
    jz wp_zero
    mov ecx,0x26
    test eax,eax
    jg wheel_go
    mov ecx,0x28
wheel_go:
    call explorer_key
    jmp key_redraw
wm_drag:
    test dword ptr [rsp+112],1
    jz wm_release
    mov ecx,[rsp+120]
    call mouse_logical
    call studio_drag
    jmp key_redraw
wm_release:
    cmp dword ptr [rip+studio_dragging],0
    je wp_zero
    mov dword ptr [rip+studio_dragging],0
    call ReleaseCapture
    call profile_autosave
    jmp key_redraw
wm_capture_changed:
    cmp dword ptr [rip+studio_dragging],0
    je wp_zero
    mov dword ptr [rip+studio_dragging],0
    call profile_autosave
    jmp key_redraw
wm_click:
    mov ecx,[rsp+120]
    call mouse_logical
    call explorer_click
    mov [rsp+128],eax
    cmp dword ptr [rip+studio_dragging],0
    je 1f
    mov rcx,[rsp+96]
    call SetCapture
1:  cmp dword ptr [rip+studio_dragging],0
    jne 2f
    call profile_autosave
2:  cmp dword ptr [rsp+128],0
    jne key_redraw
    jmp wp_zero
wm_key:
    call local_keys_allowed
    test eax,eax
    jz wp_zero
    cmp qword ptr [rsp+112],'G'
    je local_frame_mode
    cmp qword ptr [rsp+112],'F'
    je local_frames
    cmp qword ptr [rsp+112],'D'
    je local_disk_sensor
    cmp qword ptr [rsp+112],'O'
    je local_hud
    cmp qword ptr [rsp+112],32
    je key_pause
    mov ecx,[rsp+112]
    call explorer_key
    test eax,eax
    jnz key_redraw
    jmp wp_zero
local_frame_mode:
    bt qword ptr [rsp+120],30
    jc wp_zero
    call frame_cycle_mode
    jmp key_redraw
local_frames:
    bt qword ptr [rsp+120],30
    jc wp_zero
    call frame_toggle
    jmp key_redraw
local_disk_sensor:
    bt qword ptr [rsp+120],30
    jc wp_zero
    lock xor dword ptr [rip+disk_sensor_on],1
    jmp key_redraw
local_hud:
    bt qword ptr [rsp+120],30
    jc wp_zero
    call toggle_hud
    jmp key_redraw
key_pause:
    # Ignore auto-repeat.
    bt qword ptr [rsp+120],30
    jc wp_zero
    xor dword ptr [rip+paused],1
    lock inc dword ptr [rip+pause_generation]
    cmp dword ptr [rip+hud_visible],0
    je key_redraw
    mov rcx,[rip+hud_window]
    xor edx,edx
    xor r8d,r8d
    call InvalidateRect
key_redraw:
    mov dword ptr [rip+frame_valid],0
hover_redraw:
    # INVOKE InvalidateRect | L:96 | 0 | 0
    mov rcx, qword ptr [rsp+96]
    mov rdx, 0
    mov r8, 0
    call InvalidateRect
    jmp wp_zero
wm_paint:
    # INVOKE BeginPaint | L:96 | @paintstruct
    mov rcx, qword ptr [rsp+96]
    lea rdx, [rip+paintstruct]
    call BeginPaint
    test rax,rax
    jz wp_zero
    mov [rip+paintdc],rax
    # INVOKE GetClientRect | L:96 | @clientrect
    mov rcx, qword ptr [rsp+96]
    lea rdx, [rip+clientrect]
    call GetClientRect
    call paint_dashboard
    # INVOKE EndPaint | L:96 | @paintstruct
    mov rcx, qword ptr [rsp+96]
    lea rdx, [rip+paintstruct]
    call EndPaint
    jmp wp_zero
wm_erase:
    mov eax,1
    jmp wp_return
wm_minmax:
    mov rcx,[rsp+96]
    mov rdx,[rsp+120]
    call fit_min_window
    jmp wp_zero
wm_display:
    cmp dword ptr [rip+hud_visible],0
    je key_redraw
    call hud_monitor
    call hud_layout
    jmp key_redraw
wm_size:
    cmp qword ptr [rsp+112],1
    jne key_redraw
    call free_frame_buffers
    jmp wp_zero
wm_save_placement:
    call app_state_save
    jmp wp_zero
wm_close:
    call app_state_save
    cmp dword ptr [rip+close_to_tray],0
    je close_now
    cmp dword ptr [rip+tray_ready],0
    je close_now
    call toggle_background
    jmp wp_zero
close_now:
    mov rcx,[rsp+96]
    call DestroyWindow
    jmp wp_zero
wm_destroy:
    call frame_stop
    call cleanup_background
    # INVOKE KillTimer | L:96 | 1
    mov rcx, qword ptr [rsp+96]
    mov rdx, 1
    call KillTimer
    call stop_worker
    call free_frame_buffers
    call free_fonts
    # INVOKE PostQuitMessage | 0
    mov rcx, 0
    call PostQuitMessage
wp_zero:
    xor eax,eax
wp_return:
leave
# Leaf helper must be outside wndproc's unwind region. ECX = packed physical
# mouse coordinates; ECX/EDX = signed logical coordinates, no inherited frame.
mouse_logical:
    mov eax,ecx
    movsx ecx,ax
    sar eax,16
    mov r10d,eax
    imul eax,ecx,96
    cdq
    idiv dword ptr [rip+ui_dpi]
    mov ecx,eax
    mov eax,r10d
    imul eax,96
    cdq
    idiv dword ptr [rip+ui_dpi]
    mov edx,eax
    ret
.include "telemetry.inc"
.include "registry.inc"
.include "hardware.inc"
.include "topology.inc"
.include "instrument.inc"
.include "worker.inc"
.include "ui.inc"
.include "explorer.inc"
.include "inspection.inc"
.include "sensors.inc"
.include "sensor_ui.inc"
.include "background.inc"
.include "studio.inc"
.include "frames.inc"
.include "elevation.inc"
.include "lifecycle.inc"
.include "unicode.inc"
.include "window_layout.inc"
.include "app_state.inc"
.include "data.inc"
