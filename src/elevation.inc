# UI-owned on-demand elevation. No policy changes, service or persistent auto-elevation.
# Only the explicit restart action calls runas. A fixed, validated command-line
# payload carries the current profile and capture/HUD flags without registry writes.
enter token_elevated
    mov rcx,-1 # current process pseudo-handle
    mov edx,8 # TOKEN_QUERY
    lea r8,[rsp+96]
    call OpenProcessToken
    test eax,eax
    jz token_unknown
    mov rcx,[rsp+96]
    mov edx,20 # TokenElevation
    lea r8,[rsp+104]
    mov r9d,4
    lea rax,[rsp+108]
    mov [rsp+32],rax
    call GetTokenInformation
    mov [rsp+112],eax
    mov rcx,[rsp+96]
    call CloseHandle
    cmp dword ptr [rsp+112],0
    je token_unknown
    xor eax,eax
    cmp dword ptr [rsp+104],0
    setne al
    jmp token_done
token_unknown:
    mov eax,-1
token_done:
leave
# Encode 40 profile bytes as 80 uppercase hex digits, then flags 0..3.
# Prefix --etw=; no quoting required because payload has no whitespace.
enter restart_encode
    lea r8,[rip+restart_args]
    lea r9,[rip+restart_prefix]
    xor ecx,ecx
1:  mov ax,[r9+rcx*2]
    mov [r8+rcx*2],ax
    inc ecx
    cmp ecx,6
    jb 1b
    add r8,12
    lea r9,[rip+profile]
    lea r10,[rip+hex_chars]
    xor ecx,ecx
2:  movzx eax,byte ptr [r9+rcx]
    mov edx,eax
    shr eax,4
    and edx,15
    movzx eax,byte ptr [r10+rax]
    movzx edx,byte ptr [r10+rdx]
    mov [r8+rcx*4],ax
    mov [r8+rcx*4+2],dx
    inc ecx
    cmp ecx,40
    jb 2b
    mov eax,[rip+frame_mode]
    and eax,1
    cmp dword ptr [rip+hud_visible],0
    je 3f
    or eax,2
3:  add eax,'0'
    mov [r8+160],ax
    mov word ptr [r8+162],0
    lea rax,[rip+restart_args]
leave
# RCX: NUL-terminated wide argument; returns flags+1 on success, 0 otherwise.
# Decode to temporary storage; invalid inputs never change the live profile.
enter restart_decode
    mov [rsp+96],rcx
    xor eax,eax
    test rcx,rcx
    jz decode_done
    lea r8,[rip+restart_prefix]
    xor edx,edx
1:  mov ax,[rcx+rdx*2]
    cmp ax,[r8+rdx*2]
    jne decode_bad
    inc edx
    cmp edx,6
    jb 1b
    lea r8,[rcx+12]
    lea r9,[rip+profile_input]
    xor ecx,ecx
2:  movzx eax,word ptr [r8+rcx*2]
    sub eax,'0'
    cmp eax,9
    jbe 3f
    sub eax,7
    cmp eax,10
    jb decode_bad
    cmp eax,15
    ja decode_bad
3:  test ecx,1
    jnz 4f
    shl eax,4
    mov edx,ecx
    shr edx,1
    mov [r9+rdx],al
    jmp 5f
4:  mov edx,ecx
    shr edx,1
    or [r9+rdx],al
5:  inc ecx
    cmp ecx,80
    jb 2b
    movzx eax,word ptr [r8+160]
    sub eax,'0'
    cmp eax,3
    ja decode_bad
    cmp word ptr [r8+162],0
    jne decode_bad
    mov [rsp+104],eax
    lea rcx,[rip+profile_input]
    call profile_validate
    test eax,eax
    jz decode_bad
    lea rdx,[rip+profile_input]
    lea r8,[rip+profile]
    mov ecx,10
6:  mov eax,[rdx]
    mov [r8],eax
    add rdx,4
    add r8,4
    dec ecx
    jnz 6b
    call hud_normalize_profile
    mov eax,[rsp+104]
    inc eax
    jmp decode_done
decode_bad:
    xor eax,eax
decode_done:
leave
# Parse handoff arguments; also used by the instance lock before creating windows.
enter restart_parse
    call GetCommandLineW
    mov rcx,rax
    lea rdx,[rsp+96]
    call CommandLineToArgvW
    test rax,rax
    jz parse_done
    mov [rsp+104],rax
    mov dword ptr [rsp+112],0
    cmp dword ptr [rsp+96],2
    jne resume_free
    mov rcx,[rax+8]
    call restart_decode
    mov [rsp+112],eax
resume_free:
    mov rcx,[rsp+104]
    call LocalFree
    mov eax,[rsp+112]
parse_done:
leave
enter restart_resume
    call restart_parse
    test eax,eax
    jz resume_done
    dec eax
    mov [rsp+116],eax
    and eax,1
    mov [rip+frame_mode],eax
    mov dword ptr [rip+nav_selected],-6 # Studio
    call frame_try_start # no automatic elevation here, even on failure
    test dword ptr [rsp+116],2
    jz resume_done
    call toggle_hud
resume_done:
leave
# Try capture with current token first; only offer elevation on actual error 5.
enter frame_try_start
    mov dword ptr [rip+frame_offer],0
    call frame_start
    cmp dword ptr [rip+frame_on],0
    jne try_done
    cmp dword ptr [rip+frame_error],5
    jne try_done
    call token_elevated
    test eax,eax
    jne try_done
    mov dword ptr [rip+frame_offer],1
try_done:
leave
# Only called from a labelled UI action. Cancellation leaves old instance intact.
enter request_elevation
    cmp dword ptr [rip+elevation_busy],0
    jne elevation_done
    mov dword ptr [rip+elevation_busy],1
    xor ecx,ecx
    lea rdx,[rip+restart_path]
    mov r8d,32768
    call GetModuleFileNameW
    test eax,eax
    jz elevation_fail
    cmp eax,32768
    jae elevation_fail
    call restart_encode
    # Release hotkeys before spawning to avoid a race with the new instance.
    call release_hotkeys
    mov rcx,[rip+window]
    lea rdx,[rip+restart_verb]
    lea r8,[rip+restart_path]
    lea r9,[rip+restart_args]
    mov qword ptr [rsp+32],0
    mov qword ptr [rsp+40],1 # SW_SHOWNORMAL
    call ShellExecuteW
    cmp rax,32
    ja elevation_success
    call register_hotkeys
    jmp elevation_fail
elevation_success:
    # Bypass close-to-tray. Destroy only after successful launch.
    mov rcx,[rip+window]
    call DestroyWindow
    test eax,eax
    jnz elevation_done_clear
    call register_hotkeys
elevation_fail:
    # No retry loop and no misleading success message.
    mov dword ptr [rip+frame_offer],2
elevation_done_clear:
    mov dword ptr [rip+elevation_busy],0
elevation_done:
leave
.section .rdata,"dr"
restart_prefix: .short 45,45,101,116,119,61 # --etw=
restart_verb: .short 114,117,110,97,115,0 # runas
.bss
.p2align 3
restart_path: .zero 65536
restart_args: .zero 176
frame_offer: .zero 4
elevation_busy: .zero 4
.text
