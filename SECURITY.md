# Security policy

ProcScope is experimental. There is no guaranteed security response time or supported stable release yet. If the repository has private vulnerability reporting enabled, use the Security tab to report vulnerabilities privately. Otherwise contact the repository maintainer through a private channel if one is available; avoid posting exploit details publicly.

Include the affected version, reproducible steps, and impact. Do not include secrets, personal information or unrelated process/device data.

## Release verification and elevation

The current EXE is unsigned. Verify the separately published SHA-256 and obtain the binary from a trusted source. Avoid elevating executables in untrusted or shared writable directories. The embedded dependent-load flag targets System32-only static imports, but actual loader behavior must be tested on Windows. No changes to UAC policy are made. Exclusive fullscreen and anti-cheat compatibility are not guaranteed.
