# Per-slot current metadata: 8 signed DWORDs, -1 unavailable. Worker only.
# Disk: IOPS, latency (us), active %. Network: RX Mbps, TX Mbps,
# RX MiB, TX MiB, RX errors, TX errors, RX discards, TX discards.
clear_instrument:
    lea rax,[rip+instrument_records]
    mov ecx,REG_CAP*8
1:  mov dword ptr [rax],-1
    add rax,4
    dec ecx
    jnz 1b
    mov dword ptr [rip+self_cpu_bp],-1
    mov dword ptr [rip+self_ws_mib],-1
    mov dword ptr [rip+self_private_mib],-1
    ret
# RCX registry record pointer -> associated extra fields.
instrument_slot:
    lea rax,[rip+registry_records]
    sub rcx,rax
    mov rax,rcx
    xor edx,edx
    mov ecx,REG_SIZE
    div rcx
    shl rax,5
    lea rcx,[rip+instrument_records]
    add rax,rcx
    ret
# RCX record, RDX MIB_IF_ROW2. Use 64-bit arithmetic, saturation explicit.
enter instrument_network
    mov [rsp+96],rdx
    call instrument_slot
    mov [rsp+104],rax
    mov r8,[rsp+96]
    cmp dword ptr [r8+1156],1
    jne 2f
    mov rax,[r8+1200] # RX link bps
    call link_mbps
    mov r9,[rsp+104]
    mov [r9],eax
    mov r8,[rsp+96]
    mov rax,[r8+1192] # TX link bps
    call link_mbps
    mov r9,[rsp+104]
    mov [r9+4],eax
2:  mov r8,[rsp+96]
    mov r9,[rsp+104]
    mov rax,[r8+1208]
    shr rax,20
    call sat_dword
    mov [r9+8],eax
    mov rax,[r8+1280]
    shr rax,20
    call sat_dword
    mov [r9+12],eax
    mov rax,[r8+1240]
    call sat_dword
    mov [r9+16],eax
    mov rax,[r8+1312]
    call sat_dword
    mov [r9+20],eax
    mov rax,[r8+1232]
    call sat_dword
    mov [r9+24],eax
    mov rax,[r8+1304]
    call sat_dword
    mov [r9+28],eax
leave
link_mbps:
    test rax,rax
    jz 1f
    cmp rax,-1
    je 1f
    xor edx,edx
    mov ecx,1000000
    div rcx
    jmp sat_dword
1:  mov eax,-1
    ret
sat_dword:
    mov ecx,0x7fffffff
    cmp rax,rcx
    cmova rax,rcx
    ret
# Sample self CPU as basis points of total machine CPU capacity, not of one core.
# Wall-time in ms, CPU FILETIME in 100ns. Working set and private commit in MiB.
enter sample_self
    mov dword ptr [rip+self_cpu_bp],-1
    mov dword ptr [rip+self_ws_mib],-1
    mov dword ptr [rip+self_private_mib],-1
    mov rcx,-1 # current process pseudo-handle
    lea rdx,[rip+self_create]
    lea r8,[rip+self_exit]
    lea r9,[rip+self_kernel]
    lea rax,[rip+self_user]
    mov [rsp+32],rax
    call GetProcessTimes
    test eax,eax
    jz self_fail
    mov rax,[rip+self_kernel]
    add rax,[rip+self_user]
    jc self_fail
    mov [rsp+96],rax
    call GetTickCount64
    mov [rsp+104],rax
    cmp dword ptr [rip+self_ready],0
    je self_baseline
    sub rax,[rip+self_tick]
    jbe self_baseline
    mov ecx,[rip+nav_core_total]
    test ecx,ecx
    jz self_baseline
    mul rcx
    test rdx,rdx
    jnz self_baseline
    mov rcx,rax
    mov rax,[rsp+96]
    sub rax,[rip+self_prev]
    jc self_baseline
    xor edx,edx
    div rcx # 100ns/ms = 10000 -> directly basis points
    cmp rax,10000
    ja self_baseline
    mov [rip+self_cpu_bp],eax
self_baseline:
    mov rax,[rsp+96]
    mov [rip+self_prev],rax
    mov rax,[rsp+104]
    mov [rip+self_tick],rax
    mov dword ptr [rip+self_ready],1
    jmp self_mem
self_fail:
    mov dword ptr [rip+self_ready],0
self_mem:
    mov dword ptr [rip+self_memory],80
    mov rcx,-1
    lea rdx,[rip+self_memory]
    mov r8d,80
    call K32GetProcessMemoryInfo
    test eax,eax
    jz self_done
    mov rax,[rip+self_memory+16]
    shr rax,20
    call sat_dword
    mov [rip+self_ws_mib],eax
    mov rax,[rip+self_memory+72]
    shr rax,20
    call sat_dword
    mov [rip+self_private_mib],eax
self_done:
leave
# Disk instrumentation from wildcard formatted doubles. EDX selects slot 0..2.
enter sample_disk_instrument
    mov [rsp+96],edx
    mov edx,0x1200
    call read_array
    mov [rsp+104],eax
    mov rax,[rip+array_ptr]
    mov [rsp+112],rax
1:  cmp dword ptr [rsp+104],0
    je 6f
    mov rax,[rsp+112]
    cmp dword ptr [rax+8],1
    ja 5f
    mov rdx,[rax]
    test rdx,rdx
    jz 5f
    movzx ecx,byte ptr [rdx]
    sub ecx,'0'
    cmp ecx,9
    ja 5f
    movsd xmm0,[rax+16]
    xorpd xmm1,xmm1
    ucomisd xmm0,xmm1
    jb 5f # negative or NaN
    cmp dword ptr [rsp+96],1
    jne 2f
    mulsd xmm0,[rip+one_million]
    jmp 3f
2:  cmp dword ptr [rsp+96],2
    jne 3f
    movsd xmm1,[rip+one_hundred]
    minsd xmm0,xmm1
    subsd xmm1,xmm0 # % idle -> active
    movapd xmm0,xmm1
3:  cvttsd2si rax,xmm0
    cmp rax,0x7fffffff
    ja 5f
    mov [rsp+120],eax
    mov ecx,2
    call registry_get
    test rax,rax
    jz 5f
    mov rcx,rax
    call instrument_slot
    mov ecx,[rsp+96]
    mov edx,[rsp+120]
    mov [rax+rcx*4],edx
5:  add qword ptr [rsp+112],24
    dec dword ptr [rsp+104]
    jmp 1b
6:  leave
# RCX 120 signed samples, RDX four DWORD output (min, floor mean, max, count).
# Invalid samples never contribute. All missing -> -1, -1, -1, 0.
enter graph_stats
    mov [rsp+96],rdx
    mov dword ptr [rsp+104],0x7fffffff
    mov dword ptr [rsp+108],0
    mov dword ptr [rsp+112],0
    xor r8d,r8d # sum
    mov r9d,120
1:  mov eax,[rcx]
    test eax,eax
    js 2f
    add r8,rax
    cmp eax,[rsp+104]
    cmovg eax,[rsp+104]
    mov [rsp+104],eax
    mov eax,[rcx]
    cmp eax,[rsp+108]
    cmovl eax,[rsp+108]
    mov [rsp+108],eax
    inc dword ptr [rsp+112]
2:  add rcx,4
    dec r9d
    jnz 1b
    mov r9,[rsp+96]
    mov ecx,[rsp+112]
    mov [r9+12],ecx
    test ecx,ecx
    jz 3f
    mov rax,r8
    xor edx,edx
    div rcx
    mov [r9+4],eax
    mov eax,[rsp+104]
    mov [r9],eax
    mov eax,[rsp+108]
    mov [r9+8],eax
    jmp 4f
3:  mov qword ptr [r9],-1
    mov dword ptr [r9+8],-1
4:  leave
# RCX series, EDX chronological slot 0..119, R8D next ring slot -> sample.
graph_pick:
    cmp edx,119
    ja 1f
    cmp r8d,119
    ja 1f
    add edx,r8d
    cmp edx,120
    jb 2f
    sub edx,120
2:  mov eax,[rcx+rdx*4]
    ret
1:  mov eax,-1
    ret
# Aggregate busiest observed engine in each type per adapter (not sum of engines).
# RCX device, RDX suffix, R8D percent. 3D, Compute*, Copy, VideoEncode, VideoDecode, Other.
enter instrument_gpu_engine
    mov [rsp+96],rcx
    mov [rsp+104],r8d
    mov ecx,256
    lea r9,[rip+engine_marker]
    xor r8d,r8d
1:  mov al,[rdx]
    test al,al
    jz gpu_type_other
    cmp al,[r9+r8]
    jne 2f
    inc r8d
    cmp r8d,9
    je gpu_type_found
    jmp 3f
2:  xor r8d,r8d
    cmp al,'_'
    jne 3f
    inc r8d
3:  inc rdx
    dec ecx
    jnz 1b
    jmp gpu_type_other
gpu_type_found:
    inc rdx
    mov [rsp+112],rdx
    xor r8d,r8d
    lea r9,[rip+engine_types]
4:  mov rcx,[r9+r8*8]
    mov rdx,[rsp+112]
5:  mov al,[rcx]
    test al,al
    jz 6f
    cmp al,[rdx]
    jne 7f
    inc rcx
    inc rdx
    jmp 5b
6:  cmp r8d,1 # Compute may have a numbered suffix
    je gpu_type_store
    cmp byte ptr [rdx],0
    je gpu_type_store
7:  inc r8d
    cmp r8d,5
    jb 4b
gpu_type_other:
    mov r8d,5
gpu_type_store:
    mov [rsp+120],r8d
    mov rcx,[rsp+96]
    call instrument_slot
    mov ecx,[rsp+120]
    mov edx,[rsp+104]
    cmp edx,[rax+rcx*4]
    jle 8f
    mov [rax+rcx*4],edx
8:  leave
