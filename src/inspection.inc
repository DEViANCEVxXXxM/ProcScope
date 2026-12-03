# UI-thread only: inspector consumes immutable render snapshot. No provider calls.
# Base frame registers plots; overlay follows the pointer and samples nearest history.
enter graph_inspector
    cmp dword ptr [rip+inspect_enabled],1
    jne ins_done
    cmp dword ptr [rip+area_enabled],1
    jne ins_done
    cmp dword ptr [rip+gh],66
    jl ins_done
    cmp dword ptr [rip+gw],260
    jl ins_done
    mov eax,[rip+inspect_region_count]
    cmp eax,16
    jae ins_register_done
    lea rdx,[rip+inspect_regions]
    shl eax,6
    add rdx,rax
    mov eax,[rip+gx]
    mov [rdx],eax
    mov eax,[rip+gy]
    mov [rdx+4],eax
    mov eax,[rip+gw]
    mov [rdx+8],eax
    mov eax,[rip+gh]
    mov [rdx+12],eax
    mov eax,[rip+scale]
    mov [rdx+16],eax
    mov eax,[rip+rateflag]
    mov [rdx+20],eax
    mov [rdx+24],rcx
    mov rax,[rip+inspect_pair_ptr]
    mov [rdx+32],rax
    mov rax,[rip+label1]
    mov [rdx+40],rax
    mov rax,[rip+label2]
    mov [rdx+48],rax
    mov eax,[rip+color1]
    mov [rdx+56],eax
    mov eax,[rip+color2]
    mov [rdx+60],eax
    inc dword ptr [rip+inspect_region_count]
ins_register_done:
ins_done:
leave
# Render only the hover overlay using descriptors captured in the base frame.
enter draw_inspection
    mov ecx,[rip+inspect_x]
    mov edx,[rip+inspect_y]
    call inspect_hit
    test rax,rax
    jz overlay_done
    mov ecx,[rax]
    mov [rip+gx],ecx
    mov ecx,[rax+4]
    mov [rip+gy],ecx
    mov ecx,[rax+8]
    mov [rip+gw],ecx
    mov ecx,[rax+12]
    mov [rip+gh],ecx
    mov ecx,[rax+16]
    mov [rip+scale],ecx
    mov ecx,[rax+20]
    mov [rip+rateflag],ecx
    mov rcx,[rax+24]
    mov [rsp+96],rcx
    mov rcx,[rax+32]
    mov [rip+inspect_pair_ptr],rcx
    mov rcx,[rax+40]
    mov [rip+label1],rcx
    mov rcx,[rax+48]
    mov [rip+label2],rcx
    mov ecx,[rax+56]
    mov [rip+color1],ecx
    mov ecx,[rax+60]
    mov [rip+color2],ecx
    mov eax,[rip+inspect_x]
    sub eax,[rip+gx]
    # Nearest chronological sample (same mapping as graph_series_ptr).
    dec eax
    jns 1f
    xor eax,eax
1:  imul eax,119
    mov ecx,[rip+gw]
    sub ecx,3
    mov edx,ecx
    shr edx,1
    add eax,edx
    xor edx,edx
    div ecx
    cmp eax,119
    jbe 2f
    mov eax,119
2:  mov [rsp+104],eax
    mov eax,[rip+inspect_x]
    mov [rsp+112],eax
    R eax,[rip+gy],1,[rip+gh],MUTED
    mov rcx,[rsp+96]
    mov edx,[rsp+104]
    mov r8d,[rip+render_next_slot]
    call graph_pick
    mov [rsp+120],eax
    test eax,eax
    js ins_nodot
    mov ecx,[rip+scale]
    test ecx,ecx
    jz ins_nodot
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
    R [rip+gx],edx,[rip+gw],1,MUTED
ins_nodot:
    mov rcx,[rsp+96]
    lea rdx,[rip+inspect_stats]
    call graph_stats
    # Use side opposite the pointer, clamp inside graph. 248 x 64 logical pixels.
    mov eax,[rsp+112]
    add eax,8
    mov ecx,[rip+gx]
    add ecx,[rip+gw]
    sub ecx,250
    cmp eax,ecx
    jbe 3f
    mov eax,[rsp+112]
    sub eax,252
    mov ecx,[rip+gx]
    add ecx,2
    cmp eax,ecx
    cmovl eax,ecx
3:  mov [rip+ins_box_x],eax
    mov eax,[rip+gy]
    add eax,2
    mov [rip+ins_box_y],eax
    R [rip+ins_box_x],eax,248,62,GRID
    mov ecx,[rip+ins_box_x]
    inc ecx
    mov edx,[rip+ins_box_y]
    inc edx
    R ecx,edx,246,60,SURFACE
    F small
    cmp qword ptr [rip+inspect_pair_ptr],0
    jne ins_pair
    mov eax,[rsp+120]
    mov edx,[rip+rateflag]
    call format_value_raw
    lea rcx,[rip+ins_line]
    lea rdx,[rip+ins_sample_fmt]
    mov r8d,119
    sub r8d,[rsp+104]
    lea r9,[rip+valbuf]
    call wsprintfA
    mov ecx,[rip+ins_box_x]
    add ecx,6
    mov edx,[rip+ins_box_y]
    add edx,3
    T ecx,edx,ins_line,WHITE
    # Numeric extrema with native units; each own row, no truncation of scale.
    mov eax,[rip+inspect_stats]
    mov edx,[rip+rateflag]
    call format_value_raw
    mov ecx,[rip+ins_box_x]
    add ecx,6
    mov edx,[rip+ins_box_y]
    add edx,20
    T ecx,edx,ins_min,MUTED
    mov ecx,[rip+ins_box_x]
    add ecx,45
    mov edx,[rip+ins_box_y]
    add edx,20
    T ecx,edx,valbuf,WHITE
    mov eax,[rip+inspect_stats+4]
    mov edx,[rip+rateflag]
    call format_value_raw
    mov ecx,[rip+ins_box_x]
    add ecx,6
    mov edx,[rip+ins_box_y]
    add edx,34
    T ecx,edx,ins_avg,MUTED
    mov ecx,[rip+ins_box_x]
    add ecx,45
    mov edx,[rip+ins_box_y]
    add edx,34
    T ecx,edx,valbuf,WHITE
    mov eax,[rip+inspect_stats+8]
    mov edx,[rip+rateflag]
    call format_value_raw
    mov ecx,[rip+ins_box_x]
    add ecx,6
    mov edx,[rip+ins_box_y]
    add edx,48
    T ecx,edx,ins_peak,MUTED
    mov ecx,[rip+ins_box_x]
    add ecx,45
    mov edx,[rip+ins_box_y]
    add edx,48
    T ecx,edx,valbuf,WHITE
    jmp overlay_done
ins_pair:
    lea rcx,[rip+ins_line]
    lea rdx,[rip+ins_tick_fmt]
    mov r8d,119
    sub r8d,[rsp+104]
    call wsprintfA
    mov ecx,[rip+ins_box_x]
    add ecx,6
    mov edx,[rip+ins_box_y]
    add edx,3
    T ecx,edx,ins_line,WHITE
    mov eax,[rsp+120]
    mov edx,1
    call format_value_raw
    mov ecx,[rip+ins_box_x]
    add ecx,6
    mov edx,[rip+ins_box_y]
    add edx,20
    mov r8,[rip+label1]
    mov r9d,[rip+color1]
    call draw_text
    mov ecx,[rip+ins_box_x]
    add ecx,88
    mov edx,[rip+ins_box_y]
    add edx,20
    T ecx,edx,valbuf,[rip+color1]
    mov rcx,[rip+inspect_pair_ptr]
    mov edx,[rsp+104]
    mov r8d,[rip+render_next_slot]
    call graph_pick
    mov edx,1
    call format_value_raw
    mov ecx,[rip+ins_box_x]
    add ecx,6
    mov edx,[rip+ins_box_y]
    add edx,38
    mov r8,[rip+label2]
    mov r9d,[rip+color2]
    call draw_text
    mov ecx,[rip+ins_box_x]
    add ecx,88
    mov edx,[rip+ins_box_y]
    add edx,38
    T ecx,edx,valbuf,[rip+color2]
overlay_done:
leave
# Logical hit test, returns descriptor or NULL.
inspect_hit:
    mov r8d,[rip+inspect_region_count]
    lea r9,[rip+inspect_regions]
inspect_hit_loop:
    test r8d,r8d
    jz inspect_hit_no
    mov eax,ecx
    sub eax,[r9]
    js inspect_hit_next
    cmp eax,[r9+8]
    jae inspect_hit_next
    mov eax,edx
    sub eax,[r9+4]
    js inspect_hit_next
    cmp eax,[r9+12]
    jb inspect_hit_yes
inspect_hit_next:
    add r9,64
    dec r8d
    jmp inspect_hit_loop
inspect_hit_yes:
    mov rax,r9
    ret
inspect_hit_no:
    xor eax,eax
    ret
# Physical WM_MOUSEMOVE coordinates; negative clears hover.
enter inspect_mouse
    mov [rip+mouse_raw_x],ecx
    mov [rip+mouse_raw_y],edx
    mov dword ptr [rip+mouse_present],0
    test ecx,ecx
    js mouse_out
    test edx,edx
    js mouse_out
    mov dword ptr [rip+mouse_present],1
    cmp ecx,[rip+physical_w]
    jae mouse_out
    cmp edx,[rip+physical_h]
    jae mouse_out
    mov [rsp+96],edx
    imul eax,ecx,96
    xor edx,edx
    div dword ptr [rip+ui_dpi]
    mov [rsp+104],eax
    imul eax,[rsp+96],96
    xor edx,edx
    div dword ptr [rip+ui_dpi]
    mov [rsp+112],eax
    mov ecx,[rsp+104]
    mov edx,eax
    call inspect_hit
    test rax,rax
    jz mouse_out
    mov ecx,[rsp+104]
    # Overlay depends only on X within the same graph; keep a stable Y marker
    # in the graph to avoid needless repaint on vertical-only motion.
    mov edx,[rax+4]
    jmp mouse_compare
mouse_out:
    mov ecx,-1
    mov edx,-1
mouse_compare:
    cmp ecx,[rip+inspect_x]
    jne mouse_changed
    cmp edx,[rip+inspect_y]
    jne mouse_changed
    xor eax,eax
    jmp mouse_done
mouse_changed:
    mov [rip+inspect_x],ecx
    mov [rip+inspect_y],edx
    mov eax,1
mouse_done:
leave
# Display self overhead in footer, independently unavailable fields.
enter render_self_footer
    F small
    mov eax,[rip+render_self_cpu]
    test eax,eax
    js self_text_na
    xor edx,edx
    mov ecx,100
    div ecx
    mov [rsp+96],eax
    mov eax,edx
    xor edx,edx
    mov ecx,10
    div ecx
    mov [rsp+32],rdx
    mov r9d,eax
    mov r8d,[rsp+96]
    lea rcx,[rip+self_cpu_text]
    lea rdx,[rip+self_cpu_fmt]
    call wsprintfA
    jmp self_text_mem
self_text_na:
    mov dword ptr [rip+self_cpu_text],0x00412f4e
self_text_mem:
    mov eax,[rip+render_self_ws]
    call format_capacity
    lea rcx,[rip+self_ws_text]
    lea rdx,[rip+str_fmt]
    lea r8,[rip+valbuf]
    call wsprintfA
    mov eax,[rip+render_self_private]
    call format_capacity
    lea rcx,[rip+ins_line]
    lea rdx,[rip+self_fmt]
    lea r8,[rip+self_cpu_text]
    lea r9,[rip+self_ws_text]
    lea rax,[rip+valbuf]
    mov [rsp+32],rax
    call wsprintfA
    mov ecx,[rip+winw]
    sub ecx,500
    mov edx,[rip+fy]
    T ecx,edx,ins_line,MUTED
leave
# Per-device summary strip; read only current metadata from snapshot.
# 3 cards for disk, 4 paired cards for network, GPU uses existing data.
enter render_device_summary
    cmp dword ptr [rip+explorer_category],4
    jne 1f
    call render_gpu_engines
    jmp summary_done
1:  mov eax,[rip+nav_selected]
    shl eax,5
    lea rdx,[rip+render_instrument]
    add rax,rdx
    mov [rip+summary_ptr],rax
    mov dword ptr [rip+summary_count],4
    mov eax,[rip+explorer_category]
    cmp eax,3
    jne 1f
    mov dword ptr [rip+summary_count],4
1:  mov eax,[rip+nav_w]
    xor edx,edx
    div dword ptr [rip+summary_count]
    mov [rip+summary_stride],eax
    mov dword ptr [rip+summary_i],0
summary_loop:
    mov eax,[rip+summary_i]
    imul eax,[rip+summary_stride]
    add eax,300
    mov [rip+summary_x],eax
    mov eax,[rip+summary_stride]
    sub eax,8
    R [rip+summary_x],188,eax,68,SURFACE
    R [rip+summary_x],188,3,68,[rip+explorer_accent]
    F small
    mov ecx,[rip+summary_i]
    mov eax,[rip+explorer_category]
    cmp eax,3
    je summary_net_label
    cmp eax,4
    je summary_gpu_label
    lea rax,[rip+disk_summary_labels]
    jmp summary_label
summary_net_label:
    lea rax,[rip+net_summary_labels]
    jmp summary_label
summary_gpu_label:
    lea rax,[rip+gpu_summary_labels]
summary_label:
    mov r8,[rax+rcx*8]
    mov ecx,[rip+summary_x]
    add ecx,10
    mov edx,194
    mov r9d,MUTED
    call draw_text
    mov ecx,[rip+summary_i]
    cmp dword ptr [rip+explorer_category],3
    je summary_net
    cmp dword ptr [rip+explorer_category],4
    je summary_gpu
    cmp ecx,3
    jne 1f
    cmp dword ptr [rip+disk_sensor_on],0
    je summary_na
1:  mov rdx,[rip+summary_ptr]
    mov eax,[rdx+rcx*4]
    test eax,eax
    js summary_na
    mov r8d,eax
    lea rdx,[rip+num_fmt]
    cmp ecx,1
    jne 2f
    lea rdx,[rip+latency_fmt]
2:  cmp ecx,2
    jne summary_format
    lea rdx,[rip+fmt_pct]
    jmp summary_format
summary_format:
    cmp ecx,3
    jne 1f
    lea rdx,[rip+disk_temp_fmt]
1:  lea rcx,[rip+valbuf]
    call wsprintfA
    jmp summary_value
summary_gpu:
    mov rdx,[rip+explorer_record]
    cmp ecx,0
    jne 3f
    mov eax,[rdx+4]
    xor edx,edx
    call format_value_raw
    jmp summary_value
3:  cmp ecx,1
    jne 4f
    mov eax,[rdx+8]
    call format_capacity
    jmp summary_value
4:  mov eax,[rdx+1200]
    call format_capacity
    jmp summary_value
summary_net:
    # paired fields in order RX / TX; format each individually then draw compact.
    shl ecx,1
    mov rdx,[rip+summary_ptr]
    mov eax,[rdx+rcx*4]
    mov edx,[rip+summary_i]
    call format_net_meta
    F medium
    mov ecx,[rip+summary_x]
    add ecx,10
    T ecx,211,valbuf,BLUE
    mov ecx,[rip+summary_i]
    shl ecx,1
    inc ecx
    mov rdx,[rip+summary_ptr]
    mov eax,[rdx+rcx*4]
    mov edx,[rip+summary_i]
    call format_net_meta
    mov ecx,[rip+summary_x]
    add ecx,10
    T ecx,232,valbuf,PURPLE
    jmp summary_next
summary_na:
    mov dword ptr [rip+valbuf],0x00412f4e
summary_value:
    F medium
    mov ecx,[rip+summary_x]
    add ecx,10
    T ecx,221,valbuf,[rip+explorer_accent]
summary_next:
    inc dword ptr [rip+summary_i]
    mov eax,[rip+summary_i]
    cmp eax,[rip+summary_count]
    jb summary_loop
summary_done:
leave
# EAX value, EDX network group index. Capacity uses MiB -> GiB as needed.
enter format_net_meta
    test eax,eax
    js net_meta_na
    cmp edx,1
    jne 1f
    call format_capacity
    jmp net_meta_done
1:  mov r8d,eax
    lea rax,[rip+num_fmt]
    test edx,edx
    jne 2f
    lea rax,[rip+link_fmt]
2:  mov rdx,rax
    lea rcx,[rip+valbuf]
    call wsprintfA
    jmp net_meta_done
net_meta_na:
    mov dword ptr [rip+valbuf],0x00412f4e
net_meta_done:
leave
# GPU engine tiles: 6 across on wide layout, 3x2 otherwise. Unknown is N/A.
enter render_gpu_engines
    mov eax,[rip+nav_selected]
    shl eax,5
    lea rdx,[rip+render_instrument]
    add rax,rdx
    mov [rip+summary_ptr],rax
    mov dword ptr [rip+engine_columns],3
    cmp dword ptr [rip+winw],1450
    jb 1f
    mov dword ptr [rip+engine_columns],6
1:  mov eax,[rip+nav_w]
    xor edx,edx
    div dword ptr [rip+engine_columns]
    mov [rip+summary_stride],eax
    mov dword ptr [rip+summary_i],0
2:  mov eax,[rip+summary_i]
    xor edx,edx
    div dword ptr [rip+engine_columns]
    imul eax,48
    add eax,188
    mov [rip+engine_row_y],eax
    imul edx,[rip+summary_stride]
    add edx,300
    mov [rip+summary_x],edx
    mov eax,[rip+summary_stride]
    sub eax,8
    R [rip+summary_x],[rip+engine_row_y],eax,44,SURFACE
    R [rip+summary_x],[rip+engine_row_y],3,44,PINK
    F small
    mov eax,[rip+summary_i]
    lea rdx,[rip+engine_labels]
    mov r8,[rdx+rax*8]
    mov ecx,[rip+summary_x]
    add ecx,8
    mov edx,[rip+engine_row_y]
    add edx,3
    mov r9d,MUTED
    call draw_text
    mov eax,[rip+summary_i]
    mov rdx,[rip+summary_ptr]
    mov eax,[rdx+rax*4]
    xor edx,edx
    call format_value_raw
    F medium
    mov ecx,[rip+summary_x]
    add ecx,8
    mov edx,[rip+engine_row_y]
    add edx,17
    T ecx,edx,valbuf,PINK
    inc dword ptr [rip+summary_i]
    cmp dword ptr [rip+summary_i],6
    jb 2b
leave
# Always-visible per-plot statistics, above chart and separate from hover.
enter render_plot_stats
    mov rcx,[rip+explorer_history]
    lea rdx,[rip+stats_values]
    call graph_stats
    mov eax,[rip+plot_x]
    add eax,[rip+plot_w]
    sub eax,170
    mov [rip+stats_x],eax
    mov eax,[rip+explorer_y]
    add eax,12
    mov [rip+stats_y],eax
    mov dword ptr [rip+stats_i],0
    F small
1:  mov eax,[rip+stats_i]
    lea rdx,[rip+stats_values]
    mov eax,[rdx+rax*4]
    mov edx,[rip+rateflag]
    call format_value_raw
    mov eax,[rip+stats_i]
    lea rdx,[rip+stat_labels]
    mov r8,[rdx+rax*8]
    mov ecx,[rip+stats_x]
    mov edx,[rip+stats_y]
    mov r9d,MUTED
    call draw_text
    mov ecx,[rip+stats_x]
    add ecx,42
    T ecx,[rip+stats_y],valbuf,WHITE
    add dword ptr [rip+stats_y],18
    inc dword ptr [rip+stats_i]
    cmp dword ptr [rip+stats_i],3
    jb 1b
leave
