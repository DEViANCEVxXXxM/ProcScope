# Same assembly/mocks as Linux, not live Win32 acceptance.
# Requires existing LLVM, MSVC/Windows SDK and Git for Windows' libiconv.
param(
    [string]$LLVMPath = 'C:\Program Files\LLVM\bin',
    [string]$VCPath = 'C:\Program Files (x86)\Microsoft Visual Studio\2022\BuildTools\VC\Tools\MSVC',
    [string]$SDKPath = 'C:\Program Files (x86)\Windows Kits\10',
    [string]$IconvPath = 'C:\Program Files\Git\mingw64\bin'
)
$ErrorActionPreference = 'Stop'
$root = Split-Path $PSScriptRoot
$vc = Get-ChildItem $VCPath -Directory | Sort-Object Name -Descending | Select-Object -First 1
$sdk = Get-ChildItem "$SDKPath\Include" -Directory | Sort-Object Name -Descending | Select-Object -First 1
$env:INCLUDE = "$($vc.FullName)\include;$($sdk.FullName)\ucrt;$($sdk.FullName)\shared;$($sdk.FullName)\um"
$env:LIB = "$($vc.FullName)\lib\x64;$SDKPath\Lib\$($sdk.Name)\ucrt\x64;$SDKPath\Lib\$($sdk.Name)\um\x64"
$env:PATH = "$LLVMPath;$IconvPath;$env:PATH"
$out = Join-Path $root 'build\mock-windows'
New-Item -ItemType Directory -Force $out | Out-Null
function Run-Tool($tool, [string[]]$arguments) {
    & $tool @arguments
    if ($LASTEXITCODE -ne 0) { throw "$tool failed ($LASTEXITCODE)" }
}
Run-Tool 'python' @("$PSScriptRoot\verify_asm.py")
Run-Tool 'clang' @('-std=c11', '-fsyntax-only', "$PSScriptRoot\etw_abi.c")
Write-Output 'PASS: independent Windows SDK layout assertions (no mocks)'
Run-Tool 'python' @("$PSScriptRoot\run_linux.py", '--emit', "$out\test.s")
# COFF section metadata; instructions and mock assertions remain unchanged.
$asm = [IO.File]::ReadAllText("$out\test.s").Replace('.section .rodata', '.section .rdata,"dr"').Replace('.section .note.GNU-stack,"",@progbits', '')
# Isolate mocked APIs from the real imports used by the test CRT.
$defines = @()
Get-ChildItem "$root\imports\*.def" | ForEach-Object {
    Get-Content $_ | Where-Object { $_ -match '^\s*[A-Za-z_][A-Za-z_0-9]*\s*$' -and $_.Trim() -ne 'EXPORTS' } | ForEach-Object {
        $name = $_.Trim()
        $asm = [regex]::Replace($asm, "\b$name\b", "ps_mock_$name")
        $defines += "-D$name=ps_mock_$name"
    }
}
[IO.File]::WriteAllText("$out\test.s", $asm)
@'
#include <stddef.h>
typedef void *iconv_t;
__declspec(dllimport) iconv_t libiconv_open(const char *, const char *);
__declspec(dllimport) size_t libiconv(iconv_t, char **, size_t *, char **, size_t *);
__declspec(dllimport) int libiconv_close(iconv_t);
#define iconv_open libiconv_open
#define iconv libiconv
#define iconv_close libiconv_close
'@ | Set-Content "$out\iconv.h"
@'
LIBRARY libiconv-2.dll
EXPORTS
libiconv_open
libiconv
libiconv_close
'@ | Set-Content "$out\iconv.def"
Run-Tool 'lld-link' @('/lib', "/def:$out\iconv.def", '/machine:x64', "/out:$out\iconv.lib")
Run-Tool 'clang' (@('-std=c11', '-DPROCSCOPE_MOCK_ABI', '-D_CRT_SECURE_NO_WARNINGS', "-I$out",
    "$out\test.s", "$PSScriptRoot\telemetry_test.c", "$out\iconv.lib", '-fuse-ld=lld', '-o', "$out\test.exe") + $defines)
Run-Tool "$out\test.exe" @()
