#!/usr/bin/env python3
"""Assemble the original telemetry module for Linux and mock the Win64 APIs."""
from pathlib import Path
import tempfile, subprocess, re
root=Path(__file__).resolve().parents[1]
main=(root/'src/main.s').read_text()
ui=(root/'src/ui.inc').read_text()
tele=(root/'src/telemetry.inc').read_text()
data=(root/'src/data.inc').read_text()
# Same instructions, replacing Windows object metadata only.
macros=main[main.index('.macro enter'):main.index('enter start')]
macros='\n'.join(l for l in macros.splitlines() if '.seh_' not in l)
colors='\n'.join(l for l in ui.splitlines() if l.startswith('.equ '))
data=data.replace('.section .rdata,"dr"','.section .rodata')
with tempfile.TemporaryDirectory() as t:
    d=Path(t); a=d/'test.s'; exe=d/'test'
    a.write_text('.intel_syntax noprefix\n.text\n.globl init_telemetry,sample_all,shutdown_telemetry,values,history,next_slot\n'+macros+'\n'+colors+'\n'+tele+'\n'+data+'\n.section .note.GNU-stack,"",@progbits\n')
    subprocess.run(['clang','-no-pie',str(a),str(root/'tests/telemetry_test.c'),'-o',str(exe)],check=True)
    subprocess.run([str(exe)],check=True)
