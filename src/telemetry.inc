# Provider output: non-negative int32, or -1 for missing/warm-up.
# Metric indices: CPU RAM diskR diskW netRX netTX battery GPU.
enter init_telemetry
    lea rax,[rip+history]
    mov ecx,960
init_hist:
    mov dword ptr [rax],-1
    add rax,4
    dec ecx
    jnz init_hist
    # INVOKE PdhOpenQueryA | 0 | 0 | @pdh_query
    mov rcx, 0
    mov rdx, 0
    lea r8, [rip+pdh_query]
    call PdhOpenQueryA
    test eax,eax
    jnz init_done
    # INVOKE PdhAddEnglishCounterA | Q:pdh_query | @disk_read_path | 0 | @disk_read_handle
    mov rcx, qword ptr [rip+pdh_query]
    lea rdx, [rip+disk_read_path]
    mov r8, 0
    lea r9, [rip+disk_read_handle]
    call PdhAddEnglishCounterA
    test eax,eax
    jz add_write
    mov qword ptr [rip+disk_read_handle],0
add_write:
    # INVOKE PdhAddEnglishCounterA | Q:pdh_query | @disk_write_path | 0 | @disk_write_handle
    mov rcx, qword ptr [rip+pdh_query]
    lea rdx, [rip+disk_write_path]
    mov r8, 0
    lea r9, [rip+disk_write_handle]
    call PdhAddEnglishCounterA
    test eax,eax
    jz init_done
    mov qword ptr [rip+disk_write_handle],0
init_done:
leave
enter shutdown_telemetry
    cmp qword ptr [rip+pdh_query],0
    je shutdown_done
    # INVOKE PdhCloseQuery | Q:pdh_query
    mov rcx, qword ptr [rip+pdh_query]
    call PdhCloseQuery
    mov qword ptr [rip+pdh_query],0
shutdown_done:
leave
enter sample_all
    lea rax,[rip+values]
    mov ecx,8
clear_values:
    mov dword ptr [rax],-1
    add rax,4
    dec ecx
    jnz clear_values
    call sample_cpu
    call sample_ram
    call sample_disk
    call sample_net
    call sample_power
    # All providers publish atomically on UI thread; shared chronological slot.
    lea r8,[rip+values]
    lea r9,[rip+history]
    mov ecx,[rip+next_slot]
    mov edx,8
publish_loop:
    mov eax,[r8]
    mov [r9+rcx*4],eax
    add r8,4
    add r9,480
    dec edx
    jnz publish_loop
    inc ecx
    cmp ecx,120
    jb publish_slot
    xor ecx,ecx
publish_slot:
    mov [rip+next_slot],ecx
    inc dword ptr [rip+sample_count]
leave
enter sample_cpu
    # INVOKE GetSystemTimes | @idle_time | @kernel_time | @user_time
    lea rcx, [rip+idle_time]
    lea rdx, [rip+kernel_time]
    lea r8, [rip+user_time]
    call GetSystemTimes
    test eax,eax
    jz cpu_fail
    mov rax,[rip+kernel_time]
    add rax,[rip+user_time]
    mov rcx,[rip+idle_time]
    mov rdx,rax
    sub rdx,[rip+prev_total]
    mov r8,rcx
    sub r8,[rip+prev_idle]
    mov [rip+prev_total],rax
    mov [rip+prev_idle],rcx
    cmp dword ptr [rip+cpu_ready],0
    je cpu_baseline
    test rdx,rdx
    jle cpu_baseline
    cmp r8,rdx
    ja cpu_baseline
    mov rax,rdx
    sub rax,r8
    imul rax,100
    mov rcx,rdx
    xor edx,edx
    div rcx
    mov [rip+values],eax
cpu_baseline:
    mov dword ptr [rip+cpu_ready],1
    jmp cpu_done
cpu_fail:
    mov dword ptr [rip+cpu_ready],0
cpu_done:
leave
enter sample_ram
    mov dword ptr [rip+memstatus],64
    # INVOKE GlobalMemoryStatusEx | @memstatus
    lea rcx, [rip+memstatus]
    call GlobalMemoryStatusEx
    test eax,eax
    jz ram_done
    mov eax,[rip+memstatus+4]
    cmp eax,100
    ja ram_done
    mov [rip+values+4],eax
ram_done:
leave
enter sample_disk
    cmp qword ptr [rip+pdh_query],0
    je disk_done
    # INVOKE PdhCollectQueryData | Q:pdh_query
    mov rcx, qword ptr [rip+pdh_query]
    call PdhCollectQueryData
    test eax,eax
    jnz disk_fail
    cmp dword ptr [rip+pdh_ready],0
    je disk_baseline
    # INVOKE read_pdh_rate | Q:disk_read_handle
    mov rcx, qword ptr [rip+disk_read_handle]
    call read_pdh_rate
    mov [rip+values+8],eax
    # INVOKE read_pdh_rate | Q:disk_write_handle
    mov rcx, qword ptr [rip+disk_write_handle]
    call read_pdh_rate
    mov [rip+values+12],eax
    jmp disk_done
disk_baseline:
    mov dword ptr [rip+pdh_ready],1
    jmp disk_done
disk_fail:
    mov dword ptr [rip+pdh_ready],0
disk_done:
leave
enter read_pdh_rate
    test rcx,rcx
    jz rate_bad
    mov edx,0x400 # PDH_FMT_LARGE
    xor r8d,r8d
    lea r9,[rip+pdh_value]
    call PdhGetFormattedCounterValue
    test eax,eax
    jnz rate_bad
    cmp dword ptr [rip+pdh_value],1
    ja rate_bad
    mov rax,[rip+pdh_value+8]
    test rax,rax
    js rate_bad
    shr rax,10
    cmp rax,0x7fffffff
    ja rate_bad
    jmp rate_done
rate_bad:
    mov eax,-1
rate_done:
leave
# Aggregate operational hardware Ethernet/Wi-Fi. Baseline resets on interface set
# change or counter reset. LUID xor + count identify ordinary topology changes.
# MIB_IF_ROW2 x64: size 1352; table offset 8; see ABI layout in README.
enter sample_net
    # INVOKE GetIfTable2 | @iftable
    lea rcx, [rip+iftable]
    call GetIfTable2
    test eax,eax
    jnz net_fail
    mov rax,[rip+iftable]
    test rax,rax
    jz net_fail
    mov ecx,[rax]
    lea rdx,[rax+8]
    xor r8d,r8d # total received
    xor r9d,r9d # total sent
    xor r10d,r10d # LUID fingerprint
    xor r11d,r11d # interface count
net_loop:
    test ecx,ecx
    jz net_collected
    test byte ptr [rdx+1152],1
    jz net_next
    test byte ptr [rdx+1152],2
    jnz net_next
    cmp dword ptr [rdx+1156],1
    jne net_next
    cmp dword ptr [rdx+1128],6
    je net_add
    cmp dword ptr [rdx+1128],71
    jne net_next
net_add:
    add r8,[rdx+1208]
    add r9,[rdx+1280]
    xor r10,[rdx]
    inc r11d
net_next:
    add rdx,1352
    dec ecx
    jmp net_loop
net_collected:
    mov [rsp+96],r8
    mov [rsp+104],r9
    mov [rsp+112],r10
    mov [rsp+120],r11
    # INVOKE FreeMibTable | Q:iftable
    mov rcx, qword ptr [rip+iftable]
    call FreeMibTable
    mov qword ptr [rip+iftable],0
    # INVOKE GetTickCount64
    call GetTickCount64
    mov [rsp+128],rax
    cmp qword ptr [rsp+120],0
    je net_fail
    cmp dword ptr [rip+net_ready],0
    je net_baseline
    mov rcx,[rsp+112]
    cmp rcx,[rip+net_hash]
    jne net_baseline
    mov rcx,[rsp+120]
    cmp rcx,[rip+net_count]
    jne net_baseline
    mov rax,[rsp+96]
    sub rax,[rip+net_prev_rx]
    jc net_baseline
    mov r8,[rsp+104]
    sub r8,[rip+net_prev_tx]
    jc net_baseline
    mov rcx,[rsp+128]
    sub rcx,[rip+net_prev_tick]
    test rcx,rcx
    jz net_baseline
    # KiB/s = delta * 1000 / elapsed_ms / 1024; 128-bit multiply.
    mov r9,1000
    mul r9
    cmp rdx,rcx
    jae net_baseline
    div rcx
    shr rax,10
    cmp rax,0x7fffffff
    ja net_baseline
    mov r10d,eax
    mov rax,r8
    mul r9
    cmp rdx,rcx
    jae net_baseline
    div rcx
    shr rax,10
    cmp rax,0x7fffffff
    ja net_baseline
    mov [rip+values+16],r10d
    mov [rip+values+20],eax
net_baseline:
    mov rax,[rsp+96]
    mov [rip+net_prev_rx],rax
    mov rax,[rsp+104]
    mov [rip+net_prev_tx],rax
    mov rax,[rsp+112]
    mov [rip+net_hash],rax
    mov rax,[rsp+120]
    mov [rip+net_count],rax
    mov rax,[rsp+128]
    mov [rip+net_prev_tick],rax
    mov dword ptr [rip+net_ready],1
    jmp net_done
net_fail:
    mov dword ptr [rip+net_ready],0
net_done:
leave
enter sample_power
    # INVOKE GetSystemPowerStatus | @powerstatus
    lea rcx, [rip+powerstatus]
    call GetSystemPowerStatus
    test eax,eax
    jz power_done
    test byte ptr [rip+powerstatus+1],128
    jnz power_done
    movzx eax,byte ptr [rip+powerstatus+2]
    cmp eax,100
    ja power_done
    mov [rip+values+24],eax
power_done:
leave
