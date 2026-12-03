# A single producer owns every provider and history. The UI never holds
# the lock while an OS provider is queried. Snapshots are copied in bounded snapshot.
enter start_worker
    # Initialize empty renderer snapshot before the first paint.
    lea rax,[rip+render_snapshot]
    mov ecx,SNAP_DWORDS
worker_init_render:
    mov dword ptr [rax],-1
    add rax,4
    dec ecx
    jnz worker_init_render
    mov dword ptr [rip+render_next_slot],0
    mov dword ptr [rip+render_core_count],0
    mov dword ptr [rip+render_ram_total],0
    mov dword ptr [rip+render_registry_count],0
    mov dword ptr [rip+render_registry_overflow],0
    xor ecx,ecx
    mov edx,1
    xor r8d,r8d
    xor r9d,r9d
    call CreateEventA
    test rax,rax
    jz worker_start_fail
    mov [rip+stop_event],rax
    xor ecx,ecx
    xor edx,edx
    lea r8,[rip+worker_main]
    xor r9d,r9d
    mov qword ptr [rsp+32],0
    mov qword ptr [rsp+40],0
    call CreateThread
    test rax,rax
    jz worker_start_cleanup
    mov [rip+worker_handle],rax
    mov eax,1
    jmp worker_start_done
worker_start_cleanup:
    mov rcx,[rip+stop_event]
    call CloseHandle
    mov qword ptr [rip+stop_event],0
worker_start_fail:
    xor eax,eax
worker_start_done:
leave
enter stop_worker
    cmp qword ptr [rip+worker_handle],0
    je worker_stop_done
    mov rcx,[rip+stop_event]
    call SetEvent
    mov rcx,[rip+worker_handle]
    mov edx,-1
    call WaitForSingleObject
    mov rcx,[rip+worker_handle]
    call CloseHandle
    mov rcx,[rip+stop_event]
    call CloseHandle
    mov qword ptr [rip+worker_handle],0
    mov qword ptr [rip+stop_event],0
worker_stop_done:
leave
enter worker_main
    call init_telemetry
    call init_sensors
worker_loop:
    mov eax,[rip+pause_generation]
    cmp eax,[rip+worker_generation]
    je worker_pause_check
    mov [rip+worker_generation],eax
    mov dword ptr [rip+cpu_ready],0
    mov dword ptr [rip+net_ready],0
    mov dword ptr [rip+pdh_ready],0
    mov dword ptr [rip+self_ready],0
    test eax,1
    jnz worker_wait
    call publish_gap
    mov eax,[rip+worker_generation]
worker_pause_check:
    test eax,1
    jnz worker_wait
    call collect_metrics
    # Ignore publication if pause/resume happened while collection ran.
    mov eax,[rip+pause_generation]
    cmp eax,[rip+worker_generation]
    jne worker_wait
    call publish_sample
    lea rcx,[rip+snapshot_lock]
    call AcquireSRWLockExclusive
    lea r8,[rip+snapshot_begin]
    lea r9,[rip+published]
    mov ecx,SNAP_DWORDS
worker_copy:
    mov eax,[r8]
    mov [r9],eax
    add r8,4
    add r9,4
    dec ecx
    jnz worker_copy
    mov eax,[rip+worker_generation]
    mov [rip+published_generation],eax
    mov dword ptr [rip+snapshot_ready],1
    lea rcx,[rip+snapshot_lock]
    call ReleaseSRWLockExclusive
worker_wait:
    mov rcx,[rip+stop_event]
    mov edx,1000
    call WaitForSingleObject
    cmp eax,258 # WAIT_TIMEOUT
    je worker_loop
    call shutdown_sensors
    call shutdown_telemetry
    xor eax,eax
leave
# UI copies only changed snapshots, and never waits on collection.
enter refresh_snapshot
    lea rcx,[rip+snapshot_lock]
    call TryAcquireSRWLockExclusive
    test al,al
    jz refresh_no_lock
    mov dword ptr [rsp+96],0
    cmp dword ptr [rip+snapshot_ready],0
    je refresh_unlock
    mov eax,[rip+published_generation]
    cmp eax,[rip+pause_generation]
    jne refresh_unlock
    mov eax,[rip+published+4]
    cmp eax,[rip+render_snapshot+4]
    je refresh_unlock
    lea r8,[rip+published]
    lea r9,[rip+render_snapshot]
    mov ecx,SNAP_DWORDS
refresh_copy:
    mov eax,[r8]
    mov [r9],eax
    add r8,4
    add r9,4
    dec ecx
    jnz refresh_copy
    mov dword ptr [rsp+96],1
refresh_unlock:
    lea rcx,[rip+snapshot_lock]
    call ReleaseSRWLockExclusive
    mov eax,[rsp+96]
    jmp refresh_done
refresh_no_lock:
    xor eax,eax
refresh_done:
leave
