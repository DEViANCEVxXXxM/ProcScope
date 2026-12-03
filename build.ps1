# Requires clang.exe and lld-link.exe from LLVM, on PATH. No Windows SDK or CRT.
$ErrorActionPreference = 'Stop'
Set-Location $PSScriptRoot
New-Item -ItemType Directory -Force build | Out-Null
function Run-Tool($tool, [string[]]$arguments) {
    & $tool @arguments
    if ($LASTEXITCODE -ne 0) { throw "$tool failed ($LASTEXITCODE)" }
}
Run-Tool 'clang' @('--target=x86_64-pc-windows-msvc','-c','src/main.s','-I','src','-o','build/main.obj')
$libs = @()
Get-ChildItem imports/*.def | ForEach-Object {
    $lib = "build/$($_.BaseName).lib"
    Run-Tool 'lld-link' @('/lib',"/def:$($_.FullName)",'/machine:x64',"/out:$lib")
    $libs += $lib
}
Run-Tool 'lld-link' (@('/entry:start','/subsystem:windows','/machine:x64','/nodefaultlib','/dynamicbase','/nxcompat','/highentropyva','/out:ProcScope.exe','build/main.obj') + $libs)
Get-Item ProcScope.exe | Select-Object Name,Length
