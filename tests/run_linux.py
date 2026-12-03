#!/usr/bin/env python3
"""Assemble the original telemetry module for Linux and mock the Win64 APIs."""
from pathlib import Path
import tempfile, subprocess, re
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
    a.write_text('.intel_syntax noprefix\n.text\n.equ REG_CAP,128\n.equ REG_SIZE,1216\n.equ SNAP_BYTES,4636+8+REG_CAP*REG_SIZE+44+12+REG_CAP*32+24+960\n.equ SNAP_DWORDS,SNAP_BYTES/4\n.globl publish_sample,sensor_history,render_sensor_history,profile_validate,profile_load,profile_save,profile,studio_click,render_studio,hud_mask,hud_scale,hud_monitor_index,hud_offset_x,hud_offset_y,close_to_tray,studio_status,hud_logical_h,hud_pixel_w,hud_pixel_h,init_background,cleanup_background,toggle_background,toggle_hud,hud_cycle_preset,hud_cycle_alpha,hud_cycle_corner,hud_draw,hud_visible,hud_preset,hud_alpha,hud_corner,hotkey_mask,tray_ready,hud_window,window,parse_disk_temperature,query_disk_temperature,disk_sensor_on,render_sensor_page,init_sensors,shutdown_sensors,sample_sensors,sensor_values,paint_dashboard,free_frame_buffers,inspect_mouse,draw_inspection,inspect_region_count,inspect_regions,frame_valid,clientrect,paintdc,graph_stats,graph_pick,inspect_x,inspect_y,self_cpu_bp,self_ws_mib,self_private_mib,instrument_records,init_topology,parse_topology,topo_valid,topo_counts,sample_cpu_extra,cpu_mhz,cpu_max_mhz,uptime_min,mem_extra,sample_memory_extra,init_telemetry,sample_all,shutdown_telemetry,values,history,next_slot,core_count,core_values,ram_total_mib,ram_used_mib,ac_state,worker_main,refresh_snapshot,pause_generation,published_generation,render_snapshot,snapshot_ready,snapshot_lock,worker_generation,sample_count,registry_records,registry_count,registry_overflow,registry_get,render_explorer,explorer_key,explorer_click,explorer_category,winw,winh,drawdc,font_small,font_medium,font_big,nav_selected,nav_thread_id,nav_matrix_ids,nav_matrix_count,nav_matrix_top,nav_cellw,nav_cellh,nav_count,nav_pos,nav_core_total,ui_dpi,physical_w,physical_h,setup_ui_scale,hardware_gpu_total,hardware_vram_total,render_registry_records,render_registry_count\n'+macros+'\n'+ui+'\n'+(root/'src/explorer.inc').read_text()+'\n'+(root/'src/inspection.inc').read_text()+'\n'+tele+'\n'+(root/'src/sensor_ui.inc').read_text().replace('.section .rdata,"dr"','.section .rodata')+'\n'+(root/'src/background.inc').read_text().replace('.section .rdata,"dr"','.section .rodata')+'\n'+(root/'src/studio.inc').read_text().replace('.section .rdata,"dr"','.section .rodata')+'\n'+data+'\n.section .note.GNU-stack,"",@progbits\n')
    subprocess.run(['clang','-no-pie',str(a),str(root/'tests/telemetry_test.c'),'-o',str(exe)],check=True)
    subprocess.run([str(exe)],check=True)
