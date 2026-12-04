# UI thread owns one session-local mutex throughout the application lifetime.
# An elevated handoff may wait for the old instance to finish normal cleanup.
# No window, hotkeys or worker exist during this bounded wait.
enter instance_acquire
    mov dword ptr [rip+instance_handoff_waited],0
    xor ecx,ecx
    xor edx,edx
    lea r8,[rip+instance_mutex_name]
    call CreateMutexA
    test rax,rax
    jz instance_failed
    mov [rip+instance_mutex],rax
    mov rcx,rax
    xor edx,edx
    call WaitForSingleObject
    cmp eax,258 # WAIT_TIMEOUT
    jne instance_check
    call token_elevated
    cmp eax,1
    jne instance_close
    call restart_parse
    test eax,eax
    jz instance_close
    mov rcx,[rip+instance_mutex]
    mov dword ptr [rip+instance_handoff_waited],1
    mov edx,15000
    call WaitForSingleObject
instance_check:
    test eax,eax
    jz instance_owned
    cmp eax,0x80 # WAIT_ABANDONED
    je instance_owned
instance_close:
    mov rcx,[rip+instance_mutex]
    call CloseHandle
    mov qword ptr [rip+instance_mutex],0
instance_failed:
    xor eax,eax
    jmp instance_done
instance_owned:
    mov eax,1
instance_done:
leave
enter instance_release
    mov rcx,[rip+instance_mutex]
    test rcx,rcx
    jz 1f
    call ReleaseMutex
    mov rcx,[rip+instance_mutex]
    call CloseHandle
    mov qword ptr [rip+instance_mutex],0
1: leave
# Best-effort restore, never weaken UIPI. Fall back to existing dialog.
enter instance_restore
    xor eax,eax
    cmp dword ptr [rip+instance_handoff_waited],0
    jne 1f
    lea rcx,[rip+classname]
    xor edx,edx
    call FindWindowA
    test rax,rax
    jz 1f
    mov rcx,rax
    mov edx,0x8002
    xor r8d,r8d
    xor r9d,r9d
    call PostMessageA
1: leave
.section .rdata,"dr"
instance_mutex_name: .asciz "Local\\ProcScope-Instance-7A32D28E"
instance_busy_text: .asciz "ProcScope is already running, or its instance lock is unavailable. Check the system tray."
.bss
.p2align 3
instance_mutex: .zero 8
instance_handoff_waited: .zero 4
.text

# Local shortcuts are not Ctrl/Alt combinations (global hotkeys unaffected).
enter local_keys_allowed
    mov ecx,0x11
    call GetKeyState
    test ax,ax
    js 1f
    mov ecx,0x12
    call GetKeyState
    test ax,ax
    js 1f
    mov eax,1
    jmp 2f
1:  xor eax,eax
2: leave
