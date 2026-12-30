#!/bin/sh
# Lager nettsiden med samme Breeze-kode som i programmet: ZIG=/sti/til/zig web/bygg-web.sh ut.html
set -e
cd "$(dirname "$0")"; T=$(mktemp -d)
"${ZIG:-zig}" c++ -target wasm32-wasi -mexec-model=reactor -Oz -s -std=c++17 -fno-exceptions -fno-rtti -nostdlib++ web.cpp -o "$T/b.wasm"
python3 -I - "$T/b.wasm" "$1" <<'P'
import base64,sys
r=lambda p:open(p,encoding='utf-8').read()
s=r('mal.html').replace('@@WALL@@',r('bakgrunner.html')).replace('@@ICONS@@',r('ikoner.js')).replace('@@WASM@@',base64.b64encode(open(sys.argv[1],'rb').read()).decode())
s=s.replace('/*TEST*/\n','')
assert '@@' not in s; open(sys.argv[2],'w',encoding='utf-8').write(s)
P
rm -r "$T"
