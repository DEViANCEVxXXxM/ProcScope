# Read-only NVML. Load from System32 only, never the current directory.
# Independent NVIDIA index 0: do not claim identity with a DXGI adapter.
enter init_sensors
    lea rcx,[rip+nvml_dll]
    xor edx,edx
    mov r8d,0x800 # LOAD_LIBRARY_SEARCH_SYSTEM32
    call LoadLibraryExA
    test rax,rax
    jz sensor_init_end
    mov [rip+nvml_module],rax
    mov dword ptr [rsp+96],0
sensor_resolve:
    mov eax,[rsp+96]
    lea rdx,[rip+nvml_names]
    mov rdx,[rdx+rax*8]
    mov rcx,[rip+nvml_module]
    call GetProcAddress
    mov ecx,[rsp+96]
    lea rdx,[rip+nvml_functions]
    mov [rdx+rcx*8],rax
    inc dword ptr [rsp+96]
    cmp dword ptr [rsp+96],11
    jb sensor_resolve
    cmp qword ptr [rip+nvml_functions],0
    je sensor_init_fail
    cmp qword ptr [rip+nvml_functions+8],0
    je sensor_init_fail
    cmp qword ptr [rip+nvml_functions+16],0
    je sensor_init_fail
    cmp qword ptr [rip+nvml_functions+24],0
    je sensor_init_fail
    call qword ptr [rip+nvml_functions]
    test eax,eax
    jnz sensor_init_fail
    mov dword ptr [rip+nvml_ready],1
    jmp sensor_init_end
sensor_init_fail:
    mov rcx,[rip+nvml_module]
    call FreeLibrary
    mov qword ptr [rip+nvml_module],0
sensor_init_end:
leave
enter shutdown_sensors
    cmp dword ptr [rip+nvml_ready],0
    je 1f
    call qword ptr [rip+nvml_functions+8]
    mov dword ptr [rip+nvml_ready],0
1:  mov rcx,[rip+nvml_module]
    test rcx,rcx
    jz 2f
    call FreeLibrary
    mov qword ptr [rip+nvml_module],0
2: leave
clear_sensors:
    lea rax,[rip+sensor_values]
    mov ecx,8
1:  mov dword ptr [rax],-1
    add rax,4
    dec ecx
    jnz 1b
    ret
# Eight dwords: count, temperature C, power mW, graphics MHz, memory MHz, fan %, vendor GPU activity %, vendor FB used MiB.
enter sample_sensors
    call clear_sensors
    cmp dword ptr [rip+nvml_ready],0
    je sensor_sample_end
    lea rcx,[rsp+96]
    call qword ptr [rip+nvml_functions+16]
    test eax,eax
    jnz sensor_sample_end
    mov eax,[rsp+96]
    cmp eax,128
    ja sensor_sample_end
    mov [rip+sensor_values],eax
    test eax,eax
    jz sensor_sample_end
    xor ecx,ecx
    lea rdx,[rsp+104]
    call qword ptr [rip+nvml_functions+24]
    test eax,eax
    jnz sensor_sample_end
    cmp qword ptr [rsp+104],0
    je sensor_sample_end
    mov dword ptr [rsp+112],0
sensor_query:
    mov eax,[rsp+112]
    lea rdx,[rip+nvml_functions+32]
    mov rax,[rdx+rax*8]
    test rax,rax
    jz sensor_next
    mov rcx,[rsp+104]
    lea rdx,[rsp+120]
    cmp dword ptr [rsp+112],1 # power and fan are two argument calls
    je sensor_call
    cmp dword ptr [rsp+112],4
    je sensor_call
    mov edx,0 # GPU temperature, graphics clock
    cmp dword ptr [rsp+112],3
    jne 1f
    mov edx,2 # memory clock
1:  lea r8,[rsp+120]
sensor_call:
    call rax
    test eax,eax
    jnz sensor_next
    mov ecx,[rsp+112]
    mov eax,[rsp+120]
    lea rdx,[rip+nvml_limits]
    cmp eax,[rdx+rcx*4]
    ja sensor_next
    lea rdx,[rip+sensor_values+4]
    mov [rdx+rcx*4],eax
sensor_next:
    inc dword ptr [rsp+112]
    cmp dword ptr [rsp+112],5
    jb sensor_query
    # Optional independent vendor metrics. Never substitute them for PDH.
    mov rax,[rip+nvml_functions+72]
    test rax,rax
    jz sensor_fb
    mov rcx,[rsp+104]
    lea rdx,[rsp+112] # nvmlUtilization_t: two uint32
    call rax
    test eax,eax
    jnz sensor_fb
    mov eax,[rsp+112]
    cmp eax,100
    ja sensor_fb
    mov [rip+sensor_values+24],eax
sensor_fb:
    mov rax,[rip+nvml_functions+80]
    test rax,rax
    jz sensor_sample_end
    mov rcx,[rsp+104]
    lea rdx,[rsp+96] # nvmlMemory_t: total, free, used; handle loaded before overwrite
    call rax
    test eax,eax
    jnz sensor_sample_end
    cmp qword ptr [rsp+96],0
    je sensor_sample_end
    mov rax,[rsp+112]
    cmp rax,[rsp+96]
    ja sensor_sample_end
    shr rax,20
    cmp rax,0x7fffffff
    ja sensor_sample_end
    mov [rip+sensor_values+28],eax
sensor_sample_end:
leave
.section .rdata,"dr"
nvml_dll: .asciz "nvml.dll"
nvml_init_name: .asciz "nvmlInit_v2"
nvml_shutdown_name: .asciz "nvmlShutdown"
nvml_count_name: .asciz "nvmlDeviceGetCount_v2"
nvml_handle_name: .asciz "nvmlDeviceGetHandleByIndex_v2"
nvml_temp_name: .asciz "nvmlDeviceGetTemperature"
nvml_power_name: .asciz "nvmlDeviceGetPowerUsage"
nvml_clock_name: .asciz "nvmlDeviceGetClockInfo"
nvml_fan_name: .asciz "nvmlDeviceGetFanSpeed"
nvml_util_name: .asciz "nvmlDeviceGetUtilizationRates"
nvml_mem_name: .asciz "nvmlDeviceGetMemoryInfo"
.p2align 3
nvml_names: .quad nvml_init_name,nvml_shutdown_name,nvml_count_name,nvml_handle_name,nvml_temp_name,nvml_power_name,nvml_clock_name,nvml_clock_name,nvml_fan_name,nvml_util_name,nvml_mem_name
nvml_limits: .long 150,2000000,100000,100000,100
.bss
.p2align 3
nvml_module: .zero 8
nvml_functions: .zero 88
nvml_ready: .zero 4
.text
# Disk temperature: opt-in because polling may wake sleeping drives.
# Cached per stable session slot, refreshed every 15 samples while present.
enter sample_disk_sensors
    mov dword ptr [rsp+96],0
    mov eax,[rip+sample_count]
    xor edx,edx
    mov ecx,15
    div ecx
    mov [rsp+104],edx
    cmp dword ptr [rip+disk_sensor_on],0
    jne disk_sensor_scan
    mov dword ptr [rip+disk_sensor_running],0
    jmp disk_sensor_end
 disk_sensor_scan:
    cmp dword ptr [rip+disk_sensor_running],0
    jne disk_sensor_loop
    call reset_disk_sensor_cache
    mov dword ptr [rip+disk_sensor_running],1
    mov dword ptr [rsp+104],0
 disk_sensor_loop:
    mov eax,[rsp+96]
    cmp eax,[rip+registry_count]
    jae disk_sensor_end
    cmp eax,REG_CAP
    jae disk_sensor_end
    imul eax,REG_SIZE
    lea rcx,[rip+registry_records]
    add rcx,rax
    cmp dword ptr [rcx],2
    jne disk_sensor_next
    cmp dword ptr [rcx+12],0
    jne disk_sensor_present
    mov eax,[rsp+96]
    lea rdx,[rip+disk_sensor_cache]
    mov dword ptr [rdx+rax*4],-1
    jmp disk_sensor_next
 disk_sensor_present:
    cmp dword ptr [rsp+104],0
    jne disk_sensor_cached
    add rcx,16
    call query_disk_temperature
    mov ecx,[rsp+96]
    lea rdx,[rip+disk_sensor_cache]
    mov [rdx+rcx*4],eax
 disk_sensor_cached:
    mov ecx,[rsp+96]
    lea rdx,[rip+disk_sensor_cache]
    mov eax,[rdx+rcx*4]
    shl ecx,5
    lea rdx,[rip+instrument_records]
    mov [rdx+rcx+12],eax
 disk_sensor_next:
    inc dword ptr [rsp+96]
    jmp disk_sensor_loop
 disk_sensor_end:
leave
reset_disk_sensor_cache:
    lea rdx,[rip+disk_sensor_cache]
    mov ecx,REG_CAP
1:  mov dword ptr [rdx],-1
    add rdx,4
    dec ecx
    jnz 1b
    ret
# RCX PDH disk instance key. Use only numeric leading disk number followed by
# NUL or space; no raw reads, writes or control commands.
enter query_disk_temperature
    xor eax,eax
    xor edx,edx
1:  movzx r8d,byte ptr [rcx+rdx]
    sub r8d,'0'
    cmp r8d,9
    ja 2f
    cmp edx,6
    jae disk_temp_fail
    imul eax,10
    add eax,r8d
    inc edx
    jmp 1b
2:  test edx,edx
    jz disk_temp_fail
    cmp byte ptr [rcx+rdx],0
    je 3f
    cmp byte ptr [rcx+rdx],' '
    jne disk_temp_fail
3:  mov r8d,eax
    lea rcx,[rip+disk_dev_pathbuf]
    lea rdx,[rip+disk_dev_fmt]
    call wsprintfA
    lea rcx,[rip+disk_dev_pathbuf]
    xor edx,edx
    mov r8d,3
    xor r9d,r9d
    mov qword ptr [rsp+32],3
    mov qword ptr [rsp+40],0
    mov qword ptr [rsp+48],0
    call CreateFileA
    cmp rax,-1
    je disk_temp_fail
    mov [rsp+96],rax
    mov rcx,rax
    mov edx,0x2d1400
    lea r8,[rip+disk_temp_property]
    mov r9d,12
    lea rax,[rip+disk_property_buf]
    mov [rsp+32],rax
    mov qword ptr [rsp+40],1024
    lea rax,[rsp+104]
    mov [rsp+48],rax
    mov qword ptr [rsp+56],0
    call DeviceIoControl
    mov [rsp+112],eax
    mov rcx,[rsp+96]
    call CloseHandle
    cmp dword ptr [rsp+112],0
    je disk_temp_fail
    lea rcx,[rip+disk_property_buf]
    mov edx,[rsp+104]
    call parse_disk_temperature
    jmp disk_temp_done
 disk_temp_fail:
    mov eax,-1
 disk_temp_done:
leave
# RCX descriptor, EDX returned bytes. Index 0 only, composite when driver says so.
# Fail closed on truncation, unsupported/negative values or invalid index.
parse_disk_temperature:
    mov eax,-1
    cmp edx,40
    jb 3f
    cmp edx,1024
    ja 3f
    mov r8d,[rcx+4]
    cmp r8d,40
    jb 3f
    cmp r8d,edx
    ja 3f
    movzx r9d,word ptr [rcx+12]
    test r9d,r9d
    jz 3f
    mov edx,r9d
    shl edx,4
    add edx,24
    cmp edx,r8d
    ja 3f
    add rcx,24
1:  cmp word ptr [rcx],0
    je 2f
    add rcx,16
    dec r9d
    jnz 1b
    ret
2:  movsx edx,word ptr [rcx+2]
    cmp edx,150
    ja 3f
    mov eax,edx
3:  ret
.section .rdata,"dr"
disk_temp_property: .long 52,0,0
.bss
.p2align 3
disk_sensor_on: .zero 4
disk_sensor_running: .zero 4
disk_sensor_cache: .zero REG_CAP*4
.text
