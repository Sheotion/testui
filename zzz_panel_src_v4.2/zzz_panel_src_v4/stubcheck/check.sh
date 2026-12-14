#!/bin/bash
# Syntax-check one panel source with SEH -> try/catch transformation
set -e
SRC="$1"
TMP="/tmp/check_$(basename $SRC)"
# __try { -> try {
# __except (X) { -> catch (...) {
sed -E 's/__except\s*\([^)]*\)\s*\{/catch (...) {/g; s/__try\s*\{/try {/g' "$SRC" > "$TMP"
# also transform in headers included locally (icon_cache.h copy)
mkdir -p /tmp/check_inc
for h in icon_cache.h menu.h dex_explorer.h offsets.h dexui.h dex_icons.h theme.h hooks.h; do
  [ -f "$h" ] && sed -E 's/__except\s*\([^)]*\)\s*\{/catch (...) {/g; s/__try\s*\{/try {/g' "$h" > "/tmp/check_inc/$h"
done
g++ -std=c++20 -fsyntax-only -I /tmp/check_inc -I stubcheck -I stubcheck/real -I . "$TMP" 2>&1 | grep -v "^In file included\|note:" | head -40
echo "EXIT: $?"
