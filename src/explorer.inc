# Unified shell: one stable selection; static pages and hardware records share navigation.
.macro R x,y,w,h,c
    mov ecx,\x
    mov edx,\y
    mov r8d,\w
    mov r9d,\h
    mov eax,\c
    mov [rsp+32],rax
    call rect
.endm
.macro T x,y,ptr,c
    mov ecx,\x
    mov edx,\y
    lea r8,[rip+\ptr]
    mov r9d,\c
    call draw_text
.endm
.macro F name
    mov rcx,[rip+font_\name]
    call select_font
.endm
# text_clipped(x,y,UTF-8,color,max mono columns); measure GDI extent.
enter text_clipped
    mov [rsp+96],ecx
    mov [rsp+100],edx
    mov [rsp+104],r9d
    mov eax,[rsp+176]
    cmp eax,120
    jbe 1f
    mov eax,120
1:  shl eax,3
    mov [rsp+108],eax
    mov rcx,r8
    call ui_utf16
    mov [rsp+112],eax
    mov [rsp+116],eax
    mov dword ptr [rsp+120],0
clip_measure:
    mov rcx,[rip+drawdc]
    lea rdx,[rip+ui_wtext]
    mov r8d,[rsp+112]
    lea r9,[rsp+124]
    call GetTextExtentPoint32W
    test eax,eax
    jz clip_fallback
    mov eax,[rsp+124]
    cmp eax,[rsp+108]
    jle clip_draw
clip_fallback:
    mov eax,[rsp+116]
    test eax,eax
    jz clip_empty
    dec eax
    lea rdx,[rip+ui_wtext]
    # Never cut between a high and low surrogate.
    movzx ecx,word ptr [rdx+rax*2]
    cmp ecx,0xdc00
    jb 2f
    cmp ecx,0xdfff
    ja 2f
    test eax,eax
    jz 2f
    dec eax
2:  mov [rsp+116],eax
    # Need room for three dots inside the fixed scratch buffer.
    cmp eax,252
    ja clip_fallback
    mov word ptr [rdx+rax*2],'.'
    mov word ptr [rdx+rax*2+2],'.'
    mov word ptr [rdx+rax*2+4],'.'
    add eax,3
    mov [rsp+112],eax
    jmp clip_measure
clip_empty:
    mov dword ptr [rsp+112],0
clip_draw:
    mov ecx,[rsp+96]
    mov edx,[rsp+100]
    mov r8d,[rsp+112]
    mov r9d,[rsp+104]
    call draw_wide
leave
# Fill under each valid run with a low-contrast polygon. No interpolation over gaps.
enter graph_area
    mov [rsp+96],rcx
    # Blend accent into background (1/8 accent + 7/8 background).
    and edx,0x00f8f8f8
    shr edx,3
    add edx,0x000e100e
    mov [rip+area_color],edx
    mov rcx,[rip+drawdc]
    call SaveDC
    test eax,eax
    jz area_done
    mov [rsp+104],eax
    mov ecx,8 # NULL_PEN
    call GetStockObject
    mov rdx,rax
    mov rcx,[rip+drawdc]
    call SelectObject
    mov rcx,[rip+drawdc]
    mov edx,[rip+area_color]
    call SetDCBrushColor
    mov dword ptr [rip+area_n],0
    mov dword ptr [rip+area_i],0
    mov eax,[rip+render_next_slot]
    mov [rsp+112],eax
area_loop:
    mov rax,[rsp+96]
    mov ecx,[rsp+112]
    mov eax,[rax+rcx*4]
    test eax,eax
    js area_gap
    mov ecx,[rip+scale]
    test ecx,ecx
    jz area_gap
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
    mov [rsp+120],edx
    mov eax,[rip+gw]
    sub eax,3
    imul eax,[rip+area_i]
    xor edx,edx
    mov ecx,119
    div ecx
    add eax,[rip+gx]
    inc eax
    lea r8,[rip+area_points]
    mov ecx,[rip+area_n]
    test ecx,ecx
    jnz area_add
    mov [r8],eax
    mov edx,[rip+gy]
    add edx,[rip+gh]
    sub edx,2
    mov [r8+4],edx
    inc ecx
area_add:
    mov [r8+rcx*8],eax
    mov edx,[rsp+120]
    mov [r8+rcx*8+4],edx
    inc ecx
    mov [rip+area_n],ecx
    jmp area_next
area_gap:
    call area_flush
area_next:
    inc dword ptr [rsp+112]
    cmp dword ptr [rsp+112],120
    jb area_wrap_ok
    mov dword ptr [rsp+112],0
area_wrap_ok:
    inc dword ptr [rip+area_i]
    cmp dword ptr [rip+area_i],120
    jb area_loop
    call area_flush
    mov rcx,[rip+drawdc]
    mov edx,[rsp+104]
    call RestoreDC
area_done:
leave
enter area_flush
    mov r8d,[rip+area_n]
    mov dword ptr [rip+area_n],0
    cmp r8d,3
    jb area_flush_done
    lea rdx,[rip+area_points]
    mov eax,[rdx+r8*8-8]
    mov [rdx+r8*8],eax
    mov eax,[rip+gy]
    add eax,[rip+gh]
    sub eax,2
    mov [rdx+r8*8+4],eax
    inc r8d
    mov rcx,[rip+drawdc]
    call Polygon
area_flush_done:
leave
# Rebuild ordered nav list from immutable snapshot; selection is stable slot ID.
enter nav_build
    lea r8,[rip+nav_ids]
    mov dword ptr [r8],-1
    mov dword ptr [r8+4],-2
    mov dword ptr [r8+8],-3
    mov dword ptr [r8+12],-4
    mov r9d,3
    cmp dword ptr [rip+render_values+24],0
    jl nav_no_bat
    inc r9d
nav_no_bat:
    mov dword ptr [rsp+96],4
nav_kind:
    xor ecx,ecx
    lea rdx,[rip+render_registry_records]
nav_scan:
    cmp ecx,[rip+render_registry_count]
    jae nav_kind_next
    cmp ecx,REG_CAP
    jae nav_kind_next
    mov eax,[rsp+96]
    cmp [rdx],eax
    jne nav_next
    cmp eax,4
    jne nav_append
    test dword ptr [rdx+1208],2
    jnz nav_next
nav_append:
    mov [r8+r9*4],ecx
    inc r9d
nav_next:
    inc ecx
    add rdx,REG_SIZE
    jmp nav_scan
nav_kind_next:
    cmp dword ptr [rsp+96],4
    jne nav_kind_inc
    mov dword ptr [rsp+96],2
    jmp nav_kind
nav_kind_inc:
    inc dword ptr [rsp+96]
    cmp dword ptr [rsp+96],4
    jb nav_kind
    mov dword ptr [r8+r9*4],-5
    inc r9d
    mov dword ptr [r8+r9*4],-6
    inc r9d
    mov [rip+nav_count],r9d
    xor ecx,ecx
nav_find:
    cmp ecx,r9d
    jae nav_reset
    mov eax,[r8+rcx*4]
    cmp eax,[rip+nav_selected]
    je nav_found
    inc ecx
    jmp nav_find
nav_reset:
    xor ecx,ecx
    mov dword ptr [rip+nav_selected],-1
nav_found:
    mov [rip+nav_pos],ecx
    mov eax,[rip+winh]
    sub eax,303
    jg nav_rows_calc
    mov eax,42
nav_rows_calc:
    xor edx,edx
    mov ecx,42
    div ecx
    test eax,eax
    jnz nav_rows_ok
    inc eax
nav_rows_ok:
    mov [rip+nav_rows],eax
    mov ecx,[rip+nav_pos]
    mov edx,[rip+nav_count]
    sub edx,2
    cmp ecx,edx
    jae nav_fit # tools never scroll device list
    cmp ecx,[rip+nav_first]
    jae nav_scroll_down
    mov [rip+nav_first],ecx
nav_scroll_down:
    mov edx,[rip+nav_first]
    add edx,eax
    cmp ecx,edx
    jb nav_fit
    sub ecx,eax
    inc ecx
    mov [rip+nav_first],ecx
nav_fit:
    mov ecx,[rip+nav_count]
    sub ecx,2
    sub ecx,eax
    jns nav_fit_nonneg
    xor ecx,ecx
nav_fit_nonneg:
    cmp [rip+nav_first],ecx
    jbe nav_build_done
    mov [rip+nav_first],ecx
nav_build_done:
leave
# select by visible index
enter nav_select
    test ecx,ecx
    jns nav_sel_hi
    xor ecx,ecx
nav_sel_hi:
    mov eax,[rip+nav_count]
    dec eax
    cmp ecx,eax
    cmova ecx,eax
    lea rax,[rip+nav_ids]
    mov eax,[rax+rcx*4]
    mov [rip+nav_selected],eax
    cmp eax,-6
    jne 1f
    cmp dword ptr [rip+hud_visible],0
    jne 1f
    call hud_monitor
1:  mov dword ptr [rip+nav_thread_id],-1
    call nav_build
    call app_state_save
    mov eax,1
leave
enter explorer_key
    mov [rsp+96],ecx
    call nav_build
    mov ecx,[rsp+96]
    cmp ecx,'0'
    je nav_home
    cmp ecx,0x24
    je nav_home
    cmp ecx,'1'
    je nav_cpu_key
    cmp ecx,'H'
    je nav_studio_key
    cmp ecx,'S'
    je nav_sensor_key
    cmp ecx,0x26
    je nav_up
    cmp ecx,0x28
    je nav_down
    cmp ecx,9
    je nav_down
    cmp ecx,0x21
    je nav_pgup
    cmp ecx,0x22
    je nav_pgdn
    cmp ecx,'2'
    jb nav_key_no
    cmp ecx,'4'
    ja nav_key_no
    sub ecx,'0'
    mov edx,3
    lea r8,[rip+nav_ids]
nav_key_kind:
    cmp edx,[rip+nav_count]
    jae nav_key_no
    mov eax,[r8+rdx*4]
    test eax,eax
    js nav_key_next
    imul rax,REG_SIZE
    lea r9,[rip+render_registry_records]
    cmp [r9+rax],ecx
    je nav_key_found
nav_key_next:
    inc edx
    jmp nav_key_kind
nav_key_found:
    mov ecx,edx
    jmp nav_key_select
nav_home:
    xor ecx,ecx
    jmp nav_key_select
nav_studio_key:
    mov ecx,[rip+nav_count]
    dec ecx
    jmp nav_key_select
nav_sensor_key:
    mov ecx,[rip+nav_count]
    sub ecx,2
    jmp nav_key_select
nav_cpu_key:
    mov ecx,1
    jmp nav_key_select
nav_up:
    mov ecx,[rip+nav_pos]
    dec ecx
    jmp nav_key_select
nav_down:
    mov ecx,[rip+nav_pos]
    inc ecx
    jmp nav_key_select
nav_pgup:
    mov ecx,[rip+nav_pos]
    sub ecx,[rip+nav_rows]
    jmp nav_key_select
nav_pgdn:
    mov ecx,[rip+nav_pos]
    add ecx,[rip+nav_rows]
nav_key_select:
    call nav_select
    jmp nav_key_done
nav_key_no:
    xor eax,eax
nav_key_done:
leave
enter explorer_click
    # caller passes logical client coordinates
    cmp ecx,20
    jb nav_click_no
    cmp ecx,284
    jae nav_click_matrix
    mov eax,[rip+winh]
    sub eax,175
    cmp edx,eax
    jl nav_click_top
    sub edx,eax
    cmp edx,39
    jb nav_click_sensor
    cmp edx,42
    jb nav_click_no
    cmp edx,81
    jae nav_click_no
    mov ecx,[rip+nav_count]
    dec ecx
    jmp nav_click_select
nav_click_sensor:
    mov ecx,[rip+nav_count]
    sub ecx,2
    jmp nav_click_select
nav_click_top:
    cmp edx,126
    jb nav_click_no
    mov eax,edx
    sub eax,126
    xor edx,edx
    mov ecx,42
    div ecx
    cmp eax,[rip+nav_rows]
    jae nav_click_no
    cmp edx,39
    jae nav_click_no
    add eax,[rip+nav_first]
    mov ecx,[rip+nav_count]
    sub ecx,2
    cmp eax,ecx
    jae nav_click_no
    mov ecx,eax
nav_click_select:
    call nav_select
    jmp nav_click_done
nav_click_matrix:
    # Explicit navigation to independent sensor source from GPU detail header.
    mov eax,[rip+nav_selected]
    test eax,eax
    js 2f
    cmp eax,[rip+render_registry_count]
    jae 2f
    imul eax,REG_SIZE
    lea r8,[rip+render_registry_records]
    cmp dword ptr [r8+rax],4
    jne 2f
    cmp edx,96
    jb 2f
    cmp edx,130
    jae 2f
    mov eax,[rip+winw]
    sub eax,164
    cmp ecx,eax
    jb 2f
    add eax,144
    cmp ecx,eax
    jae 2f
    mov ecx,'S'
    call explorer_key
    jmp nav_click_done
2:  cmp dword ptr [rip+nav_selected],-6
    jne 1f
    call studio_click
    jmp nav_click_done
1:
    cmp dword ptr [rip+nav_selected],-1
    je nav_click_overview
    cmp dword ptr [rip+nav_selected],-2
    jne nav_click_no
    cmp ecx,300
    jb nav_click_no
    cmp dword ptr [rip+nav_matrix_rows],0
    je nav_click_no
    cmp edx,[rip+nav_matrix_top]
    jb nav_click_no
    sub edx,[rip+nav_matrix_top]
    mov eax,edx
    xor edx,edx
    div dword ptr [rip+nav_cellh]
    cmp eax,[rip+nav_matrix_rows]
    jae nav_click_no
    imul eax,8
    mov r8d,eax
    mov eax,ecx
    sub eax,300
    xor edx,edx
    div dword ptr [rip+nav_cellw]
    cmp eax,8
    jae nav_click_no
    add eax,r8d
    cmp eax,[rip+nav_matrix_count]
    jae nav_click_no
    lea rdx,[rip+nav_matrix_ids]
    mov eax,[rdx+rax*4]
    cmp eax,[rip+nav_thread_id]
    jne nav_thread_set
    mov eax,-1
nav_thread_set:
    mov [rip+nav_thread_id],eax
    mov eax,1
    jmp nav_click_done
nav_click_overview:
    # The overview cards route to the same permanent sidebar entries.
    cmp ecx,300
    jb nav_click_no
    mov eax,[rip+winw]
    sub eax,20
    cmp ecx,eax
    jae nav_click_no
    cmp edx,96
    jb nav_click_no
    mov eax,[rip+winh]
    sub eax,48
    cmp edx,eax
    jae nav_click_no
    mov eax,[rip+winh]
    sub eax,168
    mov [rsp+96],ecx
    mov [rsp+104],edx
    xor edx,edx
    mov ecx,3
    div ecx
    lea r8d,[rax+rax*2+24]
    mov edx,[rsp+104]
    sub edx,96
    cmp edx,r8d
    jae nav_click_no
    cmp edx,eax
    jb ov_click_top
    add eax,12
    cmp edx,eax
    jb nav_click_no
    mov ecx,[rsp+96]
    mov r8d,[rip+winw]
    sub r8d,332
    shr r8d,1
    add r8d,300
    cmp ecx,r8d
    jb ov_click_gpu
    add r8d,12
    cmp ecx,r8d
    jb nav_click_no
    shl eax,1
    cmp edx,eax
    jae ov_click_net
    sub eax,12
    cmp edx,eax
    jae nav_click_no
    mov ecx,'2'
    jmp ov_click_key
ov_click_gpu:
    mov ecx,'4'
    jmp ov_click_key
ov_click_net:
    mov ecx,'3'
    jmp ov_click_key
ov_click_top:
    mov eax,[rip+winw]
    sub eax,332
    shr eax,1
    add eax,300
    cmp [rsp+96],eax
    jb ov_click_cpu
    add eax,12
    cmp [rsp+96],eax
    jb nav_click_no
    mov ecx,2
    call nav_select
    jmp nav_click_done
ov_click_cpu:
    mov ecx,'1'
ov_click_key:
    call explorer_key
    jmp nav_click_done
nav_click_no:
    xor eax,eax
nav_click_done:
leave
# Renders sidebar and selected page, no alternate layout.
enter render_explorer
    mov dword ptr [rip+inspect_region_count],0
    call nav_build
    call render_nav
    mov eax,[rip+nav_selected]
    cmp eax,-1
    je shell_overview
    cmp eax,-2
    je shell_cpu
    cmp eax,-3
    je shell_ram
    cmp eax,-4
    je shell_power
    cmp eax,-6
    je shell_studio
    cmp eax,-5
    je shell_sensors
    call render_device
    jmp shell_done
shell_studio:
    call render_studio
    jmp shell_done
shell_sensors:
    call render_sensor_page
    jmp shell_done
shell_overview:
    call render_overview
    jmp shell_done
shell_cpu:
    call render_cpu
    jmp shell_done
shell_ram:
    call render_memory_page
    jmp shell_done
shell_power:
    mov eax,6
shell_full:
    shl eax,6
    lea rdx,[rip+panels]
    add rax,rdx
    mov [rip+panel],rax
    mov dword ptr [rip+card_x],300
    mov dword ptr [rip+cy],96
    mov eax,[rip+winw]
    sub eax,320
    mov [rip+cardw],eax
    mov eax,[rip+winh]
    sub eax,144
    mov [rip+cardh],eax
    call render_panel
shell_done:
leave
enter render_nav
    mov eax,[rip+winh]
    sub eax,144
    R 20,96,264,eax,SURFACE
    F small
    T 30,104,nav_index,MUTED
    cmp dword ptr [rip+render_registry_overflow],0
    je nav_index_ok
    R 24,100,256,24,ORANGE
    T 30,104,nav_reg_limit,INK
nav_index_ok:
    mov dword ptr [rip+nav_i],0
nav_draw_loop:
    mov eax,[rip+nav_i]
    cmp eax,[rip+nav_rows]
    jae nav_draw_tools
    add eax,[rip+nav_first]
    mov ecx,[rip+nav_count]
    sub ecx,2
    cmp eax,ecx
    jae nav_draw_jump_tools
    mov ecx,[rip+nav_i]
    imul ecx,42
    add ecx,126
    jmp nav_draw_at
nav_draw_jump_tools:
    mov eax,[rip+nav_rows]
    mov [rip+nav_i],eax
nav_draw_tools:
    sub eax,[rip+nav_rows]
    cmp eax,2
    jae nav_draw_end
    imul ecx,eax,42
    add ecx,[rip+winh]
    sub ecx,175
    add eax,[rip+nav_count]
    sub eax,2
nav_draw_at:
    mov [rip+nav_y],ecx
    lea rdx,[rip+nav_ids]
    mov eax,[rdx+rax*4]
    mov [rip+nav_id],eax
    mov eax,[rip+nav_id]
    mov dword ptr [rip+nav_value],-1
    lea rdx,[rip+nav_overview]
    mov ecx,WHITE
    cmp eax,-1
    je nav_row_meta
    lea rdx,[rip+nav_cpu]
    mov ecx,LIME
    mov r8d,[rip+render_values]
    cmp eax,-2
    je nav_row_pct
    lea rdx,[rip+nav_ram]
    mov ecx,CYAN
    mov r8d,[rip+render_values+4]
    cmp eax,-3
    je nav_row_pct
    lea rdx,[rip+nav_power]
    mov ecx,YELLOW
    mov r8d,[rip+render_values+24]
    cmp eax,-4
    je nav_row_pct
    lea rdx,[rip+nav_sensors]
    mov ecx,YELLOW
    cmp eax,-5
    je nav_row_meta
    lea rdx,[rip+nav_studio]
    mov ecx,WHITE
    cmp eax,-6
    je nav_row_meta
    imul rax,REG_SIZE
    lea rdx,[rip+render_registry_records]
    add rdx,rax
    mov r8d,[rdx+4]
    mov eax,[rdx]
    cmp eax,4
    je nav_row_name
    # Both I/O channels must be known before displaying their sum.
    mov r9d,[rdx+8]
    test r8d,r8d
    js nav_rate_missing
    test r9d,r9d
    js nav_rate_missing
    add r8d,r9d
    jno nav_row_name
    mov r8d,0x7fffffff
    jmp nav_row_name
nav_rate_missing:
    mov r8d,-1
nav_row_name:
    add rdx,1104
    mov ecx,PINK
    cmp eax,4
    je nav_row_pct
    mov ecx,BLUE
    cmp eax,3
    je nav_row_rate
    mov ecx,ORANGE
nav_row_rate:
    mov dword ptr [rip+rateflag],1
    jmp nav_row_val
nav_row_pct:
    mov dword ptr [rip+rateflag],0
nav_row_val:
    mov [rip+nav_value],r8d
nav_row_meta:
    mov [rip+nav_name],rdx
    mov [rip+explorer_accent],ecx
    mov eax,SURFACE
    mov edx,[rip+nav_id]
    cmp edx,[rip+nav_selected]
    mov r8d,GRID
    cmove eax,r8d
    R 24,[rip+nav_y],256,39,eax
    R 24,[rip+nav_y],4,39,[rip+explorer_accent]
    F small
    mov r9d,WHITE
    mov eax,[rip+nav_id]
    cmp eax,[rip+nav_selected]
    mov eax,WHITE
    cmove r9d,eax
    mov ecx,34
    mov edx,[rip+nav_y]
    add edx,4
    mov r8,[rip+nav_name]
    mov qword ptr [rsp+32],29
    call text_clipped
    cmp dword ptr [rip+nav_id],-1
    je nav_row_next
    cmp dword ptr [rip+nav_id],-5
    je nav_row_next
    cmp dword ptr [rip+nav_id],-6
    je nav_row_next
    mov eax,[rip+nav_value]
    mov edx,[rip+rateflag]
    call format_value_raw
    cmp dword ptr [rip+rateflag],1
    jne nav_value_color
    # Explicitly mark aggregate as RX+TX or R+W in sidebar.
    lea rcx,[rip+valbuf]
    call lstrlenA
    lea rdx,[rip+valbuf]
    mov dword ptr [rdx+rax],0x4d555320 # " SUM"
    mov byte ptr [rdx+rax+4],0
nav_value_color:
    mov r9d,[rip+explorer_accent]
    mov eax,[rip+nav_id]
    cmp eax,[rip+nav_selected]
    mov eax,WHITE
    cmove r9d,eax
    mov ecx,34
    mov edx,[rip+nav_y]
    add edx,20
    lea r8,[rip+valbuf]
    call draw_text
nav_row_next:
    inc dword ptr [rip+nav_i]
    jmp nav_draw_loop
nav_draw_end:
    F small
    mov edx,[rip+winh]
    sub edx,83
    lea r8,[rip+ac_unknown]
    cmp dword ptr [rip+render_ac],1
    jne nav_ac_off
    lea r8,[rip+ac_online]
    jmp nav_ac_draw
nav_ac_off:
    cmp dword ptr [rip+render_ac],0
    jne nav_ac_draw
    lea r8,[rip+ac_offline]
nav_ac_draw:
    mov ecx,30
    mov r9d,MUTED
    call draw_text
    mov edx,[rip+winh]
    sub edx,64
    T 30,edx,nav_scroll,MUTED
leave
# Overview uses one persistent shell and 5 panels; GPU and VRAM combined.
enter render_overview
    mov eax,[rip+winw]
    sub eax,332
    shr eax,1
    mov [rip+nav_w],eax
    mov eax,[rip+winh]
    sub eax,168
    xor edx,edx
    mov ecx,3
    div ecx
    mov [rip+nav_h],eax
    mov dword ptr [rip+nav_i],0
ov_loop:
    mov eax,[rip+nav_i]
    shl eax,6
    lea rdx,[rip+panels]
    add rax,rdx
    mov [rip+panel],rax
    mov eax,[rip+nav_w]
    mov [rip+cardw],eax
    mov eax,[rip+nav_h]
    mov [rip+cardh],eax
    mov dword ptr [rip+card_x],300
    mov dword ptr [rip+cy],96
    mov eax,[rip+nav_i]
    cmp eax,0
    je ov_top_cpu
    cmp eax,1
    je ov_top_ram
    mov eax,[rip+nav_h]
    add eax,12
    add [rip+cy],eax
    cmp dword ptr [rip+nav_i],2
    jne ov_io
    add [rip+cardh],eax
    jmp ov_render
ov_io:
    cmp dword ptr [rip+nav_i],3
    je ov_right
    add [rip+cy],eax
    jmp ov_right
ov_top_cpu:
    jmp ov_render
ov_top_ram:
ov_right:
    mov eax,[rip+nav_w]
    add eax,12
    add [rip+card_x],eax
    mov eax,[rip+winw]
    sub eax,320
    sub eax,[rip+nav_w]
    sub eax,12
    mov [rip+cardw],eax
ov_render:
    call render_panel
    inc dword ptr [rip+nav_i]
    cmp dword ptr [rip+nav_i],5
    jb ov_loop
leave
# CPU natural ordering: numeric group and logical index packed into one key.
# rcx points to group,index. Returns sort key (invalid sorts last).
core_sort_key:
    xor eax,eax
    xor edx,edx
    xor r8d,r8d
sort_group:
    movzx r9d,byte ptr [rcx]
    inc rcx
    cmp r9b,','
    je sort_proc
    sub r9d,'0'
    cmp r9d,9
    ja sort_bad
    imul eax,10
    add eax,r9d
    inc r8d
    cmp r8d,5
    jb sort_group
    jmp sort_bad
sort_proc:
    shl eax,16
    xor r8d,r8d
sort_number:
    movzx r9d,byte ptr [rcx]
    inc rcx
    test r9d,r9d
    jz sort_done
    sub r9d,'0'
    cmp r9d,9
    ja sort_bad
    imul edx,10
    add edx,r9d
    inc r8d
    cmp r8d,5
    jb sort_number
sort_bad:
    mov eax,-1
    ret
sort_done:
    or eax,edx
    ret
enter build_matrix
    mov dword ptr [rip+nav_matrix_count],0
    mov dword ptr [rsp+96],0
matrix_scan:
    mov eax,[rsp+96]
    cmp eax,[rip+render_registry_count]
    jae matrix_done
    cmp eax,REG_CAP
    jae matrix_done
    imul rax,REG_SIZE
    lea rcx,[rip+render_registry_records]
    add rcx,rax
    cmp dword ptr [rcx],1
    jne matrix_next
    add rcx,16
    call core_sort_key
    lea r8,[rip+nav_matrix_keys]
    lea r9,[rip+nav_matrix_ids]
    mov ecx,[rip+nav_matrix_count]
    cmp ecx,64
    jae matrix_done
matrix_insert:
    test ecx,ecx
    jz matrix_store
    cmp eax,[r8+rcx*4-4]
    jae matrix_store
    mov edx,[r8+rcx*4-4]
    mov [r8+rcx*4],edx
    mov edx,[r9+rcx*4-4]
    mov [r9+rcx*4],edx
    dec ecx
    jmp matrix_insert
matrix_store:
    mov [r8+rcx*4],eax
    mov edx,[rsp+96]
    mov [r9+rcx*4],edx
    inc dword ptr [rip+nav_matrix_count]
matrix_next:
    inc dword ptr [rsp+96]
    jmp matrix_scan
matrix_done:
leave
enter render_cpu
    call build_matrix
    mov eax,[rip+winw]
    sub eax,320
    mov [rip+nav_w],eax
    R 300,96,[rip+nav_w],34,SURFACE
    R 300,96,3,34,LIME
    F medium
    T 312,102,nav_cpu_title,LIME
    F small
    mov ecx,312
    mov edx,139
    lea r8,[rip+cpu_name]
    mov r9d,WHITE
    mov eax,[rip+nav_w]
    sub eax,24
    shr eax,3
    mov [rsp+32],rax
    call text_clipped
    lea rcx,[rip+valbuf]
    lea rdx,[rip+nav_cpu_count]
    mov r8d,[rip+render_core_count]
    mov r9d,[rip+nav_core_total]
    call wsprintfA
    T 312,159,valbuf,MUTED
    call render_topology
    # CPU total / selected logical processor uses same chart primitive.
    mov eax,[rip+winh]
    sub eax,500
    cmp dword ptr [rip+nav_matrix_count],32
    ja cpu_chart_size
    sub eax,40
cpu_chart_size:
    cmp dword ptr [rip+winw],1450
    jb 1f
    mov ecx,340
    cmp eax,ecx
    cmovg eax,ecx
1:  mov [rip+explorer_height],eax
    mov dword ptr [rip+explorer_y],242
    mov dword ptr [rip+explorer_category],1
    mov dword ptr [rip+explorer_channel],0
    mov dword ptr [rip+explorer_accent],LIME
    mov eax,[rip+nav_thread_id]
    test eax,eax
    js cpu_total_chart
    imul rax,REG_SIZE
    lea rdx,[rip+render_registry_records]
    add rax,rdx
    mov [rip+explorer_record],rax
    mov dword ptr [rip+plot_x],300
    mov eax,[rip+nav_w]
    mov [rip+plot_w],eax
    call render_explorer_plot
    F small
    mov rax,[rip+explorer_record]
    lea r9,[rax+16]
    lea rcx,[rip+valbuf]
    lea rdx,[rip+nav_core_fmt]
    mov r8,r9
    call wsprintfA
    T 620,159,valbuf,LIME
    jmp cpu_matrix
cpu_total_chart:
    # dedicated aggregate graph card. use same generic panel.
    lea rax,[rip+panels]
    mov [rip+panel],rax
    mov dword ptr [rip+card_x],300
    mov dword ptr [rip+cy],242
    mov eax,[rip+nav_w]
    mov [rip+cardw],eax
    mov eax,[rip+explorer_height]
    mov [rip+cardh],eax
    call render_panel
cpu_matrix:
    mov eax,[rip+explorer_height]
    add eax,254
    mov [rip+nav_y],eax
    F small
    T 300,[rip+nav_y],nav_cpu_hint,MUTED
    add dword ptr [rip+nav_y],22
    mov eax,[rip+nav_y]
    mov [rip+nav_matrix_top],eax
    mov eax,[rip+nav_w]
    shr eax,3
    mov [rip+nav_cellw],eax
    mov eax,[rip+nav_matrix_count]
    add eax,7
    shr eax,3
    mov [rip+nav_matrix_rows],eax
    test eax,eax
    jz cpu_matrix_done
    mov ecx,eax
    mov eax,[rip+winh]
    sub eax,[rip+nav_matrix_top]
    sub eax,48
    xor edx,edx
    div ecx
    mov [rip+nav_cellh],eax
    mov dword ptr [rip+nav_i],0
cpu_tile:
    mov eax,[rip+nav_i]
    cmp eax,[rip+nav_matrix_count]
    jae cpu_matrix_done
    lea rdx,[rip+nav_matrix_ids]
    mov ecx,[rdx+rax*4]
    mov [rip+nav_id],ecx
    imul rcx,REG_SIZE
    lea rdx,[rip+render_registry_records]
    add rcx,rdx
    mov [rip+nav_rec],rcx
    mov ecx,eax
    and ecx,7
    imul ecx,[rip+nav_cellw]
    add ecx,300
    mov [rip+nav_x],ecx
    shr eax,3
    imul eax,[rip+nav_cellh]
    add eax,[rip+nav_matrix_top]
    mov [rip+nav_y],eax
    mov r8d,[rip+nav_cellw]
    sub r8d,4
    mov r9d,[rip+nav_cellh]
    sub r9d,4
    mov edx,[rip+nav_y]
    mov ecx,[rip+nav_x]
    mov eax,[rip+nav_id]
    cmp eax,[rip+nav_thread_id]
    mov eax,SURFACE
    mov r10d,GRID
    cmove eax,r10d
    mov [rsp+32],rax
    call rect
    # visual utilization bar, missing is no fill
    mov rax,[rip+nav_rec]
    mov eax,[rax+4]
    test eax,eax
    js cpu_tile_text
    imul eax,[rip+nav_cellw]
    xor edx,edx
    mov ecx,100
    div ecx
    mov ecx,[rip+nav_cellw]
    sub ecx,4
    cmp eax,ecx
    cmova eax,ecx
    mov r8d,eax
    mov r9d,[rip+nav_cellh]
    sub r9d,4
    mov ecx,[rip+nav_x]
    mov edx,[rip+nav_y]
    mov qword ptr [rsp+32],0x00283b27
    call rect
cpu_tile_text:
    # Single line at dense 64-thread size; value on next line when space permits.
    mov rax,[rip+nav_rec]
    lea r8,[rax+16]
    mov ecx,[rip+nav_x]
    add ecx,4
    mov edx,[rip+nav_y]
    add edx,2
    mov r9d,WHITE
    call draw_text
    cmp dword ptr [rip+nav_cellh],34
    jb cpu_tile_inline
    mov rax,[rip+nav_rec]
    mov eax,[rax+4]
    xor edx,edx
    call format_value_raw
    mov ecx,[rip+nav_x]
    add ecx,4
    mov edx,[rip+nav_y]
    add edx,17
    lea r8,[rip+valbuf]
    mov r9d,LIME
    call draw_text
    jmp cpu_tile_short
cpu_tile_inline:
    mov rax,[rip+nav_rec]
    mov eax,[rax+4]
    xor edx,edx
    call format_value_raw
    mov ecx,[rip+nav_x]
    add ecx,42
    mov edx,[rip+nav_y]
    add edx,2
    lea r8,[rip+valbuf]
    mov r9d,LIME
    call draw_text
cpu_tile_short:
    cmp dword ptr [rip+nav_cellh],50
    jb cpu_tile_next
    mov eax,[rip+nav_x]
    add eax,4
    mov [rip+gx],eax
    mov eax,[rip+nav_y]
    add eax,35
    mov [rip+gy],eax
    mov eax,[rip+nav_cellw]
    sub eax,12
    mov [rip+gw],eax
    mov eax,[rip+nav_cellh]
    sub eax,43
    mov [rip+gh],eax
    R [rip+gx],[rip+gy],[rip+gw],[rip+gh],BG
    mov dword ptr [rip+scale],100
    mov dword ptr [rip+area_enabled],0
    mov rcx,[rip+nav_rec]
    add rcx,112
    mov edx,LIME
    call graph_series_ptr
    mov dword ptr [rip+area_enabled],1
cpu_tile_next:
    inc dword ptr [rip+nav_i]
    jmp cpu_tile
cpu_matrix_done:
leave
enter render_device
    mov eax,[rip+nav_selected]
    imul rax,REG_SIZE
    lea rdx,[rip+render_registry_records]
    add rax,rdx
    mov [rip+explorer_record],rax
    mov ecx,[rax]
    mov [rip+explorer_category],ecx
    lea rdx,[rip+explorer_colors]
    mov eax,[rdx+rcx*4-4]
    mov [rip+explorer_accent],eax
    mov eax,[rip+winw]
    sub eax,320
    mov [rip+nav_w],eax
    R 300,96,[rip+nav_w],34,SURFACE
    R 300,96,3,34,[rip+explorer_accent]
    F medium
    mov ecx,[rip+explorer_category]
    lea rax,[rip+explorer_titles]
    mov r8,[rax+rcx*8-8]
    mov ecx,312
    mov edx,102
    mov r9d,[rip+explorer_accent]
    call draw_text
    cmp dword ptr [rip+explorer_category],4
    jne 1f
    mov eax,[rip+winw]
    sub eax,164
    R eax,98,142,30,SURFACE
    F small
    mov ecx,[rip+winw]
    sub ecx,154
    T ecx,105,gpu_sensor_link,PINK
1:  F small
    mov rax,[rip+explorer_record]
    lea r8,[rax+1104]
    mov ecx,312
    mov edx,140
    mov r9d,WHITE
    mov eax,[rip+nav_w]
    sub eax,24
    shr eax,3
    mov [rsp+32],rax
    call text_clipped
    mov rax,[rip+explorer_record]
    lea r8,[rip+exp_seen]
    cmp dword ptr [rax+12],0
    jne dev_state
    lea r8,[rip+exp_missing]
dev_state:
    mov ecx,312
    mov edx,160
    mov r9d,MUTED
    call draw_text
    cmp dword ptr [rip+explorer_category],4
    jne dev_plots
    mov rax,[rip+explorer_record]
    mov eax,[rax+1200]
    test eax,eax
    jle dev_shared
    call format_capacity
    lea rcx,[rip+capacity_text]
    lea rdx,[rip+str_fmt]
    lea r8,[rip+valbuf]
    call wsprintfA
    mov rax,[rip+explorer_record]
    mov eax,[rax+8]
    call format_capacity
    lea rcx,[rip+axisbuf]
    lea rdx,[rip+capacity_pair_fmt]
    lea r8,[rip+valbuf]
    lea r9,[rip+capacity_text]
    call wsprintfA
    T 530,160,axisbuf,WHITE
dev_shared:
    # Shared usage is a distinct counter; not added to dedicated VRAM.
    mov eax,[rip+nav_selected]
    shl eax,5
    lea rdx,[rip+render_instrument]
    mov eax,[rdx+rax+24]
    call format_capacity
    lea rcx,[rip+axisbuf]
    lea rdx,[rip+shared_gpu_fmt]
    lea r8,[rip+valbuf]
    call wsprintfA
    T 780,160,axisbuf,MUTED
dev_plots:
    call render_device_summary
    mov dword ptr [rip+explorer_channel],0
    mov dword ptr [rip+explorer_y],268
    cmp dword ptr [rip+explorer_category],4
    jne 1f
    cmp dword ptr [rip+engine_columns],3
    jne 1f
    mov dword ptr [rip+explorer_y],288
1:  mov dword ptr [rip+plot_x],300
    mov eax,[rip+nav_w]
    mov [rip+plot_w],eax
    mov dword ptr [rip+plot_split],0
    # Wide views compare both traces on the same horizontal time axis.
    cmp dword ptr [rip+winw],1450
    jb dev_stack
    mov dword ptr [rip+plot_split],1
    sub eax,12
    shr eax,1
    mov [rip+plot_w],eax
    mov eax,[rip+winh]
    sub eax,[rip+explorer_y]
    sub eax,48
    jmp dev_height
 dev_stack:
    mov eax,[rip+winh]
    sub eax,[rip+explorer_y]
    sub eax,60
    shr eax,1
 dev_height:
    mov [rip+explorer_height],eax
    call render_explorer_plot
    mov dword ptr [rip+explorer_channel],1
    cmp dword ptr [rip+plot_split],0
    je dev_second_stack
    mov eax,[rip+plot_w]
    add eax,12
    add [rip+plot_x],eax
    jmp dev_second
 dev_second_stack:
    mov eax,[rip+explorer_height]
    add eax,12
    add [rip+explorer_y],eax
 dev_second:
    call render_explorer_plot
leave
enter render_explorer_plot
    mov qword ptr [rip+inspect_pair_ptr],0
    mov dword ptr [rip+inspect_enabled],1
    mov ecx,[rip+plot_x]
    mov edx,[rip+explorer_y]
    mov r8d,[rip+plot_w]
    mov r9d,[rip+explorer_height]
    mov qword ptr [rsp+32],SURFACE
    call rect
    F small
    mov dword ptr [rip+area_enabled],1
    mov eax,[rip+explorer_category]
    dec eax
    shl eax,1
    add eax,[rip+explorer_channel]
    lea rdx,[rip+explorer_plot_labels]
    mov r8,[rdx+rax*8]
    mov ecx,[rip+plot_x]
    add ecx,12
    mov edx,[rip+explorer_y]
    add edx,10
    mov r9d,[rip+explorer_accent]
    cmp dword ptr [rip+explorer_channel],0
    je 91f
    cmp dword ptr [rip+explorer_category],2
    jne 92f
    mov r9d,YELLOW
    jmp 91f
92: cmp dword ptr [rip+explorer_category],3
    jne 91f
    mov r9d,PURPLE
91: call draw_text
    mov rax,[rip+explorer_record]
    mov ecx,[rip+explorer_channel]
    mov eax,[rax+rcx*4+4]
    mov edx,1
    cmp dword ptr [rip+explorer_category],1
    je exp_plot_pct
    cmp dword ptr [rip+explorer_category],4
    jne exp_plot_format
    cmp dword ptr [rip+explorer_channel],0
    je exp_plot_pct
    mov edx,2
    jmp exp_plot_format
exp_plot_pct:
    xor edx,edx
exp_plot_format:
    mov [rip+rateflag],edx
    call format_value_raw
    mov rcx,[rip+font_big]
    call select_font
    mov ecx,[rip+plot_x]
    add ecx,12
    mov edx,[rip+explorer_y]
    add edx,28
    lea r8,[rip+valbuf]
    mov r9d,[rip+explorer_accent]
    cmp dword ptr [rip+explorer_channel],0
    je 91f
    cmp dword ptr [rip+explorer_category],2
    jne 92f
    mov r9d,YELLOW
    jmp 91f
92: cmp dword ptr [rip+explorer_category],3
    jne 91f
    mov r9d,PURPLE
91: call draw_text
    mov eax,[rip+plot_x]
    add eax,114
    mov [rip+gx],eax
    mov eax,[rip+explorer_y]
    add eax,84
    mov [rip+gy],eax
    mov eax,[rip+plot_w]
    sub eax,128
    mov [rip+gw],eax
    mov eax,[rip+explorer_height]
    sub eax,114
    mov [rip+gh],eax
    mov ecx,[rip+gx]
    mov edx,[rip+gy]
    mov r8d,[rip+gw]
    mov r9d,[rip+gh]
    mov qword ptr [rsp+32],BG
    call rect
    mov rax,[rip+explorer_record]
    mov ecx,[rip+explorer_channel]
    imul ecx,480
    lea rax,[rax+rcx+112]
    mov [rip+explorer_history],rax
    call render_plot_stats
    mov dword ptr [rip+scale],100
    cmp dword ptr [rip+rateflag],0
    je exp_plot_grid
    mov dword ptr [rip+scale],64
    mov rcx,[rip+explorer_history]
    call find_scale_ptr
    cmp dword ptr [rip+rateflag],2
    jne exp_plot_round
    mov rax,[rip+explorer_record]
    mov eax,[rax+1200]
    cmp eax,[rip+scale]
    jle exp_plot_grid
    mov [rip+scale],eax
    jmp exp_plot_grid
exp_plot_round:
    mov eax,[rip+scale]
    dec eax
    bsr ecx,eax
    cmp ecx,30
    jae exp_plot_grid
    inc ecx
    mov eax,1
    shl eax,cl
    mov [rip+scale],eax
exp_plot_grid:
    mov rcx,[rip+font_small]
    call select_font
    mov dword ptr [rip+grid_i],0
exp_plot_h:
    mov eax,[rip+gh]
    dec eax
    imul eax,[rip+grid_i]
    shr eax,2
    add eax,[rip+gy]
    mov [rip+grid_y],eax
    mov ecx,[rip+gx]
    mov edx,eax
    mov r8d,[rip+gw]
    mov r9d,1
    mov qword ptr [rsp+32],GRID
    call rect
    mov eax,4
    sub eax,[rip+grid_i]
    mov ecx,[rip+scale]
    mul rcx
    shr rax,2
    mov r8d,eax
    mov eax,r8d
    cmp dword ptr [rip+rateflag],0
    je detail_axis_percent
    cmp dword ptr [rip+rateflag],2
    je detail_axis_capacity
    mov edx,1
    call format_value_raw
    jmp detail_axis_draw
 detail_axis_capacity:
    call format_capacity
    jmp detail_axis_draw
 detail_axis_percent:
    xor edx,edx
    call format_value_raw
 detail_axis_draw:
    mov ecx,[rip+plot_x]
    add ecx,12
    mov edx,[rip+grid_y]
    sub edx,7
    lea r8,[rip+valbuf]
    mov r9d,MUTED
    call draw_text
    inc dword ptr [rip+grid_i]
    cmp dword ptr [rip+grid_i],5
    jb exp_plot_h
    mov dword ptr [rip+grid_i],0
exp_plot_v:
    mov eax,[rip+gw]
    dec eax
    imul eax,[rip+grid_i]
    shr eax,2
    add eax,[rip+gx]
    mov ecx,eax
    mov edx,[rip+gy]
    mov r8d,1
    mov r9d,[rip+gh]
    mov qword ptr [rsp+32],GRID
    call rect
    inc dword ptr [rip+grid_i]
    cmp dword ptr [rip+grid_i],5
    jb exp_plot_v
    mov rcx,[rip+explorer_history]
    mov edx,[rip+explorer_accent]
    cmp dword ptr [rip+explorer_channel],0
    je plot_line_color
    cmp dword ptr [rip+explorer_category],2
    jne plot_line_net
    mov edx,YELLOW
    jmp plot_line_color
plot_line_net:
    cmp dword ptr [rip+explorer_category],3
    jne plot_line_color
    mov edx,PURPLE
plot_line_color:
    call graph_series_ptr
    mov ecx,[rip+gx]
    mov edx,[rip+gy]
    add edx,[rip+gh]
    add edx,6
    lea r8,[rip+exp_time]
    mov r9d,MUTED
    call draw_text
    mov ecx,[rip+plot_x]
    add ecx,[rip+plot_w]
    sub ecx,50
    mov edx,[rip+gy]
    add edx,[rip+gh]
    add edx,6
    lea r8,[rip+exp_now]
    mov r9d,MUTED
    call draw_text
leave

# Second series inside the same overview GPU card, separate scale and units.
enter gpu_overview_extra
    F small
    mov edx,[rip+gy]
    add edx,[rip+gh]
    add edx,3
    T [rip+gx],edx,gpu_overview_load_axis,MUTED
    mov eax,[rip+gy]
    add eax,[rip+gh]
    add eax,22
    mov [rip+gy],eax
    sub dword ptr [rip+gx],40
    add dword ptr [rip+gw],40
    F medium
    mov ecx,8
    mov edx,2
    call format_value
    mov ecx,[rip+gx]
    mov edx,[rip+gy]
    lea r8,[rip+valbuf]
    mov r9d,PINK
    call draw_text
    F small
    mov ecx,[rip+gx]
    add ecx,130
    mov edx,[rip+gy]
    add edx,4
    T ecx,edx,gpu_overview_mem_label,MUTED
    add dword ptr [rip+gy],27
    mov eax,[rip+cy]
    add eax,[rip+cardh]
    sub eax,[rip+gy]
    sub eax,25
    mov [rip+gh],eax
    R [rip+gx],[rip+gy],[rip+gw],[rip+gh],BG
    mov dword ptr [rip+grid_i],0
ov_vram_grid:
    mov eax,[rip+gh]
    dec eax
    imul eax,[rip+grid_i]
    shr eax,2
    add eax,[rip+gy]
    R [rip+gx],eax,[rip+gw],1,GRID
    inc dword ptr [rip+grid_i]
    cmp dword ptr [rip+grid_i],5
    jb ov_vram_grid
    mov dword ptr [rip+scale],64
    mov ecx,8
    call find_scale
    # Use aggregate known hardware capacity only if all observed physical adapters have known capacities.
    lea rdx,[rip+render_registry_records]
    mov ecx,[rip+render_registry_count]
    xor r8d,r8d
ov_capacity_loop:
    test ecx,ecx
    jz ov_capacity_done
    cmp dword ptr [rdx],4
    jne ov_capacity_next
    test dword ptr [rdx+1208],2
    jnz ov_capacity_next
    cmp dword ptr [rdx+12],0
    je ov_capacity_next
    mov eax,[rdx+1200]
    test eax,eax
    js ov_capacity_unknown
    add r8,rax
ov_capacity_next:
    add rdx,REG_SIZE
    dec ecx
    jmp ov_capacity_loop
ov_capacity_unknown:
    xor r8d,r8d
ov_capacity_done:
    cmp r8,0x7fffffff
    ja ov_capacity_scale
    cmp r8d,[rip+scale]
    jbe ov_capacity_scale
    mov [rip+scale],r8d
ov_capacity_scale:
    mov dword ptr [rip+area_enabled],1
    mov dword ptr [rip+rateflag],2
    mov qword ptr [rip+inspect_pair_ptr],0
    mov dword ptr [rip+inspect_enabled],1
    mov ecx,8
    mov edx,PINK
    call graph_series
    mov eax,[rip+scale]
    call format_capacity
    lea rcx,[rip+axisbuf]
    lea rdx,[rip+capacity_axis_fmt]
    lea r8,[rip+valbuf]
    call wsprintfA
    mov edx,[rip+gy]
    add edx,[rip+gh]
    add edx,5
    T [rip+gx],edx,axisbuf,MUTED
leave

# Capacity in MiB or one-decimal GiB (unsigned valid values; -1 unavailable).
enter format_capacity
    test eax,eax
    js capacity_na
    cmp eax,1024
    jb capacity_mib
    mov r8d,eax
    shr r8d,10
    and eax,1023
    imul eax,10
    shr eax,10
    mov r9d,eax
    lea rcx,[rip+valbuf]
    lea rdx,[rip+fmt_gib]
    call wsprintfA
    jmp capacity_done
capacity_mib:
    mov r8d,eax
    lea rcx,[rip+valbuf]
    lea rdx,[rip+fmt_vram]
    call wsprintfA
    jmp capacity_done
capacity_na:
    mov dword ptr [rip+valbuf],0x00412f4e
capacity_done:
leave

# CPU metadata rows; never infer SMT capability from model names.
enter render_topology
    # Four modular metadata blocks. Same height on compact and wide screens.
    mov eax,[rip+nav_w]
    shr eax,2
    mov [rip+summary_stride],eax
    mov dword ptr [rip+summary_i],0
1:  mov eax,[rip+summary_i]
    imul eax,[rip+summary_stride]
    add eax,300
    mov [rip+summary_x],eax
    mov eax,[rip+summary_stride]
    sub eax,8
    R [rip+summary_x],178,eax,58,SURFACE
    R [rip+summary_x],178,3,58,LIME
    inc dword ptr [rip+summary_i]
    cmp dword ptr [rip+summary_i],4
    jb 1b
    F small
    T 310,181,topo_core_label,MUTED
    cmp dword ptr [rip+topo_valid],1
    jne topo_tiles_unknown
    lea rcx,[rip+valbuf]
    lea rdx,[rip+topo_pair_fmt]
    mov r8d,[rip+topo_cores]
    mov r9d,[rip+nav_core_total]
    call wsprintfA
    F medium
    T 310,197,valbuf,LIME
    F small
    lea r8,[rip+topo_smt_inactive]
    cmp dword ptr [rip+topo_smt],0
    je 2f
    lea r8,[rip+topo_smt_active]
2:  mov ecx,310
    mov edx,219
    mov r9d,MUTED
    call draw_text
    # Cache block, each level in its own row.
    mov eax,[rip+summary_stride]
    add eax,310
    mov [rip+summary_x],eax
    mov dword ptr [rip+summary_i],0
3:  mov ecx,[rip+summary_i]
    lea rax,[rip+topo_cache_kib]
    mov eax,[rax+rcx*4]
    test eax,eax
    jz topo_cache_na
    lea rdx,[rip+topo_cache_line]
    lea rcx,[rip+valbuf]
    mov r8d,[rip+summary_i]
    inc r8d
    mov r9d,eax
    call wsprintfA
    jmp topo_cache_draw
topo_cache_na:
    lea rcx,[rip+valbuf]
    lea rdx,[rip+topo_cache_na_line]
    mov r8d,[rip+summary_i]
    inc r8d
    call wsprintfA
topo_cache_draw:
    mov edx,[rip+summary_i]
    imul edx,17
    add edx,182
    T [rip+summary_x],edx,valbuf,WHITE
    inc dword ptr [rip+summary_i]
    cmp dword ptr [rip+summary_i],3
    jb 3b
    mov eax,[rip+summary_stride]
    imul eax,2
    add eax,310
    mov [rip+summary_x],eax
    lea rcx,[rip+valbuf]
    lea rdx,[rip+topo_socket_line]
    mov r8d,[rip+topo_packages]
    call wsprintfA
    T [rip+summary_x],182,valbuf,WHITE
    lea rcx,[rip+valbuf]
    lea rdx,[rip+topo_numa_line]
    mov r8d,[rip+topo_numa_count]
    call wsprintfA
    T [rip+summary_x],199,valbuf,WHITE
    lea rcx,[rip+valbuf]
    lea rdx,[rip+topo_group_line]
    mov r8d,[rip+topo_groups]
    call wsprintfA
    T [rip+summary_x],216,valbuf,WHITE
    jmp topo_tiles_clock
topo_tiles_unknown:
    T 310,201,topo_unknown_short,MUTED
    mov eax,[rip+summary_stride]
    add eax,310
    T eax,182,topo_unknown_short,MUTED
    mov eax,[rip+summary_stride]
    imul eax,2
    add eax,310
    T eax,182,topo_unknown_short,MUTED
topo_tiles_clock:
    mov eax,[rip+summary_stride]
    imul eax,3
    add eax,310
    mov [rip+summary_x],eax
    T [rip+summary_x],181,topo_clock_label,MUTED
    mov eax,[rip+render_cpu_mhz]
    test eax,eax
    jle topo_clock_na
    mov r8d,eax
    lea rcx,[rip+valbuf]
    lea rdx,[rip+topo_clock_line]
    call wsprintfA
    F medium
    T [rip+summary_x],197,valbuf,LIME
    jmp topo_clock_max
topo_clock_na:
    T [rip+summary_x],199,topo_freq_na,MUTED
topo_clock_max:
    F small
    mov eax,[rip+render_cpu_max_mhz]
    test eax,eax
    jle topo_clock_max_na
    mov r8d,eax
    lea rcx,[rip+valbuf]
    lea rdx,[rip+topo_clock_max_line]
    call wsprintfA
    T [rip+summary_x],219,valbuf,MUTED
    jmp topo_clock_done
topo_clock_max_na:
    T [rip+summary_x],219,topo_clock_max_na_text,MUTED
topo_clock_done:
    # Uptime is separate from topology, keep alongside counters.
    mov eax,[rip+render_uptime_min]
    test eax,eax
    js 4f
    xor edx,edx
    mov ecx,60
    div ecx
    mov r8d,eax
    mov r9d,edx
    lea rcx,[rip+valbuf]
    lea rdx,[rip+topo_up_line]
    call wsprintfA
    mov ecx,[rip+winw]
    sub ecx,220
    T ecx,159,valbuf,MUTED
4:  leave

# Dedicated memory page: chart, capacity bar, and six measured metrics.
enter render_memory_page
    lea rax,[rip+panels+64]
    mov [rip+panel],rax
    mov dword ptr [rip+card_x],300
    mov dword ptr [rip+cy],96
    mov eax,[rip+winw]
    sub eax,320
    mov [rip+cardw],eax
    mov [rip+mem_page_w],eax
    mov eax,[rip+winh]
    sub eax,144
    shr eax,1
    cmp dword ptr [rip+winw],1450
    jb 1f
    mov ecx,360
    cmp eax,ecx
    cmovg eax,ecx
1:  mov [rip+cardh],eax
    add eax,108
    mov [rip+mem_page_y],eax
    call render_panel
    mov eax,[rip+winh]
    sub eax,[rip+mem_page_y]
    sub eax,48
    R 300,[rip+mem_page_y],[rip+mem_page_w],eax,SURFACE
    F small
    mov edx,[rip+mem_page_y]
    add edx,10
    T 312,edx,mem_capacity_title,CYAN
    mov eax,[rip+render_mem_extra+32]
    call format_capacity
    lea rcx,[rip+axisbuf]
    lea rdx,[rip+mem_peak_fmt]
    lea r8,[rip+valbuf]
    call wsprintfA
    mov edx,[rip+mem_page_y]
    add edx,10
    T 660,edx,axisbuf,MUTED
    mov eax,[rip+render_ram_total]
    test eax,eax
    jle mem_bar_missing
    mov eax,[rip+render_ram_total]
    sub eax,[rip+render_ram_used]
    js mem_bar_missing
    call format_capacity
    mov edx,[rip+mem_page_y]
    add edx,30
    T 520,edx,mem_available,MUTED
    mov edx,[rip+mem_page_y]
    add edx,30
    T 616,edx,valbuf,WHITE
    mov eax,[rip+render_ram_used]
    call format_capacity
    mov edx,[rip+mem_page_y]
    add edx,30
    T 312,edx,mem_used,MUTED
    mov edx,[rip+mem_page_y]
    add edx,30
    T 368,edx,valbuf,CYAN
    mov eax,[rip+mem_page_w]
    sub eax,24
    mov [rsp+96],eax
    mov edx,[rip+mem_page_y]
    add edx,51
    R 312,edx,[rsp+96],14,GRID
    mov eax,[rip+render_ram_used]
    mul dword ptr [rsp+96]
    div dword ptr [rip+render_ram_total]
    cmp eax,[rsp+96]
    cmova eax,[rsp+96]
    mov edx,[rip+mem_page_y]
    add edx,51
    R 312,edx,eax,14,CYAN
    jmp mem_tiles
 mem_bar_missing:
    mov edx,[rip+mem_page_y]
    add edx,30
    T 312,edx,nav_no_data,MUTED
 mem_tiles:
    mov dword ptr [rip+mem_columns],2
    mov dword ptr [rip+mem_rows],3
    cmp dword ptr [rip+winw],1450
    jb 1f
    mov dword ptr [rip+mem_columns],3
    mov dword ptr [rip+mem_rows],2
1:  mov eax,[rip+mem_page_w]
    sub eax,12
    xor edx,edx
    div dword ptr [rip+mem_columns]
    sub eax,12
    mov [rip+mem_tile_w],eax
    mov eax,[rip+winh]
    sub eax,[rip+mem_page_y]
    sub eax,126
    xor edx,edx
    div dword ptr [rip+mem_rows]
    sub eax,8
    mov ecx,104
    cmp eax,ecx
    cmova eax,ecx
    mov [rip+mem_tile_h],eax
    mov dword ptr [rip+mem_tile_i],0
 mem_tile_loop:
    mov eax,[rip+mem_tile_i]
    xor edx,edx
    div dword ptr [rip+mem_columns]
    mov ecx,[rip+mem_tile_w]
    add ecx,12
    imul edx,ecx
    add edx,312
    mov [rip+mem_tile_x],edx
    mov ecx,[rip+mem_tile_h]
    add ecx,8
    imul eax,ecx
    add eax,[rip+mem_page_y]
    add eax,78
    mov [rip+mem_tile_y],eax
    R [rip+mem_tile_x],eax,[rip+mem_tile_w],[rip+mem_tile_h],BG
    F small
    mov eax,[rip+mem_tile_i]
    lea rdx,[rip+mem_tile_labels]
    mov r8,[rdx+rax*8]
    mov ecx,[rip+mem_tile_x]
    add ecx,8
    mov edx,[rip+mem_tile_y]
    add edx,5
    mov r9d,MUTED
    call draw_text
    mov ecx,[rip+mem_tile_i]
    lea rdx,[rip+render_mem_extra]
    mov eax,[rdx+rcx*4]
    cmp ecx,5
    je mem_tile_count
    call format_capacity
    jmp mem_tile_value
 mem_tile_count:
    test eax,eax
    js mem_tile_count_na
    mov r8d,eax
    lea rcx,[rip+valbuf]
    lea rdx,[rip+exp_axis_num]
    call wsprintfA
    jmp mem_tile_value
 mem_tile_count_na:
    mov dword ptr [rip+valbuf],0x00412f4e
 mem_tile_value:
    cmp dword ptr [rip+mem_tile_h],82
    jb 1f
    F big
    jmp 2f
1:  F medium
2:
    mov ecx,[rip+mem_tile_x]
    add ecx,8
    mov edx,[rip+mem_tile_y]
    add edx,25
    lea r8,[rip+valbuf]
    mov r9d,CYAN
    call draw_text
    inc dword ptr [rip+mem_tile_i]
    cmp dword ptr [rip+mem_tile_i],6
    jb mem_tile_loop
leave

# Compact percentage ticks for shared CPU/RAM/GPU overview and total CPU page.
enter panel_percent_ticks
    F small
    mov eax,[rip+card_x]
    add eax,12
    mov [rsp+96],eax
    T [rsp+96],[rip+gy],tick_100,MUTED
    mov edx,[rip+gh]
    shr edx,1
    add edx,[rip+gy]
    sub edx,7
    T [rsp+96],edx,tick_50,MUTED
    mov edx,[rip+gy]
    add edx,[rip+gh]
    sub edx,14
    T [rsp+96],edx,tick_0,MUTED
leave
