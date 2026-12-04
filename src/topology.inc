# Static startup topology. Variable-sized x64 SYSTEM_LOGICAL_PROCESSOR_INFORMATION_EX records.
# topology fields: cores, SMT-active cores, packages, NUMA nodes, groups, dies,
# L1/L2/L3 total KiB. Invalid or oversized buffers are rejected as a unit.
enter init_topology
    mov dword ptr [rip+topo_valid],0
    mov dword ptr [rip+topo_len],0
    mov ecx,0xffff
    xor edx,edx
    lea r8,[rip+topo_len]
    call GetLogicalProcessorInformationEx
    mov eax,[rip+topo_len]
    test eax,eax
    jz topo_init_done
    cmp eax,131072
    ja topo_init_done
    mov ecx,0xffff
    lea rdx,[rip+topo_buffer]
    lea r8,[rip+topo_len]
    call GetLogicalProcessorInformationEx
    test eax,eax
    jz topo_init_done
    mov edx,[rip+topo_len]
    cmp edx,131072
    ja topo_init_done
    lea rcx,[rip+topo_buffer]
    call parse_topology
 topo_init_done:
leave
# Leaf, no nonvolatile registers modified. rcx=buffer, edx=length.
parse_topology:
    mov dword ptr [rip+topo_valid],0
    lea r8,[rip+topo_counts]
    xor eax,eax
    mov r9d,9
 topo_clear:
    mov [r8+r9*4-4],eax
    dec r9d
    jnz topo_clear
    lea r8,[rip+topo_nodes]
    mov r9d,1024
 topo_clear_nodes:
    mov [r8+r9*8-8],rax
    dec r9d
    jnz topo_clear_nodes
    test edx,edx
    jz topo_bad
 topo_record:
    cmp edx,8
    jb topo_bad
    mov r10d,[rcx+4]
    cmp r10d,8
    jb topo_bad
    cmp r10d,edx
    ja topo_bad
    mov eax,[rcx]
    cmp eax,0
    je topo_core
    cmp eax,1
    je topo_numa
    cmp eax,6
    je topo_numa
    cmp eax,2
    je topo_cache
    cmp eax,3
    je topo_package
    cmp eax,4
    je topo_group
    cmp eax,5
    je topo_die
    jmp topo_next
 topo_core:
    cmp r10d,48
    jb topo_bad
    inc dword ptr [rip+topo_cores]
    test byte ptr [rcx+8],1
    jz topo_next
    inc dword ptr [rip+topo_smt]
    jmp topo_next
 topo_numa:
    cmp r10d,48
    jb topo_bad
    mov eax,[rcx+8]
    cmp eax,65535
    ja topo_bad
    lea r8,[rip+topo_nodes]
    bts dword ptr [r8],eax
    jc topo_next
    inc dword ptr [rip+topo_numa_count]
    jmp topo_next
 topo_cache:
    cmp r10d,56
    jb topo_bad
    movzx eax,byte ptr [rcx+8]
    dec eax
    cmp eax,2
    ja topo_next
    mov r9d,[rcx+12]
    shr r9d,10
    lea r8,[rip+topo_cache_kib]
    add [r8+rax*4],r9d
    jc topo_bad
    jmp topo_next
 topo_package:
    cmp r10d,48
    jb topo_bad
    inc dword ptr [rip+topo_packages]
    jmp topo_next
 topo_group:
    cmp r10d,32
    jb topo_bad
    movzx eax,word ptr [rcx+10]
    mov [rip+topo_groups],eax
    jmp topo_next
 topo_die:
    cmp r10d,48
    jb topo_bad
    inc dword ptr [rip+topo_dies]
 topo_next:
    add rcx,r10
    sub edx,r10d
    jnz topo_record
    cmp dword ptr [rip+topo_cores],0
    je topo_bad
    mov dword ptr [rip+topo_valid],1
    mov eax,1
    ret
 topo_bad:
    xor eax,eax
    ret

# Single-group power API only. Averages reported CurrentMhz, maximum reported MaxMhz.
# Not an effective clock measurement. All live metrics are worker-owned snapshot fields.
enter sample_cpu_extra
    mov dword ptr [rip+cpu_mhz],-1
    mov dword ptr [rip+cpu_max_mhz],-1
    mov dword ptr [rip+uptime_min],-1
    call GetTickCount64
    xor edx,edx
    mov ecx,60000
    div rcx
    cmp rax,0x7fffffff
    ja freq_done
    mov [rip+uptime_min],eax
    cmp dword ptr [rip+topo_groups],1
    jne freq_done
    cmp dword ptr [rip+topo_valid],1
    jne freq_done
    mov eax,[rip+nav_core_total]
    test eax,eax
    jz freq_done
    cmp eax,64
    ja freq_done
    mov [rsp+96],eax
    imul eax,24
    mov [rsp+32],rax
    mov ecx,11 # ProcessorInformation
    xor edx,edx
    xor r8d,r8d
    lea r9,[rip+power_cpu_buffer]
    call CallNtPowerInformation
    test eax,eax
    jnz freq_done
    lea r8,[rip+power_cpu_buffer]
    mov ecx,[rsp+96]
    xor r9d,r9d
    xor r10d,r10d
 freq_loop:
    mov eax,[r8+8]
    test eax,eax
    jz freq_done
    cmp eax,100000
    ja freq_done
    add r9d,eax
    mov eax,[r8+4]
    cmp eax,100000
    ja freq_done
    cmp eax,r10d
    cmova r10d,eax
    add r8,24
    dec ecx
    jnz freq_loop
    mov eax,r9d
    xor edx,edx
    div dword ptr [rsp+96]
    mov [rip+cpu_mhz],eax
    test r10d,r10d
    jz freq_done
    mov [rip+cpu_max_mhz],r10d
 freq_done:
leave

# PERFORMANCE_INFORMATION x64: 104 bytes. Convert page counts to MiB with overflow checks.
enter sample_memory_extra
    lea r8,[rip+mem_extra]
    mov ecx,9
 mem_extra_clear:
    mov dword ptr [r8+rcx*4-4],-1
    dec ecx
    jnz mem_extra_clear
    lea rcx,[rip+perf_info]
    mov dword ptr [rcx],104
    mov edx,104
    call K32GetPerformanceInfo
    test eax,eax
    jz mem_extra_done
    mov r8,[rip+perf_info+80]
    test r8,r8
    jz mem_extra_done
    lea r9,[rip+perf_info]
    lea r10,[rip+mem_extra]
    lea r11,[rip+perf_offsets]
    xor ecx,ecx
 mem_extra_loop:
    movzx eax,byte ptr [r11+rcx]
    mov rax,[r9+rax]
    mul r8
    test rdx,rdx
    jnz mem_extra_next
    shr rax,20
    cmp rax,0x7fffffff
    ja mem_extra_next
    mov [r10+rcx*4],eax
 mem_extra_next:
    inc ecx
    cmp ecx,5
    jb mem_extra_loop
    mov eax,[r9+92] # ProcessCount
    mov [r10+20],eax
    mov eax,[r9+96] # ThreadCount
    mov [r10+24],eax
    mov eax,[r9+88] # HandleCount
    mov [r10+28],eax
    mov rax,[r9+24] # CommitPeak, pages since boot
    mul r8
    test rdx,rdx
    jnz mem_extra_done
    shr rax,20
    cmp rax,0x7fffffff
    ja mem_extra_done
    mov [r10+32],eax
 mem_extra_done:
leave
