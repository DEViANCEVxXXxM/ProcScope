# GDI double-buffered immediate mode UI; no system controls or CRT.
.equ BG, 0x00101210
.equ SURFACE, 0x001d201b
.equ GRID, 0x00414c40
.equ WHITE, 0x00e9efed
.equ MUTED, 0x00a3a6a0
.equ INK, 0x00101210
.equ LIME, 0x0045ffc7
.equ CYAN, 0x00f4e948
.equ PINK, 0x00bd61ff
.equ ORANGE, 0x003ca4ff
.equ BLUE, 0x00ff9f60
.equ YELLOW, 0x0068e8f5
.equ PURPLE, 0x00f480cc
# Graph value units (rateflag): 0 percent, 1 KiB/s, 2 MiB, 3 Celsius, 4 watts.
.equ UNIT_CELSIUS, 3
.equ UNIT_WATTS, 4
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
    mov rax, 0x22
    mov qword ptr [rsp+96], rax
    lea rax, [rip+displayface]
    mov qword ptr [rsp+104], rax
    call CreateFontA
    mov [rip+font_medium],rax
    # INVOKE CreateFontA | -37 | 0 | 0 | 0 | 800 | 0 | 0 | 0 | 1 | 0 | 0 | 5 | 0x31 | @mono
    mov rcx, -42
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
    mov rax, 0x22
    mov qword ptr [rsp+96], rax
    lea rax, [rip+displayface]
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
    mov [rsp+112],r9d
    mov rcx,r8
    call ui_utf16
    mov r8d,eax
    mov ecx,[rsp+96]
    mov edx,[rsp+104]
    mov r9d,[rsp+112]
    call draw_wide
leave
# x,y, UTF-16 count, color; uses UI scratch.
enter draw_wide
    mov [rsp+96],ecx
    mov [rsp+104],edx
    mov [rsp+112],r8d
    mov rcx,[rip+drawdc]
    mov edx,r9d
    call SetTextColor
    mov rcx,[rip+drawdc]
    mov edx,[rsp+96]
    mov r8d,[rsp+104]
    lea r9,[rip+ui_wtext]
    mov eax,[rsp+112]
    mov [rsp+32],rax
    call TextOutW
leave
# Persistent buffers: base scene and optional hover composition. Triple = DC/bitmap/old.
alloc_frame_buffer:
    mov rdx,[rip+paintdc]
    mov r8d,[rip+physical_w]
    mov r9d,[rip+physical_h]
    jmp alloc_surface
# RCX = resource triple, RDX = compatible DC, R8D/R9D = pixel size.
enter alloc_surface
    mov [rsp+96],rcx
    mov [rsp+104],rdx
    mov [rsp+112],r8d
    mov [rsp+116],r9d
    mov rcx,rdx
    call CreateCompatibleDC
    test rax,rax
    jz buffer_failed
    mov rcx,[rsp+96]
    mov [rcx],rax
    mov rcx,[rsp+104]
    mov edx,[rsp+112]
    mov r8d,[rsp+116]
    call CreateCompatibleBitmap
    test rax,rax
    jz buffer_failed
    mov rcx,[rsp+96]
    mov [rcx+8],rax
    mov rdx,rax
    mov rcx,[rcx]
    call SelectObject
    test rax,rax
    jz buffer_failed
    cmp rax,-1
    je buffer_failed
    mov rcx,[rsp+96]
    mov [rcx+16],rax
    mov eax,1
    jmp buffer_alloc_done
buffer_failed:
    mov rcx,[rsp+96]
    call free_frame_buffer
    xor eax,eax
buffer_alloc_done:
leave
enter free_frame_buffer
    mov [rsp+96],rcx
    mov rdx,[rcx+16]
    test rdx,rdx
    jz buffer_delete_dc
    mov rcx,[rcx]
    call SelectObject
buffer_delete_dc:
    mov rcx,[rsp+96]
    mov rcx,[rcx]
    test rcx,rcx
    jz buffer_delete_bitmap
    call DeleteDC
buffer_delete_bitmap:
    mov rcx,[rsp+96]
    mov rcx,[rcx+8]
    test rcx,rcx
    jz buffer_clear
    call DeleteObject
buffer_clear:
    mov rcx,[rsp+96]
    mov qword ptr [rcx],0
    mov qword ptr [rcx+8],0
    mov qword ptr [rcx+16],0
leave
enter free_frame_buffers
    lea rcx,[rip+compose_dc]
    call free_frame_buffer
    lea rcx,[rip+backdc]
    call free_frame_buffer
    mov dword ptr [rip+frame_valid],0
leave
# Copy physical pixels between DCs, both in their restored default mapping.
frame_blit:
    mov r8d,[rip+physical_w]
    mov r9d,[rip+physical_h]
    jmp blit_surface
# RCX/RDX = destination/source DC, R8D/R9D = width/height.
enter blit_surface
    mov [rsp+40],rdx
    mov [rsp+32],r9
    mov r9d,r8d
    xor edx,edx
    xor r8d,r8d
    mov qword ptr [rsp+48],0
    mov qword ptr [rsp+56],0
    mov qword ptr [rsp+64],0x00cc0020
    call BitBlt
leave
enter begin_frame_draw
    mov rcx,[rip+drawdc]
    call SaveDC
    mov [rip+saved_dc],eax
    call setup_ui_scale
    mov ecx,18
    call GetStockObject
    mov rdx,rax
    mov rcx,[rip+drawdc]
    call SelectObject
    mov ecx,19
    call GetStockObject
    mov rdx,rax
    mov rcx,[rip+drawdc]
    call SelectObject
    mov rcx,[rip+drawdc]
    mov edx,1
    call SetBkMode
leave
enter end_frame_draw
    mov edx,[rip+saved_dc]
    test edx,edx
    jz end_draw_done
    mov rcx,[rip+drawdc]
    call RestoreDC
end_draw_done:
leave
enter paint_dashboard
    mov eax,[rip+clientrect+8]
    test eax,eax
    jle paint_done
    mov [rip+physical_w],eax
    mov eax,[rip+clientrect+12]
    test eax,eax
    jle paint_done
    mov [rip+physical_h],eax
    cmp eax,[rip+buffer_h]
    jne resize_buffers
    mov eax,[rip+physical_w]
    cmp eax,[rip+buffer_w]
    je buffers_ready
resize_buffers:
    call free_frame_buffers
    mov eax,[rip+physical_w]
    mov [rip+buffer_w],eax
    mov eax,[rip+physical_h]
    mov [rip+buffer_h],eax
buffers_ready:
    cmp qword ptr [rip+backdc],0
    jne have_base
    lea rcx,[rip+backdc]
    call alloc_frame_buffer
    test eax,eax
    jz direct_frame
have_base:
    cmp dword ptr [rip+frame_valid],1
    je present_frame
    mov rax,[rip+backdc]
    mov [rip+drawdc],rax
    call draw_base_frame
    mov dword ptr [rip+frame_valid],1
present_frame:
    cmp dword ptr [rip+inspect_x],0
    jl base_only
    cmp qword ptr [rip+compose_dc],0
    jne have_compose
    lea rcx,[rip+compose_dc]
    call alloc_frame_buffer
    test eax,eax
    jz direct_overlay
have_compose:
    mov rcx,[rip+compose_dc]
    mov rdx,[rip+backdc]
    call frame_blit
    test eax,eax
    jz direct_overlay
    mov rax,[rip+compose_dc]
    mov [rip+drawdc],rax
    call begin_frame_draw
    call draw_inspection
    call end_frame_draw
    mov rcx,[rip+paintdc]
    mov rdx,[rip+compose_dc]
    call frame_blit
    jmp paint_done
base_only:
    mov rcx,[rip+paintdc]
    mov rdx,[rip+backdc]
    call frame_blit
    jmp paint_done
direct_overlay:
    mov rcx,[rip+paintdc]
    mov rdx,[rip+backdc]
    call frame_blit
    jmp draw_direct_overlay
direct_frame:
    mov rax,[rip+paintdc]
    mov [rip+drawdc],rax
    call draw_base_frame
draw_direct_overlay:
    mov rax,[rip+paintdc]
    mov [rip+drawdc],rax
    call begin_frame_draw
    call draw_inspection
    call end_frame_draw
paint_done:
leave
enter draw_base_frame
    mov eax,[rip+physical_w]
    mov [rip+winw],eax
    mov eax,[rip+physical_h]
    mov [rip+winh],eax
    call begin_frame_draw
    xor ecx,ecx
    xor edx,edx
    mov r8d,[rip+winw]
    mov r9d,[rip+winh]
    mov qword ptr [rsp+32],BG
    call rect
    mov dword ptr [rip+inspect_region_count],0
    call render_header
    # Compact fallback only when an externally forced window is too small.
    cmp dword ptr [rip+winw],1020
    jl small_window
    cmp dword ptr [rip+winh],750
    jl small_window
    call render_explorer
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
    call format_footer
    mov r8,rax
    mov rcx, 20
    mov edx, dword ptr [rip+fy]
    mov r9, MUTED
    call draw_text
    cmp dword ptr [rip+winw],1020
    jl 1f
    call render_self_footer
1:
    call end_frame_draw
    # Re-hit-test raw pointer after layout/DPI changes, even without mouse motion.
    cmp dword ptr [rip+mouse_present],0
    je base_no_mouse
    mov ecx,[rip+mouse_raw_x]
    mov edx,[rip+mouse_raw_y]
    call inspect_mouse
    jmp base_draw_done
base_no_mouse:
    mov dword ptr [rip+inspect_x],-1
    mov dword ptr [rip+inspect_y],-1
base_draw_done:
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
    mov rdx, 6
    lea r8, [rip+brand]
    mov r9, WHITE
    call draw_text
    # INVOKE select_font | Q:font_small
    mov rcx, qword ptr [rip+font_small]
    call select_font
    # INVOKE draw_text | 43 | 57 | @tagline | MUTED
    mov rcx, 43
    mov rdx, 65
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
    mov ecx,[rip+ix]
    mov edx,[rip+iy]
    mov r8d,5
    mov r9d,30
    mov eax,[rip+color1]
    mov [rsp+32],rax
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
    mov r9d,[rip+color1]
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
    mov eax,[rip+cardw]
    sub eax,24
    shr eax,3
    mov [rsp+32],rax
    call text_clipped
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
    cmp dword ptr [rip+rateflag],0
    jne panel_tick_margin_done
    add dword ptr [rip+gx],40
    sub dword ptr [rip+gw],40
panel_tick_margin_done:
    mov eax,[rip+cardh]
    sub eax,140
    cmp dword ptr [rip+metric1],7
    jne panel_graph_height
    sub eax,24
    shr eax,1
panel_graph_height:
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
    cmp dword ptr [rip+rateflag],0
    jne panel_ticks_done
    call panel_percent_ticks
panel_ticks_done:
    mov qword ptr [rip+inspect_pair_ptr],0
    mov dword ptr [rip+inspect_enabled],0
    cmp dword ptr [rip+metric2],-1
    je 1f
    movsxd rax,dword ptr [rip+metric2]
    imul rax,480
    lea rdx,[rip+render_history]
    add rax,rdx
    mov [rip+inspect_pair_ptr],rax
1:  mov dword ptr [rip+inspect_enabled],1
    mov dword ptr [rip+area_enabled],1
    # INVOKE graph_series | D:metric1 | D:color1
    mov ecx, dword ptr [rip+metric1]
    mov edx, dword ptr [rip+color1]
    call graph_series
    mov qword ptr [rip+inspect_pair_ptr],0
    cmp dword ptr [rip+metric2],-1
    je graph_footer
    mov dword ptr [rip+area_enabled],0
    # INVOKE graph_series | D:metric2 | D:color2
    mov ecx, dword ptr [rip+metric2]
    mov edx, dword ptr [rip+color2]
    call graph_series
 graph_footer:
    cmp dword ptr [rip+metric1],7
    jne panel_normal_footer
    call gpu_overview_extra
    jmp panel_done
panel_normal_footer:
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
    mov eax,[rip+scale]
    mov edx,[rip+rateflag]
    call format_value_raw
    lea rcx,[rip+axisbuf]
    lea rdx,[rip+rate_axis_fmt]
    lea r8,[rip+valbuf]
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
    cmp edx,1
    je format_rate
    cmp edx,2
    je format_memory
    lea rdx,[rip+disk_temp_fmt]
    cmp dword ptr [rsp+96],UNIT_CELSIUS
    je format_sensor
    lea rdx,[rip+sensor_power_fmt]
    cmp dword ptr [rsp+96],UNIT_WATTS
    jne format_missing
format_sensor:
    lea rcx,[rip+valbuf]
    mov r8d,[rsp+104]
    call wsprintfA
    jmp format_done
format_memory:
    call format_capacity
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
    cmp dword ptr [rip+area_enabled],0
    je series_no_area
    mov rcx,[rsp+96]
    call graph_area
series_no_area:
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
    mov rcx,[rsp+96]
    call graph_inspector
leave
# Secondary context without mixing units on a graph.
enter render_extra
    cmp dword ptr [rip+metric1],0
    je extra_done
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
extra_done:
leave

# Per-monitor DPI logical layout, fit down only if needed to preserve minimum UI geometry.
enter setup_ui_scale
    mov rcx,[rip+window]
    call GetDpiForWindow
    test eax,eax
    jnz dpi_valid
    mov eax,96
dpi_valid:
    mov [rip+window_dpi],eax
    mov [rsp+96],eax
    mov eax,[rip+physical_w]
    imul eax,96
    xor edx,edx
    mov ecx,1020
    div ecx
    cmp eax,[rsp+96]
    cmova eax,[rsp+96]
    mov [rsp+96],eax
    mov eax,[rip+physical_h]
    imul eax,96
    xor edx,edx
    mov ecx,750
    div ecx
    cmp eax,[rsp+96]
    cmova eax,[rsp+96]
    cmp eax,48
    jae dpi_fit
    mov eax,48
dpi_fit:
    mov [rip+ui_dpi],eax
    mov rcx,[rip+drawdc]
    mov edx,8
    call SetMapMode
    test eax,eax
    jz dpi_fallback
    mov rcx,[rip+drawdc]
    mov edx,96
    mov r8d,96
    xor r9d,r9d
    call SetWindowExtEx
    test eax,eax
    jz dpi_fallback
    mov rcx,[rip+drawdc]
    mov edx,[rip+ui_dpi]
    mov r8d,edx
    xor r9d,r9d
    call SetViewportExtEx
    test eax,eax
    jz dpi_fallback
    mov eax,[rip+physical_w]
    imul eax,96
    xor edx,edx
    div dword ptr [rip+ui_dpi]
    mov [rip+winw],eax
    mov eax,[rip+physical_h]
    imul eax,96
    xor edx,edx
    div dword ptr [rip+ui_dpi]
    mov [rip+winh],eax
    jmp dpi_done
dpi_fallback:
    mov rcx,[rip+drawdc]
    mov edx,1
    call SetMapMode
    mov dword ptr [rip+ui_dpi],96
dpi_done:
leave

# State labels use existing footer space; no extra UI objects.
enter format_footer
    lea r8,[rip+footer_live]
    cmp dword ptr [rip+paused],0
    je 1f
    lea r8,[rip+footer_paused]
1:  lea r9,[rip+footer_etw_off]
    cmp dword ptr [rip+frame_error],0
    je 2f
    lea r9,[rip+footer_etw_error]
2:  cmp dword ptr [rip+frame_on],0
    je 3f
    lea r9,[rip+footer_etw_on]
    cmp dword ptr [rip+frame_lost],0
    je 3f
    lea r9,[rip+footer_etw_error]
3:  lea rax,[rip+footer_empty]
    cmp dword ptr [rip+disk_sensor_on],0
    je 4f
    lea rax,[rip+footer_disk_on]
4:  mov [rsp+32],rax
    lea rcx,[rip+footer_buf]
    lea rdx,[rip+footer]
    call wsprintfA
    lea rax,[rip+footer_buf]
leave
.bss
footer_buf: .zero 96
.text
