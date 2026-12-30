#!/bin/sh
# Bygger Breeze.exe. Krever Zig: ZIG=/sti/til/zig ./bygg.sh
# Kompileres og lenkes hver for seg, så C-kjøretiden kan utelates. Programmet starter i start() i breeze.cpp.
set -e
cd "$(dirname "$0")"; Z="${ZIG:-zig}"; T=$(mktemp -d); trap 'rm -r "$T"' EXIT
"$Z" c++ -target x86_64-windows-gnu -Os -std=c++17 -DUNICODE -D_UNICODE -fno-threadsafe-statics -fno-exceptions -fno-rtti -fno-stack-protector -fno-builtin-wcslen \
  -ffunction-sections -fdata-sections -Wall -Wextra -Wno-missing-field-initializers -Wno-cast-function-type-mismatch -Wno-missing-braces -c breeze.cpp -o "$T/breeze.obj"
"$Z" build-exe -target x86_64-windows-gnu -O ReleaseSmall -fstrip --subsystem windows -fentry=start --gc-sections -femit-bin=Breeze.exe "$T/breeze.obj" app.rc \
  -lole32 -lshell32 -ldwmapi -lgdi32 -luser32 -ladvapi32 -lkernel32
