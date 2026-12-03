# Windows acceptance checklist — 0.2.0

Status: **NOT RUN on Windows** at package creation. Linux mocks do not substitute for these checks.

1. Build from a new PowerShell and from an existing VS Code terminal. Check automatic LLVM discovery, optional `-LLVMPath`, and actionable missing-tool errors.
2. Launch as a standard user. Confirm seven panels, dark caption where supported, no text clipping at default and minimum window sizes, minimize/restore and resize.
3. After several samples, compare CPU and RAM to Task Manager. Check logical CPU bars against the logical processor view. Do not expect exact numerical equality across different time windows.
4. Compare the GPU busiest-engine reading and dedicated usage with Task Manager while idle and during a GPU workload. Multiple adapters are aggregated; integrated graphics can lack meaningful dedicated memory data. If a panel reports N/A, report Windows version, GPU model and whether Task Manager shows the relevant metric. Do not post private device IDs.
5. Copy a local file and transfer network data. Check direction and approximate rate. Verify N/A behavior on unavailable hardware and battery/AC status.
6. Pause for several seconds, resume, and confirm the explicit graph gap and rate warm-up; rapid toggles must not crash or publish a stale pre-pause snapshot. Repeat during load and resize. Close the app during collection; verify the process exits.
7. Leave it running for at least five minutes. Observe CPU usage, working set, handle/GDI object counts and graph wrap in Task Manager or Process Explorer. No resource threshold has been validated yet.

Record pass/fail and observations for each step. Keep this pre-release until the new Windows checks pass.
