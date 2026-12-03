#!/usr/bin/env python3
"""Assemble the original telemetry module for Linux and mock the Win64 APIs."""
from pathlib import Path
import tempfile, subprocess, re
root=Path(__file__).resolve().parents[1]
main=(root/'src/main.s').read_text()
ui=(root/'src/ui.inc').read_text()
tele=(root/'src/telemetry.inc').read_text()+'\n'+(root/'src/registry.inc').read_text()+'\n'+(root/'src/hardware.inc').read_text()+'\n'+(root/'src/worker.inc').read_text()
data=(root/'src/data.inc').read_text()
# Same instructions, replacing Windows object metadata only.
macros=main[main.index('.macro enter'):main.index('enter start')]
macros='\n'.join(l for l in macros.splitlines() if '.seh_' not in l)
colors='\n'.join(l for l in ui.splitlines() if l.startswith('.equ '))
tele='\n'.join(l for l in tele.splitlines() if not l.strip().startswith('.seh_'))
data=data.replace('.section .rdata,"dr"','.section .rodata')
with tempfile.TemporaryDirectory() as t:
    d=Path(t); a=d/'test.s'; exe=d/'test'
    a.write_text('.intel_syntax noprefix\n.text\n.equ REG_CAP,128\n.equ REG_SIZE,1216\n.equ SNAP_BYTES,4636+8+REG_CAP*REG_SIZE\n.equ SNAP_DWORDS,SNAP_BYTES/4\n.globl init_telemetry,sample_all,shutdown_telemetry,values,history,next_slot,core_count,core_values,ram_total_mib,ram_used_mib,ac_state,worker_main,refresh_snapshot,pause_generation,published_generation,render_snapshot,snapshot_ready,snapshot_lock,worker_generation,sample_count,registry_records,registry_count,registry_overflow,registry_get,render_explorer,explorer_key,explorer_click,explorer_selection,explorer_mode,explorer_category,explorer_count_value,winw,winh,drawdc,font_small,font_medium,font_big\n'+macros+'\n'+ui+'\n'+(root/'src/explorer.inc').read_text()+'\n'+tele+'\n'+data+'\n.section .note.GNU-stack,"",@progbits\n')
    subprocess.run(['clang','-no-pie',str(a),str(root/'tests/telemetry_test.c'),'-o',str(exe)],check=True)
    subprocess.run([str(exe)],check=True)
