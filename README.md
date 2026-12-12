# FCP NASTRO

FCP NASTRO, the tape machine by Feliciano Chiriaco Plugins (AU / VST3, Mac; Windows and Linux VST3 Beta): seven calibrated machines, Drive, Bias, wow & flutter and hiss, SOURCE/TAPE Mix with Auto Gain, console EQ and compressor before or after the tape, up to 7.1.4. C++ engine, web interface.

Part of **Feliciano Chiriaco Plugins (FCP)** · https://felicianochiriaco.it/software-nastro.html · all FCP software: **FCP Factory** (https://felicianochiriaco.it/software-factory.html).

## License
GNU AGPL-3.0-only (see `LICENSE.txt`), with the additional terms of AGPL §7 (see `NOTICE.txt`): visible attribution to Feliciano Chiriaco; the names and logos FCP and FCP NASTRO are not licensed as trademarks.

## Notes
- This repository contains the source code only, published without the private development history.
- Private services (license server, download storage, tester lists) are not included; release scripts that use them are omitted.
- Third-party SDKs (Steinberg VST3 SDK, WebView2 and the others listed below) are not included: download them as described in the project notes.
- The project notes below are in Italian.

---


**Feliciano Chiriaco Plugins** · registratore a nastro con EQ da console e compressore, plugin AU / VST3.
Licenza AGPL-3.0-only (`LICENSE.txt`). Latenza 144 campioni a 48 kHz (sovracampionamento), dichiarata all'host.

Stato (10/12/2026): **versione 1.0.0**. Motore, riga di comando, prove, brand kit, pannello a bobine con NASTRO SCOPE,
plugin AU e VST3 per Mac; Windows e Linux VST3 (Beta, compilati dal Mac con Zig, mai provati su sistemi veri).
AU validato da `auval`; VST3 e AU provati in REAPER (render identico alla riga di comando) e in Logic Pro (AU).
Ableton Live non ancora provato.

## Come suona

Catena per canale: Input -> console (EQ e compressore, ognuno prima o dopo il nastro) -> nastro -> Output.

1. Elettronica di registrazione: Drive (0 dB = 0 VU a -18 dBFS), asimmetria (seconda armonica), compressione dinamica
   del nastro (spenta in Econo).
2. Sovracampionamento 4x (2x a 88/96 kHz), pre-enfasi, magnetizzazione (curva anisteretica di Langevin con un ciclo
   d'isteresi che si apre verso la saturazione), de-enfasi: gli acuti saturano prima, come sul nastro vero.
3. Riproduzione: head bump e taglio dei bassi, perdita degli acuti, legati alla velocita'.
4. Trasporto: wow e flutter (uguali sui canali), fruscio (diverso per canale).
5. Mix da SOURCE (solo elettronica, allineata in tempo) a TAPE.

Sette macchine (`engine/src/Machines.cpp`), tarate con `tools/refmeasure` su misure di registratori a nastro
(risposta a -20 dBFS, armoniche e compressione da -24 a +12 dB, fruscio, wow e flutter): Swiss 1/2" 2-track,
American 2" 24-track, Vintage 1" 8-track, Mastering 1/2" 2-track, Studio 2" 16-track, Semi-pro 1/4" 4-track,
Cassette 4-track. I nomi descrivono il tipo di macchina, non un prodotto.

## Comandi

| Sezione | Comandi |
|---|---|
| Nastro | Machine, Speed (Half/Normal/Double), Tape (Vintage/Classic/High Output), Drive -12..+18 dB, Bias -100..+100 %, Mix 0..100 %, Noise 0..200 %, Wow & Flutter 0..200 %, Econo, Auto Gain |
| EQ da console | EQ on, modello A '76 / B '79 / C '82, Pre/Post Tape, HPF 10..400 Hz, Low, Mid (con Q), High |
| Compressore | Comp on, Pre/Post Tape, Compressor/Limiter, Threshold, Ratio, Attack, Release, Makeup, Comp Mix |
| Generali | Active, Input, Output, memorie A-D, ordine dei canali IN/OUT (5.1, 7.1, 7.1.4) |

Pannello: due unita' rack. NASTRO (bobine, VU TAPE/OUT/GR, riga dei meter: TAPE vs IN a 4 bande, SATURATION,
CORRELATION, READOUT, TAPE COUNTER) e NASTRO SCOPE (STEREO, WAVE, SPECTRO, SONO da IN, OUT o DELTA), che si puo' chiudere.

## Uso

```
make            # build/nastro
make test       # prove del motore
make plugin-test
make plugins    # build/plugins/FCP NASTRO.component e .vst3
make pkg        # installer Mac (Apple Silicon e Intel) con FCP Factory
ZIG=/percorso/zig tools/cross-build.sh all   # build/win-x64 e build/linux-x64
zsh installer/build-xplat.sh all             # setup Windows e archivio Linux con README e FCP Factory
build/nastro render IN.wav OUT.wav [--preset "Glue on the mix"] [--drive 6 ...] [--bits 24]
bash tests/daw/prova-mac.sh   # dal Terminale: installa, auval, render in REAPER (VST3 e AU) e confronto
```

## Preset

Unica sorgente `presets.json` (16 preset in gruppi). `make` lancia `tools/gen-presets.py`, che ne ricava
`engine/include/nastro/Presets.h` e `ui/presets-data.js`. Preset dell'utente salvabili, condivisi tra le istanze.

## Cartelle

- `engine/` motore C++17 senza dipendenze (`Nastro.h/.cpp`, `Machines.cpp`, `Dsp.h`, `Presets.h`, `Wav.h/.cpp`)
- `plugin/` AU (API C) e VST3 (SDK di PRECISION), nucleo comune `NastroCore`, email obbligatoria (`Account`, condivisa
  con PRECISION e Factory)
- `ui/` pannello a bobine; prova nel browser: configurazione `nastro-ui` in `.claude/launch.json` (segnale finto)
- `tools/refmeasure` misura dei riferimenti e taratura delle macchine; `misure/` risultati
- `docs/manuale` manuali IT/EN e guide rapide (PDF con `genera-pdf.js`)
- `installer/` pkg Mac, setup Windows (NSIS), archivio Linux
- brand kit: `VIXER/brand/nastro/`
