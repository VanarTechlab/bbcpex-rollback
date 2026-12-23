#!/bin/bash
# Genera dinput8.dll. Linux o WSL. Necesita: sudo apt install g++-mingw-w64-i686
set -e
cd "$(dirname "$0")"
CXX=i686-w64-mingw32-g++
OBJ=$(mktemp -d)

echo "GGPO..."
for f in main sync input_queue game_input bitvector log poll timesync platform_windows \
         network/udp network/udp_proto backends/p2p backends/synctest backends/spectator; do
  $CXX -O2 -w -c -D_WINDOWS -DDllMain=GgpoDllMainSinUso \
    -Iggpo -Iggpo/network -Iggpo/backends "ggpo/$f.cpp" -o "$OBJ/$(basename "$f").o"
done

echo "Mod..."
$CXX -O2 -Wall -static -shared -s -Wl,--kill-at -Iggpo src/main.cpp "$OBJ"/*.o \
  -lws2_32 -lwinmm -lgdi32 -o dinput8.dll
echo "Listo: $(pwd)/dinput8.dll"
