# ProcScope — project instructions for OpenCode

## Current task

Continue the existing Windows x64 hardware monitor, currently **v0.10.0 HUD development preview**, based on the v0.9.9.1 RC, not a greenfield implementation. Read `docs/HANDOFF.md` and `docs/RC-AUDIT.md` before changing code. Preserve the stable RC and focus on explicitly requested UX/HUD changes; do not broaden the telemetry engine spec. Do not declare v1.0 or publish anything without the owner. Communicate with the owner in Russian; keep the existing English application UI and source/documentation conventions.

## Non-negotiable project constraints

- Production implementation remains pure LLVM Intel-syntax x86-64 assembly, Microsoft x64 ABI, one portable native EXE. No CRT, .NET, new mandatory third-party runtime, drivers, injection, game hooks, services, auto-start, network telemetry or cloud dependency. Python/C in build/test tools are allowed, not in the executable.
- Windows 10 1703+ and Windows 11 x64 target; optional NVML may be absent. Preserve existing icon (`resources/ProcScope.ico`), five HUD presets, 40-byte profile compatibility, only changed user-action HUD autosave (not capture or background writes), explicit capture and disk-temperature opt-in.
- KISS: use existing modules, ownership, utilities and direct Win32 APIs. No broad rewrites, unnecessary frameworks, speculative abstraction, token-heavy scaffolding, or new threads for convenience. Preserve the restrained cyberbrutalist design; no gratuitous cards, graphics, settings or duplicate metrics. Optimize measured bottlenecks, not EXE size at the expense of correctness.
- Never invent telemetry; unavailable is N/A (-1), not zero. Preserve units, source labels, validity, gaps and stable identities. PDH GPU engine load is not NVML utilization; Present event rate is not displayed FPS.
- Respect UAC/UIPI, System32 loader restrictions, input validation, lock ordering, user consent and cleanup. Do not weaken security to make a test pass. Never stop unrelated ETW sessions, alter security policy, install drivers or elevate automatically. Ask before destructive actions, installing tools, modifying real system configuration or publishing/pushing.

## Working method

1. Inspect the current git status, baseline hash and actual code. Preserve any owner edits. Work in coherent small diffs, validate at logical boundaries; no redundant plan/agent orchestration. Treat older audit notes as hypotheses/history, not a list of outstanding defects. Sources and current tests take priority over stale docs.
2. Audit ABI/unwind and stack alignment, ownership and lifetimes, arithmetic/units, bounds and identity, Windows failure paths, and performance. Confirm a finding with file/function/line and a failure scenario; fix root cause and add regression coverage. Don't change working code for cosmetic reasons. Separate confirmed defect, hypothesis, and deferred enhancement.
3. Build and test after changes. Do not rewrite assertions to conceal regressions. Keep `build.ps1`, `build.sh`, import definitions, PE checks and SDK ABI tests aligned. Maintain `/brepro` and compare clean builds with the same toolchain.
4. Update only affected documentation and `CHANGELOG.md` for actual changes. Preserve historical records. At handback give a short report with diff, tests, toolchain, exact SHA-256, outstanding Windows gates and next step. Update `docs/HANDOFF.md` with current state if you make changes.

## Commands (from repository root)

Windows PowerShell:

```powershell
.\build.ps1 -LLVMPath 'C:\Program Files\LLVM\bin'
Get-FileHash .\ProcScope.exe -Algorithm SHA256
```

Linux (or available WSL):

```sh
sh build.sh
python3 tests/run_linux.py
python3 tests/verify_pe.py ProcScope.exe
sha256sum ProcScope.exe
```

`tests/run_linux.py` runs the real assembly routines with mock Win32 APIs on Linux; it does not validate Windows execution. `tests/etw_abi.c` + `.h` check independent SDK layouts in Windows CI. Do not report CI as passed unless executed. For live Windows tests use `docs/WINDOWS-TEST.md`; the owner cannot complete all gates right now. Record PASS / FAIL / NOT RUN with evidence, not assumptions.
