#!/usr/bin/env sh
set -eu
cd "$(dirname "$0")"
mkdir -p build
clang --target=x86_64-pc-windows-msvc -c src/main.s -I src -o build/main.obj
clang --target=x86_64-pc-windows-msvc -c src/loadcfg.s -o build/loadcfg.obj
for f in imports/*.def; do
    lld-link /lib "/def:$f" /machine:x64 "/out:build/$(basename "$f" .def).lib"
done
lld-link /entry:start /subsystem:windows /machine:x64 /nodefaultlib /dynamicbase /nxcompat /highentropyva /brepro /manifest:no /out:ProcScope.exe build/main.obj build/loadcfg.obj resources/ProcScope.res $(for f in imports/*.def; do printf "build/%s.lib\n" "$(basename "$f" .def)"; done)
