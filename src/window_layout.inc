# Pure geometry: ECX/EDX base width/height at 96 DPI, R8D DPI,
# R9=MONITORINFO (valid work rect). EAX width, EDX height.
window_dimensions:
    test r8d,r8d
    jnz 1f
    mov r8d,96
1:  imul ecx,r8d
    imul edx,r8d
    mov r10d,edx
    mov eax,ecx
    add eax,48
    xor edx,edx
    mov ecx,96
    div ecx
    mov r11d,eax
    mov eax,r10d
    add eax,48
    xor edx,edx
    div ecx
    mov edx,eax
    mov eax,r11d
    test r9,r9
    jz 3f
    mov ecx,[r9+28]
    sub ecx,[r9+20]
    jle 2f
    cmp eax,ecx
    cmova eax,ecx
2:  mov ecx,[r9+32]
    sub ecx,[r9+24]
    jle 3f
    cmp edx,ecx
    cmova edx,ecx
3:  ret
# Get current window's DPI/work area. RCX hwnd, RDX MONITORINFO out.
# Return dpi in EAX, caller checks work rect (zero when unavailable).
enter window_metrics
    mov [rsp+96],rcx
    mov [rsp+104],rdx
    mov dword ptr [rdx],40
    mov qword ptr [rdx+20],0
    mov qword ptr [rdx+28],0
    call GetDpiForWindow
    mov [rsp+112],eax
    mov rcx,[rsp+96]
    mov edx,2 # MONITOR_DEFAULTTONEAREST
    call MonitorFromWindow
    test rax,rax
    jz 1f
    mov rcx,rax
    mov rdx,[rsp+104]
    call GetMonitorInfoA
    test eax,eax
    jnz 1f
    mov rdx,[rsp+104]
    mov qword ptr [rdx+20],0
    mov qword ptr [rdx+28],0
1:  mov eax,[rsp+112]
leave
# Resize hidden startup window to DPI-scaled dimensions, centered in work area.
enter fit_start_window
    mov rcx,[rip+window]
    lea rdx,[rsp+96]
    call window_metrics
    mov r8d,eax
    lea r9,[rsp+96]
    mov ecx,1180
    mov edx,940
    call window_dimensions
    mov [rsp+32],rax
    mov [rsp+40],rdx
    mov r8d,[rsp+124]
    sub r8d,[rsp+116]
    jle 1f
    sub r8d,eax
    sar r8d,1
    add r8d,[rsp+116]
    mov r9d,[rsp+128]
    sub r9d,[rsp+120]
    jle 1f
    sub r9d,edx
    sar r9d,1
    add r9d,[rsp+120]
    mov qword ptr [rsp+48],0x14 # NOZORDER | NOACTIVATE
    jmp 2f
1:  xor r8d,r8d
    xor r9d,r9d
    mov qword ptr [rsp+48],0x16 # also NOMOVE
2:  mov rcx,[rip+window]
    xor edx,edx
    call SetWindowPos
leave
# RCX hwnd, RDX MINMAXINFO. Work area caps min tracking on small monitors.
enter fit_min_window
    mov [rsp+88],rdx
    lea rdx,[rsp+96]
    call window_metrics
    mov r8d,eax
    lea r9,[rsp+96]
    mov ecx,900
    mov edx,700
    call window_dimensions
    mov r9,[rsp+88]
    mov [r9+24],eax
    mov [r9+28],edx
leave
# RCX hwnd, EDX packed WM_MOUSEWHEEL screen point; only sidebar accepts wheel.
enter wheel_nav_hit
    movsx eax,dx
    mov [rsp+96],eax
    sar edx,16
    mov [rsp+100],edx
    lea rdx,[rsp+96]
    call ScreenToClient
    test eax,eax
    jz wheel_miss
    cmp dword ptr [rip+ui_dpi],0
    je wheel_miss
    mov eax,[rsp+96]
    imul eax,96
    cdq
    idiv dword ptr [rip+ui_dpi]
    cmp eax,24
    jl wheel_miss
    cmp eax,280
    jge wheel_miss
    mov eax,[rsp+100]
    imul eax,96
    cdq
    idiv dword ptr [rip+ui_dpi]
    cmp eax,96
    jl wheel_miss
    mov ecx,[rip+winh]
    sub ecx,96
    cmp eax,ecx
    jge wheel_miss
    mov eax,1
    jmp wheel_hit_done
wheel_miss:
    xor eax,eax
wheel_hit_done:
leave
