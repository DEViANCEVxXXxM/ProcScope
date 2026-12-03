# DXGI metadata is advisory. No D3D device, vendor SDK or driver access.
# Re-enumerate every 15 successful samples; match by numeric LUID, not list order.
enter refresh_dxgi
    mov dword ptr [rip+dxgi_count],0
    mov qword ptr [rsp+96],0
    lea rcx,[rip+iid_factory]
    lea rdx,[rsp+96]
    call CreateDXGIFactory1
    test eax,eax
    js dxgi_done
    cmp qword ptr [rsp+96],0
    je dxgi_done
    mov dword ptr [rsp+104],0
 dxgi_enum:
    mov qword ptr [rsp+112],0
    mov rcx,[rsp+96]
    mov rax,[rcx]
    mov edx,[rsp+104]
    lea r8,[rsp+112]
    call qword ptr [rax+96] # IDXGIFactory1::EnumAdapters1
    test eax,eax
    js dxgi_release_factory
    mov rcx,[rsp+112]
    test rcx,rcx
    jz dxgi_release_factory
    mov rax,[rcx]
    lea rdx,[rip+dxgi_desc]
    call qword ptr [rax+80] # IDXGIAdapter1::GetDesc1
    test eax,eax
    js dxgi_release_adapter
    mov eax,[rip+dxgi_count]
    imul eax,112
    lea rdx,[rip+dxgi_records]
    add rdx,rax
    lea r8,[rip+dxgi_desc]
    mov rax,[r8+296]
    mov [rdx],rax
    mov rax,[r8+272]
    shr rax,20
    cmp rax,0x7fffffff
    jbe dxgi_capacity
    mov eax,-1
 dxgi_capacity:
    mov [rdx+8],eax
    mov eax,[r8+304]
    mov [rdx+12],eax
    xor ecx,ecx
 dxgi_name:
    movzx eax,word ptr [r8+rcx*2]
    test eax,eax
    jz dxgi_name_end
    cmp eax,32
    jb dxgi_replace
    cmp eax,126
    jbe dxgi_char
 dxgi_replace:
    mov eax,'?'
 dxgi_char:
    mov [rdx+rcx+16],al
    inc ecx
    cmp ecx,95
    jb dxgi_name
 dxgi_name_end:
    mov byte ptr [rdx+rcx+16],0
    inc dword ptr [rip+dxgi_count]
 dxgi_release_adapter:
    mov rcx,[rsp+112]
    mov rax,[rcx]
    call qword ptr [rax+16]
    inc dword ptr [rsp+104]
    cmp dword ptr [rsp+104],16
    jb dxgi_enum
 dxgi_release_factory:
    mov rcx,[rsp+96]
    mov rax,[rcx]
    call qword ptr [rax+16]
 dxgi_done:
leave
# Parse up to 8 hex digits, requires following underscore. RCX input -> EAX value,
# RCX at underscore, EDX success flag. Only validated keys reach this routine.
parse_hex_part:
    xor eax,eax
    xor r8d,r8d
 ph_loop:
    movzx edx,byte ptr [rcx]
    cmp dl,'_'
    je ph_end
    cmp r8d,8
    jae ph_bad
    cmp dl,'0'
    jb ph_bad
    cmp dl,'9'
    jbe ph_digit
    or dl,32
    cmp dl,'a'
    jb ph_bad
    cmp dl,'f'
    ja ph_bad
    sub edx,'a'-10
    jmp ph_add
 ph_digit:
    sub edx,'0'
 ph_add:
    shl eax,4
    or eax,edx
    inc rcx
    inc r8d
    jmp ph_loop
 ph_end:
    test r8d,r8d
    jz ph_bad
    mov edx,1
    ret
 ph_bad:
    xor edx,edx
    ret
# RCX record. Match phys_0 only; avoid assigning an adapter total to a partition.
enter attach_gpu_metadata
    mov [rsp+96],rcx
    mov dword ptr [rcx+1200],-1
    cmp dword ptr [rcx+16],0x6469756c # luid
    jne meta_done
    # prefix is luid_0x; first hex digit follows.
    lea rcx,[rcx+20]
    cmp word ptr [rcx],0x305f
    jne meta_done
    cmp byte ptr [rcx+2],'x'
    jne meta_done
    add rcx,3
    call parse_hex_part
    test edx,edx
    jz meta_done
    mov [rsp+104],eax
    cmp word ptr [rcx],0x305f
    jne meta_done
    cmp byte ptr [rcx+2],'x'
    jne meta_done
    add rcx,3
    call parse_hex_part
    test edx,edx
    jz meta_done
    cmp dword ptr [rcx],0x7968705f # _phy
    jne meta_done
    cmp dword ptr [rcx+4],0x00305f73 # s_0\0
    jne meta_done
    mov edx,[rsp+104]
    shl rdx,32
    or rax,rdx
    lea r8,[rip+dxgi_records]
    mov ecx,[rip+dxgi_count]
 meta_loop:
    test ecx,ecx
    jz meta_done
    cmp rax,[r8]
    je meta_found
    add r8,112
    dec ecx
    jmp meta_loop
 meta_found:
    mov rdx,[rsp+96]
    mov eax,[r8+8]
    mov [rdx+1200],eax
    mov eax,[r8+12]
    mov [rdx+1208],eax
    cmp byte ptr [r8+16],0
    je meta_done
    xor ecx,ecx
 meta_name:
    mov al,[r8+rcx+16]
    mov [rdx+rcx+1104],al
    inc ecx
    test al,al
    jnz meta_name
 meta_done:
leave
# CPUID brand; invoked on UI thread before window creation. Preserve nonvolatile RBX.
.seh_proc init_cpu_name
init_cpu_name:
    push rbx
    .seh_pushreg rbx
    .seh_endprologue
    mov eax,0x80000000
    cpuid
    cmp eax,0x80000004
    jb cpu_name_done
    lea r8,[rip+cpu_name]
    mov r9d,0x80000002
 cpu_brand_loop:
    mov eax,r9d
    cpuid
    mov [r8],eax
    mov [r8+4],ebx
    mov [r8+8],ecx
    mov [r8+12],edx
    add r8,16
    inc r9d
    cmp r9d,0x80000004
    jbe cpu_brand_loop
    mov byte ptr [r8],0
 cpu_name_done:
    pop rbx
    ret
.seh_endproc
# Optional read-only disk product name. Access mask=0, no data reads/writes.
# One attempt per PDH instance per session, on the telemetry worker.
enter attach_disk_metadata
    cmp dword ptr [rcx+1204],0
    jne disk_meta_done
    mov dword ptr [rcx+1204],1
    mov [rsp+96],rcx
    lea rdx,[rcx+16]
    xor eax,eax
    xor ecx,ecx
 disk_num:
    movzx r8d,byte ptr [rdx+rcx]
    sub r8d,'0'
    cmp r8d,9
    ja disk_num_end
    cmp ecx,6
    jae disk_meta_done
    imul eax,10
    add eax,r8d
    inc ecx
    jmp disk_num
 disk_num_end:
    test ecx,ecx
    jz disk_meta_done
    mov r8d,eax
    lea rcx,[rip+disk_dev_pathbuf]
    lea rdx,[rip+disk_dev_fmt]
    call wsprintfA
    lea rcx,[rip+disk_dev_pathbuf]
    xor edx,edx
    mov r8d,3
    xor r9d,r9d
    mov qword ptr [rsp+32],3 # OPEN_EXISTING
    mov qword ptr [rsp+40],0
    mov qword ptr [rsp+48],0
    call CreateFileA
    cmp rax,-1
    je disk_meta_done
    mov [rsp+104],rax
    mov rcx,rax
    mov edx,0x2d1400
    lea r8,[rip+disk_property_query]
    mov r9d,12
    lea rax,[rip+disk_property_buf]
    mov [rsp+32],rax
    mov qword ptr [rsp+40],1024
    lea rax,[rsp+112]
    mov [rsp+48],rax
    mov qword ptr [rsp+56],0
    call DeviceIoControl
    mov [rsp+120],eax
    mov rcx,[rsp+104]
    call CloseHandle
    cmp dword ptr [rsp+120],0
    je disk_meta_done
    mov ecx,[rsp+112]
    cmp ecx,36
    jb disk_meta_done
    cmp ecx,1024
    ja disk_meta_done
    lea rdx,[rip+disk_property_buf]
    mov eax,[rdx+4]
    cmp eax,36
    jb disk_meta_done
    cmp ecx,eax
    cmova ecx,eax
    mov eax,[rdx+16]
    cmp eax,36
    jb disk_meta_done
    cmp eax,ecx
    jae disk_meta_done
    sub ecx,eax
    add rdx,rax
    cmp byte ptr [rdx],0
    je disk_meta_done
    mov r8,[rsp+96]
    lea r8,[r8+1104]
    xor eax,eax
 disk_meta_endname:
    cmp byte ptr [r8+rax],0
    je disk_meta_append
    inc eax
    cmp eax,91
    jb disk_meta_endname
    jmp disk_meta_done
 disk_meta_append:
    mov byte ptr [r8+rax],' '
    mov byte ptr [r8+rax+1],'/'
    mov byte ptr [r8+rax+2],' '
    add eax,3
 disk_meta_copy:
    test ecx,ecx
    jz disk_meta_term
    cmp eax,95
    jae disk_meta_term
    mov r9b,[rdx]
    test r9b,r9b
    jz disk_meta_term
    cmp r9b,32
    jb disk_meta_replace
    cmp r9b,126
    jbe disk_meta_char
 disk_meta_replace:
    mov r9b,'?'
 disk_meta_char:
    mov [r8+rax],r9b
    inc eax
    inc rdx
    dec ecx
    jmp disk_meta_copy
 disk_meta_term:
    mov byte ptr [r8+rax],0
 disk_meta_done:
leave

# Aggregate only valid hardware/unknown-class adapter values; exclude known software.
hardware_gpu_total:
    mov eax,-1
    lea rdx,[rip+registry_records]
    mov ecx,[rip+registry_count]
1:  test ecx,ecx
    jz 3f
    cmp dword ptr [rdx],4
    jne 2f
    test dword ptr [rdx+1208],2
    jnz 2f
    cmp eax,[rdx+4]
    cmovl eax,[rdx+4]
2:  add rdx,REG_SIZE
    dec ecx
    jmp 1b
3:  mov [rip+values+28],eax
    ret
hardware_vram_total:
    xor eax,eax
    xor r8d,r8d
    lea rdx,[rip+registry_records]
    mov ecx,[rip+registry_count]
1:  test ecx,ecx
    jz 3f
    cmp dword ptr [rdx],4
    jne 2f
    test dword ptr [rdx+1208],2
    jnz 2f
    mov r9d,[rdx+8]
    test r9d,r9d
    js 2f
    add rax,r9
    inc r8d
2:  add rdx,REG_SIZE
    dec ecx
    jmp 1b
3:  test r8d,r8d
    jz 4f
    cmp rax,0x7fffffff
    jbe 5f
4:  mov eax,-1
5:  mov [rip+values+32],eax
    ret
