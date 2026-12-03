# GDI double-buffered immediate mode UI; no system controls or CRT.
.equ BG, 0x00141411
.equ SURFACE, 0x00201e1b
.equ GRID, 0x00413a33
.equ WHITE, 0x00e9efed
.equ MUTED, 0x00a3a6a0
.equ INK, 0x00141411
.equ LIME, 0x005bffbd
.equ CYAN, 0x00f4e948
.equ PINK, 0x00bd61ff
.equ ORANGE, 0x003ca4ff
.equ BLUE, 0x00ff9f60
.equ YELLOW, 0x0068e8f5
.equ PURPLE, 0x00f480cc
enter init_fonts
    # INVOKE CreateFontA | -14 | 0 | 0 | 0 | 500 | 0 | 0 | 0 | 1 | 0 | 0 | 5 | 0x31 | @mono
    mov rcx, -14
    mov rdx, 0
    mov r8, 0
    mov r9, 0
    mov rax, 500
    mov qword ptr [rsp+32], rax
    mov rax, 0
    mov qword ptr [rsp+40], rax
    mov rax, 0
    mov qword ptr [rsp+48], rax
    mov rax, 0
    mov qword ptr [rsp+56], rax
    mov rax, 1
    mov qword ptr [rsp+64], rax
    mov rax, 0
    mov qword ptr [rsp+72], rax
    mov rax, 0
    mov qword ptr [rsp+80], rax
    mov rax, 5
    mov qword ptr [rsp+88], rax
    mov rax, 0x31
    mov qword ptr [rsp+96], rax
    lea rax, [rip+mono]
    mov qword ptr [rsp+104], rax
    call CreateFontA
    mov [rip+font_small],rax
    # INVOKE CreateFontA | -18 | 0 | 0 | 0 | 700 | 0 | 0 | 0 | 1 | 0 | 0 | 5 | 0x31 | @mono
    mov rcx, -18
    mov rdx, 0
    mov r8, 0
    mov r9, 0
    mov rax, 700
    mov qword ptr [rsp+32], rax
    mov rax, 0
    mov qword ptr [rsp+40], rax
    mov rax, 0
    mov qword ptr [rsp+48], rax
    mov rax, 0
    mov qword ptr [rsp+56], rax
    mov rax, 1
    mov qword ptr [rsp+64], rax
    mov rax, 0
    mov qword ptr [rsp+72], rax
    mov rax, 0
    mov qword ptr [rsp+80], rax
    mov rax, 5
    mov qword ptr [rsp+88], rax
    mov rax, 0x31
    mov qword ptr [rsp+96], rax
    lea rax, [rip+mono]
    mov qword ptr [rsp+104], rax
    call CreateFontA
    mov [rip+font_medium],rax
    # INVOKE CreateFontA | -37 | 0 | 0 | 0 | 800 | 0 | 0 | 0 | 1 | 0 | 0 | 5 | 0x31 | @mono
    mov rcx, -37
    mov rdx, 0
    mov r8, 0
    mov r9, 0
    mov rax, 800
    mov qword ptr [rsp+32], rax
    mov rax, 0
    mov qword ptr [rsp+40], rax
    mov rax, 0
    mov qword ptr [rsp+48], rax
    mov rax, 0
    mov qword ptr [rsp+56], rax
    mov rax, 1
    mov qword ptr [rsp+64], rax
    mov rax, 0
    mov qword ptr [rsp+72], rax
    mov rax, 0
    mov qword ptr [rsp+80], rax
    mov rax, 5
    mov qword ptr [rsp+88], rax
    mov rax, 0x31
    mov qword ptr [rsp+96], rax
    lea rax, [rip+mono]
    mov qword ptr [rsp+104], rax
    call CreateFontA
    mov [rip+font_big],rax
leave
enter free_fonts
    # INVOKE DeleteObject | Q:font_small
    mov rcx, qword ptr [rip+font_small]
    call DeleteObject
    # INVOKE DeleteObject | Q:font_medium
    mov rcx, qword ptr [rip+font_medium]
    call DeleteObject
    # INVOKE DeleteObject | Q:font_big
    mov rcx, qword ptr [rip+font_big]
    call DeleteObject
    mov qword ptr [rip+font_small],0
    mov qword ptr [rip+font_medium],0
    mov qword ptr [rip+font_big],0
leave
# rcx font handle; if unavailable retain default.
enter select_font
    test rcx,rcx
    jz select_font_done
    mov rdx,rcx
    mov rcx,[rip+drawdc]
    call SelectObject
select_font_done:
leave
# rect(x,y,width,height,color) using DC_BRUSH + PatBlt.
enter rect
    mov [rsp+96],ecx
    mov [rsp+104],edx
    mov [rsp+112],r8d
    mov [rsp+120],r9d
    # INVOKE SetDCBrushColor | Q:drawdc | LD:176
    mov rcx, qword ptr [rip+drawdc]
    mov edx, dword ptr [rsp+176]
    call SetDCBrushColor
    # INVOKE PatBlt | Q:drawdc | LD:96 | LD:104 | LD:112 | LD:120 | 0x00f00021
    mov rcx, qword ptr [rip+drawdc]
    mov edx, dword ptr [rsp+96]
    mov r8d, dword ptr [rsp+104]
    mov r9d, dword ptr [rsp+112]
    mov eax, dword ptr [rsp+120]
    mov qword ptr [rsp+32], rax
    mov rax, 0x00f00021
    mov qword ptr [rsp+40], rax
    call PatBlt
leave
# text(x,y,ptr,color) with the currently selected font.
enter draw_text
    mov [rsp+96],ecx
    mov [rsp+104],edx
    mov [rsp+112],r8
    mov [rsp+120],r9d
    # INVOKE SetTextColor | Q:drawdc | LD:120
    mov rcx, qword ptr [rip+drawdc]
    mov edx, dword ptr [rsp+120]
    call SetTextColor
    # INVOKE lstrlenA | L:112
    mov rcx, qword ptr [rsp+112]
    call lstrlenA
    mov [rsp+128],eax
    # INVOKE TextOutA | Q:drawdc | LD:96 | LD:104 | L:112 | LD:128
    mov rcx, qword ptr [rip+drawdc]
    mov edx, dword ptr [rsp+96]
    mov r8d, dword ptr [rsp+104]
    mov r9, qword ptr [rsp+112]
    mov eax, dword ptr [rsp+128]
    mov qword ptr [rsp+32], rax
    call TextOutA
leave
enter paint_dashboard
    mov eax,[rip+clientrect+8]
    mov [rip+winw],eax
    mov eax,[rip+clientrect+12]
    mov [rip+winh],eax
    cmp dword ptr [rip+winw],0
    jle paint_done
    cmp eax,0
    jle paint_done
    mov qword ptr [rip+backdc],0
    mov qword ptr [rip+backbmp],0
    mov rax,[rip+paintdc]
    mov [rip+drawdc],rax
    # INVOKE CreateCompatibleDC | Q:paintdc
    mov rcx, qword ptr [rip+paintdc]
    call CreateCompatibleDC
    test rax,rax
    jz render_frame
    mov [rip+backdc],rax
    # INVOKE CreateCompatibleBitmap | Q:paintdc | D:winw | D:winh
    mov rcx, qword ptr [rip+paintdc]
    mov edx, dword ptr [rip+winw]
    mov r8d, dword ptr [rip+winh]
    call CreateCompatibleBitmap
    test rax,rax
    jz render_frame
    mov [rip+backbmp],rax
    # INVOKE SelectObject | Q:backdc | Q:backbmp
    mov rcx, qword ptr [rip+backdc]
    mov rdx, qword ptr [rip+backbmp]
    call SelectObject
    test rax,rax
    jz render_frame
    cmp rax,-1
    je render_frame
    mov [rip+oldbmp],rax
    mov rax,[rip+backdc]
    mov [rip+drawdc],rax
render_frame:
    # INVOKE SaveDC | Q:drawdc
    mov rcx, qword ptr [rip+drawdc]
    call SaveDC
    mov [rip+saved_dc],eax
    # INVOKE GetStockObject | 18 # DC_BRUSH
    mov rcx, 18 # DC_BRUSH
    call GetStockObject
    mov rdx,rax
    mov rcx,[rip+drawdc]
    call SelectObject
    # INVOKE GetStockObject | 19 # DC_PEN
    mov rcx, 19 # DC_PEN
    call GetStockObject
    mov rdx,rax
    mov rcx,[rip+drawdc]
    call SelectObject
    # INVOKE SetBkMode | Q:drawdc | 1
    mov rcx, qword ptr [rip+drawdc]
    mov rdx, 1
    call SetBkMode
    # INVOKE rect | 0 | 0 | D:winw | D:winh | BG
    mov rcx, 0
    mov rdx, 0
    mov r8d, dword ptr [rip+winw]
    mov r9d, dword ptr [rip+winh]
    mov rax, BG
    mov qword ptr [rsp+32], rax
    call rect
    call render_header
    # Compact fallback only when an externally forced window is too small.
    cmp dword ptr [rip+winw],1020
    jl small_window
    cmp dword ptr [rip+winh],750
    jl small_window
    cmp dword ptr [rip+explorer_mode],0
    je overview_layout
    call render_explorer
    jmp frame_footer
overview_layout:
    mov eax,[rip+winw]
    sub eax,64
    xor edx,edx
    mov ecx,3
    div ecx
    mov [rip+basew],eax
    mov eax,[rip+winh]
    sub eax,166
    xor edx,edx
    mov ecx,3
    div ecx
    mov [rip+cardh],eax
    mov dword ptr [rip+panel_no],0
panel_loop:
    mov eax,[rip+panel_no]
    imul eax,12
    lea rdx,[rip+layout_table]
    add rdx,rax
    mov eax,[rip+basew]
    add eax,12
    imul eax,[rdx]
    add eax,20
    mov [rip+card_x],eax
    mov eax,[rip+cardh]
    add eax,12
    imul eax,[rdx+4]
    add eax,96
    mov [rip+cy],eax
    mov eax,[rip+basew]
    add eax,12
    imul eax,[rdx+8]
    sub eax,12
    mov [rip+cardw],eax
    mov eax,[rip+panel_no]
    shl rax,6
    lea rcx,[rip+panels]
    add rax,rcx
    mov [rip+panel],rax
    call render_panel
    inc dword ptr [rip+panel_no]
    cmp dword ptr [rip+panel_no],7
    jb panel_loop
    jmp frame_footer
small_window:
    # INVOKE select_font | Q:font_medium
    mov rcx, qword ptr [rip+font_medium]
    call select_font
    # INVOKE draw_text | 20 | 110 | @small_msg | WHITE
    mov rcx, 20
    mov rdx, 110
    lea r8, [rip+small_msg]
    mov r9, WHITE
    call draw_text
frame_footer:
    mov eax,[rip+winh]
    sub eax,33
    mov [rip+fy],eax
    # INVOKE rect | 20 | D:fy | 34 | 3 | LIME
    mov rcx, 20
    mov edx, dword ptr [rip+fy]
    mov r8, 34
    mov r9, 3
    mov rax, LIME
    mov qword ptr [rsp+32], rax
    call rect
    add dword ptr [rip+fy],9
    # INVOKE select_font | Q:font_small
    mov rcx, qword ptr [rip+font_small]
    call select_font
    # INVOKE draw_text | 20 | D:fy | @footer | MUTED
    mov rcx, 20
    mov edx, dword ptr [rip+fy]
    lea r8, [rip+footer]
    mov r9, MUTED
    call draw_text
    cmp dword ptr [rip+saved_dc],0
    je blit_frame
    # INVOKE RestoreDC | Q:drawdc | D:saved_dc
    mov rcx, qword ptr [rip+drawdc]
    mov edx, dword ptr [rip+saved_dc]
    call RestoreDC
blit_frame:
    mov rax,[rip+drawdc]
    cmp rax,[rip+paintdc]
    je clean_frame
    # INVOKE BitBlt | Q:paintdc | 0 | 0 | D:winw | D:winh | Q:backdc | 0 | 0 | 0x00cc0020
    mov rcx, qword ptr [rip+paintdc]
    mov rdx, 0
    mov r8, 0
    mov r9d, dword ptr [rip+winw]
    mov eax, dword ptr [rip+winh]
    mov qword ptr [rsp+32], rax
    mov rax, qword ptr [rip+backdc]
    mov qword ptr [rsp+40], rax
    mov rax, 0
    mov qword ptr [rsp+48], rax
    mov rax, 0
    mov qword ptr [rsp+56], rax
    mov rax, 0x00cc0020
    mov qword ptr [rsp+64], rax
    call BitBlt
    # INVOKE SelectObject | Q:backdc | Q:oldbmp
    mov rcx, qword ptr [rip+backdc]
    mov rdx, qword ptr [rip+oldbmp]
    call SelectObject
clean_frame:
    cmp qword ptr [rip+backbmp],0
    je clean_dc
    # INVOKE DeleteObject | Q:backbmp
    mov rcx, qword ptr [rip+backbmp]
    call DeleteObject
clean_dc:
    cmp qword ptr [rip+backdc],0
    je paint_done
    # INVOKE DeleteDC | Q:backdc
    mov rcx, qword ptr [rip+backdc]
    call DeleteDC
paint_done:
leave
enter render_header
    # INVOKE rect | 20 | 18 | 8 | 48 | LIME
    mov rcx, 20
    mov rdx, 18
    mov r8, 8
    mov r9, 48
    mov rax, LIME
    mov qword ptr [rsp+32], rax
    call rect
    # INVOKE select_font | Q:font_big
    mov rcx, qword ptr [rip+font_big]
    call select_font
    # INVOKE draw_text | 40 | 13 | @brand | WHITE
    mov rcx, 40
    mov rdx, 13
    lea r8, [rip+brand]
    mov r9, WHITE
    call draw_text
    # INVOKE select_font | Q:font_small
    mov rcx, qword ptr [rip+font_small]
    call select_font
    # INVOKE draw_text | 43 | 57 | @tagline | MUTED
    mov rcx, 43
    mov rdx, 57
    lea r8, [rip+tagline]
    mov r9, MUTED
    call draw_text
    mov eax,[rip+winw]
    sub eax,230
    mov [rip+hx],eax
    cmp dword ptr [rip+paused],0
    jne paused_header
    # INVOKE rect | D:hx | 20 | 210 | 31 | LIME
    mov ecx, dword ptr [rip+hx]
    mov rdx, 20
    mov r8, 210
    mov r9, 31
    mov rax, LIME
    mov qword ptr [rsp+32], rax
    call rect
    add dword ptr [rip+hx],12
    # INVOKE select_font | Q:font_medium
    mov rcx, qword ptr [rip+font_medium]
    call select_font
    # INVOKE draw_text | D:hx | 25 | @live_msg | INK
    mov ecx, dword ptr [rip+hx]
    mov rdx, 25
    lea r8, [rip+live_msg]
    mov r9, INK
    call draw_text
    jmp header_sub
paused_header:
    # INVOKE rect | D:hx | 20 | 210 | 31 | ORANGE
    mov ecx, dword ptr [rip+hx]
    mov rdx, 20
    mov r8, 210
    mov r9, 31
    mov rax, ORANGE
    mov qword ptr [rsp+32], rax
    call rect
    add dword ptr [rip+hx],12
    # INVOKE select_font | Q:font_medium
    mov rcx, qword ptr [rip+font_medium]
    call select_font
    # INVOKE draw_text | D:hx | 25 | @pause_msg | INK
    mov ecx, dword ptr [rip+hx]
    mov rdx, 25
    lea r8, [rip+pause_msg]
    mov r9, INK
    call draw_text
header_sub:
    mov rcx,[rip+font_small]
    call select_font
    mov ecx,510
    mov edx,57
    lea r8,[rip+exp_nav]
    cmp dword ptr [rip+explorer_mode],0
    je header_nav_text
    lea r8,[rip+exp_nav_back]
header_nav_text:
    mov r9d,LIME
    call draw_text
    # INVOKE select_font | Q:font_small
    mov rcx, qword ptr [rip+font_small]
    call select_font
    # INVOKE draw_text | D:hx | 57 | @space_msg | MUTED
    mov ecx, dword ptr [rip+hx]
    mov rdx, 57
    lea r8, [rip+space_msg]
    mov r9, MUTED
    call draw_text
    mov eax,[rip+winw]
    sub eax,40
    mov [rip+tempw],eax
    # INVOKE rect | 20 | 80 | D:tempw | 2 | GRID
    mov rcx, 20
    mov rdx, 80
    mov r8d, dword ptr [rip+tempw]
    mov r9, 2
    mov rax, GRID
    mov qword ptr [rsp+32], rax
    call rect
leave
# 64-byte panel descriptor: metric ids, colors, title/subtitle/labels,
# rate flag, reserved. Graph and presentation are provider-independent.
enter render_panel
    mov rax,[rip+panel]
    mov ecx,[rax]
    mov [rip+metric1],ecx
    mov ecx,[rax+4]
    mov [rip+metric2],ecx
    mov ecx,[rax+8]
    mov [rip+color1],ecx
    mov ecx,[rax+12]
    mov [rip+color2],ecx
    mov rcx,[rax+16]
    mov [rip+ptitle],rcx
    mov rcx,[rax+24]
    mov [rip+psub],rcx
    mov rcx,[rax+32]
    mov [rip+label1],rcx
    mov rcx,[rax+40]
    mov [rip+label2],rcx
    mov ecx,[rax+48]
    mov [rip+rateflag],ecx
    # INVOKE rect | D:card_x | D:cy | D:cardw | D:cardh | GRID
    mov ecx, dword ptr [rip+card_x]
    mov edx, dword ptr [rip+cy]
    mov r8d, dword ptr [rip+cardw]
    mov r9d, dword ptr [rip+cardh]
    mov rax, GRID
    mov qword ptr [rsp+32], rax
    call rect
    mov eax,[rip+card_x]
    add eax,2
    mov [rip+ix],eax
    mov eax,[rip+cy]
    add eax,2
    mov [rip+iy],eax
    mov eax,[rip+cardw]
    sub eax,4
    mov [rip+iw],eax
    mov eax,[rip+cardh]
    sub eax,4
    mov [rip+ih],eax
    # INVOKE rect | D:ix | D:iy | D:iw | D:ih | SURFACE
    mov ecx, dword ptr [rip+ix]
    mov edx, dword ptr [rip+iy]
    mov r8d, dword ptr [rip+iw]
    mov r9d, dword ptr [rip+ih]
    mov rax, SURFACE
    mov qword ptr [rsp+32], rax
    call rect
    # INVOKE rect | D:ix | D:iy | D:iw | 30 | D:color1
    mov ecx, dword ptr [rip+ix]
    mov edx, dword ptr [rip+iy]
    mov r8d, dword ptr [rip+iw]
    mov r9, 30
    mov eax, dword ptr [rip+color1]
    mov qword ptr [rsp+32], rax
    call rect
    mov eax,[rip+card_x]
    add eax,12
    mov [rip+tx],eax
    mov eax,[rip+cy]
    add eax,7
    mov [rip+ty],eax
    # INVOKE select_font | Q:font_medium
    mov rcx, qword ptr [rip+font_medium]
    call select_font
    # INVOKE draw_text | D:tx | D:ty | Q:ptitle | INK
    mov ecx, dword ptr [rip+tx]
    mov edx, dword ptr [rip+ty]
    mov r8, qword ptr [rip+ptitle]
    mov r9, INK
    call draw_text
    add dword ptr [rip+ty],31
    # INVOKE select_font | Q:font_small
    mov rcx, qword ptr [rip+font_small]
    call select_font
    # INVOKE draw_text | D:tx | D:ty | Q:psub | MUTED
    mov ecx, dword ptr [rip+tx]
    mov edx, dword ptr [rip+ty]
    mov r8, qword ptr [rip+psub]
    mov r9, MUTED
    call draw_text
    # Two channels share one scale. Single metric uses a prominent value.
    add dword ptr [rip+ty],19
    cmp dword ptr [rip+rateflag],1
    je panel_dual
    # INVOKE select_font | Q:font_big
    mov rcx, qword ptr [rip+font_big]
    call select_font
    # INVOKE format_value | D:metric1 | 0
    mov ecx, dword ptr [rip+metric1]
    mov edx,[rip+rateflag]
    call format_value
    # INVOKE draw_text | D:tx | D:ty | @valbuf | D:color1
    mov ecx, dword ptr [rip+tx]
    mov edx, dword ptr [rip+ty]
    lea r8, [rip+valbuf]
    mov r9d, dword ptr [rip+color1]
    call draw_text
    call render_extra
    jmp panel_graph
panel_dual:
    # INVOKE select_font | Q:font_medium
    mov rcx, qword ptr [rip+font_medium]
    call select_font
    # INVOKE format_value | D:metric1 | 1
    mov ecx, dword ptr [rip+metric1]
    mov rdx, 1
    call format_value
    # INVOKE draw_text | D:tx | D:ty | @valbuf | D:color1
    mov ecx, dword ptr [rip+tx]
    mov edx, dword ptr [rip+ty]
    lea r8, [rip+valbuf]
    mov r9d, dword ptr [rip+color1]
    call draw_text
    mov eax,[rip+cardw]
    shr eax,1
    add eax,[rip+tx]
    mov [rip+tx2],eax
    # INVOKE format_value | D:metric2 | 1
    mov ecx, dword ptr [rip+metric2]
    mov rdx, 1
    call format_value
    # INVOKE draw_text | D:tx2 | D:ty | @valbuf | D:color2
    mov ecx, dword ptr [rip+tx2]
    mov edx, dword ptr [rip+ty]
    lea r8, [rip+valbuf]
    mov r9d, dword ptr [rip+color2]
    call draw_text
    add dword ptr [rip+ty],23
    # INVOKE select_font | Q:font_small
    mov rcx, qword ptr [rip+font_small]
    call select_font
    # INVOKE draw_text | D:tx | D:ty | Q:label1 | D:color1
    mov ecx, dword ptr [rip+tx]
    mov edx, dword ptr [rip+ty]
    mov r8, qword ptr [rip+label1]
    mov r9d, dword ptr [rip+color1]
    call draw_text
    # INVOKE draw_text | D:tx2 | D:ty | Q:label2 | D:color2
    mov ecx, dword ptr [rip+tx2]
    mov edx, dword ptr [rip+ty]
    mov r8, qword ptr [rip+label2]
    mov r9d, dword ptr [rip+color2]
    call draw_text
panel_graph:
    mov eax,[rip+card_x]
    add eax,12
    mov [rip+gx],eax
    mov eax,[rip+cy]
    add eax,109
    mov [rip+gy],eax
    mov eax,[rip+cardw]
    sub eax,24
    mov [rip+gw],eax
    mov eax,[rip+cardh]
    sub eax,140
    mov [rip+gh],eax
    # INVOKE rect | D:gx | D:gy | D:gw | D:gh | BG
    mov ecx, dword ptr [rip+gx]
    mov edx, dword ptr [rip+gy]
    mov r8d, dword ptr [rip+gw]
    mov r9d, dword ptr [rip+gh]
    mov rax, BG
    mov qword ptr [rsp+32], rax
    call rect
    mov eax,[rip+gy]
    mov [rip+grid_y],eax
    mov dword ptr [rip+grid_i],0
horizontal_grid:
    # INVOKE rect | D:gx | D:grid_y | D:gw | 1 | GRID
    mov ecx, dword ptr [rip+gx]
    mov edx, dword ptr [rip+grid_y]
    mov r8d, dword ptr [rip+gw]
    mov r9, 1
    mov rax, GRID
    mov qword ptr [rsp+32], rax
    call rect
    inc dword ptr [rip+grid_i]
    mov eax,[rip+gh]
    dec eax
    imul eax,[rip+grid_i]
    shr eax,2
    add eax,[rip+gy]
    mov [rip+grid_y],eax
    cmp dword ptr [rip+grid_i],5
    jb horizontal_grid
    mov dword ptr [rip+grid_i],0
vertical_grid:
    mov eax,[rip+gw]
    dec eax
    imul eax,[rip+grid_i]
    shr eax,2
    add eax,[rip+gx]
    mov [rip+grid_x],eax
    # INVOKE rect | D:grid_x | D:gy | 1 | D:gh | GRID
    mov ecx, dword ptr [rip+grid_x]
    mov edx, dword ptr [rip+gy]
    mov r8, 1
    mov r9d, dword ptr [rip+gh]
    mov rax, GRID
    mov qword ptr [rsp+32], rax
    call rect
    inc dword ptr [rip+grid_i]
    cmp dword ptr [rip+grid_i],5
    jb vertical_grid
    mov dword ptr [rip+scale],100
    cmp dword ptr [rip+rateflag],0
    je draw_series
    mov dword ptr [rip+scale],64
    # INVOKE find_scale | D:metric1
    mov ecx, dword ptr [rip+metric1]
    call find_scale
    cmp dword ptr [rip+metric2],-1
    je scale_round
    mov ecx,[rip+metric2]
    call find_scale
scale_round:
    # Round to next power of two where representable.
    mov eax,[rip+scale]
    dec eax
    bsr ecx,eax
    cmp ecx,30
    jae draw_series
    inc ecx
    mov eax,1
    shl eax,cl
    mov [rip+scale],eax
 draw_series:
    # INVOKE graph_series | D:metric1 | D:color1
    mov ecx, dword ptr [rip+metric1]
    mov edx, dword ptr [rip+color1]
    call graph_series
    cmp dword ptr [rip+metric2],-1
    je graph_footer
    # INVOKE graph_series | D:metric2 | D:color2
    mov ecx, dword ptr [rip+metric2]
    mov edx, dword ptr [rip+color2]
    call graph_series
 graph_footer:
    mov eax,[rip+cy]
    add eax,[rip+cardh]
    sub eax,24
    mov [rip+ty],eax
    # INVOKE select_font | Q:font_small
    mov rcx, qword ptr [rip+font_small]
    call select_font
    cmp dword ptr [rip+rateflag],0
    je percent_axis
    # INVOKE wsprintfA | @axisbuf | @axis_fmt | D:scale
    lea rcx, [rip+axisbuf]
    lea rdx, [rip+axis_fmt]
    cmp dword ptr [rip+rateflag],2
    jne axis_units
    lea rdx,[rip+axis_vram]
axis_units:
    mov r8d, dword ptr [rip+scale]
    call wsprintfA
    # INVOKE draw_text | D:tx | D:ty | @axisbuf | MUTED
    mov ecx, dword ptr [rip+tx]
    mov edx, dword ptr [rip+ty]
    lea r8, [rip+axisbuf]
    mov r9, MUTED
    call draw_text
    jmp panel_done
 percent_axis:
    # INVOKE draw_text | D:tx | D:ty | @axis_pct | MUTED
    mov ecx, dword ptr [rip+tx]
    mov edx, dword ptr [rip+ty]
    lea r8, [rip+axis_pct]
    mov r9, MUTED
    call draw_text
 panel_done:
leave
# format_value(metric id, rate flag). Bounded output buffer (64 bytes).
format_value:
    lea rax,[rip+render_values]
    mov eax,[rax+rcx*4]
    jmp format_value_raw
enter format_value_raw
    mov [rsp+96],edx
    test eax,eax
    js format_missing
    mov [rsp+104],eax
    cmp dword ptr [rsp+96],0
    je format_percent
    cmp dword ptr [rsp+96],2
    jne format_rate
    lea rcx,[rip+valbuf]
    lea rdx,[rip+fmt_vram]
    mov r8d,eax
    call wsprintfA
    jmp format_done
format_rate:
    cmp eax,1024
    jb format_kib
    # One decimal place; display MiB/s for higher throughput.
    mov edx,eax
    shr eax,10
    and edx,1023
    imul edx,10
    shr edx,10
    mov [rsp+112],eax
    mov [rsp+120],edx
    # INVOKE wsprintfA | @valbuf | @fmt_mib | LD:112 | LD:120
    lea rcx, [rip+valbuf]
    lea rdx, [rip+fmt_mib]
    mov r8d, dword ptr [rsp+112]
    mov r9d, dword ptr [rsp+120]
    call wsprintfA
    jmp format_done
format_kib:
    # INVOKE wsprintfA | @valbuf | @fmt_kib | LD:104
    lea rcx, [rip+valbuf]
    lea rdx, [rip+fmt_kib]
    mov r8d, dword ptr [rsp+104]
    call wsprintfA
    jmp format_done
format_percent:
    # INVOKE wsprintfA | @valbuf | @fmt_pct | LD:104
    lea rcx, [rip+valbuf]
    lea rdx, [rip+fmt_pct]
    mov r8d, dword ptr [rsp+104]
    call wsprintfA
    jmp format_done
format_missing:
    mov dword ptr [rip+valbuf],0x00412f4e # N/A
format_done:
leave
# find_scale: update shared max with valid history.
find_scale:
    imul rcx,480
    lea rax,[rip+render_history]
    add rax,rcx
    mov rcx,rax
find_scale_ptr:
    mov rax,rcx
    mov edx,[rip+scale]
    mov ecx,120
scale_loop:
    mov r8d,[rax]
    cmp r8d,edx
    cmovg edx,r8d
    add rax,4
    dec ecx
    jnz scale_loop
    mov [rip+scale],edx
    ret
# graph_series(metric, color). Split line at every invalid sample.
graph_series:
    imul rcx,480
    lea rax,[rip+render_history]
    add rcx,rax
    jmp graph_series_ptr
enter graph_series_ptr
    mov [rsp+96],rcx
    mov [rsp+104],edx
    xor ecx,ecx
    mov edx,2
    mov r8d,[rsp+104]
    call CreatePen
    mov [rsp+64],rax
    mov qword ptr [rsp+72],0
    test rax,rax
    jz series_stock_pen
    mov rdx,rax
    mov rcx,[rip+drawdc]
    call SelectObject
    test rax,rax
    jz series_stock_pen
    cmp rax,-1
    je series_stock_pen
    mov [rsp+72],rax
    jmp series_pen_ready
series_stock_pen:
    mov rcx,[rip+drawdc]
    mov edx,[rsp+104]
    call SetDCPenColor
series_pen_ready:
    mov dword ptr [rsp+112],0 # x index
    mov dword ptr [rsp+116],0 # contiguous flag
    mov eax,[rip+render_next_slot]
    mov [rsp+120],eax # chronological ring index
series_loop:
    mov rax,[rsp+96]
    mov ecx,[rsp+120]
    mov eax,[rax+rcx*4]
    test eax,eax
    js series_gap
    mov ecx,[rip+scale]
    cmp eax,ecx
    cmova eax,ecx
    mov edx,[rip+gh]
    sub edx,3
    imul rax,rdx
    xor edx,edx
    div rcx
    mov edx,[rip+gy]
    add edx,[rip+gh]
    sub edx,2
    sub edx,eax
    mov [rsp+124],edx
    mov eax,[rip+gw]
    sub eax,3
    imul eax,[rsp+112]
    xor edx,edx
    mov ecx,119
    div ecx
    add eax,[rip+gx]
    inc eax
    mov [rsp+128],eax
    cmp dword ptr [rsp+116],0
    jne series_line
    # INVOKE MoveToEx | Q:drawdc | LD:128 | LD:124 | 0
    mov rcx, qword ptr [rip+drawdc]
    mov edx, dword ptr [rsp+128]
    mov r8d, dword ptr [rsp+124]
    mov r9, 0
    call MoveToEx
    # Show isolated points, too.
    # INVOKE SetPixelV | Q:drawdc | LD:128 | LD:124 | LD:104
    mov rcx, qword ptr [rip+drawdc]
    mov edx, dword ptr [rsp+128]
    mov r8d, dword ptr [rsp+124]
    mov r9d, dword ptr [rsp+104]
    call SetPixelV
    mov dword ptr [rsp+116],1
    jmp series_next
series_line:
    # INVOKE LineTo | Q:drawdc | LD:128 | LD:124
    mov rcx, qword ptr [rip+drawdc]
    mov edx, dword ptr [rsp+128]
    mov r8d, dword ptr [rsp+124]
    call LineTo
    jmp series_next
series_gap:
    mov dword ptr [rsp+116],0
series_next:
    inc dword ptr [rsp+120]
    cmp dword ptr [rsp+120],120
    jb series_index
    mov dword ptr [rsp+120],0
series_index:
    inc dword ptr [rsp+112]
    cmp dword ptr [rsp+112],120
    jb series_loop
    cmp qword ptr [rsp+72],0
    je series_delete_pen
    mov rcx,[rip+drawdc]
    mov rdx,[rsp+72]
    call SelectObject
series_delete_pen:
    mov rcx,[rsp+64]
    test rcx,rcx
    jz series_end
    call DeleteObject
series_end:
leave
# Secondary context without mixing units on a graph.
enter render_extra
    cmp dword ptr [rip+metric1],0
    je extra_core
    cmp dword ptr [rip+metric1],1
    je extra_ram
    cmp dword ptr [rip+metric1],6
    je extra_power
    jmp extra_done
extra_ram:
    cmp dword ptr [rip+render_ram_total],0
    je extra_done
    mov rcx,[rip+font_small]
    call select_font
    mov eax,[rip+render_ram_used]
    mov r8d,eax
    shr r8d,10
    and eax,1023
    imul eax,10
    shr eax,10
    mov r9d,eax
    mov eax,[rip+render_ram_total]
    mov edx,eax
    shr edx,10
    mov [rsp+32],rdx
    and eax,1023
    imul eax,10
    shr eax,10
    mov [rsp+40],rax
    lea rcx,[rip+valbuf]
    lea rdx,[rip+fmt_mem]
    call wsprintfA
    mov ecx,[rip+tx]
    add ecx,102
    mov edx,[rip+ty]
    add edx,10
    lea r8,[rip+valbuf]
    mov r9d,WHITE
    call draw_text
    jmp extra_done
extra_power:
    cmp dword ptr [rip+render_values+24],-1
    jne extra_done
    mov rcx,[rip+font_small]
    call select_font
    lea r8,[rip+ac_unknown]
    cmp dword ptr [rip+render_ac],1
    jne extra_ac_off
    lea r8,[rip+ac_online]
    jmp extra_ac_text
extra_ac_off:
    cmp dword ptr [rip+render_ac],0
    jne extra_ac_text
    lea r8,[rip+ac_offline]
extra_ac_text:
    mov ecx,[rip+tx]
    add ecx,92
    mov edx,[rip+ty]
    add edx,10
    mov r9d,MUTED
    call draw_text
    jmp extra_done
extra_core:
    mov rcx,[rip+font_small]
    call select_font
    mov ecx,[rip+tx]
    add ecx,175
    mov [rip+core_x],ecx
    mov edx,[rip+ty]
    sub edx,3
    lea r8,[rip+core_label]
    cmp dword ptr [rip+render_core_count],0
    jne extra_core_title
    lea r8,[rip+core_missing]
extra_core_title:
    mov r9d,MUTED
    call draw_text
    mov ecx,[rip+render_core_count]
    test ecx,ecx
    jz extra_done
    mov eax,[rip+cardw]
    sub eax,201
    xor edx,edx
    div ecx
    cmp eax,24
    jbe core_width
    mov eax,24
core_width:
    mov [rip+core_w],eax
    mov dword ptr [rip+core_i],0
core_bar_loop:
    mov ecx,[rip+core_x]
    mov edx,[rip+ty]
    add edx,16
    mov r8d,[rip+core_w]
    dec r8d
    mov r9d,23
    mov qword ptr [rsp+32],GRID
    call rect
    lea rax,[rip+render_core_values]
    mov ecx,[rip+core_i]
    mov eax,[rax+rcx*4]
    test eax,eax
    js core_bar_next
    imul eax,23
    xor edx,edx
    mov ecx,100
    div ecx
    test eax,eax
    jz core_bar_next
    mov r9d,eax
    mov edx,[rip+ty]
    add edx,39
    sub edx,eax
    mov ecx,[rip+core_x]
    mov r8d,[rip+core_w]
    dec r8d
    mov qword ptr [rsp+32],LIME
    call rect
core_bar_next:
    mov eax,[rip+core_w]
    add [rip+core_x],eax
    inc dword ptr [rip+core_i]
    mov eax,[rip+core_i]
    cmp eax,[rip+render_core_count]
    jb core_bar_loop
extra_done:
leave
