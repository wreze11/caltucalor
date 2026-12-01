#!/bin/bash
# Doom pro ukázku kalkulačky na webu: engine (doomgeneric) + doomport (ovládání na dotykovém displeji)
# z tohohle projektu beze změn, jen jiná "deska" (doomweb.cpp) -> doom.wasm (wasm32-wasi, na webu demo/doom.wasm).
# Potřeba: clang 18 a knihovny pro wasm32-wasi (Debian/Ubuntu: clang-18 lld-18 wasi-libc libc++-18-dev-wasm32
# libc++abi-18-dev-wasm32 libclang-rt-18-dev-wasm32). Spustit: ./build.sh (DOOM_LIB = jiná složka lib).
set -e
cd "$(dirname "$0")"
D=$(cd "${DOOM_LIB:-../lib}" && pwd)
W="--target=wasm32-wasi --sysroot=/usr -isystem /usr/include/wasm32-wasi"
WXX="$W -isystem /usr/lib/llvm-18/include/wasm32-wasi/c++/v1"
DEF="-DCALTUCALOR -DCMAP256 -DDOOMGENERIC_RESX=320 -DDOOMGENERIC_RESY=200 -DNORMALUNIX -I$D/doomport -I$D/doomgeneric -w -O2"
mkdir -p obj patched
# Ve WebAssemblymu musí funkce volaná přes ukazatel sedět i v návratovém typu: G_CheckDemoStatus (vrací boolean)
# se v d_main.c registruje jako funkce na konec bez návratové hodnoty – v kopii přes obal z doomweb.cpp.
python3 - "$D/doomgeneric/d_main.c" patched/d_main.c <<'PY'
import sys
s = open(sys.argv[1], encoding='latin-1').read()
old = "I_AtExit((atexit_func_t) G_CheckDemoStatus, true);"
assert s.count(old) == 1
s = s.replace(old, "{ extern void DGW_CheckDemoStatus(void); I_AtExit(DGW_CheckDemoStatus, true); }")
new = '/* kopie pro web (webdemo/doom/build.sh) */\n#line 1 "d_main.c"\n' + s
try:
    if open(sys.argv[2], encoding='latin-1').read() == new: sys.exit(0)
except FileNotFoundError: pass
open(sys.argv[2], 'w', encoding='latin-1').write(new)
PY
pids=()
build() { # zdroj objekt překladač příznaky…
  local src=$1 o=$2; shift 2
  if [ ! -f $o ] || [ $src -nt $o ] || [ -n "$(find $D -name '*.h' -newer $o | head -1)" ]; then "$@" -c $src -o $o & pids+=($!); fi
}
for f in $(ls $D/doomgeneric/*.c | grep -v "/d_main\.c$") patched/d_main.c $D/doomport/*.c; do build $f obj/$(basename $f .c).o clang $W $DEF; done
build $D/doomport/doompad.cpp obj/doompad.o clang++ $WXX $DEF -std=gnu++17 -fno-exceptions
# DG_GetKey z doomport.cpp se jmenuje DG_GetKey_pad – doomweb.cpp k dotykům přidá klávesnici počítače
build $D/doomport/doomport.cpp obj/doomport.o clang++ $WXX $DEF -std=gnu++17 -fno-exceptions -DDG_GetKey=DG_GetKey_pad
build doomweb.cpp obj/doomweb.o clang++ $WXX $DEF -std=gnu++17 -fno-exceptions
build cxa_stub.cpp obj/cxa_stub.o clang++ $WXX -O2 -fno-exceptions
for p in "${pids[@]}"; do wait $p; done
clang++ $W -O2 -mexec-model=reactor obj/*.o -o doom.wasm -L/usr/lib/wasm32-wasi -nostdlib++ -lc++ -lc++abi \
  -Wl,--export=malloc -Wl,--initial-memory=33554432 -Wl,--max-memory=134217728 -Wl,--strip-all -Wl,--gc-sections
ls -la doom.wasm
