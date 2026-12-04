.intel_syntax noprefix
# IMAGE_LOAD_CONFIG_DIRECTORY64, through GuardFlags. Static import search only
# in System32 (Windows 10 1607+). Offset checked by SDK test.
.section .rdata,"dr"
.globl _load_config_used
.p2align 3
_load_config_used:
    .long 0x94
    .zero 0x4e-4
    .short 0x800
    .zero 0x94-0x50
