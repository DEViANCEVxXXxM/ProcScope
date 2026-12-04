# UI-owned profile. Registry writes on changed user actions, or explicit Save Now.
# Versioned binary, all fields validated before commit, never auto-enable HUD.
enter profile_load
    mov dword ptr [rsp+104],0
profile_load_try:
    mov dword ptr [rsp+96],40
    mov rcx,-2147483647 # HKCU sign extended
    lea rdx,[rip+profile_key]
    lea r8,[rip+profile_value]
    cmp dword ptr [rsp+104],0
    je 2f
    lea r8,[rip+profile_value_v1]
2:  mov r9d,8 # RRF_RT_REG_BINARY
    mov qword ptr [rsp+32],0
    lea rax,[rip+profile_input]
    mov [rsp+40],rax
    lea rax,[rsp+96]
    mov [rsp+48],rax
    call RegGetValueA
    test eax,eax
    jnz profile_load_fallback
    cmp dword ptr [rsp+96],40
    jne profile_load_fallback
    lea rcx,[rip+profile_input]
    call profile_validate
    test eax,eax
    jz profile_load_fallback
    cmp dword ptr [rsp+104],0
    je 2f
    test dword ptr [rip+profile_input+8],0x4000
    jnz profile_load_done
2:  lea rdx,[rip+profile_input]
    lea r8,[rip+profile]
    mov ecx,10
1:  mov eax,[rdx]
    mov [r8],eax
    add rdx,4
    add r8,4
    dec ecx
    jnz 1b
    jmp profile_load_done
profile_load_fallback:
    cmp dword ptr [rsp+104],0
    jne profile_load_done
    mov dword ptr [rsp+104],1
    jmp profile_load_try
profile_load_done:
    call hud_normalize_profile
    call profile_mark_clean
leave
# RCX -> 40-byte profile; return 1 iff valid.
profile_validate:
    xor eax,eax
    cmp dword ptr [rcx],0x31535048
    jne 1f
    cmp dword ptr [rcx+4],4
    ja 1f
    cmp dword ptr [rcx+8],1
    jb 1f
    cmp dword ptr [rcx+8],0x7fff
    ja 1f
    test dword ptr [rcx+8],0x3fff
    jz 1f
    cmp dword ptr [rcx+12],3
    ja 1f
    cmp dword ptr [rcx+16],255
    ja 1f
    cmp dword ptr [rcx+20],75
    jb 1f
    cmp dword ptr [rcx+20],200
    ja 1f
    cmp dword ptr [rcx+24],16
    ja 1f
    cmp dword ptr [rcx+28],-4096
    jl 1f
    cmp dword ptr [rcx+28],4096
    jg 1f
    cmp dword ptr [rcx+32],-4096
    jl 1f
    cmp dword ptr [rcx+32],4096
    jg 1f
    cmp dword ptr [rcx+36],1
    ja 1f
    mov eax,1
1:  ret
enter profile_save
    mov rcx,-2147483647
    lea rdx,[rip+profile_key]
    lea r8,[rip+profile_value]
    mov r9d,3
    lea rax,[rip+profile]
    mov [rsp+32],rax
    mov qword ptr [rsp+40],40
    call RegSetKeyValueA
    mov dword ptr [rip+studio_status],2
    test eax,eax
    jnz 1f
    mov dword ptr [rip+studio_status],1
    call profile_mark_clean
1: leave
# Baseline is the current validated profile; no disk access here.
profile_mark_clean:
    lea rdx,[rip+profile]
    lea r8,[rip+profile_committed]
    xor ecx,ecx
1:  mov rax,[rdx+rcx*8]
    mov [r8+rcx*8],rax
    inc ecx
    cmp ecx,5
    jb 1b
    ret
# Compare only on explicit input completion. Do not save unchanged settings.
enter profile_autosave
    cmp dword ptr [rip+studio_dragging],0
    jne profile_auto_done
    lea rdx,[rip+profile]
    lea r8,[rip+profile_committed]
    xor ecx,ecx
1:  mov rax,[rdx+rcx*8]
    cmp rax,[r8+rcx*8]
    jne 2f
    inc ecx
    cmp ecx,5
    jb 1b
    jmp profile_auto_done
2:  call profile_save
profile_auto_done:
leave
hud_normalize_profile:
    # Legacy Dense (4) maps to Full; keep the user's mask.
    cmp dword ptr [rip+hud_preset],4
    jne 1f
    mov dword ptr [rip+hud_preset],3
1:  and dword ptr [rip+hud_mask],0x5eff
    cmp dword ptr [rip+hud_preset],0
    jne 2f
    and dword ptr [rip+hud_mask],0x4003
2:  test dword ptr [rip+hud_mask],0x1eff
    jne 3f
    or dword ptr [rip+hud_mask],3
3:  ret
hud_apply_preset:
    mov eax,[rip+hud_preset]
    lea rdx,[rip+studio_masks]
    mov eax,[rdx+rax*4]
    mov ecx,[rip+hud_mask]
    and ecx,0x4000
    or eax,ecx
    mov [rip+hud_mask],eax
    ret
# Shared geometry for actual HUD, preview and monitor position map.
hud_dimensions:
    mov dword ptr [rip+hud_logical_w],264
    cmp dword ptr [rip+hud_preset],0
    jne 9f
    mov eax,[rip+hud_mask]
    and eax,3
    mov ecx,176
    cmp eax,3
    jne 8f
    mov ecx,248
8:  mov [rip+hud_logical_w],ecx
    mov dword ptr [rip+hud_logical_h],24
    ret
9:  mov eax,[rip+hud_mask]
    and eax,0x1eff
    xor ecx,ecx
1:  test eax,eax
    jz 2f
    lea edx,[eax-1]
    and eax,edx
    inc ecx
    jmp 1b
2:  # Compact uses two columns for its default four metrics. Custom
    # masks with longer labels use the same flat rows as Advanced/Full.
    cmp dword ptr [rip+hud_preset],1
    jne 3f
    test dword ptr [rip+hud_mask],0x1ef0
    jnz 3f
    inc ecx
    shr ecx,1
3:  imul ecx,20
    add ecx,8
    cmp dword ptr [rip+frame_on],0
    je 4f
    add ecx,42
    cmp dword ptr [rip+hud_preset],1
    je 4f
    add ecx,42
4:  mov [rip+hud_logical_h],ecx
    ret
# Same renderer for HUD and preview. No title, tiles or duplicate bars.
enter render_hud_card
    mov [rip+hud_origin_x],ecx
    mov [rip+hud_origin_y],edx
    call hud_dimensions
    R [rip+hud_origin_x],[rip+hud_origin_y],[rip+hud_logical_w],[rip+hud_logical_h],BG
    cmp dword ptr [rip+hud_preset],0
    jne hud_card_full
    call render_hud_line
    jmp hud_card_done
hud_card_full:
    R [rip+hud_origin_x],[rip+hud_origin_y],2,[rip+hud_logical_h],LIME
    cmp dword ptr [rip+frame_on],0
    je 1f
    call frame_draw_header
1:  mov dword ptr [rsp+96],0
    mov dword ptr [rsp+100],0
hud_cell_loop:
    mov eax,[rsp+96]
    cmp eax,8
    je hud_cell_next
    cmp eax,13
    je hud_cell_next
    bt dword ptr [rip+hud_mask],eax
    jnc hud_cell_next
    mov eax,[rsp+100]
    xor ecx,ecx
    cmp dword ptr [rip+hud_preset],1
    jne 2f
    test dword ptr [rip+hud_mask],0x1ef0
    jnz 2f
    mov ecx,eax
    and ecx,1
    imul ecx,132
    shr eax,1
2:  imul eax,20
    add ecx,[rip+hud_origin_x]
    add ecx,8
    mov [rsp+104],ecx
    add eax,[rip+hud_origin_y]
    add eax,4
    cmp dword ptr [rip+frame_on],0
    je 1f
    add eax,42
    cmp dword ptr [rip+hud_preset],1
    je 1f
    add eax,42
1:  mov [rsp+108],eax
    mov eax,[rsp+96]
    lea rdx,[rip+studio_metrics]
    mov rdx,[rdx+rax*8]
    mov eax,[rdx]
    cmp dword ptr [rsp+96],1
    jne 1f
    test dword ptr [rip+hud_mask],0x4000
    jz 1f
    mov eax,[rip+render_sensors+24]
1:  mov ecx,[rsp+96]
    lea rdx,[rip+studio_units]
    mov edx,[rdx+rcx*4]
    mov [rsp+120],edx
    cmp edx,2
    jbe hud_cell_format
    test eax,eax
    js hud_cell_missing
    cmp edx,4
    jne 2f
    xor edx,edx
    mov ecx,1000
    div ecx
2:  mov r8d,eax
    mov eax,[rsp+120]
    lea rdx,[rip+studio_extra_formats]
    mov rdx,[rdx+rax*8-24]
    lea rcx,[rip+valbuf]
    call wsprintfA
    jmp hud_cell_value
hud_cell_missing:
    mov dword ptr [rip+valbuf],0x00412f4e
    jmp hud_cell_value
hud_cell_format:
    call format_value_raw
hud_cell_value:
    F small
    mov eax,[rsp+96]
    lea rdx,[rip+studio_colors]
    mov eax,[rdx+rax*4]
    mov [rsp+112],eax
    mov eax,[rsp+96]
    lea rdx,[rip+strip_labels]
    mov r8,[rdx+rax*8]
    cmp eax,1
    jne 1f
    test dword ptr [rip+hud_mask],0x4000
    jz 1f
    lea r8,[rip+strip_gpu_nvml]
1:  mov ecx,[rsp+104]
    mov edx,[rsp+108]
    mov r9d,[rsp+112]
    call hud_draw_text
    mov ecx,[rsp+104]
    add ecx,88
    mov qword ptr [rsp+32],20
    cmp dword ptr [rip+hud_preset],1
    jne 1f
    test dword ptr [rip+hud_mask],0x1ef0
    jnz 1f
    sub ecx,48
    mov qword ptr [rsp+32],10
1:  mov edx,[rsp+108]
    lea r8,[rip+valbuf]
    mov r9d,WHITE
    call hud_clipped_text
    inc dword ptr [rsp+100]
hud_cell_next:
    inc dword ptr [rsp+96]
    cmp dword ptr [rsp+96],14
    jb hud_cell_loop
hud_card_done:
leave
# Minimal uses short, bounded fields, no decorative object or source suffix.
enter render_hud_line
    F small
    mov ecx,[rip+hud_origin_x]
    add ecx,8
    mov edx,[rip+hud_origin_y]
    add edx,5
    cmp dword ptr [rip+paused],0
    je 1f
    lea r8,[rip+studio_paused]
    mov r9d,LIME
    call hud_draw_text
    jmp 2f
1:  mov r8d,[rip+frame_current]
    cmp dword ptr [rip+frame_lost],0
    je 8f
    mov r8d,-1
8:  lea r9,[rip+frame_line_generic]
    call frame_draw_value
2:  mov dword ptr [rsp+96],100
    test dword ptr [rip+hud_mask],1
    jz 3f
    mov ecx,[rip+hud_origin_x]
    add ecx,[rsp+96]
    mov edx,[rip+hud_origin_y]
    add edx,5
    mov r8d,[rip+render_values]
    lea r9,[rip+frame_line_cpu]
    call frame_draw_value
    add dword ptr [rsp+96],72
3:  test dword ptr [rip+hud_mask],2
    jz 4f
    mov ecx,[rip+hud_origin_x]
    add ecx,[rsp+96]
    mov edx,[rip+hud_origin_y]
    add edx,5
    mov r8d,[rip+render_values+28]
    lea r9,[rip+frame_line_gpu]
    test dword ptr [rip+hud_mask],0x4000
    jz 1f
    mov r8d,[rip+render_sensors+24]
    lea r9,[rip+frame_line_nvml]
1:  call frame_draw_value
4: leave
# ECX/EDX position, R8D signed value, R9 points to format with a string argument.
enter frame_draw_value
    mov [rsp+96],ecx
    mov [rsp+100],edx
    mov [rsp+104],r9
    test r8d,r8d
    js frame_value_missing
    lea rcx,[rip+frame_num_buf]
    lea rdx,[rip+frame_num_fmt]
    call wsprintfA
    lea r8,[rip+frame_num_buf]
    jmp frame_value_format
frame_value_missing:
    mov rax,[rsp+104]
    lea rdx,[rip+frame_line_cpu]
    cmp rax,rdx
    jne 1f
    lea rax,[rip+frame_line_cpu_na]
    jmp 3f
1:  lea rdx,[rip+frame_line_gpu]
    cmp rax,rdx
    jne 2f
    lea rax,[rip+frame_line_gpu_na]
    jmp 3f
2:  lea rdx,[rip+frame_line_nvml]
    cmp rax,rdx
    jne 4f
    lea rax,[rip+frame_line_nvml_na]
3:  mov [rsp+104],rax
4:  lea r8,[rip+frame_na]
frame_value_format:
    lea rcx,[rip+valbuf]
    mov rdx,[rsp+104]
    call wsprintfA
    mov ecx,[rsp+96]
    mov edx,[rsp+100]
    lea r8,[rip+valbuf]
    mov r9d,WHITE
    call hud_draw_text
leave
# FPS estimated from observed Present intervals, not displayed FPS.
enter frame_draw_header
    F medium
    mov ecx,[rip+hud_origin_x]
    add ecx,8
    mov edx,[rip+hud_origin_y]
    add edx,2
    cmp dword ptr [rip+paused],0
    je 1f
    lea r8,[rip+studio_paused]
    mov r9d,LIME
    call hud_draw_text
    jmp 9f
1:  mov r8d,[rip+frame_current]
    lea r9,[rip+frame_line_generic]
1:  cmp dword ptr [rip+frame_lost],0
    je 8f
    mov r8d,-1
8:  call frame_draw_value
9:  F small
    mov ecx,[rip+hud_origin_x]
    add ecx,8
    mov edx,[rip+hud_origin_y]
    add edx,22
    mov r8d,[rip+frame_rate]
    cmp dword ptr [rip+frame_lost],0
    je 8f
    mov r8d,-1
8:  lea r9,[rip+frame_avg_label]
    call frame_draw_value
    mov ecx,[rip+hud_origin_x]
    add ecx,88
    mov edx,[rip+hud_origin_y]
    add edx,22
    mov r8d,[rip+frame_low]
    cmp dword ptr [rip+frame_lost],0
    je 8f
    mov r8d,-1
8:  lea r9,[rip+frame_low_label]
    call frame_draw_value
    mov ecx,[rip+hud_origin_x]
    add ecx,168
    mov edx,[rip+hud_origin_y]
    add edx,22
    mov r8d,[rip+frame_low01]
    cmp dword ptr [rip+frame_lost],0
    je 8f
    mov r8d,-1
8:  lea r9,[rip+frame_low01_label]
    call frame_draw_value
    cmp dword ptr [rip+hud_preset],1
    je frame_header_done
    mov eax,[rip+frame_ms]
    test eax,eax
    js frame_time_missing
    cmp dword ptr [rip+frame_lost],0
    jne frame_time_missing
    add eax,50
    xor edx,edx
    mov ecx,100
    div ecx
    xor edx,edx
    mov ecx,10
    div ecx
    mov r8d,eax
    mov r9d,edx
    lea rcx,[rip+valbuf]
    lea rdx,[rip+frame_interval_label]
    call wsprintfA
    jmp frame_time_draw
frame_time_missing:
    lea rcx,[rip+valbuf]
    lea rdx,[rip+frame_time_na]
    call wsprintfA
frame_time_draw:
    mov ecx,[rip+hud_origin_x]
    add ecx,8
    mov edx,[rip+hud_origin_y]
    add edx,42
    lea r8,[rip+valbuf]
    mov r9d,WHITE
    call hud_draw_text
    call frame_draw_spark
frame_header_done:
leave
# HUD timing sparkline: latest 120 observed intervals, 0..33.3ms clipped.
enter frame_draw_spark
    mov eax,[rip+hud_origin_x]
    add eax,8
    mov [rsp+96],eax
    mov eax,[rip+hud_origin_y]
    add eax,60
    mov [rsp+100],eax
    R [rsp+96],[rsp+100],248,20,BG
    cmp dword ptr [rip+frame_lost],0
    jne frame_spark_done
    cmp dword ptr [rip+frame_rate],0
    jl frame_spark_done
    cmp dword ptr [rip+frame_plot_count],2
    jb frame_spark_done
    mov rcx,[rip+drawdc]
    call SaveDC
    test eax,eax
    jz frame_spark_done
    mov [rsp+104],eax
    mov ecx,19
    call GetStockObject
    mov rdx,rax
    mov rcx,[rip+drawdc]
    call SelectObject
    mov rcx,[rip+drawdc]
    mov edx,LIME
    call SetDCPenColor
    mov dword ptr [rsp+108],0
frame_spark_loop:
    mov ecx,[rsp+108]
    lea rdx,[rip+frame_plot]
    mov eax,[rdx+rcx*4]
    mov edx,33333
    cmp eax,edx
    cmova eax,edx
    imul eax,18
    xor edx,edx
    mov ecx,33333
    div ecx
    mov r8d,[rsp+100]
    add r8d,18
    sub r8d,eax
    mov eax,[rsp+108]
    add eax,120
    sub eax,[rip+frame_plot_count]
    imul eax,247
    xor edx,edx
    mov ecx,119
    div ecx
    mov edx,[rsp+96]
    add edx,eax
    mov rcx,[rip+drawdc]
    cmp dword ptr [rsp+108],0
    jne 1f
    xor r9d,r9d
    call MoveToEx
    jmp 2f
1:  call LineTo
2:  inc dword ptr [rsp+108]
    mov eax,[rsp+108]
    cmp eax,[rip+frame_plot_count]
    jb frame_spark_loop
    mov rcx,[rip+drawdc]
    mov edx,[rsp+104]
    call RestoreDC
frame_spark_done:
leave
# Color-key background keeps text opaque; a one-pixel black shadow improves
# contrast on bright scenery. Preview uses exactly the same drawing path.
enter hud_draw_text
    mov [rsp+96],ecx
    mov [rsp+100],edx
    mov [rsp+104],r8
    mov [rsp+112],r9d
    cmp dword ptr [rip+hud_alpha],0
    jne 1f
    inc ecx
    inc edx
    xor r9d,r9d
    call draw_text
1:  mov ecx,[rsp+96]
    mov edx,[rsp+100]
    mov r8,[rsp+104]
    mov r9d,[rsp+112]
    call draw_text
leave
enter hud_clipped_text
    mov [rsp+96],ecx
    mov [rsp+100],edx
    mov [rsp+104],r8
    mov [rsp+112],r9d
    mov eax,[rsp+176]
    mov [rsp+116],eax
    cmp dword ptr [rip+hud_alpha],0
    jne 1f
    inc ecx
    inc edx
    xor r9d,r9d
    mov [rsp+32],rax
    call text_clipped
1:  mov ecx,[rsp+96]
    mov edx,[rsp+100]
    mov r8,[rsp+104]
    mov r9d,[rsp+112]
    mov eax,[rsp+116]
    mov [rsp+32],rax
    call text_clipped
leave
enter render_studio
    mov eax,[rip+winw]
    sub eax,320
    R 300,96,eax,34,SURFACE
    R 300,96,3,34,LIME
    F medium
    T 312,102,studio_title,LIME
    F small
    T 300,140,studio_controls,MUTED
    T 610,140,studio_preview,MUTED
    cmp dword ptr [rip+frame_on],0
    je 9f
    lea rcx,[rip+valbuf]
    lea rdx,[rip+studio_pidfmt]
    mov r8d,[rip+frame_pid]
    call wsprintfA
    T 790,140,valbuf,LIME
9:
    mov dword ptr [rsp+96],0
studio_button_loop:
    mov eax,[rsp+96]
    mov ecx,eax
    and ecx,1
    imul ecx,150
    add ecx,300
    mov [rsp+100],ecx
    shr eax,1
    imul eax,42
    add eax,164
    mov [rsp+104],eax
    R [rsp+100],[rsp+104],144,38,SURFACE
    cmp dword ptr [rsp+96],8
    jne 1f
    R [rsp+100],[rsp+104],3,38,LIME
1:  mov eax,[rsp+96]
    lea rdx,[rip+studio_actions]
    mov r8,[rdx+rax*8]
    mov ecx,[rsp+100]
    add ecx,8
    mov edx,[rsp+104]
    add edx,2
    mov r9d,WHITE
    call draw_text
    mov eax,[rsp+96]
    cmp eax,8
    je studio_button_hud_status
    ja studio_button_next
    lea rdx,[rip+studio_action_values]
    mov rdx,[rdx+rax*8]
    mov r8d,[rdx]
    cmp eax,0
    jne 1f
    lea rdx,[rip+studio_preset_names]
    mov r8,[rdx+r8*8]
    jmp studio_button_text
1:  cmp eax,2
    jne 2f
    lea rdx,[rip+studio_corner_names]
    mov r8,[rdx+r8*8]
    jmp studio_button_text
2:  cmp eax,3
    jne 3f
    test r8d,r8d
    jnz 3f
    lea r8,[rip+studio_no_bg]
    jmp studio_button_text
3:  cmp eax,4
    jne 4f
    test r8d,r8d
    jnz 4f
    lea r8,[rip+studio_auto]
    jmp studio_button_text
4:  cmp eax,5
    jne studio_button_num
    lea r8,[rip+studio_off]
    cmp dword ptr [rip+close_to_tray],0
    je studio_button_text
    lea r8,[rip+studio_on]
    jmp studio_button_text
studio_button_hud_status:
    lea r8,[rip+studio_off]
    cmp dword ptr [rip+hud_visible],0
    je studio_button_text
    lea r8,[rip+studio_on]
    jmp studio_button_text
studio_button_num:
    cmp eax,3
    jne 9f
    mov eax,r8d
    imul eax,100
    add eax,127
    xor edx,edx
    mov ecx,255
    div ecx
    mov r8d,eax
    lea rcx,[rip+valbuf]
    lea rdx,[rip+studio_percentfmt]
    call wsprintfA
    lea r8,[rip+valbuf]
    jmp studio_button_text
9:
    lea rcx,[rip+valbuf]
    lea rdx,[rip+num_fmt]
    # Display signed offsets via absolute magnitude and separate sign.
    cmp eax,6
    jb 1f
    test r8d,r8d
    jns 1f
    neg r8d
    lea rdx,[rip+studio_negative]
1:  call wsprintfA
    lea r8,[rip+valbuf]
studio_button_text:
    mov ecx,[rsp+100]
    add ecx,8
    mov edx,[rsp+104]
    add edx,19
    mov r9d,LIME
    mov qword ptr [rsp+32],16
    call text_clipped
studio_button_next:
    cmp dword ptr [rsp+96],1
    je studio_bar_scale
    cmp dword ptr [rsp+96],3
    jne studio_bar_done
    mov eax,[rip+hud_alpha]
    imul eax,128
    xor edx,edx
    mov ecx,255
    div ecx
    jmp studio_bar_draw
studio_bar_scale:
    mov eax,[rip+hud_scale]
    sub eax,75
    imul eax,128
    xor edx,edx
    mov ecx,125
    div ecx
studio_bar_draw:
    mov [rsp+112],eax
    mov ecx,[rsp+100]
    add ecx,8
    mov edx,[rsp+104]
    add edx,34
    R ecx,edx,128,3,GRID
    mov ecx,[rsp+100]
    add ecx,8
    mov edx,[rsp+104]
    add edx,34
    R ecx,edx,[rsp+112],3,LIME
studio_bar_done:
    inc dword ptr [rsp+96]
    cmp dword ptr [rsp+96],12
    jb studio_button_loop
    F small
    T 300,420,studio_metric_hint,MUTED
    mov dword ptr [rsp+96],0
studio_metric_loop:
    mov eax,[rsp+96]
    mov ecx,eax
    and ecx,1
    imul ecx,150
    add ecx,300
    mov [rsp+100],ecx
    shr eax,1
    imul eax,29
    add eax,442
    mov [rsp+104],eax
    mov eax,[rsp+96]
    cmp eax,8
    jb 8f
    inc eax
8:  mov [rsp+112],eax
    mov r8d,SURFACE
    bt dword ptr [rip+hud_mask],eax
    jnc 1f
    mov r8d,GRID
1:  mov [rsp+108],r8d
    R [rsp+100],[rsp+104],144,25,[rsp+108]
    mov eax,[rsp+112]
    bt dword ptr [rip+hud_mask],eax
    jnc 1f
    R [rsp+100],[rsp+104],3,25,LIME
1:  mov eax,[rsp+112]
    lea rdx,[rip+studio_labels]
    mov r8,[rdx+rax*8]
    mov ecx,[rsp+100]
    add ecx,7
    mov edx,[rsp+104]
    add edx,4
    mov r9d,MUTED
    mov eax,[rsp+112]
    bt dword ptr [rip+hud_mask],eax
    jnc 2f
    mov r9d,LIME
2:  call draw_text
    inc dword ptr [rsp+96]
    cmp dword ptr [rsp+96],12
    jb studio_metric_loop
    cmp dword ptr [rip+hud_visible],0
    jne 9f
    call hud_monitor
9:  mov ecx,610
    mov edx,164
    call render_hud_card
    call studio_map_geometry
    F small
    R 610,[rip+studio_gpu_y],264,26,SURFACE
    lea r8,[rip+studio_gpu_pdh]
    test dword ptr [rip+hud_mask],0x4000
    jz 1f
    lea r8,[rip+studio_gpu_nvml]
1:  mov ecx,618
    mov edx,[rip+studio_gpu_y]
    add edx,5
    mov r9d,PINK
    call draw_text
    R 610,[rip+studio_pin_y],264,26,SURFACE
    lea r8,[rip+studio_pin_auto]
    cmp dword ptr [rip+frame_pinned],0
    je 1f
    lea r8,[rip+studio_pin_fixed]
1:  mov ecx,618
    mov edx,[rip+studio_pin_y]
    add edx,5
    mov r9d,LIME
    call draw_text
    mov ecx,[rip+studio_map_x]
    mov edx,[rip+studio_map_y]
    sub edx,18
    T ecx,edx,studio_map_hint,MUTED
    call render_position_map
    mov eax,[rip+studio_map_y]
    add eax,[rip+studio_map_h]
    add eax,24
    cmp eax,[rip+winh]
    jae 8f
    mov ecx,[rip+studio_map_x]
    mov edx,[rip+studio_map_y]
    add edx,[rip+studio_map_h]
    add edx,6
    T ecx,edx,studio_note4,MUTED
8:
    R 300,681,294,28,SURFACE
    cmp dword ptr [rip+frame_offer],0
    je 1f
    R 300,681,294,28,LIME
1:  F small
    call frame_format
    mov r8,rax
    mov ecx,307
    mov edx,686
    mov r9d,LIME
    cmp dword ptr [rip+frame_offer],0
    je 1f
    mov r9d,INK
1:  mov qword ptr [rsp+32],33
    call text_clipped
    # Compact capture diagnostics: session totals, not FPS. Visible in minimum window.
    cmp dword ptr [rip+frame_on],0
    jne 1f
    cmp dword ptr [rip+frame_error],0
    je studio_source_mode
    lea rcx,[rip+valbuf]
    lea rdx,[rip+studio_stage_fmt]
    mov r8d,[rip+frame_stage]
    mov r9d,[rip+frame_error]
    call wsprintfA
    T 300,711,valbuf,MUTED
    jmp studio_source_mode
1:  lea rcx,[rip+valbuf]
    lea rdx,[rip+studio_sources_fmt]
    mov r8d,[rip+frame_dxgi_error]
    mov r9d,[rip+frame_kernel_error]
    call wsprintfA
    T 300,711,valbuf,MUTED
    cmp dword ptr [rip+winh],810
    jb studio_source_mode
    lea rcx,[rip+valbuf]
    lea rdx,[rip+studio_diag_dx]
    mov r8d,[rip+frame_dx_raw]
    mov r9d,[rip+frame_dx_type]
    mov eax,[rip+frame_dx_pid]
    mov [rsp+32],rax
    mov eax,[rip+frame_dx_accept]
    mov [rsp+40],rax
    call wsprintfA
    T 300,729,valbuf,MUTED
    lea rcx,[rip+valbuf]
    lea rdx,[rip+studio_diag_k]
    mov r8d,[rip+frame_k_raw]
    mov r9d,[rip+frame_k_type]
    mov eax,[rip+frame_k_pid]
    mov [rsp+32],rax
    mov eax,[rip+frame_k_accept]
    mov [rsp+40],rax
    call wsprintfA
    T 300,747,valbuf,MUTED
    T 300,765,studio_diag_hint,MUTED
    lea rcx,[rip+valbuf]
    lea rdx,[rip+studio_warmup_fmt]
    mov r8d,[rip+frame_sample_count_ui]
    call wsprintfA
    T 300,783,valbuf,MUTED
studio_source_mode:
    R 300,632,294,22,SURFACE
    # Source mode control before profile status
    lea r8,[rip+studio_mode_auto]
    cmp dword ptr [rip+frame_mode],0
    je 7f
    lea r8,[rip+studio_mode_kernel]
7:  mov ecx,300
    mov edx,635
    mov r9d,LIME
    call draw_text
    mov eax,[rip+studio_status]
    lea r8,[rip+studio_unsaved]
    cmp eax,1
    jne 1f
    lea r8,[rip+studio_saved]
1:  cmp eax,2
    jne 2f
    lea r8,[rip+studio_save_fail]
2:  mov ecx,300
    mov edx,657
    mov r9d,WHITE
    call draw_text
leave
# Click actions match the drawn control rectangles. X/Y offsets cycle in 24px steps.
enter studio_click
    mov [rip+studio_input_x],ecx
    mov dword ptr [rip+studio_dragging],0
    mov [rsp+96],ecx
    mov [rsp+100],edx
    cmp ecx,610
    jb studio_controls_click
    call studio_map_geometry
    mov ecx,[rsp+96]
    mov edx,[rsp+100]
    cmp ecx,874
    jae 8f
    mov eax,edx
    sub eax,[rip+studio_gpu_y]
    js 8f
    cmp eax,26
    jae 1f
    xor dword ptr [rip+hud_mask],0x4000
    jmp studio_changed
1:  sub edx,[rip+studio_pin_y]
    js 8f
    cmp edx,26
    jae 8f
    call frame_pin_toggle
    jmp studio_yes
8:  mov ecx,[rsp+96]
    mov edx,[rsp+100]
    sub ecx,[rip+studio_map_x]
    js studio_no
    cmp ecx,[rip+studio_map_w]
    jae studio_no
    sub edx,[rip+studio_map_y]
    js studio_no
    cmp edx,[rip+studio_map_h]
    jae studio_no
    mov dword ptr [rip+studio_dragging],1
    mov ecx,[rsp+96]
    mov edx,[rsp+100]
    call studio_place
    jmp studio_changed
studio_controls_click:
    cmp ecx,300
    jb studio_no
    cmp ecx,594
    jae studio_no
    cmp edx,632
    jb 9f
    cmp edx,654
    jae 1f
    call frame_cycle_mode
    jmp studio_yes
1:  cmp edx,681
    jb studio_no
    cmp edx,709
    jae studio_no
    call frame_toggle
    jmp studio_yes
9:
    cmp ecx,300
    jb studio_no
    cmp ecx,594
    jae studio_no
    sub ecx,300
    mov [rsp+96],edx
    mov eax,ecx
    xor edx,edx
    mov ecx,150
    div ecx
    cmp edx,144
    jae studio_no
    mov [rsp+100],eax
    mov eax,[rsp+96]
    cmp eax,164
    jb studio_no
    cmp eax,412
    jae studio_metric_click
    sub eax,164
    xor edx,edx
    mov ecx,42
    div ecx
    cmp edx,38
    jae studio_no
    lea eax,[rax*2]
    add eax,[rsp+100]
    lea rdx,[rip+studio_dispatch]
    jmp qword ptr [rdx+rax*8]
studio_metric_click:
    cmp eax,442
    jb studio_no
    sub eax,442
    xor edx,edx
    mov ecx,29
    div ecx
    cmp eax,6
    jae studio_no
    cmp edx,25
    jae studio_no
    lea ecx,[rax*2]
    add ecx,[rsp+100]
    cmp ecx,8
    jb 8f
    inc ecx
8:  cmp dword ptr [rip+hud_preset],0
    jne 9f
    cmp ecx,2
    jb 9f
    mov dword ptr [rip+hud_preset],1
9:  btc dword ptr [rip+hud_mask],ecx
    test dword ptr [rip+hud_mask],0x1eff
    jne studio_changed
    bts dword ptr [rip+hud_mask],ecx
    jmp studio_no
studio_preset_action:
    call hud_cycle_preset
    jmp studio_changed
studio_scale_action:
    mov eax,[rsp+96]
    cmp eax,192
    jb 1f
    mov ecx,[rip+studio_input_x]
    mov edx,eax
    mov dword ptr [rip+studio_dragging],2
    call studio_drag_value
    jmp studio_changed
1:     add dword ptr [rip+hud_scale],25
    cmp dword ptr [rip+hud_scale],200
    jbe studio_changed
    mov dword ptr [rip+hud_scale],75
    jmp studio_changed
studio_corner_action:
    call hud_cycle_corner
    jmp studio_changed
studio_alpha_action:
    mov eax,[rsp+96]
    cmp eax,234
    jb 1f
    mov ecx,[rip+studio_input_x]
    mov edx,eax
    mov dword ptr [rip+studio_dragging],3
    call studio_drag_value
    jmp studio_changed
1:     call hud_cycle_alpha
    jmp studio_changed
studio_monitor_action:
    call hud_monitor
    inc dword ptr [rip+hud_monitor_index]
    mov eax,[rip+monitor_count]
    cmp [rip+hud_monitor_index],eax
    jbe 1f
    mov dword ptr [rip+hud_monitor_index],0
1:  call hud_monitor
    jmp studio_changed
studio_close_action:
    xor dword ptr [rip+close_to_tray],1
    jmp studio_changed
studio_x_action:
    add dword ptr [rip+hud_offset_x],24
    cmp dword ptr [rip+hud_offset_x],4096
    jle studio_changed
    mov dword ptr [rip+hud_offset_x],-4096
    jmp studio_changed
studio_y_action:
    add dword ptr [rip+hud_offset_y],24
    cmp dword ptr [rip+hud_offset_y],4096
    jle studio_changed
    mov dword ptr [rip+hud_offset_y],-4096
    jmp studio_changed
studio_toggle_action:
    call toggle_hud
    jmp studio_yes
studio_hide_action:
    call toggle_background
    jmp studio_yes
studio_save_action:
    call profile_save
    jmp studio_yes
studio_reset_action:
    lea rdx,[rip+profile_defaults]
    lea r8,[rip+profile]
    mov ecx,10
1:  mov eax,[rdx]
    mov [r8],eax
    add rdx,4
    add r8,4
    dec ecx
    jnz 1b
    call hud_monitor
studio_changed:
    mov dword ptr [rip+studio_status],0
    cmp dword ptr [rip+hud_visible],0
    je studio_yes
    call hud_layout
studio_yes:
    mov eax,1
    jmp studio_done
studio_no:
    xor eax,eax
studio_done:
leave
# Aspect-correct monitor canvas. At wide sizes, use independent right column.
enter studio_map_geometry
    call hud_bounds
    mov dword ptr [rip+studio_map_x],610
    mov eax,[rip+hud_logical_h]
    add eax,176 # preview top + 12 px separation
    mov [rip+studio_gpu_y],eax
    add eax,32
    mov [rip+studio_pin_y],eax
    add eax,48 # control height + gap + map label
    mov [rip+studio_map_y],eax
    cmp dword ptr [rip+winw],1280
    jb 1f
    mov dword ptr [rip+studio_map_x],898
    mov dword ptr [rip+studio_map_y],164
1:  mov eax,[rip+winw]
    sub eax,[rip+studio_map_x]
    sub eax,20
    mov ecx,264
    cmp dword ptr [rip+winw],1280
    jb 7f
    mov ecx,360
7:  cmp eax,ecx
    cmovg eax,ecx
    mov [rip+studio_map_w],eax
    mov eax,[rip+winh]
    sub eax,[rip+studio_map_y]
    sub eax,48
    mov [rip+studio_map_h],eax
    mov ecx,[rip+hud_right]
    sub ecx,[rip+hud_left]
    mov r8d,[rip+hud_bottom]
    sub r8d,[rip+hud_top]
    test ecx,ecx
    jle 2f
    test r8d,r8d
    jle 2f
    mov eax,[rip+studio_map_w]
    imul eax,r8d
    cdq
    idiv ecx
    cmp eax,[rip+studio_map_h]
    ja 3f
    mov [rip+studio_map_h],eax
    jmp 2f
3:  mov eax,[rip+studio_map_h]
    imul eax,ecx
    cdq
    idiv r8d
    mov [rip+studio_map_w],eax
2:  cmp dword ptr [rip+studio_map_w],2
    jge 4f
    mov dword ptr [rip+studio_map_w],2
4:  cmp dword ptr [rip+studio_map_h],2
    jge 5f
    mov dword ptr [rip+studio_map_h],2
5: leave
enter studio_place
    sub ecx,[rip+studio_map_x]
    xor eax,eax
    test ecx,ecx
    cmovs ecx,eax
    mov eax,[rip+studio_map_w]
    dec eax
    cmp ecx,eax
    cmovg ecx,eax
    mov [rsp+96],ecx
    sub edx,[rip+studio_map_y]
    xor eax,eax
    test edx,edx
    cmovs edx,eax
    mov eax,[rip+studio_map_h]
    dec eax
    cmp edx,eax
    cmovg edx,eax
    mov [rsp+100],edx
    mov eax,[rip+hud_right]
    sub eax,[rip+hud_left]
    sub eax,[rip+hud_pixel_w]
    imul eax,[rsp+96]
    cdq
    mov ecx,[rip+studio_map_w]
    dec ecx
    idiv ecx
    sub eax,12
    cmp eax,4096
    jle 1f
    mov eax,4096
1:  mov [rip+hud_offset_x],eax
    mov eax,[rip+hud_bottom]
    sub eax,[rip+hud_top]
    sub eax,[rip+hud_pixel_h]
    imul eax,[rsp+100]
    cdq
    mov ecx,[rip+studio_map_h]
    dec ecx
    idiv ecx
    sub eax,12
    cmp eax,4096
    jle 2f
    mov eax,4096
2:  mov [rip+hud_offset_y],eax
    mov dword ptr [rip+hud_corner],0
leave
enter studio_drag_value
    sub ecx,458
    xor eax,eax
    test ecx,ecx
    cmovs ecx,eax
    mov eax,128
    cmp ecx,eax
    cmovg ecx,eax
    cmp dword ptr [rip+studio_dragging],2
    jne 1f
    imul eax,ecx,125
    add eax,64
    shr eax,7
    add eax,75
    mov [rip+hud_scale],eax
    jmp 2f
1:  imul eax,ecx,255
    add eax,64
    shr eax,7
    mov [rip+hud_alpha],eax
2: leave
enter studio_drag
    cmp dword ptr [rip+studio_dragging],0
    je 3f
    cmp dword ptr [rip+studio_dragging],1
    jne 1f
    call studio_place
    jmp 2f
1:  call studio_drag_value
2:  mov dword ptr [rip+studio_status],0
    cmp dword ptr [rip+hud_visible],0
    je 3f
    call hud_layout
3: leave
enter render_position_map
    R [rip+studio_map_x],[rip+studio_map_y],[rip+studio_map_w],[rip+studio_map_h],SURFACE
    R [rip+studio_map_x],[rip+studio_map_y],[rip+studio_map_w],1,GRID
    mov eax,[rip+hud_right]
    sub eax,[rip+hud_left]
    test eax,eax
    jle position_done
    mov [rsp+96],eax
    mov eax,[rip+hud_bottom]
    sub eax,[rip+hud_top]
    test eax,eax
    jle position_done
    mov [rsp+100],eax
    mov eax,[rip+hud_pos_x]
    sub eax,[rip+hud_left]
    imul eax,[rip+studio_map_w]
    xor edx,edx
    div dword ptr [rsp+96]
    add eax,[rip+studio_map_x]
    mov [rsp+104],eax
    mov eax,[rip+hud_pos_y]
    sub eax,[rip+hud_top]
    imul eax,[rip+studio_map_h]
    xor edx,edx
    div dword ptr [rsp+100]
    add eax,[rip+studio_map_y]
    mov [rsp+108],eax
    mov eax,[rip+hud_pixel_w]
    imul eax,[rip+studio_map_w]
    xor edx,edx
    div dword ptr [rsp+96]
    mov [rsp+112],eax
    mov eax,[rip+hud_pixel_h]
    imul eax,[rip+studio_map_h]
    xor edx,edx
    div dword ptr [rsp+100]
    mov [rsp+116],eax
    R [rsp+104],[rsp+108],[rsp+112],[rsp+116],GRID
    cmp dword ptr [rsp+112],3
    jb position_done
    R [rsp+104],[rsp+108],3,[rsp+116],LIME
position_done:
leave
.section .rdata,"dr"
nav_studio: .asciz "Overlay Studio"
frame_line_generic: .asciz "%s FPS~"
frame_line_cpu: .asciz "CPU %s%%"
frame_line_gpu: .asciz "GPUe %s%%"
frame_line_nvml: .asciz "GPU0 %s%%"
frame_line_cpu_na: .asciz "CPU %s"
frame_line_gpu_na: .asciz "GPUe %s"
frame_line_nvml_na: .asciz "GPU0 %s"
strip_gpu_nvml: .asciz "GPU0"
studio_gpu_pdh: .asciz "GPU: PDH ENGINE / CLICK"
studio_gpu_nvml: .asciz "GPU: NVML #0 / CLICK"
studio_pin_auto: .asciz "TARGET AUTO / CTRL+SHIFT+L"
studio_pin_fixed: .asciz "TARGET LOCKED / CTRL+SHIFT+L"
frame_avg_label: .asciz "AVG %s"
frame_low_label: .asciz "1%% %s"
frame_low01_label: .asciz "0.1%% %s"
frame_interval_label: .asciz "FRAME %u.%u ms"
frame_time_na: .asciz "FRAME N/A ms"
frame_num_fmt: .asciz "%u"
frame_na: .asciz "N/A"
studio_sources_fmt: .asciz "PROVIDER ERR / DX %u / K %u"
studio_stage_fmt: .asciz "ETW STAGE %u / ERROR %u"
studio_diag_dx: .asciz "DX %u / %u / %u / %u"
studio_diag_k: .asciz "K  %u / %u / %u / %u"
studio_warmup_fmt: .asciz "HISTORY %u/2048 / LOW 100/1000"
studio_diag_hint: .asciz "RAW / TYPE / PID / INTERVALS"
studio_mode_auto: .asciz "SOURCE: AUTO / G"
studio_mode_kernel: .asciz "SOURCE: KERNEL / G"
studio_title: .asciz "Overlay Studio"
studio_controls: .asciz "Appearance & profile"
studio_preview: .asciz "HUD preview / 100%"
studio_metric_hint: .asciz "Hardware metrics / click to toggle"
studio_paused: .asciz "PAUSED"
studio_map_hint: .asciz "Position / click or drag"
studio_note2: .asciz "Click or drag to place HUD"
studio_note3: .asciz "TRANSPARENT / SOLID TEXT"
studio_note4: .asciz "HUD: windowed / borderless only."
studio_unsaved: .asciz "PROFILE / AUTO SAVE"
studio_saved: .asciz "PROFILE SAVED"
studio_save_fail: .asciz "SAVE FAILED / SESSION ONLY"
studio_pidfmt: .asciz "PID %u"
studio_percentfmt: .asciz "%u%%"
studio_negative: .asciz "-%u"
studio_minimal: .asciz "MINIMAL"
studio_compact: .asciz "COMPACT"
studio_advanced: .asciz "ADVANCED"
studio_full: .asciz "FULL"
studio_tl: .asciz "TOP LEFT"
studio_tr: .asciz "TOP RIGHT"
studio_bl: .asciz "BOTTOM LEFT"
studio_br: .asciz "BOTTOM RIGHT"
studio_no_bg: .asciz "TRANSPARENT"
studio_auto: .asciz "ACTIVE WINDOW"
studio_on: .asciz "ON"
studio_off: .asciz "OFF"
.p2align 3
studio_preset_names: .quad studio_minimal,studio_compact,studio_advanced,studio_full
studio_corner_names: .quad studio_tl,studio_tr,studio_bl,studio_br
profile_key: .asciz "Software\\ProcScope"
profile_value: .asciz "OverlayProfileV2"
profile_value_v1: .asciz "OverlayProfileV1"
studio_l0: .asciz "CPU LOAD"
studio_l1: .asciz "GPU LOAD"
studio_l2: .asciz "RAM"
studio_l3: .asciz "VRAM USED"
studio_l4: .asciz "GPU TEMP #0"
studio_l5: .asciz "GPU POWER #0"
studio_l6: .asciz "CORE MHz #0"
studio_l7: .asciz "MEM MHz #0"
studio_l8: .asciz "FAN #0"
studio_l9: .asciz "DISK READ"
studio_l10: .asciz "DISK WRITE"
studio_l11: .asciz "NET RX"
studio_l12: .asciz "NET TX"
studio_l13: .asciz "SELF WS"
studio_a0: .asciz "PRESET"
studio_a1: .asciz "SCALE %"
studio_a2: .asciz "CORNER"
studio_a3: .asciz "OPACITY %"
studio_a4: .asciz "MONITOR"
studio_a5: .asciz "CLOSE TO TRAY"
studio_a6: .asciz "X OFFSET px"
studio_a7: .asciz "Y OFFSET px"
studio_a8: .asciz "SHOW / HIDE HUD"
studio_a9: .asciz "HIDE WINDOW"
studio_a10: .asciz "SAVE NOW"
studio_a11: .asciz "RESET DEFAULTS"
.p2align 3
studio_labels: .quad studio_l0,studio_l1,studio_l2,studio_l3,studio_l4,studio_l5,studio_l6,studio_l7,studio_l8,studio_l9,studio_l10,studio_l11,studio_l12,studio_l13
strip_l0: .asciz "CPU"
strip_l1: .asciz "GPUe"
strip_l2: .asciz "RAM"
strip_l3: .asciz "VRAM"
strip_l4: .asciz "TEMP #0"
strip_l5: .asciz "POWER #0"
strip_l6: .asciz "CORE MHz"
strip_l7: .asciz "MEM MHz"
strip_l8: .asciz "FAN #0"
strip_l9: .asciz "DISK R"
strip_l10: .asciz "DISK W"
strip_l11: .asciz "NET RX"
strip_l12: .asciz "NET TX"
strip_l13: .asciz "SELF WS"
.p2align 3
strip_labels: .quad strip_l0,strip_l1,strip_l2,strip_l3,strip_l4,strip_l5,strip_l6,strip_l7,strip_l8,strip_l9,strip_l10,strip_l11,strip_l12,strip_l13
studio_actions: .quad studio_a0,studio_a1,studio_a2,studio_a3,studio_a4,studio_a5,studio_a6,studio_a7,studio_a8,studio_a9,studio_a10,studio_a11
studio_action_values: .quad hud_preset,hud_scale,hud_corner,hud_alpha,hud_monitor_index,close_to_tray,hud_offset_x,hud_offset_y
studio_dispatch: .quad studio_preset_action,studio_scale_action,studio_corner_action,studio_alpha_action,studio_monitor_action,studio_close_action,studio_x_action,studio_y_action,studio_toggle_action,studio_hide_action,studio_save_action,studio_reset_action
studio_metrics: .quad render_values,render_values+28,render_values+4,render_values+32,render_sensors+4,render_sensors+8,render_sensors+12,render_sensors+16,render_sensors+20,render_values+8,render_values+12,render_values+16,render_values+20,render_self_ws
studio_units: .long 0,0,0,2,3,4,5,5,0,1,1,1,1,2
studio_extra_formats: .quad disk_temp_fmt,sensor_power_fmt,sensor_mhz_fmt
studio_colors: .long LIME,PINK,CYAN,PINK,PINK,PINK,PINK,PINK,PINK,ORANGE,YELLOW,BLUE,PURPLE,WHITE
studio_masks: .long 3,15,63,0x1eff
profile_defaults: .long 0x31535048,2,63,0,210,100,0,0,0,0
.data
.p2align 3
profile: .long 0x31535048
hud_preset: .long 2
hud_mask: .long 63
hud_corner: .long 0
hud_alpha: .long 210
hud_scale: .long 100
hud_monitor_index: .long 0
hud_offset_x: .long 0
hud_offset_y: .long 0
close_to_tray: .long 0
hud_logical_w: .long 264
hud_logical_h: .long 128
hud_pixel_w: .long 264
hud_pixel_h: .long 278
.bss
.p2align 3
profile_input: .zero 40
profile_committed: .zero 40
frame_num_buf: .zero 16
monitor_handles: .zero 128
monitor_count: .zero 4
studio_status: .zero 4
studio_input_x: .zero 4
studio_dragging: .zero 4
studio_gpu_y: .zero 4
studio_pin_y: .zero 4
studio_map_x: .zero 4
studio_map_y: .zero 4
studio_map_w: .zero 4
studio_map_h: .zero 4
hud_origin_x: .zero 4
hud_origin_y: .zero 4
hud_pos_x: .zero 4
hud_pos_y: .zero 4
.text
