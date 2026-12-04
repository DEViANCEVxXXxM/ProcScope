# Provider output: non-negative int32, or -1 for missing/warm-up.
# Metric indices: CPU RAM diskR diskW netRX netTX battery GPU VRAM.
enter init_telemetry
    mov qword ptr [rip+net_freq],0
    lea rcx,[rip+net_freq]
    call QueryPerformanceFrequency
    test eax,eax
    jnz 1f
    mov qword ptr [rip+net_freq],0
1:
    mov dword ptr [rip+net_ready],0
    lea rax,[rip+array_buffer]
    mov [rip+array_ptr],rax
    mov dword ptr [rip+array_capacity],1048576
    lea rax,[rip+history]
    mov ecx,1080
init_hist:
    mov dword ptr [rax],-1
    add rax,4
    dec ecx
    jnz init_hist
    lea rax,[rip+sensor_history]
    mov ecx,240
sensor_hist_init:
    mov dword ptr [rax],-1
    add rax,4
    dec ecx
    jnz sensor_hist_init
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
    cmp qword ptr [rip+pdh_query],0
    je init_return
    lea rcx,[rip+gpu_path]
    lea rdx,[rip+gpu_handle]
    call add_optional_counter
    lea rcx,[rip+vram_path]
    lea rdx,[rip+vram_handle]
    call add_optional_counter
    lea rcx,[rip+shared_gpu_path]
    lea rdx,[rip+shared_gpu_handle]
    call add_optional_counter
    lea rcx,[rip+core_path]
    lea rdx,[rip+core_handle]
    call add_optional_counter
    lea rcx,[rip+disk_dev_read_path]
    lea rdx,[rip+disk_dev_read]
    call add_optional_counter
    lea rcx,[rip+disk_dev_write_path]
    lea rdx,[rip+disk_dev_write]
    call add_optional_counter
    lea rcx,[rip+disk_iops_path]
    lea rdx,[rip+disk_iops_handle]
    call add_optional_counter
    lea rcx,[rip+disk_latency_path]
    lea rdx,[rip+disk_latency_handle]
    call add_optional_counter
    lea rcx,[rip+disk_idle_path]
    lea rdx,[rip+disk_idle_handle]
    call add_optional_counter
init_return:
leave
enter shutdown_telemetry
    cmp qword ptr [rip+pdh_query],0
    je shutdown_done
    # INVOKE PdhCloseQuery | Q:pdh_query
    mov rcx, qword ptr [rip+pdh_query]
    call PdhCloseQuery
    mov qword ptr [rip+pdh_query],0
shutdown_done:
    call free_array_heap
    lea rax,[rip+array_buffer]
    mov [rip+array_ptr],rax
    mov dword ptr [rip+array_capacity],1048576
leave
enter sample_all
    call collect_metrics
    call publish_sample
leave
enter collect_metrics
    call registry_clear
    call clear_instrument
    mov eax,[rip+sample_count]
    xor edx,edx
    mov ecx,15
    div ecx
    test edx,edx
    jnz skip_dxgi_refresh
    call refresh_dxgi
skip_dxgi_refresh:
    mov dword ptr [rip+core_count],0
    mov dword ptr [rip+ac_state],-1
    mov dword ptr [rip+ram_total_mib],0
    mov dword ptr [rip+ram_used_mib],-1
    lea rax,[rip+values]
    mov ecx,9
clear_values:
    mov dword ptr [rax],-1
    add rax,4
    dec ecx
    jnz clear_values
    call sample_cpu
    call sample_ram
    call sample_cpu_extra
    call sample_memory_extra
    call sample_disk
    call sample_net
    call sample_power
    call sample_self
    call sample_sensors
    call sample_disk_sensors
leave
# Append an explicit discontinuity on resume; no provider calls here.
enter publish_gap
    call clear_sensors
    mov dword ptr [rip+disk_sensor_running],0
    call registry_clear
    call clear_instrument
    lea rax,[rip+values]
    mov ecx,9
clear_gap:
    mov dword ptr [rax],-1
    add rax,4
    dec ecx
    jnz clear_gap
    call publish_sample
leave
enter publish_sample
    call registry_publish
    # Single producer; shared chronological slot.
    lea r8,[rip+values]
    lea r9,[rip+history]
    mov ecx,[rip+next_slot]
    mov edx,9
publish_loop:
    mov eax,[r8]
    mov [r9+rcx*4],eax
    add r8,4
    add r9,480
    dec edx
    jnz publish_loop
    lea r9,[rip+sensor_history]
    mov eax,[rip+sensor_values+4]
    mov [r9+rcx*4],eax
    mov eax,[rip+sensor_values+8]
    test eax,eax
    js 1f
    xor edx,edx
    mov r8d,1000
    div r8d
1:  mov [r9+480+rcx*4],eax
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
    mov rax,[rip+memstatus+8]
    mov rcx,rax
    sub rcx,[rip+memstatus+16]
    jc ram_done
    shr rax,20
    shr rcx,20
    test rax,rax
    jz ram_done
    cmp rax,0x7fffffff
    ja ram_done
    mov [rip+ram_total_mib],eax
    mov [rip+ram_used_mib],ecx
    mov eax,[rip+memstatus+4]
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
    call sample_gpu
    call sample_vram
    call sample_cores
    mov rcx,[rip+disk_dev_read]
    mov edx,4
    call sample_disk_devices
    mov rcx,[rip+disk_dev_write]
    mov edx,8
    call sample_disk_devices
    mov rcx,[rip+disk_iops_handle]
    xor edx,edx
    call sample_disk_instrument
    mov rcx,[rip+disk_latency_handle]
    mov edx,1
    call sample_disk_instrument
    mov rcx,[rip+disk_idle_handle]
    mov edx,2
    call sample_disk_instrument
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
    cmp qword ptr [rip+net_freq],0
    je net_free_fail
    lea rcx,[rip+net_qpc]
    call QueryPerformanceCounter
    test eax,eax
    jz net_free_fail
    mov rax,[rip+iftable]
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
    call registry_network
    # INVOKE FreeMibTable | Q:iftable
    mov rcx, qword ptr [rip+iftable]
    call FreeMibTable
    mov qword ptr [rip+iftable],0
    mov rax,[rip+net_qpc]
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
    jbe net_baseline
    mov [rsp+64],rcx
    mov [rsp+72],r8
    call registry_rate
    test eax,eax
    js net_baseline
    mov [rsp+80],eax
    mov rax,[rsp+72]
    mov rcx,[rsp+64]
    call registry_rate
    test eax,eax
    js net_baseline
    mov edx,[rsp+80]
    mov [rip+values+16],edx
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
net_free_fail:
    mov rcx,[rip+iftable]
    call FreeMibTable
    mov qword ptr [rip+iftable],0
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
    movzx eax,byte ptr [rip+powerstatus]
    mov [rip+ac_state],eax
    test byte ptr [rip+powerstatus+1],128
    jnz power_done
    movzx eax,byte ptr [rip+powerstatus+2]
    cmp eax,100
    ja power_done
    mov [rip+values+24],eax
power_done:
leave
# Optional wildcard counters. On failure the handle stays null.
enter add_optional_counter
    mov [rsp+96],rdx
    mov r9,rdx
    mov rdx,rcx
    mov rcx,[rip+pdh_query]
    xor r8d,r8d
    call PdhAddEnglishCounterA
    test eax,eax
    jz optional_done
    mov rdx,[rsp+96]
    mov qword ptr [rdx],0
optional_done:
leave
# PDH wildcard array: one bounded retry on MORE_DATA; retain grown worker buffer.
# 8 MiB ceiling; all failure paths produce missing data, never partial results.
enter read_array
    test rcx,rcx
    jz array_bad
    mov [rsp+96],rcx
    mov [rsp+104],edx
    call read_array_once
    cmp eax,0x800007d2 # PDH_MORE_DATA
    jne array_check
    mov eax,[rip+array_size]
    cmp eax,[rip+array_capacity]
    jbe array_bad
    cmp eax,8388608
    ja array_bad
    mov [rsp+112],eax
    call GetProcessHeap
    test rax,rax
    jz array_bad
    mov rcx,rax
    xor edx,edx
    mov r8d,[rsp+112]
    call HeapAlloc
    test rax,rax
    jz array_bad
    mov [rsp+120],rax
    call free_array_heap
    mov rax,[rsp+120]
    mov [rip+array_ptr],rax
    mov eax,[rsp+112]
    mov [rip+array_capacity],eax
    mov rcx,[rsp+96]
    mov edx,[rsp+104]
    call read_array_once
array_check:
    test eax,eax
    jnz array_bad
    mov eax,[rip+array_count]
    cmp eax,32768
    ja array_bad
    imul edx,eax,24
    cmp edx,[rip+array_capacity]
    ja array_bad
    jmp array_done
array_bad:
    xor eax,eax
array_done:
leave
enter read_array_once
    mov eax,[rip+array_capacity]
    mov [rip+array_size],eax
    mov dword ptr [rip+array_count],0
    lea r8,[rip+array_size]
    lea r9,[rip+array_count]
    mov rax,[rip+array_ptr]
    mov [rsp+32],rax
    call PdhGetFormattedCounterArrayA
leave
enter free_array_heap
    mov rax,[rip+array_ptr]
    test rax,rax
    jz 1f
    lea rcx,[rip+array_buffer]
    cmp rax,rcx
    je 1f
    mov [rsp+96],rax
    call GetProcessHeap
    test rax,rax
    jz 1f
    mov rcx,rax
    xor edx,edx
    mov r8,[rsp+96]
    call HeapFree
1: leave
# GPU counters are per PID/engine. Group by full physical-engine suffix
# (LUID, physical adapter, engine index/type), then take busiest group.
# 4096 bounded hash slots; values in hundredths of a percent.
enter sample_gpu
    mov rcx,[rip+gpu_handle]
    mov edx,0x1200 # PDH_FMT_DOUBLE | PDH_FMT_NOSCALE
    call read_array
    test eax,eax
    jz gpu_done
    mov [rsp+96],eax
    lea rdx,[rip+gpu_keys]
    xor eax,eax
    mov ecx,4096
 gpu_clear:
    mov [rdx],rax
    add rdx,8
    dec ecx
    jnz gpu_clear
    mov rax,[rip+array_ptr]
    mov [rsp+104],rax
 gpu_loop:
    mov r10,[rsp+104]
    cmp dword ptr [r10+8],1
    ja gpu_next
    mov r8,[r10]
    test r8,r8
    jz gpu_next
    cmp dword ptr [r8],0x5f646970 # pid_
    jne gpu_next
    add r8,4
    mov ecx,12
 gpu_pid:
    movzx eax,byte ptr [r8]
    cmp al,'_'
    je gpu_suffix
    sub al,'0'
    cmp al,9
    ja gpu_next
    inc r8
    dec ecx
    jnz gpu_pid
    jmp gpu_next
 gpu_suffix:
    inc r8
    cmp dword ptr [r8],0x6469756c # luid
    jne gpu_next
    movsd xmm0,[r10+16]
    xorpd xmm1,xmm1
    ucomisd xmm0,xmm1
    jp gpu_next
    jb gpu_next
    mov eax,100
    cvtsi2sd xmm1,eax
    minsd xmm0,xmm1
    mulsd xmm0,xmm1
    cvttsd2si r11d,xmm0
    # Hash suffix, bounded to 256 chars.
    mov eax,2166136261
    xor ecx,ecx
 gpu_hash:
    movzx edx,byte ptr [r8+rcx]
    test dl,dl
    jz gpu_hash_end
    xor eax,edx
    imul eax,eax,16777619
    inc ecx
    cmp ecx,256
    jb gpu_hash
    jmp gpu_next
 gpu_hash_end:
    and eax,4095
    mov r9d,4096
 gpu_probe:
    lea rdx,[rip+gpu_keys]
    mov r10,[rdx+rax*8]
    test r10,r10
    jz gpu_insert
    xor ecx,ecx
 gpu_compare:
    mov dl,[r8+rcx]
    cmp dl,[r10+rcx]
    jne gpu_collision
    test dl,dl
    jz gpu_accumulate
    inc ecx
    jmp gpu_compare
 gpu_collision:
    inc eax
    and eax,4095
    dec r9d
    jnz gpu_probe
    jmp gpu_done # overflow = unavailable, not partial total
 gpu_insert:
    lea rdx,[rip+gpu_keys]
    mov [rdx+rax*8],r8
    lea rdx,[rip+gpu_sums]
    mov dword ptr [rdx+rax*4],0
 gpu_accumulate:
    lea rdx,[rip+gpu_sums]
    add r11d,[rdx+rax*4]
    mov ecx,10000
    cmp r11d,ecx
    cmova r11d,ecx
    mov [rdx+rax*4],r11d
 gpu_next:
    add qword ptr [rsp+104],24
    dec dword ptr [rsp+96]
    jnz gpu_loop
    call registry_gpu_engines
    call hardware_gpu_total
 gpu_done:
leave
enter sample_vram
    mov rcx,[rip+vram_handle]
    mov edx,0x1400 # PDH_FMT_LARGE | PDH_FMT_NOSCALE
    call read_array
    test eax,eax
    jz vram_shared
    mov ecx,eax
    xor edx,edx
    call registry_gpu_memory
    call hardware_vram_total
 vram_shared:
    mov rcx,[rip+shared_gpu_handle]
    mov edx,0x1400
    call read_array
    test eax,eax
    jz vram_done
    mov ecx,eax
    mov edx,1
    call registry_gpu_memory
 vram_done:
leave
enter sample_cores
    mov rcx,[rip+core_handle]
    mov edx,0x1400 # PDH_FMT_LARGE | PDH_FMT_NOSCALE
    call read_array
    test eax,eax
    jz cores_done
    mov ecx,eax
    mov rdx,[rip+array_ptr]
    xor r10d,r10d
 cores_loop:
    mov r8,[rdx]
    test r8,r8
    jz cores_next
    # Only group,processor names (not _Total or group,_Total).
    mov r11d,8
 core_group:
    mov al,[r8]
    cmp al,','
    je core_number
    sub al,'0'
    cmp al,9
    ja cores_next
    inc r8
    dec r11d
    jnz core_group
    jmp cores_next
 core_number:
    inc r8
    mov al,[r8]
    sub al,'0'
    cmp al,9
    ja cores_next
    mov eax,-1
    cmp dword ptr [rdx+8],1
    ja core_save
    mov rax,[rdx+16]
    cmp rax,100
    jbe core_save
    mov eax,-1
 core_save:
    mov [rsp+96],rcx
    mov [rsp+104],rdx
    mov [rsp+120],r10
    mov rcx,[rdx]
    mov edx,eax
    call registry_core
    mov rcx,[rsp+96]
    mov rdx,[rsp+104]
    mov r10,[rsp+120]
    inc r10d
    cmp r10d,64
    je cores_publish
 cores_next:
    add rdx,24
    dec ecx
    jnz cores_loop
 cores_publish:
    mov [rip+core_count],r10d
 cores_done:
leave
