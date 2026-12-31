#!/bin/sh
# After build_linux.sh: OUT/SolaceVI-OutfitGenerator-<version>.zip, to unpack in the mods folder. One .asi and one folder: the SolaceVI app takes no other add-on.   ./pack.sh OUT
set -eu
cd "$(dirname "$0")"
mkdir -p "$1"
v=$(sed -n 's/.*MOD_VERSION "\([0-9.]*\)"$/\1/p' src/version.h)
python3 - "$1/SolaceVI-OutfitGenerator-$v.zip" <<'P'
import pathlib, sys, zipfile
inner = "SolaceVI Outfit Generator/"
text = {"INSTALL.txt": "INSTALL.txt", "LICENSE": "LICENSE.txt", "NOTICE.md": "NOTICE.txt"}
crlf = lambda b: b.replace(b"\r\n", b"\n").replace(b"\n", b"\r\n")
with zipfile.ZipFile(sys.argv[1], "w", zipfile.ZIP_DEFLATED) as z:
    z.write("build/pack/SolaceVI-OutfitGenerator.asi", "SolaceVI-OutfitGenerator.asi")
    for a, b in text.items(): z.writestr(inner + b, crlf(pathlib.Path(a).read_bytes()))
    print(sys.argv[1], *(f"\n  {i.filename} {i.file_size}" for i in z.infolist()))
P
