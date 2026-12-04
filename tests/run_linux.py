#!/usr/bin/env python3
"""Assemble the original telemetry module for Linux and mock the Win64 APIs."""
from pathlib import Path
import tempfile, subprocess, re, sys
root=Path(__file__).resolve().parents[1]
main=(root/'src/main.s').read_text()
ui=(root/'src/ui.inc').read_text()
tele=(root/'src/telemetry.inc').read_text()+'\n'+(root/'src/registry.inc').read_text()+'\n'+(root/'src/hardware.inc').read_text()+'\n'+(root/'src/worker.inc').read_text()+'\n'+(root/'src/topology.inc').read_text()+'\n'+(root/'src/instrument.inc').read_text()+'\n'+(root/'src/sensors.inc').read_text().replace('.section .rdata,"dr"','.section .rodata')
data=(root/'src/data.inc').read_text()
# Same instructions, replacing Windows object metadata only.
macros=main[main.index('.macro enter'):main.index('enter start')]
macros='\n'.join(l for l in macros.splitlines() if '.seh_' not in l)
colors='\n'.join(l for l in ui.splitlines() if l.startswith('.equ '))
tele='\n'.join(l for l in tele.splitlines() if not l.strip().startswith('.seh_'))
data=data.replace('.section .rdata,"dr"','.section .rodata')
with tempfile.TemporaryDirectory() as t:
    d=Path(t); a=d/'test.s'; exe=d/'test'
    a.write_text('.intel_syntax noprefix\n.text\n.equ REG_CAP,128\n.equ REG_SIZE,1216\n.globl studio_map_geometry,studio_gpu_y,studio_pin_y,app_state_load,app_state_restore,app_state_begin,app_state_save,app_state_validate,app_state_ready,app_state_loaded,nav_rows,nav_first,frame_pin_toggle,frame_pinned,frame_target_hwnd,frame_target_tid,render_hud_card,hud_logical_w,render_values,render_sensors,worker_delay,registry_clear,registry_publish,disk_sensor_cache,published,published_registry_records,wheel_nav_hit,text_clipped,name_utf8,ui_utf16,window_dimensions,fit_start_window,fit_min_window,instance_restore,instance_acquire,instance_release,local_keys_allowed,format_footer,paused,frame_offer,frame_try_start,frame_toggle,request_elevation,restart_encode,restart_decode,restart_resume,token_elevated,frame_stage,frame_dx_raw,frame_dx_type,frame_dx_pid,frame_dx_accept,frame_k_raw,frame_k_type,frame_k_pid,frame_k_accept,frame_source,frame_source_ui,frame_mode,frame_cycle_mode,frame_kernel_error,frame_dxgi_error,frame_format,frame_start,frame_buffer,frame_stop,frame_refresh,frame_event,frame_stats,frame_accept,frame_freq,frame_pid,frame_on,frame_count,frame_head,frame_samples,frame_rate,frame_ms,frame_low,frame_current,frame_low01,frame_error,frame_lost,frame_sample_count_ui,frame_plot_count,frame_chain,frame_last,studio_map_x,studio_map_y,studio_map_w,studio_map_h,studio_dragging,studio_drag,publish_sample,sensor_history,render_sensor_history,profile_validate,profile_load,profile_save,profile_autosave,profile_mark_clean,profile,studio_click,render_studio,hud_mask,hud_scale,hud_monitor_index,hud_offset_x,hud_offset_y,close_to_tray,studio_status,hud_logical_h,hud_pixel_w,hud_pixel_h,init_background,cleanup_background,toggle_background,toggle_hud,hud_cycle_preset,hud_cycle_alpha,hud_cycle_corner,hud_draw,hud_proc,hud_backdc,hud_buffer_w,hud_buffer_h,hud_visible,hud_preset,hud_alpha,hud_corner,hotkey_mask,tray_ready,hud_window,window,parse_disk_temperature,query_disk_temperature,disk_sensor_on,render_sensor_page,init_sensors,shutdown_sensors,sample_sensors,sensor_values,paint_dashboard,free_frame_buffers,inspect_mouse,draw_inspection,inspect_region_count,inspect_regions,frame_valid,clientrect,paintdc,graph_stats,graph_pick,inspect_x,inspect_y,self_cpu_bp,self_ws_mib,self_private_mib,instrument_records,init_topology,parse_topology,topo_valid,topo_counts,sample_cpu_extra,cpu_mhz,cpu_max_mhz,uptime_min,mem_extra,sample_memory_extra,init_telemetry,sample_all,shutdown_telemetry,values,history,next_slot,core_count,ram_total_mib,ram_used_mib,ac_state,worker_main,refresh_snapshot,pause_generation,published_generation,render_snapshot,snapshot_ready,snapshot_lock,worker_generation,sample_count,registry_records,registry_count,registry_overflow,registry_get,render_explorer,explorer_key,explorer_click,explorer_category,winw,winh,drawdc,font_small,font_medium,font_big,nav_selected,nav_thread_id,nav_matrix_ids,nav_matrix_count,nav_matrix_top,nav_cellw,nav_cellh,nav_count,nav_pos,nav_core_total,ui_dpi,physical_w,physical_h,setup_ui_scale,hardware_gpu_total,hardware_vram_total,render_registry_records,render_registry_count\n'+macros+'\n'+ui+'\n'+(root/'src/explorer.inc').read_text()+'\n'+(root/'src/inspection.inc').read_text()+'\n'+tele+'\n'+(root/'src/sensor_ui.inc').read_text().replace('.section .rdata,"dr"','.section .rodata')+'\n'+(root/'src/background.inc').read_text().replace('.section .rdata,"dr"','.section .rodata')+'\n'+(root/'src/studio.inc').read_text().replace('.section .rdata,"dr"','.section .rodata')+'\n'+(root/'src/frames.inc').read_text().replace('.section .rdata,"dr"','.section .rodata')+'\n'+(root/'src/elevation.inc').read_text().replace('.section .rdata,"dr"','.section .rodata')+'\n'+(root/'src/lifecycle.inc').read_text().replace('.section .rdata,"dr"','.section .rodata')+'\n'+(root/'src/unicode.inc').read_text()+'\n'+(root/'src/window_layout.inc').read_text()+'\n'+(root/'src/app_state.inc').read_text().replace('.section .rdata,"dr"','.section .rodata')+'\n'+data+'\n.section .note.GNU-stack,"",@progbits\n')
    # Exercise the real leaf helper with a test-only C ABI return-value adapter.
    mouse = main[main.index('mouse_logical:'):main.index('.include "telemetry.inc"')]
    with a.open('a') as f:
        f.write('\n.text\n' + mouse + '''
.globl test_mouse_logical
test_mouse_logical:
    sub rsp,40
    call mouse_logical
    mov eax,ecx
    shl rdx,32
    or rax,rdx
    add rsp,40
    ret
''')
    if len(sys.argv)==3 and sys.argv[1]=='--emit':
        Path(sys.argv[2]).write_text(a.read_text())
        sys.exit(0)
    subprocess.run(['clang','-no-pie',str(a),str(root/'tests/telemetry_test.c'),'-o',str(exe)],check=True)
    subprocess.run([str(exe)],check=True)
