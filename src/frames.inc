# Experimental DXGI / DxgKrnl present cadence observer. Explicit opt-in; no injection.
# DxgKrnl Present_Info ID 184 v1 (PresentMon public ETW descriptors);
# kernel completion cadence is not display cadence or confirmed per-swapchain FPS.
# ETW ABI: Windows x64 EVENT_TRACE_PROPERTIES (120), EVENT_TRACE_LOGFILEA (448),
# EVENT_RECORD header (80), UserDataLength +86, UserData +96.
# UI thread controls session and reads results; callback owns samples under lock.
.text
enter frame_reset
    mov dword ptr [rip+frame_source],0
    mov qword ptr [rip+frame_chain],0
    mov qword ptr [rip+frame_last],0
    mov dword ptr [rip+frame_count],0
    mov dword ptr [rip+frame_head],0
leave
enter frame_start
    mov dword ptr [rip+frame_stage],0
    mov dword ptr [rip+frame_dxgi_error],-1
    mov dword ptr [rip+frame_kernel_error],-1
    lea rax,[rip+frame_diag]
    xor ecx,ecx
    mov edx,8
1:  mov [rax],ecx
    add rax,4
    dec edx
    jnz 1b
    lea rcx,[rip+frame_freq]
    call QueryPerformanceFrequency
    test eax,eax
    jz frame_start_bad
    cmp qword ptr [rip+frame_freq],0
    jle frame_start_bad
    call GetCurrentProcessId
    mov [rip+frame_self],eax
    # Stable name and GUID per Windows session, matching the instance mutex scope.
    mov ecx,eax
    lea rdx,[rip+frame_win_session]
    call ProcessIdToSessionId
    test eax,eax
    jz frame_session_error
    mov r8d,[rip+frame_win_session]
    lea rcx,[rip+frame_name]
    lea rdx,[rip+frame_namefmt]
    call wsprintfA
    mov dword ptr [rsp+96],0 # at most one recovery attempt
frame_start_attempt:
    call frame_init_props
    lea rcx,[rip+frame_session]
    lea rdx,[rip+frame_name]
    lea r8,[rip+frame_props]
    mov dword ptr [rip+frame_stage],1
    call StartTraceA
    cmp eax,183 # ERROR_ALREADY_EXISTS
    jne frame_start_result
    cmp dword ptr [rsp+96],0
    jne frame_start_result
    mov dword ptr [rsp+96],1
    call frame_recover
    test eax,eax
    jz frame_start_attempt
frame_start_result:
    test eax,eax
    jnz frame_start_error
    lea rax,[rip+frame_log]
    mov ecx,56
1:  mov qword ptr [rax],0
    add rax,8
    dec ecx
    jnz 1b
    lea rax,[rip+frame_name]
    mov [rip+frame_log+8],rax
    mov dword ptr [rip+frame_log+28],0x10001100 # real-time + event record + raw timestamps
    lea rax,[rip+frame_event]
    mov [rip+frame_log+424],rax
    lea rax,[rip+frame_buffer]
    mov [rip+frame_log+400],rax
    lea rcx,[rip+frame_log]
    mov dword ptr [rip+frame_stage],2
    call OpenTraceA
    cmp rax,-1
    je frame_open_error
    mov [rip+frame_consumer],rax
    mov rcx,[rip+frame_session]
    lea rdx,[rip+frame_dxgi]
    mov r8d,1
    mov r9d,5
    mov qword ptr [rsp+32],2 # DXGI Events keyword
    mov qword ptr [rsp+40],0
    mov qword ptr [rsp+48],0
    mov qword ptr [rsp+56],0
    mov dword ptr [rip+frame_stage],3
    call EnableTraceEx2
    mov [rip+frame_dxgi_error],eax
    # Independent optional provider: modern DxgKrnl Present keyword.
    mov rcx,[rip+frame_session]
    lea rdx,[rip+frame_kernel]
    mov r8d,1
    mov r9d,5
    mov qword ptr [rsp+32],0x08000000
    mov qword ptr [rsp+40],0
    mov qword ptr [rsp+48],0
    mov qword ptr [rsp+56],0
    call EnableTraceEx2
    mov [rip+frame_kernel_error],eax
    test eax,eax
    jz 1f
    cmp dword ptr [rip+frame_dxgi_error],0
    jne frame_enable_error
1:  call frame_reset
    mov dword ptr [rip+frame_source_ui],0
    mov qword ptr [rip+frame_published_last],0
    mov dword ptr [rip+frame_sample_count_ui],0
    mov dword ptr [rip+frame_plot_count],0
    mov dword ptr [rip+frame_rate],-1
    mov dword ptr [rip+frame_ms],-1
    mov dword ptr [rip+frame_low],-1
    mov dword ptr [rip+frame_current],-1
    mov dword ptr [rip+frame_low01],-1
    mov dword ptr [rip+frame_pid],0
    mov dword ptr [rip+frame_pinned],0
    mov qword ptr [rip+frame_target_hwnd],0
    mov dword ptr [rip+frame_target_tid],0
    mov dword ptr [rip+frame_lost],0
    mov qword ptr [rip+frame_last_query],0
    mov dword ptr [rip+frame_error],0
    mov dword ptr [rip+frame_done],0
    mov dword ptr [rip+frame_on],1
    xor ecx,ecx
    xor edx,edx
    lea r8,[rip+frame_thread_main]
    xor r9d,r9d
    mov qword ptr [rsp+32],0
    mov qword ptr [rsp+40],0
    mov dword ptr [rip+frame_stage],4
    call CreateThread
    test rax,rax
    jz frame_open_error2
    mov [rip+frame_thread],rax
    mov dword ptr [rip+frame_stage],0
    jmp frame_start_exit
frame_open_error2:
    call GetLastError
    jmp frame_enable_error
frame_open_error:
    call GetLastError
    mov [rip+frame_error],eax
    jmp frame_start_cleanup
frame_enable_error:
    mov [rip+frame_error],eax
    mov rcx,[rip+frame_consumer]
    call CloseTrace
    mov qword ptr [rip+frame_consumer],-1
frame_start_cleanup:
    mov rcx,[rip+frame_session]
    xor edx,edx
    lea r8,[rip+frame_props]
    mov r9d,1
    call ControlTraceA
    mov qword ptr [rip+frame_session],0
    mov dword ptr [rip+frame_on],0
    jmp frame_start_exit
frame_session_error:
    call GetLastError
    jmp frame_start_error
frame_start_bad:
    mov eax,1
frame_start_error:
    mov [rip+frame_error],eax
frame_start_exit:
leave
# Prepare a fresh properties block for every StartTrace call (including retry).
enter frame_init_props
    lea rax,[rip+frame_props]
    mov ecx,32
1:  mov qword ptr [rax],0
    add rax,8
    dec ecx
    jnz 1b
    mov dword ptr [rip+frame_props],256
    # Stable private identity, last DWORD incorporates the Windows session ID.
    mov dword ptr [rip+frame_props+24],0x7a32d28e
    mov dword ptr [rip+frame_props+28],0x4e0ab097
    mov dword ptr [rip+frame_props+32],0xf0ab7599
    mov eax,[rip+frame_win_session]
    xor eax,0x317cab62
    mov [rip+frame_props+36],eax
    mov dword ptr [rip+frame_props+40],1 # QPC
    mov dword ptr [rip+frame_props+44],0x20000
    mov dword ptr [rip+frame_props+48],64
    mov dword ptr [rip+frame_props+52],4
    mov dword ptr [rip+frame_props+56],64
    mov dword ptr [rip+frame_props+64],0x100
    mov dword ptr [rip+frame_props+68],1
    mov dword ptr [rip+frame_props+116],120
    mov qword ptr [rip+frame_session],0
leave
# Called only on startup with the instance mutex held and no active consumer.
# Query the collision first. Never stop a different GUID, nor retry in a loop.
enter frame_recover
    lea rax,[rip+frame_query]
    mov ecx,32
1:  mov qword ptr [rax],0
    add rax,8
    dec ecx
    jnz 1b
    mov dword ptr [rip+frame_query],256
    mov dword ptr [rip+frame_query+44],0x20000
    mov dword ptr [rip+frame_query+116],120
    xor ecx,ecx
    lea rdx,[rip+frame_name]
    lea r8,[rip+frame_query]
    xor r9d,r9d # QUERY
    call ControlTraceA
    cmp eax,4201 # ERROR_WMI_INSTANCE_NOT_FOUND: disappeared, retry once
    je frame_recover_gone
    test eax,eax
    jnz frame_recover_done
    mov rax,0x4e0ab0977a32d28e
    cmp rax,[rip+frame_query+24]
    jne frame_recover_foreign
    mov eax,[rip+frame_win_session]
    xor eax,0x317cab62
    shl rax,32
    mov edx,0xf0ab7599
    or rax,rdx
    cmp rax,[rip+frame_query+32]
    jne frame_recover_foreign
    # Stop by name only after matching the session GUID.
    mov dword ptr [rip+frame_query+112],0
    mov dword ptr [rip+frame_query+44],0x20000
    xor ecx,ecx
    lea rdx,[rip+frame_name]
    lea r8,[rip+frame_query]
    mov r9d,1
    call ControlTraceA
    cmp eax,4201
    jne frame_recover_done
frame_recover_gone:
    xor eax,eax
    jmp frame_recover_done
frame_recover_foreign:
    mov eax,183
frame_recover_done:
leave
enter frame_stop
    cmp dword ptr [rip+frame_on],0
    je frame_stop_exit
    mov dword ptr [rip+frame_on],0
    # CloseTrace cancels the consumer; then stop only our owned session.
    mov rcx,[rip+frame_consumer]
    call CloseTrace
    mov rcx,[rip+frame_session]
    xor edx,edx
    lea r8,[rip+frame_props]
    mov r9d,1
    call ControlTraceA
    mov rcx,[rip+frame_thread]
    mov edx,-1
    call WaitForSingleObject
    mov rcx,[rip+frame_thread]
    call CloseHandle
    mov qword ptr [rip+frame_thread],0
    mov qword ptr [rip+frame_session],0
    mov qword ptr [rip+frame_consumer],-1
    call frame_reset
    mov dword ptr [rip+frame_source_ui],0
    mov qword ptr [rip+frame_published_last],0
    mov dword ptr [rip+frame_sample_count_ui],0
    mov dword ptr [rip+frame_plot_count],0
    mov dword ptr [rip+frame_rate],-1
    mov dword ptr [rip+frame_ms],-1
    mov dword ptr [rip+frame_low],-1
    mov dword ptr [rip+frame_current],-1
    mov dword ptr [rip+frame_low01],-1
frame_stop_exit:
    mov dword ptr [rip+frame_pinned],0
    mov qword ptr [rip+frame_target_hwnd],0
    mov dword ptr [rip+frame_target_tid],0
leave
enter frame_toggle
    cmp dword ptr [rip+frame_on],0
    je 1f
    call frame_stop
    jmp 2f
1:  cmp dword ptr [rip+frame_offer],0
    je 4f
    call request_elevation
    jmp 3f
4:  call frame_try_start
2:  cmp dword ptr [rip+hud_visible],0
    je 3f
    call hud_layout
3: leave
enter frame_thread_main
    lea rcx,[rip+frame_consumer]
    mov edx,1
    xor r8d,r8d
    xor r9d,r9d
    call ProcessTrace
    mov [rip+frame_trace_result],eax
    mov dword ptr [rip+frame_done],1
    xor eax,eax
leave
# Buffer loss invalidates history and stays latched until capture restarted.
enter frame_buffer
    call GetTickCount64
    mov rcx,rax
    sub rax,[rip+frame_last_query]
    cmp rax,1000
    jb frame_buffer_done
    mov [rip+frame_last_query],rcx
    lea rax,[rip+frame_query]
    mov ecx,32
1:  mov qword ptr [rax],0
    add rax,8
    dec ecx
    jnz 1b
    mov dword ptr [rip+frame_query],256
    mov dword ptr [rip+frame_query+44],0x20000
    mov dword ptr [rip+frame_query+116],120
    mov rcx,[rip+frame_session]
    xor edx,edx
    lea r8,[rip+frame_query]
    xor r9d,r9d
    call ControlTraceA
    test eax,eax
    jnz frame_buffer_done
    mov eax,[rip+frame_query+88]
    or eax,[rip+frame_query+96]
    or eax,[rip+frame_query+100]
    jz frame_buffer_done
    mov dword ptr [rip+frame_lost],1
frame_buffer_done:
    mov eax,1
leave
# Source tags: 1 = DXGI API call / swapchain, 2 = kernel completion / thread.
# Only one stream is published at a time. AUTO prefers DXGI, switches to kernel
# only after a >2s gap. G forces kernel (or returns to AUTO). No cross-source deltas.
enter frame_event
    cmp dword ptr [rip+frame_on],0
    je frame_event_exit
    test dword ptr [rip+pause_generation],1
    jnz frame_event_exit
    cmp dword ptr [rip+frame_lost],0
    jne frame_event_exit
    mov eax,[rcx+12]
    mov [rsp+96],eax
    mov rax,[rcx+16]
    mov [rsp+104],rax
    cmp dword ptr [rcx+24],0xca11c036
    jne frame_event_kernel
    cmp dword ptr [rcx+28],0x4a2d0102
    jne frame_event_exit
    cmp dword ptr [rcx+32],0x3cf0ada6
    jne frame_event_exit
    cmp dword ptr [rcx+36],0xc9d3d5fe
    jne frame_event_exit
    inc dword ptr [rip+frame_dx_raw]
    cmp dword ptr [rip+frame_dxgi_error],0
    jne frame_event_exit
    cmp word ptr [rcx+40],42
    jne frame_event_exit
    cmp byte ptr [rcx+42],0
    jne frame_event_exit
    inc dword ptr [rip+frame_dx_type]
    mov eax,[rsp+96]
    test eax,eax
    jz frame_event_exit
    cmp eax,[rip+frame_pid]
    jne frame_event_exit
    inc dword ptr [rip+frame_dx_pid]
    mov dword ptr [rsp+120],1
    mov rdx,[rcx+96]
    test rdx,rdx
    jz frame_event_exit
    test word ptr [rcx+4],0x20
    jz frame_event_64
    cmp word ptr [rcx+86],8
    jb frame_event_exit
    test dword ptr [rdx+4],1
    jnz frame_event_exit
    mov eax,[rdx]
    jmp frame_event_chain
frame_event_64:
    test word ptr [rcx+4],0x40
    jz frame_event_exit
    cmp word ptr [rcx+86],12
    jb frame_event_exit
    test dword ptr [rdx+8],1
    jnz frame_event_exit
    mov rax,[rdx]
    jmp frame_event_chain
frame_event_kernel:
    cmp dword ptr [rcx+24],0x802ec45a
    jne frame_event_exit
    cmp dword ptr [rcx+28],0x4b831e99
    jne frame_event_exit
    cmp dword ptr [rcx+32],0xc9872099
    jne frame_event_exit
    cmp dword ptr [rcx+36],0x9dba7782
    jne frame_event_exit
    inc dword ptr [rip+frame_k_raw]
    cmp dword ptr [rip+frame_kernel_error],0
    jne frame_event_exit
    cmp word ptr [rcx+40],184
    jne frame_event_exit
    cmp byte ptr [rcx+42],1
    jne frame_event_exit
    cmp byte ptr [rcx+45],0 # Info opcode
    jne frame_event_exit
    cmp word ptr [rcx+46],0x6b # Present task
    jne frame_event_exit
    inc dword ptr [rip+frame_k_type]
    mov eax,[rsp+96]
    test eax,eax
    jz frame_event_exit
    cmp eax,[rip+frame_pid]
    jne frame_event_exit
    inc dword ptr [rip+frame_k_pid]
    mov eax,[rcx+8] # ThreadId, not a swapchain identity
    cmp eax,-1
    je frame_event_exit
    mov dword ptr [rsp+120],2
frame_event_chain:
    cmp qword ptr [rsp+104],0
    jle frame_event_exit
    test rax,rax
    jz frame_event_exit
    mov [rsp+112],rax
    lea rcx,[rip+frame_lock]
    call AcquireSRWLockExclusive
    mov eax,[rsp+96]
    cmp eax,[rip+frame_pid]
    jne frame_event_unlock
    mov eax,[rip+pause_generation]
    test eax,1
    jnz frame_event_unlock
    cmp eax,[rip+frame_generation]
    je 1f
    mov [rip+frame_generation],eax
    call frame_reset
1:  cmp dword ptr [rsp+120],1
    jne frame_select_source
    cmp dword ptr [rip+frame_mode],1
    je frame_event_unlock
frame_select_source:
    mov eax,[rsp+120]
    mov ecx,[rip+frame_source]
    cmp eax,ecx
    je frame_record
    test ecx,ecx
    jz frame_switch_source
    # Never allow late events from a different source to reset the active stream.
    mov rdx,[rsp+104]
    sub rdx,[rip+frame_last]
    jle frame_event_unlock
    cmp eax,1 # prefer eligible DXGI over kernel in AUTO
    je frame_switch_source
    mov rax,[rip+frame_freq]
    add rax,rax
    cmp rdx,rax
    jbe frame_event_unlock
frame_switch_source:
    call frame_reset
    mov eax,[rsp+120]
    mov [rip+frame_source],eax
frame_record:
    mov rcx,[rsp+112]
    mov rdx,[rsp+104]
    call frame_accept
frame_event_unlock:
    lea rcx,[rip+frame_lock]
    call ReleaseSRWLockExclusive
frame_event_exit:
leave
# UI source policy switch. No session restart; discard all previous intervals.
enter frame_cycle_mode
    lea rcx,[rip+frame_lock]
    call AcquireSRWLockExclusive
    xor dword ptr [rip+frame_mode],1
    call frame_reset
    mov dword ptr [rip+frame_source_ui],0
    mov qword ptr [rip+frame_published_last],0
    mov dword ptr [rip+frame_sample_count_ui],0
    mov dword ptr [rip+frame_plot_count],0
    mov dword ptr [rip+frame_rate],-1
    mov dword ptr [rip+frame_ms],-1
    mov dword ptr [rip+frame_low],-1
    mov dword ptr [rip+frame_current],-1
    mov dword ptr [rip+frame_low01],-1
    lea rcx,[rip+frame_lock]
    call ReleaseSRWLockExclusive
    cmp dword ptr [rip+hud_visible],0
    je 1f
    mov rcx,[rip+hud_window]
    xor edx,edx
    xor r8d,r8d
    call InvalidateRect
1:  call app_state_save
leave
# Pure calculation under lock: one swapchain, reset on >2s gap, QPC intervals in us.
# RCX chain, RDX timestamp. Ignores out-of-order events and other active chains.
frame_accept:
    mov r8,[rip+frame_last]
    test r8,r8
    jz frame_accept_reset
    mov r9,rdx
    sub r9,r8
    jle frame_accept_end
    mov rax,[rip+frame_freq]
    add rax,rax
    cmp r9,rax
    ja frame_accept_reset
    cmp rcx,[rip+frame_chain]
    jne frame_accept_end
    mov r10,rdx # retain candidate timestamp until interval is accepted
    imul rax,r9,1000000
    xor edx,edx
    div qword ptr [rip+frame_freq]
    test eax,eax
    jz frame_accept_end
    mov [rip+frame_last],r10
    mov ecx,[rip+frame_head]
    lea r8,[rip+frame_samples]
    mov [r8+rcx*4],eax
    cmp dword ptr [rip+frame_source],2
    je 1f
    inc dword ptr [rip+frame_dx_accept]
    jmp 2f
1:  inc dword ptr [rip+frame_k_accept]
2:  inc ecx
    and ecx,2047
    mov [rip+frame_head],ecx
    cmp dword ptr [rip+frame_count],2048
    jae frame_accept_end
    inc dword ptr [rip+frame_count]
    ret
frame_accept_reset:
    mov [rip+frame_chain],rcx
    mov [rip+frame_last],rdx
    mov dword ptr [rip+frame_count],0
    mov dword ptr [rip+frame_head],0
frame_accept_end:
    ret
# UI-owned explicit window-bound target lock. No process access or game hooks.
# Validate HWND/PID/TID on each poll; release when the original window disappears.
enter frame_pin_valid
    xor eax,eax
    cmp dword ptr [rip+frame_on],0
    je 1f
    mov rcx,[rip+frame_target_hwnd]
    test rcx,rcx
    jz 1f
    mov dword ptr [rsp+96],0
    lea rdx,[rsp+96]
    call GetWindowThreadProcessId
    test eax,eax
    jz 1f
    cmp eax,[rip+frame_target_tid]
    jne 2f
    mov eax,[rsp+96]
    cmp eax,[rip+frame_pid]
    jne 2f
    test eax,eax
    jz 2f
    cmp eax,[rip+frame_self]
    je 2f
    mov eax,1
    jmp 1f
2:  xor eax,eax
1: leave
enter frame_pin_toggle
    cmp dword ptr [rip+frame_pinned],0
    je 1f
    mov dword ptr [rip+frame_pinned],0
    jmp 2f
1:  cmp dword ptr [rip+frame_rate],0
    jl 2f
    cmp dword ptr [rip+frame_lost],0
    jne 2f
    call frame_pin_valid
    mov [rip+frame_pinned],eax
2: leave
# UI timer, never waits for event lock. Auto target foreground except ProcScope itself.
enter frame_refresh
    xor eax,eax
    cmp dword ptr [rip+frame_on],0
    je frame_refresh_done
    cmp dword ptr [rip+frame_done],0
    je frame_get_target
    mov eax,[rip+frame_trace_result]
    test eax,eax
    jnz 1f
    mov eax,995 # capture ended unexpectedly
1:  mov [rip+frame_error],eax
    mov dword ptr [rip+frame_stage],5
    call frame_stop
    cmp dword ptr [rip+hud_visible],0
    je frame_refresh_changed
    call hud_layout
    jmp frame_refresh_changed
frame_get_target:
    # Candidate window identity is UI-local until the PID change is committed
    # under the event lock. A failed try-lock must not overwrite the old identity.
    mov rax,[rip+frame_target_hwnd]
    mov [rsp+120],rax
    mov eax,[rip+frame_target_tid]
    mov [rsp+128],eax
    cmp dword ptr [rip+frame_pinned],0
    je frame_auto_target
    call frame_pin_valid
    test eax,eax
    jz 8f
    mov edx,[rip+frame_pid]
    jmp frame_target_ready
8:  mov dword ptr [rip+frame_pinned],0
frame_auto_target:
    call GetForegroundWindow
    mov [rsp+112],rax # candidate foreground, keep previous identity for self
    xor edx,edx
    test rax,rax
    jz frame_target_clear
    mov rcx,rax
    mov dword ptr [rsp+96],0
    lea rdx,[rsp+96]
    call GetWindowThreadProcessId
    mov edx,[rsp+96]
    test eax,eax
    jz frame_target_clear
    cmp edx,[rip+frame_self]
    jne 1f
    mov edx,[rip+frame_pid]
    jmp frame_target_ready
1:  mov [rsp+128],eax
    mov rax,[rsp+112]
    mov [rsp+120],rax
    jmp frame_target_ready
frame_target_clear:
    mov qword ptr [rsp+120],0
    mov dword ptr [rsp+128],0
    xor edx,edx
frame_target_ready:
    mov [rsp+96],edx
    lea rcx,[rip+frame_lock]
    call TryAcquireSRWLockExclusive
    test al,al
    jnz 9f
    # A busy event lock is normal. Retain only a recent snapshot of the same
    # target and pause generation; never leave stale values up indefinitely.
    cmp dword ptr [rip+frame_lost],0
    jne frame_refresh_no_data
    mov eax,[rsp+96]
    cmp eax,[rip+frame_pid]
    jne frame_refresh_no_data
    mov eax,[rip+pause_generation]
    cmp eax,[rip+frame_published_generation]
    jne frame_refresh_no_data
    test eax,1
    jnz frame_refresh_no_data
    mov rax,[rip+frame_published_last]
    test rax,rax
    jz frame_refresh_no_data
    mov [rsp+112],rax
    lea rcx,[rsp+104]
    call QueryPerformanceCounter
    test eax,eax
    jz frame_refresh_no_data
    mov rax,[rsp+104]
    sub rax,[rsp+112]
    js frame_refresh_no_data
    mov rcx,[rip+frame_freq]
    lea rcx,[rcx+rcx*2]
    cmp rax,rcx
    ja frame_refresh_no_data
    jmp frame_refresh_unchanged
9:
    mov rax,[rsp+120]
    mov [rip+frame_target_hwnd],rax
    mov eax,[rsp+128]
    mov [rip+frame_target_tid],eax
    mov eax,[rsp+96]
    cmp eax,[rip+frame_pid]
    je 1f
    mov [rip+frame_pid],eax
    call frame_reset
1:  mov eax,[rip+pause_generation]
    cmp eax,[rip+frame_generation]
    je 2f
    mov [rip+frame_generation],eax
    call frame_reset
2:  mov eax,[rip+frame_generation]
    mov [rsp+128],eax
    mov eax,[rip+frame_source]
    mov [rip+frame_source_ui],eax
    mov eax,[rip+frame_count]
    mov [rsp+100],eax
    mov rax,[rip+frame_last]
    mov [rsp+112],rax
    mov eax,[rip+frame_count]
    cmp eax,120
    jbe 1f
    mov eax,120
1:  mov [rip+frame_plot_count],eax
    mov ecx,[rip+frame_head]
    sub ecx,eax
    and ecx,2047
    lea rdx,[rip+frame_samples]
    lea r8,[rip+frame_plot]
    test eax,eax
    jz 3f
2:  mov r9d,[rdx+rcx*4]
    mov [r8],r9d
    add r8,4
    inc ecx
    and ecx,2047
    dec eax
    jnz 2b
3:
    lea rdx,[rip+frame_samples]
    lea r8,[rip+frame_copy]
    mov ecx,[rsp+100]
    mov r9d,[rip+frame_head]
    sub r9d,ecx
    and r9d,2047
    test ecx,ecx
    jz 2f
3:  mov eax,[rdx+r9*4]
    mov [r8],eax
    inc r9d
    and r9d,2047
    add r8,4
    dec ecx
    jnz 3b
2:  lea rcx,[rip+frame_lock]
    call ReleaseSRWLockExclusive
    cmp dword ptr [rip+frame_lost],0
    jne frame_refresh_no_data
    # Read clock AFTER copying last event: callback can advance it before lock acquisition.
    lea rcx,[rsp+104]
    call QueryPerformanceCounter
    test eax,eax
    jz frame_refresh_no_data
    mov rax,[rsp+104]
    sub rax,[rsp+112]
    js frame_refresh_no_data
    mov rcx,[rip+frame_freq]
    lea rcx,[rcx+rcx*2]
    cmp rax,rcx
    ja frame_refresh_no_data
    mov eax,[rsp+128]
    cmp eax,[rip+pause_generation]
    jne frame_refresh_no_data
    test eax,1
    jnz frame_refresh_no_data
    mov [rip+frame_published_generation],eax
    mov rax,[rsp+112]
    mov [rip+frame_published_last],rax
    mov ecx,[rsp+100]
    mov [rip+frame_sample_count_ui],ecx
    lea rdx,[rip+frame_copy]
    call frame_stats
    jmp frame_refresh_changed
frame_refresh_no_data:
    mov qword ptr [rip+frame_published_last],0
    mov dword ptr [rip+frame_sample_count_ui],0
    mov dword ptr [rip+frame_plot_count],0
    mov dword ptr [rip+frame_rate],-1
    mov dword ptr [rip+frame_ms],-1
    mov dword ptr [rip+frame_low],-1
    mov dword ptr [rip+frame_current],-1
    mov dword ptr [rip+frame_low01],-1
frame_refresh_changed:
    mov eax,1
    jmp frame_refresh_done
frame_refresh_unchanged:
    xor eax,eax
frame_refresh_done:
leave
# ECX count, RDX chronological samples (copy). Current, rolling average and lows;
# 1% low = reciprocal of mean slowest ceil(n/100) intervals, >=100 samples. 0.1% low requires >=1000 samples.
enter frame_stats
    mov [rsp+96],ecx
    mov [rsp+104],rdx
    mov dword ptr [rip+frame_rate],-1
    mov dword ptr [rip+frame_ms],-1
    mov dword ptr [rip+frame_low],-1
    mov dword ptr [rip+frame_current],-1
    mov dword ptr [rip+frame_low01],-1
    cmp ecx,2
    jb frame_stats_done
    cmp ecx,2048
    ja frame_stats_done
    xor r8d,r8d
    xor r9d,r9d
1:  mov eax,[rdx+r9*4]
    test eax,eax
    jz frame_stats_done
    add r8,rax
    inc r9d
    cmp r9d,ecx
    jb 1b
    mov eax,1000000
    imul rax,rcx
    mov rdx,r8
    shr rdx,1
    add rax,rdx
    xor edx,edx
    div r8
    mov [rip+frame_rate],eax
    mov rax,r8
    xor edx,edx
    div rcx
    mov [rip+frame_ms],eax
    # Current rate: newest intervals covering up to about one second.
    # Copy is chronological, oldest first. Include the crossing interval.
    mov rdx,[rsp+104]
    mov ecx,[rsp+96]
    xor r8d,r8d
    xor r9d,r9d
frame_recent_loop:
    dec ecx
    mov eax,[rdx+rcx*4]
    add r8,rax
    inc r9d
    cmp r8,1000000
    jae frame_recent_done
    test ecx,ecx
    jnz frame_recent_loop
frame_recent_done:
    imul rax,r9,1000000
    mov rdx,r8
    shr rdx,1
    add rax,rdx
    xor edx,edx
    div r8
    mov [rip+frame_current],eax
    mov ecx,[rsp+96]
    cmp ecx,100
    jb frame_stats_done
    lea eax,[ecx+99]
    xor edx,edx
    mov r8d,100
    div r8d
    mov [rsp+112],eax
    mov dword ptr [rsp+116],0
    mov qword ptr [rsp+120],0
frame_top_loop:
    mov rdx,[rsp+104]
    xor r8d,r8d
    xor r9d,r9d
    xor ecx,ecx
1:  mov eax,[rdx+rcx*4]
    cmp eax,r8d
    jbe 2f
    mov r8d,eax
    mov r9d,ecx
2:  inc ecx
    cmp ecx,[rsp+96]
    jb 1b
    test r8d,r8d
    jz frame_stats_done
    mov dword ptr [rdx+r9*4],0
    add [rsp+120],r8
    inc dword ptr [rsp+116]
    # First ceil(n/1000) of the descending slowest intervals, >=1000.
    cmp dword ptr [rsp+96],1000
    jb frame_top_continue
    mov eax,[rsp+96]
    add eax,999
    xor edx,edx
    mov ecx,1000
    div ecx
    cmp eax,[rsp+116]
    jne frame_top_continue
    imul eax,eax,1000000
    mov rdx,[rsp+120]
    shr rdx,1
    add rax,rdx
    xor edx,edx
    div qword ptr [rsp+120]
    mov [rip+frame_low01],eax
frame_top_continue:
    mov eax,[rsp+116]
    cmp eax,[rsp+112]
    jb frame_top_loop
    mov eax,1000000
    imul eax,[rsp+112]
    mov rdx,[rsp+120]
    shr rdx,1
    add rax,rdx
    xor edx,edx
    div qword ptr [rsp+120]
    mov [rip+frame_low],eax
frame_stats_done:
leave
# Display string: explicit source semantics; no FPS claim.
enter frame_format
    lea rax,[rip+frame_off_text]
    cmp dword ptr [rip+frame_on],0
    jne 1f
    cmp dword ptr [rip+frame_error],0
    je frame_format_done
    cmp dword ptr [rip+frame_error],5
    jne 3f
    lea rax,[rip+frame_denied_text]
    cmp dword ptr [rip+frame_offer],0
    je frame_format_done
    lea rax,[rip+frame_admin_text]
    cmp dword ptr [rip+frame_offer],2
    jne frame_format_done
    lea rax,[rip+frame_admin_retry_text]
    jmp frame_format_done
3:  cmp dword ptr [rip+frame_error],183
    jne 4f
    lea rax,[rip+frame_exists_text]
    jmp frame_format_done
4:  cmp dword ptr [rip+frame_error],1450
    jne 5f
    lea rax,[rip+frame_resources_text]
    jmp frame_format_done
5:  lea rcx,[rip+frame_text]
    lea rdx,[rip+frame_errorfmt]
    mov r8d,[rip+frame_error]
    call wsprintfA
    jmp frame_format_buf
1:  lea rax,[rip+frame_lost_text]
    cmp dword ptr [rip+frame_lost],0
    jne frame_format_done
    lea rax,[rip+frame_wait_text]
    cmp dword ptr [rip+frame_mode],0
    je 3f
    lea rax,[rip+frame_kernel_wait]
    cmp dword ptr [rip+frame_kernel_error],0
    je 3f
    lea rax,[rip+frame_kernel_unavail]
    jmp frame_format_done
3:  cmp dword ptr [rip+frame_rate],0
    jl frame_format_done
    lea rcx,[rip+frame_text]
    lea rdx,[rip+frame_fmt]
    cmp dword ptr [rip+frame_source_ui],2
    jne 3f
    lea rdx,[rip+frame_kernel_fmt]
3:  mov r8d,[rip+frame_rate]
    mov r9d,[rip+frame_ms]
    cmp dword ptr [rip+frame_low],0
    jl 2f
    lea rdx,[rip+frame_lowfmt]
    cmp dword ptr [rip+frame_source_ui],2
    jne 3f
    lea rdx,[rip+frame_kernel_lowfmt]
3:  mov eax,[rip+frame_low]
    mov [rsp+32],rax
2:  call wsprintfA
frame_format_buf:
    lea rax,[rip+frame_text]
frame_format_done:
leave
.section .rdata,"dr"
frame_dxgi: .long 0xca11c036,0x4a2d0102,0x3cf0ada6,0xc9d3d5fe
frame_kernel: .long 0x802ec45a,0x4b831e99,0xc9872099,0x9dba7782
frame_namefmt: .asciz "ProcScope-Frames-Session-%u"
frame_off_text: .asciz "F / FRAME CAPTURE OFF"
frame_wait_text: .asciz "AUTO / WAITING FOR PRESENT"
frame_kernel_wait: .asciz "KERNEL / WAITING FOR PRESENT"
frame_kernel_unavail: .asciz "KERNEL UNAVAILABLE / G AUTO"
frame_admin_text: .asciz "RESTART AS ADMIN / F"
frame_admin_retry_text: .asciz "RESTART FAILED / RETRY ADMIN"
frame_denied_text: .asciz "ETW ACCESS DENIED (5)"
frame_lost_text: .asciz "ETW LOSS / F OFF, F ON"
frame_exists_text: .asciz "ETW SESSION EXISTS (183)"
frame_resources_text: .asciz "ETW LOW RESOURCES (1450)"
frame_errorfmt: .asciz "ETW ERROR %u (F TO RETRY)"
frame_fmt: .asciz "DXGI %u calls/s / %u us"
frame_lowfmt: .asciz "DXGI %u/s / %u us / 1%%L %u"
frame_kernel_fmt: .asciz "KERNEL %u events/s / %u us"
frame_kernel_lowfmt: .asciz "KERNEL %u ev/s / %u us / 1%%L %u"
.data
.p2align 3
frame_consumer: .quad -1
frame_rate: .long -1
frame_ms: .long -1
frame_low: .long -1
frame_current: .long -1
frame_low01: .long -1
.bss
.p2align 3
frame_lock: .zero 8
frame_session: .zero 8
frame_thread: .zero 8
frame_freq: .zero 8
frame_last: .zero 8
frame_chain: .zero 8
frame_props: .zero 256
frame_query: .zero 256
frame_last_query: .zero 8
frame_published_last: .zero 8
frame_published_generation: .zero 4
.p2align 3
frame_log: .zero 448
frame_name: .zero 64
frame_text: .zero 128
frame_samples: .zero 8192
frame_copy: .zero 8192
frame_dxgi_error: .zero 4
frame_kernel_error: .zero 4
frame_source: .zero 4
frame_source_ui: .zero 4
frame_mode: .zero 4
# Cumulative diagnostics for this capture session, aligned single-writer counters.
frame_diag:
frame_dx_raw: .zero 4
frame_dx_type: .zero 4
frame_dx_pid: .zero 4
frame_dx_accept: .zero 4
frame_k_raw: .zero 4
frame_k_type: .zero 4
frame_k_pid: .zero 4
frame_k_accept: .zero 4
frame_stage: .zero 4
frame_on: .zero 4
frame_done: .zero 4
frame_trace_result: .zero 4
frame_error: .zero 4
frame_self: .zero 4
frame_win_session: .zero 4
frame_pid: .zero 4
frame_pinned: .zero 4
frame_target_tid: .zero 4
.p2align 3
frame_target_hwnd: .zero 8
frame_count: .zero 4
frame_head: .zero 4
frame_lost: .zero 4
frame_generation: .zero 4
frame_sample_count_ui: .zero 4
frame_plot_count: .zero 4
frame_plot: .zero 480
.text
