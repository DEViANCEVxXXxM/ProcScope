# Explorer: UI-owned selection; snapshot slots are stable for this session.
# Category keys 1..4, Up/Down, mouse rows, Tab/0 to overview.
.equ LIST_ROWS,15
enter explorer_count
    mov dword ptr [rip+explorer_count_value],0
    mov ecx,[rip+render_registry_count]
    cmp ecx,REG_CAP
    jbe exp_count_start
    xor ecx,ecx
exp_count_start:
    lea rax,[rip+render_registry_records]
    xor edx,edx
    lea r8,[rip+explorer_indices]
exp_count_loop:
    cmp edx,ecx
    jae exp_count_done
    mov r9d,[rax]
    cmp r9d,[rip+explorer_category]
    jne exp_count_next
    mov r9d,[rip+explorer_count_value]
    mov [r8+r9*4],edx
    inc dword ptr [rip+explorer_count_value]
exp_count_next:
    add rax,REG_SIZE
    inc edx
    jmp exp_count_loop
exp_count_done:
    mov eax,[rip+explorer_count_value]
    test eax,eax
    jz exp_empty_sel
    dec eax
    cmp [rip+explorer_selection],eax
    jbe exp_scroll
    mov [rip+explorer_selection],eax
exp_scroll:
    mov eax,[rip+explorer_selection]
    xor edx,edx
    mov ecx,LIST_ROWS
    div ecx
    imul eax,LIST_ROWS
    mov [rip+explorer_first],eax
    jmp exp_count_return
exp_empty_sel:
    mov dword ptr [rip+explorer_selection],0
    mov dword ptr [rip+explorer_first],0
exp_count_return:
leave
# rcx keyboard virtual key. Return 1 if consumed.
enter explorer_key
    cmp ecx,9
    je exp_toggle
    cmp ecx,'0'
    je exp_overview
    cmp ecx,'1'
    jb exp_arrow
    cmp ecx,'4'
    ja exp_arrow
    sub ecx,'0'
    mov [rip+explorer_category],ecx
    mov dword ptr [rip+explorer_mode],1
    mov dword ptr [rip+explorer_selection],0
    jmp exp_key_yes
exp_toggle:
    xor dword ptr [rip+explorer_mode],1
    jmp exp_key_yes
exp_overview:
    mov dword ptr [rip+explorer_mode],0
    jmp exp_key_yes
exp_arrow:
    cmp dword ptr [rip+explorer_mode],0
    je exp_key_no
    cmp ecx,0x26
    je exp_up
    cmp ecx,0x28
    je exp_down
    cmp ecx,0x21
    je exp_page_up
    cmp ecx,0x22
    je exp_page_down
    jmp exp_key_no
exp_up:
    cmp dword ptr [rip+explorer_selection],0
    je exp_key_yes
    dec dword ptr [rip+explorer_selection]
    jmp exp_key_yes
exp_down:
    inc dword ptr [rip+explorer_selection]
    jmp exp_clamp
exp_page_up:
    mov eax,[rip+explorer_selection]
    sub eax,LIST_ROWS
    jns exp_page_store
    xor eax,eax
exp_page_store:
    mov [rip+explorer_selection],eax
    jmp exp_key_yes
exp_page_down:
    add dword ptr [rip+explorer_selection],LIST_ROWS
exp_clamp:
    call explorer_count
exp_key_yes:
    mov eax,1
    jmp exp_key_return
exp_key_no:
    xor eax,eax
exp_key_return:
leave
# mouse click client x/y. Header nav is visible in both modes.
enter explorer_click
    cmp edx,57
    jb exp_click_rows
    cmp edx,78
    ja exp_click_rows
    cmp ecx,510
    jb exp_click_rows
    cmp ecx,700
    ja exp_click_rows
    mov ecx,9
    call explorer_key
    jmp exp_click_return
exp_click_rows:
    cmp dword ptr [rip+explorer_mode],0
    je exp_click_no
    cmp ecx,20
    jb exp_click_no
    cmp ecx,284
    ja exp_click_no
    cmp edx,96
    jb exp_click_no
    cmp edx,128
    jae exp_click_list
    sub ecx,20
    mov eax,ecx
    xor edx,edx
    mov ecx,66
    div ecx
    cmp eax,3
    ja exp_click_no
    lea ecx,[rax+'1']
    call explorer_key
    jmp exp_click_return
exp_click_list:
    cmp edx,148
    jb exp_click_no
    sub edx,148
    mov eax,edx
    xor edx,edx
    mov ecx,36
    div ecx
    cmp eax,LIST_ROWS
    jae exp_click_no
    add eax,[rip+explorer_first]
    cmp eax,[rip+explorer_count_value]
    jae exp_click_no
    mov [rip+explorer_selection],eax
    mov eax,1
    jmp exp_click_return
exp_click_no:
    xor eax,eax
exp_click_return:
leave
# Color lookup for category 1..4.
explorer_color:
    lea rax,[rip+explorer_colors]
    mov eax,[rax+rcx*4-4]
    ret
enter render_explorer
    call explorer_count
    mov ecx,[rip+explorer_category]
    call explorer_color
    mov [rip+explorer_accent],eax
    # Sidebar background and category tabs.
    mov ecx,20
    mov edx,96
    mov r8d,264
    mov r9d,[rip+winh]
    sub r9d,142
    mov qword ptr [rsp+32],SURFACE
    call rect
    mov dword ptr [rip+explorer_row],0
exp_tabs:
    mov eax,[rip+explorer_row]
    imul eax,66
    add eax,20
    mov [rsp+96],eax
    mov ecx,eax
    mov edx,96
    mov r8d,64
    mov r9d,30
    mov eax,[rip+explorer_row]
    inc eax
    cmp eax,[rip+explorer_category]
    mov eax,GRID
    cmove eax,[rip+explorer_accent]
    mov [rsp+32],rax
    call rect
    mov rcx,[rip+font_small]
    call select_font
    lea rax,[rip+explorer_tabs]
    mov ecx,[rip+explorer_row]
    mov r8,[rax+rcx*8]
    inc ecx
    cmp ecx,[rip+explorer_category]
    mov r9d,WHITE
    mov eax,INK
    cmove r9d,eax
    mov ecx,[rsp+96]
    add ecx,7
    mov edx,103
    call draw_text
    inc dword ptr [rip+explorer_row]
    cmp dword ptr [rip+explorer_row],4
    jb exp_tabs
    lea rcx,[rip+valbuf]
    lea rdx,[rip+exp_count_fmt]
    mov r8d,[rip+explorer_count_value]
    mov r9d,[rip+render_registry_count]
    call wsprintfA
    mov ecx,28
    mov edx,130
    lea r8,[rip+valbuf]
    mov r9d,MUTED
    call draw_text
    mov dword ptr [rip+explorer_row],0
exp_rows:
    mov eax,[rip+explorer_row]
    add eax,[rip+explorer_first]
    cmp eax,[rip+explorer_count_value]
    jae exp_rows_done
    mov [rsp+96],eax
    lea rdx,[rip+explorer_indices]
    mov eax,[rdx+rax*4]
    imul rax,REG_SIZE
    lea rdx,[rip+render_registry_records]
    add rax,rdx
    mov [rsp+104],rax
    mov eax,[rip+explorer_row]
    imul eax,36
    add eax,148
    mov [rsp+112],eax
    mov ecx,24
    mov edx,eax
    mov r8d,256
    mov r9d,33
    mov eax,[rsp+96]
    cmp eax,[rip+explorer_selection]
    mov eax,BG
    cmove eax,[rip+explorer_accent]
    mov [rsp+32],rax
    call rect
    # Row title clipped to 27 characters; actual full key in details.
    mov rax,[rsp+104]
    lea rdx,[rax+1104]
    lea r8,[rip+explorer_short]
    xor ecx,ecx
exp_short_copy:
    mov al,[rdx+rcx]
    mov [r8+rcx],al
    test al,al
    jz exp_short_done
    inc ecx
    cmp ecx,27
    jb exp_short_copy
    mov byte ptr [r8+27],0
exp_short_done:
    mov eax,[rsp+96]
    cmp eax,[rip+explorer_selection]
    mov r9d,WHITE
    mov eax,INK
    cmove r9d,eax
    mov ecx,32
    mov edx,[rsp+112]
    add edx,3
    lea r8,[rip+explorer_short]
    call draw_text
    mov rax,[rsp+104]
    lea r8,[rip+exp_missing]
    cmp dword ptr [rax+12],0
    je exp_row_status
    mov eax,[rax+4]
    mov edx,1
    cmp dword ptr [rip+explorer_category],1
    je exp_row_percent
    cmp dword ptr [rip+explorer_category],4
    jne exp_row_format
exp_row_percent:
    xor edx,edx
exp_row_format:
    call format_value_raw
    lea r8,[rip+valbuf]
exp_row_status:
    mov eax,[rsp+96]
    cmp eax,[rip+explorer_selection]
    mov r9d,MUTED
    mov eax,INK
    cmove r9d,eax
    mov ecx,32
    mov edx,[rsp+112]
    add edx,17
    call draw_text
    inc dword ptr [rip+explorer_row]
    cmp dword ptr [rip+explorer_row],LIST_ROWS
    jb exp_rows
exp_rows_done:
    mov ecx,28
    mov edx,[rip+winh]
    sub edx,65
    lea r8,[rip+exp_keys]
    mov r9d,MUTED
    call draw_text
    cmp dword ptr [rip+render_registry_overflow],0
    je exp_detail
    mov ecx,300
    mov edx,[rip+winh]
    sub edx,65
    lea r8,[rip+exp_limit]
    mov r9d,ORANGE
    call draw_text
exp_detail:
    cmp dword ptr [rip+explorer_count_value],0
    jne exp_detail_found
    mov ecx,304
    mov edx,110
    lea r8,[rip+exp_empty]
    mov r9d,MUTED
    call draw_text
    jmp exp_render_done
exp_detail_found:
    mov eax,[rip+explorer_selection]
    lea rdx,[rip+explorer_indices]
    mov eax,[rdx+rax*4]
    imul rax,REG_SIZE
    lea rdx,[rip+render_registry_records]
    add rax,rdx
    mov [rip+explorer_record],rax
    mov ecx,300
    mov edx,96
    mov r8d,[rip+winw]
    sub r8d,320
    mov r9d,34
    mov eax,[rip+explorer_accent]
    mov [rsp+32],rax
    call rect
    mov rcx,[rip+font_medium]
    call select_font
    lea rax,[rip+explorer_titles]
    mov ecx,[rip+explorer_category]
    mov r8,[rax+rcx*8-8]
    mov ecx,312
    mov edx,103
    mov r9d,INK
    call draw_text
    mov rcx,[rip+font_small]
    call select_font
    mov rax,[rip+explorer_record]
    lea r8,[rax+1104]
    # Width-safe name display (up to 75 chars at minimum window width).
    lea rdx,[rip+explorer_short]
    xor ecx,ecx
exp_detail_copy:
    mov al,[r8+rcx]
    mov [rdx+rcx],al
    test al,al
    jz exp_detail_text
    inc ecx
    cmp ecx,75
    jb exp_detail_copy
    mov byte ptr [rdx+75],0
exp_detail_text:
    mov ecx,312
    mov edx,141
    lea r8,[rip+explorer_short]
    mov r9d,WHITE
    call draw_text
    mov rax,[rip+explorer_record]
    lea r8,[rip+exp_seen]
    cmp dword ptr [rax+12],0
    jne exp_status_text
    lea r8,[rip+exp_missing]
exp_status_text:
    mov ecx,312
    mov edx,161
    mov r9d,MUTED
    call draw_text
    cmp dword ptr [rip+explorer_category],1
    jne exp_gpu_capacity
    lea r8,[rip+cpu_name]
    cmp byte ptr [r8],0
    je exp_meta_done
    mov ecx,470
    mov edx,161
    mov r9d,WHITE
    call draw_text
    jmp exp_meta_done
exp_gpu_capacity:
    cmp dword ptr [rip+explorer_category],4
    jne exp_meta_done
    mov rax,[rip+explorer_record]
    mov r8d,[rax+1200]
    test r8d,r8d
    js exp_meta_done
    lea rcx,[rip+valbuf]
    lea rdx,[rip+exp_capacity]
    call wsprintfA
    mov ecx,520
    mov edx,161
    lea r8,[rip+valbuf]
    mov r9d,WHITE
    call draw_text
exp_meta_done:
    # Each channel has independent scale (GPU percent vs MiB).
    mov dword ptr [rip+explorer_channel],0
    mov dword ptr [rip+explorer_y],188
    mov eax,[rip+winh]
    sub eax,252
    cmp dword ptr [rip+explorer_category],1
    je exp_set_height
    shr eax,1
    sub eax,6
exp_set_height:
    mov [rip+explorer_height],eax
    call render_explorer_plot
    cmp dword ptr [rip+explorer_category],1
    je exp_render_done
    mov dword ptr [rip+explorer_channel],1
    mov eax,[rip+explorer_height]
    add eax,12
    add [rip+explorer_y],eax
    call render_explorer_plot
exp_render_done:
leave
enter render_explorer_plot
    mov ecx,300
    mov edx,[rip+explorer_y]
    mov r8d,[rip+winw]
    sub r8d,320
    mov r9d,[rip+explorer_height]
    mov qword ptr [rsp+32],SURFACE
    call rect
    mov eax,[rip+explorer_category]
    dec eax
    shl eax,1
    add eax,[rip+explorer_channel]
    lea rdx,[rip+explorer_plot_labels]
    mov r8,[rdx+rax*8]
    mov ecx,312
    mov edx,[rip+explorer_y]
    add edx,10
    mov r9d,[rip+explorer_accent]
    call draw_text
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
    mov ecx,312
    mov edx,[rip+explorer_y]
    add edx,28
    lea r8,[rip+valbuf]
    mov r9d,[rip+explorer_accent]
    call draw_text
    mov dword ptr [rip+gx],414
    mov eax,[rip+explorer_y]
    add eax,84
    mov [rip+gy],eax
    mov eax,[rip+winw]
    sub eax,448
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
    mov dword ptr [rip+scale],100
    cmp dword ptr [rip+rateflag],0
    je exp_plot_grid
    mov dword ptr [rip+scale],64
    mov rcx,rax
    call find_scale_ptr
    cmp dword ptr [rip+rateflag],2
    jne exp_plot_grid
    mov rax,[rip+explorer_record]
    mov eax,[rax+1200]
    cmp eax,[rip+scale]
    jle exp_plot_grid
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
    lea rcx,[rip+axisbuf]
    lea rdx,[rip+exp_axis_num]
    call wsprintfA
    mov ecx,312
    mov edx,[rip+grid_y]
    sub edx,7
    lea r8,[rip+axisbuf]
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
    call graph_series_ptr
    mov ecx,[rip+gx]
    mov edx,[rip+gy]
    add edx,[rip+gh]
    add edx,6
    lea r8,[rip+exp_time]
    mov r9d,MUTED
    call draw_text
    mov ecx,[rip+winw]
    sub ecx,70
    mov edx,[rip+gy]
    add edx,[rip+gh]
    add edx,6
    lea r8,[rip+exp_now]
    mov r9d,MUTED
    call draw_text
leave
