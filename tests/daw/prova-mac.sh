#!/bin/bash
# FCP NASTRO: installa i plugin nel Mac, li fa validare da macOS (auval) e li prova in REAPER (VST3 e AU) su un segnale di
# prova con Drive +6 dB e Wow 0; poi confronta i render di REAPER con quello della riga di comando (devono coincidere).
# Durante la prova NASTRO usa un account di prova gia' registrato (niente email inviate); il tuo account torna com'era.
# Va lanciato dal Terminale (fuori dal sandbox di Claude):  bash "NASTRO/tests/daw/prova-mac.sh"
# Copyright (C) 2026 Feliciano Chiriaco - AGPL-3.0-only
set -euo pipefail
cd "$(dirname "$0")/../.."
make plugins build/nastro
make install-plugins
sleep 2
echo "---- auval (Audio Unit) ----"
auval -v aufx Nstr Fcpl | grep -E "AU VALIDATION|Latency|PASS|FAIL|ERROR" | tail -8
echo "---- REAPER ----"
mkdir -p tests/daw/out
rm -f tests/daw/out/reaper-*.wav
python3 -I tests/daw/wavtool.py genera tests/daw/out/in.wav
ACC="$HOME/Library/Application Support/FCP NASTRO"
mkdir -p "$ACC"
[ -f "$ACC/account.json" ] && cp "$ACC/account.json" "$ACC/account.json.prova-mac"
printf '{"email":"prova@example.com","device":"provamac","registered":true}\n' > "$ACC/account.json"
ripristina() { if [ -f "$ACC/account.json.prova-mac" ]; then mv "$ACC/account.json.prova-mac" "$ACC/account.json"; else rm -f "$ACC/account.json"; fi; }
trap ripristina EXIT
/Applications/REAPER.app/Contents/MacOS/REAPER -newinst -nosplash -new "$PWD/tests/daw/reaper-render.lua" || true
cat tests/daw/out/reaper-log.txt
echo "---- confronto con la riga di comando ----"
build/nastro render tests/daw/out/in.wav tests/daw/out/cli.wav --drive 6 --wow 0 --bits 32 > /dev/null
for k in vst3 au; do
  echo "== REAPER $k contro la riga di comando"
  python3 -I tests/daw/wavtool.py confronta "tests/daw/out/reaper-$k.wav" tests/daw/out/cli.wav
done
echo "== ingresso contro la riga di comando (quanto cambia il nastro)"
python3 -I tests/daw/wavtool.py confronta tests/daw/out/in.wav tests/daw/out/cli.wav
