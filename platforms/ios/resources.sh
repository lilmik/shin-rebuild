#!/bin/bash
set -euo pipefail
app="$TARGET_BUILD_DIR/$WRAPPER_NAME"
ditto "$1/assets" "$app/assets"
cp "$2"/icons/Icon60*.png "$app/"
cp "$1/LICENSE" "$1/THIRD_PARTY.md" "$app/"
