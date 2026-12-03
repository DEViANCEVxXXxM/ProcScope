# Session-local append-only device registry. Worker owns writes. Stable slots;
# disconnected devices retain history and receive gaps. No recycling within a session.
# kind: 1 logical CPU, 2 disk, 3 network, 4 GPU; two independent int32 channels.
# record: kind/value1/value2/seen, key[96], history1[120], history2[120],
# network baseline (rx,tx,tick,sequence), display[96], padding.
enter registry_get
    mov [rsp+96],ecx
    mov [rsp+104],rdx
    test rdx,rdx
    jz reg_fail
    xor eax,eax
reg_len:
    cmp byte ptr [rdx+rax],0
    je reg_len_ok
    inc eax
    cmp eax,96
    jb reg_len
    jmp reg_fail
reg_len_ok:
    test eax,eax
    jz reg_fail
    mov [rsp+112],eax
    lea r8,[rip+registry_records]
    xor r9d,r9d
reg_search:
    cmp r9d,[rip+registry_count]
    jae reg_new
    mov eax,[rsp+96]
    cmp [r8],eax
    jne reg_next
    xor ecx,ecx
    mov rdx,[rsp+104]
reg_compare:
    mov al,[rdx+rcx]
    cmp al,[r8+rcx+16]
    jne reg_next
    test al,al
    jz reg_found
    inc ecx
    jmp reg_compare
reg_next:
    add r8,REG_SIZE
    inc r9d
    jmp reg_search
reg_new:
    cmp r9d,REG_CAP
    jae reg_full
    inc dword ptr [rip+registry_count]
    mov eax,[rsp+96]
    mov [r8],eax
    mov dword ptr [r8+4],-1
    mov dword ptr [r8+8],-1
    mov rdx,[rsp+104]
    xor ecx,ecx
reg_copy:
    mov al,[rdx+rcx]
    mov [r8+rcx+16],al
    mov [r8+rcx+1104],al
    inc ecx
    test al,al
    jnz reg_copy
    lea rdx,[r8+112]
    mov ecx,240
reg_history_init:
    mov dword ptr [rdx],-1
    add rdx,4
    dec ecx
    jnz reg_history_init
reg_found:
    mov dword ptr [r8+12],1
    mov rax,r8
    jmp reg_end
reg_full:
    mov dword ptr [rip+registry_overflow],1
reg_fail:
    xor eax,eax
reg_end:
leave
# Clear only current values, not history or identity.
registry_clear:
    mov ecx,[rip+registry_count]
    lea rax,[rip+registry_records]
reg_clear_loop:
    test ecx,ecx
    jz reg_clear_done
    mov qword ptr [rax+4],-1
    mov dword ptr [rax+12],0
    add rax,REG_SIZE
    dec ecx
    jmp reg_clear_loop
reg_clear_done:
    ret
# Called before the shared chronological slot advances (including pause gaps).
registry_publish:
    mov ecx,[rip+registry_count]
    mov edx,[rip+next_slot]
    lea rax,[rip+registry_records]
reg_publish_loop:
    test ecx,ecx
    jz reg_publish_done
    mov r8d,[rax+4]
    mov [rax+rdx*4+112],r8d
    mov r8d,[rax+8]
    mov [rax+rdx*4+592],r8d
    add rax,REG_SIZE
    dec ecx
    jmp reg_publish_loop
reg_publish_done:
    ret
# Add disk wildcard data. RCX counter, EDX channel offset (4 or 8).
enter sample_disk_devices
    mov [rsp+96],edx
    mov edx,0x1400
    call read_array
    mov [rsp+104],eax
    lea rax,[rip+array_buffer]
    mov [rsp+112],rax
reg_disk_loop:
    cmp dword ptr [rsp+104],0
    je reg_disk_done
    mov rax,[rsp+112]
    mov rdx,[rax]
    test rdx,rdx
    jz reg_disk_next
    # PhysicalDisk numbered instance; excludes _Total.
    movzx ecx,byte ptr [rdx]
    sub ecx,'0'
    cmp ecx,9
    ja reg_disk_next
    mov ecx,2
    call registry_get
    test rax,rax
    jz reg_disk_next
    mov [rsp+120],rax
    mov rcx,rax
    call attach_disk_metadata
    mov rax,[rsp+120]
    mov rdx,[rsp+112]
    cmp dword ptr [rdx+8],1
    ja reg_disk_next
    mov rcx,[rdx+16]
    test rcx,rcx
    js reg_disk_next
    shr rcx,10
    cmp rcx,0x7fffffff
    ja reg_disk_next
    mov edx,[rsp+96]
    mov [rax+rdx],ecx
reg_disk_next:
    add qword ptr [rsp+112],24
    dec dword ptr [rsp+104]
    jmp reg_disk_loop
reg_disk_done:
leave
# GPU identity prefix (up to _eng_, or full adapter name) is copied to scratch.
# Only expected LUID-style names; avoids grouping unknown formats.
enter registry_gpu_get
    test rcx,rcx
    jz reg_gpu_bad
    cmp dword ptr [rcx],0x6469756c
    jne reg_gpu_bad
    lea rdx,[rip+registry_key]
    xor eax,eax
reg_gpu_copy:
    mov r8b,[rcx+rax]
    test r8b,r8b
    jz reg_gpu_key
    cmp r8b,'_'
    jne reg_gpu_char
    cmp byte ptr [rcx+rax+1],'e'
    jne reg_gpu_char
    cmp byte ptr [rcx+rax+2],'n'
    jne reg_gpu_char
    cmp byte ptr [rcx+rax+3],'g'
    jne reg_gpu_char
    cmp byte ptr [rcx+rax+4],'_'
    je reg_gpu_key
reg_gpu_char:
    mov [rdx+rax],r8b
    inc eax
    cmp eax,95
    jb reg_gpu_copy
    jmp reg_gpu_bad
reg_gpu_key:
    mov byte ptr [rdx+rax],0
    mov ecx,4
    call registry_get
    test rax,rax
    jz reg_gpu_done
    mov [rsp+96],rax
    mov rcx,rax
    call attach_gpu_metadata
    mov rax,[rsp+96]
    jmp reg_gpu_done
reg_gpu_bad:
    xor eax,eax
reg_gpu_done:
leave
# Called after all per-process engine sums have been finalized.
enter registry_gpu_engines
    mov dword ptr [rsp+96],0
reg_engine_loop:
    mov ecx,[rsp+96]
    lea rax,[rip+gpu_keys]
    mov rcx,[rax+rcx*8]
    test rcx,rcx
    jz reg_engine_next
    call registry_gpu_get
    test rax,rax
    jz reg_engine_next
    mov ecx,[rsp+96]
    lea rdx,[rip+gpu_sums]
    mov ecx,[rdx+rcx*4]
    mov [rsp+104],rax
    mov eax,ecx
    add eax,50
    xor edx,edx
    mov ecx,100
    div ecx
    mov rdx,[rsp+104]
    cmp eax,[rdx+4]
    jle 1f
    mov [rdx+4],eax
1:  mov r8d,eax
    mov rcx,rdx
    mov edx,[rsp+96]
    lea rax,[rip+gpu_keys]
    mov rdx,[rax+rdx*8]
    call instrument_gpu_engine
reg_engine_next:
    inc dword ptr [rsp+96]
    cmp dword ptr [rsp+96],4096
    jb reg_engine_loop
leave
# Process valid adapter-memory array before buffer is reused.
enter registry_gpu_memory
    mov [rsp+96],ecx
    lea rax,[rip+array_buffer]
    mov [rsp+104],rax
reg_memory_loop:
    cmp dword ptr [rsp+96],0
    je reg_memory_done
    mov rax,[rsp+104]
    mov rcx,[rax]
    call registry_gpu_get
    test rax,rax
    jz reg_memory_next
    mov rdx,[rsp+104]
    cmp dword ptr [rdx+8],1
    ja reg_memory_next
    mov rcx,[rdx+16]
    test rcx,rcx
    js reg_memory_next
    shr rcx,20
    cmp rcx,0x7fffffff
    ja reg_memory_next
    mov [rax+8],ecx
reg_memory_next:
    add qword ptr [rsp+104],24
    dec dword ptr [rsp+96]
    jmp reg_memory_loop
reg_memory_done:
leave
# Register one core using its group,processor name; separate stable history.
enter registry_core
    mov [rsp+96],edx
    mov rdx,rcx
    mov ecx,1
    call registry_get
    test rax,rax
    jz reg_core_done
    mov edx,[rsp+96]
    mov [rax+4],edx
reg_core_done:
leave
# Network table pass. Stable full LUID hex key, human-readable alias (ASCII fallback).
# Includes disconnected hardware Ethernet/Wi-Fi; rates require consecutive up samples.
enter registry_network
    mov rax,[rip+iftable]
    mov ecx,[rax]
    mov [rsp+96],ecx
    add rax,8
    mov [rsp+104],rax
    call GetTickCount64
    mov [rsp+112],rax
reg_net_loop:
    cmp dword ptr [rsp+96],0
    je reg_net_done
    mov rdx,[rsp+104]
    test byte ptr [rdx+1152],1
    jz reg_net_next
    test byte ptr [rdx+1152],2
    jnz reg_net_next
    cmp dword ptr [rdx+1128],6
    je reg_net_key
    cmp dword ptr [rdx+1128],71
    jne reg_net_next
reg_net_key:
    mov rax,[rdx]
    lea rdx,[rip+registry_key]
    lea r8,[rip+hex_chars]
    mov ecx,16
reg_net_hex:
    rol rax,4
    mov r9d,eax
    and r9d,15
    mov r9b,[r8+r9]
    mov [rdx],r9b
    inc rdx
    dec ecx
    jnz reg_net_hex
    mov byte ptr [rdx],0
    lea rdx,[rip+registry_key]
    mov ecx,3
    call registry_get
    test rax,rax
    jz reg_net_next
    mov [rsp+120],rax
    mov rdx,[rsp+104]
    # Alias begins at byte 28; bounded, always terminated. Keep identity separate.
    cmp word ptr [rdx+28],0
    je reg_net_desc_only
    xor ecx,ecx
reg_net_alias:
    movzx r8d,word ptr [rdx+28+rcx*2]
    test r8d,r8d
    jz reg_net_alias_end
    cmp r8d,32
    jb reg_net_alias_sub
    cmp r8d,126
    jbe reg_net_alias_char
reg_net_alias_sub:
    mov r8d,'?'
reg_net_alias_char:
    mov [rax+1104+rcx],r8b
    inc ecx
    cmp ecx,95
    jb reg_net_alias
reg_net_alias_end:
    mov byte ptr [rax+1104+rcx],0
    cmp ecx,91
    jae reg_net_status
    cmp word ptr [rdx+542],0
    je reg_net_status
    mov byte ptr [rax+1104+rcx],' '
    mov byte ptr [rax+1105+rcx],'/'
    mov byte ptr [rax+1106+rcx],' '
    add ecx,3
    jmp reg_net_desc_start
reg_net_desc_only:
    cmp word ptr [rdx+542],0
    je reg_net_status
    xor ecx,ecx
reg_net_desc_start:
    xor r9d,r9d
reg_net_desc_loop:
    movzx r8d,word ptr [rdx+542+r9*2]
    test r8d,r8d
    jz reg_net_desc_end
    cmp ecx,95
    jae reg_net_desc_end
    cmp r8d,32
    jb reg_net_desc_sub
    cmp r8d,126
    jbe reg_net_desc_char
reg_net_desc_sub:
    mov r8d,'?'
reg_net_desc_char:
    mov [rax+1104+rcx],r8b
    inc ecx
    inc r9d
    jmp reg_net_desc_loop
reg_net_desc_end:
    mov byte ptr [rax+1104+rcx],0
reg_net_status:
    mov rcx,rax
    call instrument_network
    mov rax,[rsp+120]
    mov rdx,[rsp+104]
    cmp dword ptr [rdx+1156],1
    jne reg_net_off
    mov rcx,[rax+1088]
    test rcx,rcx
    jz reg_net_base
    mov r8d,[rip+sample_count]
    dec r8d
    cmp r8d,[rax+1096]
    jne reg_net_base
    mov r9,[rsp+112]
    sub r9,rcx
    jbe reg_net_base
    mov [rsp+128],r9
    mov rcx,[rdx+1208]
    sub rcx,[rax+1072]
    jc reg_net_base
    mov r8,[rdx+1280]
    sub r8,[rax+1080]
    jc reg_net_base
    mov rax,rcx
    mov rcx,r9
    call registry_rate
    mov rdx,[rsp+120]
    mov [rdx+4],eax
    mov rax,[rsp+104]
    mov rax,[rax+1280]
    sub rax,[rdx+1080]
    mov rcx,[rsp+128]
    call registry_rate
    mov rdx,[rsp+120]
    mov [rdx+8],eax
reg_net_base:
    mov rax,[rsp+120]
    mov rdx,[rsp+104]
    mov rcx,[rdx+1208]
    mov [rax+1072],rcx
    mov rcx,[rdx+1280]
    mov [rax+1080],rcx
    mov rcx,[rsp+112]
    mov [rax+1088],rcx
    mov ecx,[rip+sample_count]
    mov [rax+1096],ecx
    jmp reg_net_next
reg_net_off:
    mov qword ptr [rax+1088],0
reg_net_next:
    add qword ptr [rsp+104],1352
    dec dword ptr [rsp+96]
    jmp reg_net_loop
reg_net_done:
leave
# RAX byte delta, RCX elapsed ms -> EAX KiB/s or -1.
registry_rate:
    test rcx,rcx
    jz reg_rate_bad
    mov r8d,1000
    mul r8
    cmp rdx,rcx
    jae reg_rate_bad
    div rcx
    shr rax,10
    cmp rax,0x7fffffff
    ja reg_rate_bad
    ret
reg_rate_bad:
    mov eax,-1
    ret
