#!/bin/bash
# Run from build/ctr with SHIN.bnr already prepared.
set -euo pipefail
commit=e8f5f529c54ff9b22a2491a480ffa69206bf7b19
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT
git init -q "$tmp"
git -C "$tmp" fetch --depth=1 https://github.com/3DSGuy/Project_CTR.git "$commit"
git -C "$tmp" checkout -q --detach "$commit"
tool="$tmp/makerom"
# v0.19.0's VER_MINOR macro shadows the title version enum index.
# Give the tool version its own names, leaving title version parsing intact.
sed -i 's/VER_MINOR/TOOL_MINOR/g' "$tool/src/version.h"
sed -i '/APP_NAME, VER_MAJOR/s/VER_MINOR/TOOL_MINOR/' "$tool/src/user_settings.c"
make -C "$tool" -j4 deps
make -C "$tool" -j4
"$tool/bin/makerom" -f cia -o SHIN.cia -target t -exefslogo \
    -rsf ../../platforms/3ds/shin.rsf -elf SHIN.elf -icon SHIN.smdh \
    -banner SHIN.bnr -DAPP_ROMFS=romfs -ver 64
