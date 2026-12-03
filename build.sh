#!/usr/bin/env sh
set -eu
cd "$(dirname "$0")"
mkdir -p build
clang --target=x86_64-pc-windows-msvc -c src/main.s -I src -o build/main.obj
for f in imports/*.def; do
    lld-link /lib "/def:$f" /machine:x64 "/out:build/$(basename "$f" .def).lib"
done
lld-link /entry:start /subsystem:windows /machine:x64 /nodefaultlib /dynamicbase /nxcompat /highentropyva /out:ProcScope.exe build/main.obj resources/ProcScope.res build/*.lib
