# UI-owned 32-byte AppStateV1, independent of the HUD profile.
# magic, static page, source policy, maximized, normal workspace RECT.
# Never persist capture, sensor polling, pause, pin or HUD visibility.
app_state_validate:
    xor eax,eax
    cmp dword ptr [rcx],0x31534150
    jne 9f
    cmp dword ptr [rcx+4],-6
    jl 9f
    cmp dword ptr [rcx+4],-1
    jg 9f
    cmp dword ptr [rcx+8],1
    ja 9f
    cmp dword ptr [rcx+12],1
    ja 9f
    mov edx,16
1:  cmp dword ptr [rcx+rdx],-262144
    jl 9f
    cmp dword ptr [rcx+rdx],262144
    jg 9f
    add edx,4
    cmp edx,32
    jb 1b
    mov edx,[rcx+24]
    sub edx,[rcx+16]
    cmp edx,200
    jl 9f
    cmp edx,32768
    jg 9f
    mov edx,[rcx+28]
    sub edx,[rcx+20]
    cmp edx,160
    jl 9f
    cmp edx,32768
    jg 9f
    mov eax,1
9:  ret
enter app_state_load
    mov dword ptr [rip+app_state_loaded],0
    mov dword ptr [rsp+96],32
    mov rcx,-2147483647
    lea rdx,[rip+profile_key]
    lea r8,[rip+app_state_name]
    mov r9d,8
    mov qword ptr [rsp+32],0
    lea rax,[rip+app_state_saved]
    mov [rsp+40],rax
    lea rax,[rsp+96]
    mov [rsp+48],rax
    call RegGetValueA
    test eax,eax
    jnz 1f
    cmp dword ptr [rsp+96],32
    jne 1f
    lea rcx,[rip+app_state_saved]
    call app_state_validate
    test eax,eax
    jz 1f
    mov eax,[rip+app_state_saved+4]
    cmp eax,-4 # battery page may not be available at initial snapshot
    jne 2f
    mov eax,-1
2:  mov [rip+nav_selected],eax
    mov eax,[rip+app_state_saved+8]
    mov [rip+frame_mode],eax
    mov dword ptr [rip+app_state_loaded],1
1: leave
# WINDOWPLACEMENT workspace coordinates are passed back only to SetWindowPlacement.
# Windows adjusts off-screen placements after display topology changes.
enter app_state_restore
    cmp dword ptr [rip+app_state_loaded],0
    je 1f
    lea rdx,[rip+app_wp]
    mov dword ptr [rdx],44
    mov dword ptr [rdx+4],0
    mov eax,1 # SW_SHOWNORMAL
    cmp dword ptr [rip+app_state_saved+12],0
    je 2f
    mov eax,3 # SW_SHOWMAXIMIZED
2:  mov [rdx+8],eax
    mov qword ptr [rdx+12],0
    mov qword ptr [rdx+20],0
    mov rax,[rip+app_state_saved+16]
    mov [rdx+28],rax
    mov rax,[rip+app_state_saved+24]
    mov [rdx+36],rax
    mov rcx,[rip+window]
    call SetWindowPlacement
    test eax,eax
    jnz 3f
1:  mov rcx,[rip+window]
    mov edx,5
    call ShowWindow
3: leave
# Capture normalized state from Win32. No registry access.
enter app_state_capture
    mov rcx,[rip+window]
    test rcx,rcx
    jz 8f
    lea rdx,[rip+app_wp]
    mov dword ptr [rdx],44
    call GetWindowPlacement
    test eax,eax
    jz 8f
    lea rcx,[rip+app_state_current]
    mov dword ptr [rcx],0x31534150
    mov eax,[rip+nav_selected]
    test eax,eax
    js 1f
    mov eax,-1 # session-local hardware slots are not persistent identities
1:  mov [rcx+4],eax
    mov eax,[rip+frame_mode]
    mov [rcx+8],eax
    xor eax,eax
    cmp dword ptr [rip+app_wp+8],3
    sete al
    test dword ptr [rip+app_wp+4],2 # WPF_RESTORETOMAXIMIZED
    jz 2f
    mov eax,1
2:  mov [rcx+12],eax
    mov rax,[rip+app_wp+28]
    mov [rcx+16],rax
    mov rax,[rip+app_wp+36]
    mov [rcx+24],rax
    call app_state_validate
    jmp 9f
8:  xor eax,eax
9: leave
app_state_commit:
    lea rdx,[rip+app_state_current]
    lea rcx,[rip+app_state_saved]
    mov r8d,4
1:  mov rax,[rdx]
    mov [rcx],rax
    add rdx,8
    add rcx,8
    dec r8d
    jnz 1b
    ret
enter app_state_begin
    call app_state_capture
    test eax,eax
    jz 1f
    call app_state_commit
1:  mov dword ptr [rip+app_state_ready],1
leave
# Only user actions / normal exit invoke this. Retry failed writes on later actions.
enter app_state_save
    cmp dword ptr [rip+app_state_ready],0
    je 9f
    call app_state_capture
    test eax,eax
    jz 9f
    lea rdx,[rip+app_state_current]
    lea rcx,[rip+app_state_saved]
    mov r8d,4
1:  mov rax,[rdx]
    cmp rax,[rcx]
    jne 2f
    add rdx,8
    add rcx,8
    dec r8d
    jnz 1b
    jmp 9f
2:  mov rcx,-2147483647
    lea rdx,[rip+profile_key]
    lea r8,[rip+app_state_name]
    mov r9d,3
    lea rax,[rip+app_state_current]
    mov [rsp+32],rax
    mov qword ptr [rsp+40],32
    call RegSetKeyValueA
    test eax,eax
    jnz 9f
    call app_state_commit
9: leave
.section .rdata,"dr"
app_state_name: .asciz "AppStateV1"
.bss
.p2align 3
app_state_saved: .zero 32
app_state_current: .zero 32
app_wp: .zero 44
app_state_loaded: .zero 4
app_state_ready: .zero 4
.text
