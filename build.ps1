# Requires LLVM clang and lld-link. No Windows SDK or CRT.
param([string]$LLVMPath = $env:LLVM_BIN)

$ErrorActionPreference = 'Stop'
Set-Location $PSScriptRoot
if ($LLVMPath) {
    if (-not (Test-Path (Join-Path $LLVMPath 'clang.exe'))) { throw "Invalid LLVMPath: $LLVMPath" }
    $env:Path = "$LLVMPath;$env:Path"
} elseif ($env:ProgramFiles) {
    $candidate = Join-Path $env:ProgramFiles 'LLVM\bin'
    if (Test-Path (Join-Path $candidate 'clang.exe')) { $env:Path = "$candidate;$env:Path" }
}
foreach ($name in @('clang','lld-link')) {
    if (-not (Get-Command $name -CommandType Application -ErrorAction SilentlyContinue)) {
        throw "Missing $name. Install LLVM with winget install --id LLVM.LLVM --exact, or pass -LLVMPath <bin-directory>."
    }
}
New-Item -ItemType Directory -Force build | Out-Null
function Run-Tool($tool, [string[]]$arguments) {
    & $tool @arguments
    if ($LASTEXITCODE -ne 0) { throw "$tool failed ($LASTEXITCODE)" }
}
Run-Tool 'clang' @('--target=x86_64-pc-windows-msvc','-c','src/main.s','-I','src','-o','build/main.obj')
Run-Tool 'clang' @('--target=x86_64-pc-windows-msvc','-c','src/loadcfg.s','-o','build/loadcfg.obj')
$libs = @()
Get-ChildItem imports/*.def | Sort-Object Name | ForEach-Object {
    $lib = "build/$($_.BaseName).lib"
    Run-Tool 'lld-link' @('/lib',"/def:$($_.FullName)",'/machine:x64',"/out:$lib")
    $libs += $lib
}
Run-Tool 'lld-link' (@('/entry:start','/subsystem:windows','/machine:x64','/nodefaultlib','/dynamicbase','/nxcompat','/highentropyva','/brepro','/manifest:no','/out:ProcScope.exe','build/main.obj','build/loadcfg.obj','resources/ProcScope.res') + $libs)
Get-Item ProcScope.exe | Select-Object Name,Length
