# Worker-only UTF-16 to bounded UTF-8 metadata. RCX=source, EDX=max UTF-16
# units, R8=destination, R9D=capacity incl NUL. Return bytes written.
enter name_utf8
    mov [rsp+96],r8
    mov [rsp+104],r9d
    xor eax,eax
    test r9d,r9d
    jz name_done
    mov byte ptr [r8],0
    cmp edx,257
    ja name_done
    xor r9d,r9d
1:  cmp r9d,edx
    jae 2f
    cmp word ptr [rcx+r9*2],0
    je 2f
    inc r9d
    jmp 1b
2:  test r9d,r9d
    jz name_done
    mov r8,rcx
    mov ecx,65001
    xor edx,edx
    lea rax,[rip+name_scratch]
    mov [rsp+32],rax
    mov qword ptr [rsp+40],1028
    mov qword ptr [rsp+48],0
    mov qword ptr [rsp+56],0
    call WideCharToMultiByte
    test eax,eax
    jle name_failed
    mov ecx,[rsp+104]
    dec ecx
    cmp eax,ecx
    jbe name_copy
    mov eax,ecx
    lea rdx,[rip+name_scratch]
3:  test eax,eax
    jz name_copy
    mov cl,[rdx+rax]
    and cl,0xc0
    cmp cl,0x80
    jne name_copy
    dec eax
    jmp 3b
name_copy:
    mov r8,[rsp+96]
    lea rdx,[rip+name_scratch]
    xor ecx,ecx
4:  cmp ecx,eax
    jae 5f
    mov r9b,[rdx+rcx]
    mov [r8+rcx],r9b
    inc ecx
    jmp 4b
5:  mov byte ptr [r8+rax],0
    jmp name_done
name_failed:
    xor eax,eax
name_done:
leave
# UI-only scratch, UTF-8 internal labels -> UTF-16. RCX = NUL-terminated text.
# Return UTF-16 units excluding NUL. Invalid data becomes replacement glyphs.
enter ui_utf16
    mov r8,rcx
    mov ecx,65001
    xor edx,edx
    mov r9d,-1
    lea rax,[rip+ui_wtext]
    mov [rsp+32],rax
    mov qword ptr [rsp+40],256
    call MultiByteToWideChar
    test eax,eax
    jz 1f
    dec eax
    jmp 2f
1:  mov dword ptr [rip+ui_wtext],0x3f
    mov eax,1
2: leave
.bss
.p2align 3
name_scratch: .zero 1028
ui_wtext: .zero 512
.text
