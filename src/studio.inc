# UI-owned profile. Registry writes happen only on explicit Save.
# Versioned binary, all fields validated before commit, never auto-enable HUD.
enter profile_load
    mov dword ptr [rsp+96],40
    mov rcx,-2147483647 # HKCU sign extended
    lea rdx,[rip+profile_key]
    lea r8,[rip+profile_value]
    mov r9d,8 # RRF_RT_REG_BINARY
    mov qword ptr [rsp+32],0
    lea rax,[rip+profile_input]
    mov [rsp+40],rax
    lea rax,[rsp+96]
    mov [rsp+48],rax
    call RegGetValueA
    test eax,eax
    jnz profile_load_done
    cmp dword ptr [rsp+96],40
    jne profile_load_done
    lea rcx,[rip+profile_input]
    call profile_validate
    test eax,eax
    jz profile_load_done
    lea rdx,[rip+profile_input]
    lea r8,[rip+profile]
    mov ecx,10
1:  mov eax,[rdx]
    mov [r8],eax
    add rdx,4
    add r8,4
    dec ecx
    jnz 1b
profile_load_done:
leave
# RCX -> 40-byte profile; return 1 iff valid.
profile_validate:
    xor eax,eax
    cmp dword ptr [rcx],0x31535048
    jne 1f
    cmp dword ptr [rcx+4],3
    ja 1f
    cmp dword ptr [rcx+8],1
    jb 1f
    cmp dword ptr [rcx+8],0x3fff
    ja 1f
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
1: leave
hud_apply_preset:
    mov eax,[rip+hud_preset]
    lea rdx,[rip+studio_masks]
    mov eax,[rdx+rax*4]
    mov [rip+hud_mask],eax
    ret
hud_dimensions:
    mov eax,[rip+hud_mask]
    xor ecx,ecx
1:  test eax,eax
    jz 2f
    lea edx,[eax-1]
    and eax,edx
    inc ecx
    jmp 1b
2:  inc ecx
    shr ecx,1
    imul ecx,48
    add ecx,38
    mov [rip+hud_logical_h],ecx
    ret
# Single source of truth for HUD and preview. ECX/EDX logical origin.
enter render_hud_card
    mov [rip+hud_origin_x],ecx
    mov [rip+hud_origin_y],edx
    call hud_dimensions
    R [rip+hud_origin_x],[rip+hud_origin_y],360,[rip+hud_logical_h],BG
    R [rip+hud_origin_x],[rip+hud_origin_y],4,[rip+hud_logical_h],LIME
    F medium
    mov ecx,[rip+hud_origin_x]
    add ecx,12
    mov edx,[rip+hud_origin_y]
    add edx,4
    T ecx,edx,studio_brand,WHITE
    F small
    mov ecx,[rip+hud_origin_x]
    add ecx,274
    mov edx,[rip+hud_origin_y]
    add edx,8
    lea r8,[rip+studio_live]
    cmp dword ptr [rip+paused],0
    je 1f
    lea r8,[rip+studio_paused]
1:  mov r9d,LIME
    call draw_text
    mov ecx,[rip+hud_origin_x]
    add ecx,10
    mov edx,[rip+hud_origin_y]
    add edx,31
    R ecx,edx,340,1,GRID
    mov dword ptr [rsp+96],0
    mov dword ptr [rsp+100],0
hud_cell_loop:
    mov eax,[rsp+96]
    bt dword ptr [rip+hud_mask],eax
    jnc hud_cell_next
    mov eax,[rsp+100]
    mov ecx,eax
    and ecx,1
    imul ecx,174
    add ecx,[rip+hud_origin_x]
    add ecx,10
    mov [rsp+104],ecx
    shr eax,1
    imul eax,48
    add eax,[rip+hud_origin_y]
    add eax,35
    mov [rsp+108],eax
    mov eax,[rsp+96]
    lea rdx,[rip+studio_colors]
    mov eax,[rdx+rax*4]
    mov [rsp+112],eax
    mov eax,SURFACE
    cmp dword ptr [rip+hud_alpha],0
    jne 1f
    mov eax,BG
1:  R [rsp+104],[rsp+108],166,44,eax
    R [rsp+104],[rsp+108],2,44,[rsp+112]
    F small
    mov eax,[rsp+96]
    lea rdx,[rip+studio_labels]
    mov r8,[rdx+rax*8]
    mov ecx,[rsp+104]
    add ecx,7
    mov edx,[rsp+108]
    add edx,2
    mov r9d,MUTED
    call draw_text
    mov eax,[rsp+96]
    lea rdx,[rip+studio_metrics]
    mov rdx,[rdx+rax*8]
    mov eax,[rdx]
    mov [rsp+116],eax
    mov ecx,[rsp+96]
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
    F medium
    mov ecx,[rsp+104]
    add ecx,7
    mov edx,[rsp+108]
    add edx,15
    T ecx,edx,valbuf,[rsp+112]
    # Percent metrics get a proportional bar, never draw N/A as zero.
    cmp dword ptr [rsp+120],0
    jne hud_cell_count
    cmp dword ptr [rsp+116],0
    jl hud_cell_count
    mov ecx,[rsp+104]
    add ecx,7
    mov edx,[rsp+108]
    add edx,39
    R ecx,edx,150,3,GRID
    mov eax,[rsp+116]
    mov ecx,100
    cmp eax,ecx
    cmova eax,ecx
    imul eax,3
    shr eax,1
    mov ecx,[rsp+104]
    add ecx,7
    mov edx,[rsp+108]
    add edx,39
    R ecx,edx,eax,3,[rsp+112]
hud_cell_count:
    cmp dword ptr [rip+hud_preset],2
    jb 1f
    cmp dword ptr [rsp+96],1
    ja 1f
    mov ecx,[rsp+104]
    add ecx,85
    mov edx,[rsp+108]
    add edx,18
    mov r8d,[rsp+96]
    mov r9d,[rsp+112]
    call hud_spark
1:  inc dword ptr [rsp+100]
hud_cell_next:
    inc dword ptr [rsp+96]
    cmp dword ptr [rsp+96],14
    jb hud_cell_loop
leave
# CPU/GPU mini-spark, last 60 ring samples on a fixed 0..100 scale.
# ECX x, EDX y, R8D metric (0 CPU, 1 GPU), R9D color.
enter hud_spark
    mov [rsp+96],ecx
    mov [rsp+100],edx
    mov [rsp+104],r9d
    lea rax,[rip+render_history]
    test r8d,r8d
    jz 1f
    add rax,7*480
1:  mov [rsp+112],rax
    mov rcx,[rip+drawdc]
    call SaveDC
    test eax,eax
    jz hud_spark_done
    mov [rsp+108],eax
    mov ecx,19
    call GetStockObject
    mov rdx,rax
    mov rcx,[rip+drawdc]
    call SelectObject
    mov rcx,[rip+drawdc]
    mov edx,[rsp+104]
    call SetDCPenColor
    mov eax,[rip+render_next_slot]
    add eax,60
    cmp eax,120
    jb 1f
    sub eax,120
1:  mov [rsp+120],eax
    mov dword ptr [rsp+124],0
    mov dword ptr [rsp+128],0
hud_spark_loop:
    mov rax,[rsp+112]
    mov ecx,[rsp+120]
    mov eax,[rax+rcx*4]
    test eax,eax
    js hud_spark_gap
    mov ecx,100
    cmp eax,ecx
    cmova eax,ecx
    imul eax,17
    xor edx,edx
    div ecx
    mov r8d,17
    sub r8d,eax
    add r8d,[rsp+100]
    mov eax,[rsp+124]
    imul eax,72
    xor edx,edx
    mov ecx,59
    div ecx
    mov edx,eax
    add edx,[rsp+96]
    mov rcx,[rip+drawdc]
    cmp dword ptr [rsp+128],0
    jne hud_spark_line
    xor r9d,r9d
    call MoveToEx
    mov dword ptr [rsp+128],1
    jmp hud_spark_next
hud_spark_line:
    call LineTo
    jmp hud_spark_next
hud_spark_gap:
    mov dword ptr [rsp+128],0
hud_spark_next:
    inc dword ptr [rsp+120]
    cmp dword ptr [rsp+120],120
    jb 1f
    mov dword ptr [rsp+120],0
1:  inc dword ptr [rsp+124]
    cmp dword ptr [rsp+124],60
    jb hud_spark_loop
    mov rcx,[rip+drawdc]
    mov edx,[rsp+108]
    call RestoreDC
hud_spark_done:
leave
# Studio layout: fixed logical coordinates, guaranteed minimum 1020x750.
enter render_studio
    mov eax,[rip+winw]
    sub eax,320
    R 300,96,eax,34,LIME
    F medium
    T 312,102,studio_title,INK
    F small
    T 300,140,studio_controls,MUTED
    T 610,140,studio_preview,MUTED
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
    R [rsp+100],[rsp+104],3,38,LIME
    mov eax,[rsp+96]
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
    call draw_text
studio_button_next:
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
    mov r8d,SURFACE
    bt dword ptr [rip+hud_mask],eax
    jnc 1f
    mov r8d,GRID
1:  mov [rsp+108],r8d
    R [rsp+100],[rsp+104],144,25,[rsp+108]
    mov eax,[rsp+96]
    bt dword ptr [rip+hud_mask],eax
    jnc 1f
    R [rsp+100],[rsp+104],3,25,LIME
1:  mov eax,[rsp+96]
    lea rdx,[rip+studio_labels]
    mov r8,[rdx+rax*8]
    mov ecx,[rsp+100]
    add ecx,7
    mov edx,[rsp+104]
    add edx,4
    mov r9d,MUTED
    mov eax,[rsp+96]
    bt dword ptr [rip+hud_mask],eax
    jnc 2f
    mov r9d,LIME
2:  call draw_text
    inc dword ptr [rsp+96]
    cmp dword ptr [rsp+96],14
    jb studio_metric_loop
    mov ecx,610
    mov edx,164
    call render_hud_card
    F small
    T 610,542,studio_map_hint,MUTED
    call render_position_map
    T 610,663,studio_note2,MUTED
    T 610,681,studio_note3,MUTED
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
    cmp ecx,610
    jb studio_controls_click
    cmp ecx,970
    jae studio_no
    cmp edx,558
    jb studio_no
    cmp edx,654
    jae studio_no
    sub ecx,610
    sub edx,558
    mov [rsp+96],ecx
    mov [rsp+100],edx
    # Refresh monitor only if HUD not active: keep current target while shown.
    cmp dword ptr [rip+hud_visible],0
    jne 1f
    call hud_monitor
1:  call hud_bounds
    mov eax,[rip+hud_right]
    sub eax,[rip+hud_left]
    sub eax,[rip+hud_pixel_w]
    imul eax,[rsp+96]
    cdq
    mov ecx,359
    idiv ecx
    sub eax,12
    mov [rip+hud_offset_x],eax
    mov eax,[rip+hud_bottom]
    sub eax,[rip+hud_top]
    sub eax,[rip+hud_pixel_h]
    imul eax,[rsp+100]
    cdq
    mov ecx,95
    idiv ecx
    sub eax,12
    mov [rip+hud_offset_y],eax
    # Bound persisted offsets even on unusually large monitor desktops.
    mov eax,4096
    cmp [rip+hud_offset_x],eax
    cmovle eax,[rip+hud_offset_x]
    mov [rip+hud_offset_x],eax
    mov eax,4096
    cmp [rip+hud_offset_y],eax
    cmovle eax,[rip+hud_offset_y]
    mov [rip+hud_offset_y],eax
    mov dword ptr [rip+hud_corner],0
    jmp studio_changed
studio_controls_click:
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
    cmp eax,7
    jae studio_no
    cmp edx,25
    jae studio_no
    lea ecx,[rax*2]
    add ecx,[rsp+100]
    btc dword ptr [rip+hud_mask],ecx
    cmp dword ptr [rip+hud_mask],0
    jne studio_changed
    bts dword ptr [rip+hud_mask],ecx
    jmp studio_no
studio_preset_action:
    call hud_cycle_preset
    jmp studio_changed
studio_scale_action:
    add dword ptr [rip+hud_scale],25
    cmp dword ptr [rip+hud_scale],200
    jbe studio_changed
    mov dword ptr [rip+hud_scale],75
    jmp studio_changed
studio_corner_action:
    call hud_cycle_corner
    jmp studio_changed
studio_alpha_action:
    call hud_cycle_alpha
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
# Normalized placement map, 360x96. Shows the clipped window position.
enter render_position_map
    call hud_bounds
    R 610,558,360,96,SURFACE
    R 610,558,360,1,GRID
    R 610,653,360,1,GRID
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
    imul eax,360
    xor edx,edx
    div dword ptr [rsp+96]
    add eax,610
    mov [rsp+104],eax
    mov eax,[rip+hud_pos_y]
    sub eax,[rip+hud_top]
    imul eax,96
    xor edx,edx
    div dword ptr [rsp+100]
    add eax,558
    mov [rsp+108],eax
    mov eax,[rip+hud_pixel_w]
    imul eax,360
    xor edx,edx
    div dword ptr [rsp+96]
    mov [rsp+112],eax
    mov eax,[rip+hud_pixel_h]
    imul eax,96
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
nav_studio: .asciz "07 / OVERLAY STUDIO"
studio_title: .asciz "07 / OVERLAY STUDIO"
studio_controls: .asciz "PROFILE / CLICK TO CYCLE"
studio_preview: .asciz "LIVE PREVIEW / 100% LOGICAL SIZE"
studio_metric_hint: .asciz "METRICS / CLICK TO TOGGLE"
studio_brand: .asciz "PROC//SCOPE"
studio_live: .asciz "LIVE"
studio_paused: .asciz "PAUSED"
studio_map_hint: .asciz "POSITION / CLICK MAP TO PLACE"
studio_note2: .asciz "Monitor 0 = foreground; 1..16 = display."
studio_note3: .asciz "Opacity 0 = color key; else whole HUD."
studio_note4: .asciz "No FPS yet / windowed or borderless."
studio_unsaved: .asciz "SESSION PROFILE / SAVE TO KEEP"
studio_saved: .asciz "PROFILE SAVED / HKCU"
studio_save_fail: .asciz "SAVE FAILED / SESSION ONLY"
studio_negative: .asciz "-%u"
studio_minimal: .asciz "MINIMAL"
studio_compact: .asciz "COMPACT"
studio_advanced: .asciz "ADVANCED"
studio_full: .asciz "FULL"
studio_tl: .asciz "TOP LEFT"
studio_tr: .asciz "TOP RIGHT"
studio_bl: .asciz "BOTTOM LEFT"
studio_br: .asciz "BOTTOM RIGHT"
studio_no_bg: .asciz "COLOR KEY"
studio_auto: .asciz "FOREGROUND"
studio_on: .asciz "ON"
studio_off: .asciz "OFF"
.p2align 3
studio_preset_names: .quad studio_minimal,studio_compact,studio_advanced,studio_full
studio_corner_names: .quad studio_tl,studio_tr,studio_bl,studio_br
profile_key: .asciz "Software\\ProcScope"
profile_value: .asciz "OverlayProfileV1"
studio_tempfmt: .asciz "%u C"
studio_wfmt: .asciz "%u W"
studio_mhzfmt: .asciz "%u MHz"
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
studio_a3: .asciz "ALPHA / 255"
studio_a4: .asciz "MONITOR"
studio_a5: .asciz "CLOSE TO TRAY"
studio_a6: .asciz "X OFFSET px"
studio_a7: .asciz "Y OFFSET px"
studio_a8: .asciz "TOGGLE HUD"
studio_a9: .asciz "HIDE WINDOW"
studio_a10: .asciz "SAVE PROFILE"
studio_a11: .asciz "RESET DEFAULTS"
.p2align 3
studio_labels: .quad studio_l0,studio_l1,studio_l2,studio_l3,studio_l4,studio_l5,studio_l6,studio_l7,studio_l8,studio_l9,studio_l10,studio_l11,studio_l12,studio_l13
studio_actions: .quad studio_a0,studio_a1,studio_a2,studio_a3,studio_a4,studio_a5,studio_a6,studio_a7,studio_a8,studio_a9,studio_a10,studio_a11
studio_action_values: .quad hud_preset,hud_scale,hud_corner,hud_alpha,hud_monitor_index,close_to_tray,hud_offset_x,hud_offset_y
studio_dispatch: .quad studio_preset_action,studio_scale_action,studio_corner_action,studio_alpha_action,studio_monitor_action,studio_close_action,studio_x_action,studio_y_action,studio_toggle_action,studio_hide_action,studio_save_action,studio_reset_action
studio_metrics: .quad render_values,render_values+28,render_values+4,render_values+32,render_sensors+4,render_sensors+8,render_sensors+12,render_sensors+16,render_sensors+20,render_values+8,render_values+12,render_values+16,render_values+20,render_self_ws
studio_units: .long 0,0,0,2,3,4,5,5,0,1,1,1,1,2
studio_extra_formats: .quad studio_tempfmt,studio_wfmt,studio_mhzfmt
studio_colors: .long LIME,PINK,CYAN,PINK,PINK,PINK,PINK,PINK,PINK,ORANGE,YELLOW,BLUE,PURPLE,WHITE
studio_masks: .long 3,15,511,16383
profile_defaults: .long 0x31535048,2,511,0,210,100,0,0,0,0
.data
.p2align 3
profile: .long 0x31535048
hud_preset: .long 2
hud_mask: .long 511
hud_corner: .long 0
hud_alpha: .long 210
hud_scale: .long 100
hud_monitor_index: .long 0
hud_offset_x: .long 0
hud_offset_y: .long 0
close_to_tray: .long 0
hud_logical_h: .long 278
hud_pixel_w: .long 360
hud_pixel_h: .long 278
.bss
.p2align 3
profile_input: .zero 40
monitor_handles: .zero 128
monitor_count: .zero 4
studio_status: .zero 4
hud_origin_x: .zero 4
hud_origin_y: .zero 4
hud_pos_x: .zero 4
hud_pos_y: .zero 4
.text
