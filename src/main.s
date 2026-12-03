.intel_syntax noprefix
.text
.equ REG_CAP,128
.equ REG_SIZE,1216
.equ SNAP_BYTES,4636+8+REG_CAP*REG_SIZE+44
.equ SNAP_DWORDS,SNAP_BYTES/4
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
    # INVOKE ShowWindow | Q:window | 5
    mov rcx, qword ptr [rip+window]
    mov rdx, 5
    call ShowWindow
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
    jle exit_app
    # INVOKE TranslateMessage | @message
    lea rcx, [rip+message]
    call TranslateMessage
    # INVOKE DispatchMessageA | @message
    lea rcx, [rip+message]
    call DispatchMessageA
    jmp msg_loop
startup_fail:
    # INVOKE MessageBoxA | 0 | @err_start | @titlebar | 0x10
    mov rcx, 0
    lea rdx, [rip+err_start]
    lea r8, [rip+titlebar]
    mov r9, 0x10
    call MessageBoxA
    # INVOKE ExitProcess | 1
    mov rcx, 1
    call ExitProcess
exit_app:
    # INVOKE ExitProcess | 0
    mov rcx, 0
    call ExitProcess
leave

enter wndproc
    mov [rsp+96],rcx
    mov [rsp+104],rdx
    mov [rsp+112],r8
    mov [rsp+120],r9
    cmp edx,1
    je wm_create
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
    cmp edx,0x201
    je wm_click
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
    call refresh_snapshot
    test eax,eax
    jz wp_zero
    # INVOKE InvalidateRect | L:96 | 0 | 0
    mov rcx, qword ptr [rsp+96]
    mov rdx, 0
    mov r8, 0
    call InvalidateRect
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
    mov eax,[rsp+112]
    sar eax,16
    mov ecx,0x26
    test eax,eax
    jg wheel_go
    mov ecx,0x28
wheel_go:
    call explorer_key
    jmp key_redraw
wm_click:
    mov eax,[rsp+120]
    movsx ecx,ax
    sar eax,16
    mov [rsp+128],eax
    imul eax,ecx,96
    cdq
    idiv dword ptr [rip+ui_dpi]
    mov ecx,eax
    mov eax,[rsp+128]
    imul eax,96
    cdq
    idiv dword ptr [rip+ui_dpi]
    mov edx,eax
    call explorer_click
    test eax,eax
    jnz key_redraw
    jmp wp_zero
wm_key:
    cmp qword ptr [rsp+112],32
    je key_pause
    mov ecx,[rsp+112]
    call explorer_key
    test eax,eax
    jnz key_redraw
    jmp wp_zero
key_pause:
    # Ignore auto-repeat.
    bt qword ptr [rsp+120],30
    jc wp_zero
    xor dword ptr [rip+paused],1
    lock inc dword ptr [rip+pause_generation]
key_redraw:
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
    mov rax,[rsp+120]
    mov dword ptr [rax+24],900
    mov dword ptr [rax+28],700
    jmp wp_zero
wm_destroy:
    # INVOKE KillTimer | L:96 | 1
    mov rcx, qword ptr [rsp+96]
    mov rdx, 1
    call KillTimer
    call stop_worker
    call free_fonts
    # INVOKE PostQuitMessage | 0
    mov rcx, 0
    call PostQuitMessage
wp_zero:
    xor eax,eax
wp_return:
leave
.include "telemetry.inc"
.include "registry.inc"
.include "hardware.inc"
.include "topology.inc"
.include "worker.inc"
.include "ui.inc"
.include "explorer.inc"
.include "data.inc"
