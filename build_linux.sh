#!/bin/sh
# Builds build/pack (what a player unpacks into the mods folder) on Linux with MinGW, and tests it with Wine and a stand-in game.
# apt install g++ g++-mingw-w64-x86-64 wine64 wine python3
set -eu
cd "$(dirname "$0")"
CXX=x86_64-w64-mingw32-g++
F="-std=c++17 -O2 -Wall -Wextra -Wno-cast-function-type -DNOMINMAX -DWIN32_LEAN_AND_MEAN -DPSAPI_VERSION=2 -D_WIN32_WINNT=0x0A00 -static -s"
rm -rf build; mkdir -p "build/pack/SolaceVI Outfit Generator" build/test build/old
x86_64-w64-mingw32-dlltool -d sdk/ViceHook.def -l build/libViceHook.a
x86_64-w64-mingw32-windres -I src src/plugin.rc -O coff -o build/plugin.res.o
$CXX $F -shared -Isdk -Isrc src/plugin.cpp build/plugin.res.o -Lbuild -lViceHook -o build/pack/SolaceVI-OutfitGenerator.asi -Wl,--no-insert-timestamp & a=$!
$CXX $F -shared tests/fake_vicehook.cpp -o build/ViceHook.dll -Wl,--out-implib,build/libfake.a & b=$!
$CXX $F -shared -DOLD tests/fake_vicehook.cpp -o build/old/ViceHook.dll & c=$!
$CXX $F -shared tests/fake_menu.cpp -o build/SolaceVI.asi & d=$!
$CXX $F -shared -DOLD tests/fake_menu.cpp -o build/old/SolaceVI.asi & e=$!
for t in rules_test paste_test changes_test; do g++ -std=c++17 -O2 -Wall -Wextra -Isrc tests/$t.cpp -o build/$t & done
wait $a; wait $b; wait $c; wait $d; wait $e; wait
# It's a page of the menu and nothing else: nothing in here may draw, read a key or the pad, or keep any from the game.
if x86_64-w64-mingw32-objdump -p build/pack/SolaceVI-OutfitGenerator.asi | grep -E 'draw|[kK]ey|Pad|blockGameInput'; then echo 'FAIL  more than a page'; exit 1; fi
$CXX $F tests/run.cpp build/libfake.a -o build/run.exe
HERE=$PWD
run() { env -i WINEPREFIX="$HERE/build/wine$wine" HOME="$HOME" PATH="$PATH" DISPLAY="${DISPLAY:-}" WINEDEBUG=-all WINEDLLOVERRIDES="mscoree,mshtml=" "$@"; }
cut -d'"' -f2,4 src/items.inc | grep '^[A-Z0-9].*"' | sed 's/"\(.*\)/ (\1)/' | head -c 70000 > build/everything.txt  # a very long page
for wine in 0 1 2; do (run wineserver -p; run wine wineboot -i) >/dev/null 2>&1 & done; wait || true
over() { for wine in 0 1 2; do run wineserver -k; done >/dev/null 2>&1 || true; }
trap over EXIT
CASES="page nomenu oldmenu folders twice jewelry vise nobody nowrite"
for n in $CASES; do
    d="build/test/$n"; mkdir -p "$d/SolaceVI/library/outfits" "$d/plugins/SolaceVI"; cp -r build/pack/* build/run.exe build/ViceHook.dll build/SolaceVI.asi tests/page.txt tests/shop.txt build/everything.txt "$d/"
done
rm build/test/nomenu/SolaceVI.asi; cp build/old/SolaceVI.asi build/test/oldmenu/
cp build/SolaceVI.asi build/test/folders/plugins/; cp build/pack/SolaceVI-OutfitGenerator.asi build/test/twice/plugins/
cp build/old/ViceHook.dll build/test/vise/
for n in jewelry vise; do printf 'hair = 0\r\njewelry = 0\r\n' > "build/test/$n/SolaceVI Outfit Generator/switches.ini"; done
rmdir build/test/nowrite/SolaceVI/library/outfits; echo > build/test/nowrite/SolaceVI/library/outfits
pids=""; i=0; r=0
# A case that wrote nothing at all never started: Wine does that now and then with several at once. It gets a second go.
for n in $CASES; do
    wine=$((i % 3)); i=$((i + 1)); (cd "build/test/$n"; run timeout 100 wine run.exe $n > out.txt; r=$?; [ -s out.txt ] || { run timeout 100 wine run.exe $n > out.txt; r=$?; }; exit $r) & pids="$pids $!"
done
for k in 0 1 2 3; do build/rules_test $k & pids="$pids $!"; done
build/paste_test & pids="$pids $!"
build/changes_test & pids="$pids $!"
for p in $pids; do wait $p || r=1; done
cat build/test/*/out.txt | grep -v '^ *[0-9.]*  '
for f in build/test/*/out.txt; do grep -q "^all passed" "$f" || { echo "FAIL  $f didn't get to its end, or failed"; r=1; }; done
exit $r
