#!/bin/bash
# FCP NASTRO: apre REAPER con NASTRO (VST3 su una traccia stereo, AU su una 5.1) e mostra le finestre del plugin.
# Finche' REAPER resta aperto NASTRO usa un account di prova gia' registrato; chiudendo REAPER il tuo account torna com'era.
# Va lanciato dal Terminale (fuori dal sandbox di Claude), dopo prova-mac.sh:  bash "NASTRO/tests/daw/finestra-mac.sh"
# Copyright (C) 2026 Feliciano Chiriaco - AGPL-3.0-only
set -euo pipefail
cd "$(dirname "$0")/../.."
[ -f tests/daw/out/in.wav ] || python3 -I tests/daw/wavtool.py genera tests/daw/out/in.wav
ACC="$HOME/Library/Application Support/FCP NASTRO"
mkdir -p "$ACC"
[ -f "$ACC/account.json" ] && cp "$ACC/account.json" "$ACC/account.json.prova-mac"
printf '{"email":"prova@example.com","device":"provamac","registered":true}\n' > "$ACC/account.json"
ripristina() { if [ -f "$ACC/account.json.prova-mac" ]; then mv "$ACC/account.json.prova-mac" "$ACC/account.json"; else rm -f "$ACC/account.json"; fi; }
trap ripristina EXIT
/Applications/REAPER.app/Contents/MacOS/REAPER -newinst -nosplash -new "$PWD/tests/daw/reaper-gui.lua" || true
