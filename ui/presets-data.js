// FCP NASTRO - preset di fabbrica. FILE GENERATO da tools/gen-presets.py (sorgente: presets.json): non modificarlo a mano.
'use strict';
const FC_PRESETS = [
 {
  "name": [
   "Mix bus",
   "Mix bus"
  ],
  "items": [
   {
    "fc": true,
    "name": "Glue on the mix",
    "d": [
     "Swiss 2-track at 15 ips, a touch of drive: the mix sticks together",
     "2 tracce svizzero a 15 ips, un filo di drive: il mix sta insieme"
    ],
    "p": {
     "machine": 0,
     "drive": 2
    }
   },
   {
    "name": "Warm mix bus",
    "d": [
     "American 24-track, more drive, softer top",
     "24 tracce americano, più drive, acuti più morbidi"
    ],
    "p": {
     "machine": 1,
     "drive": 5,
     "bias": 15
    }
   },
   {
    "name": "Mix bus glue + comp",
    "d": [
     "Tape after a gentle 2:1 compressor",
     "Nastro dopo un compressore leggero 2:1"
    ],
    "p": {
     "machine": 0,
     "drive": 3,
     "compOn": 1,
     "compThresh": -20,
     "compRatio": 2,
     "compAttack": 30,
     "compRelease": 300
    }
   }
  ]
 },
 {
  "name": [
   "Mastering",
   "Mastering"
  ],
  "items": [
   {
    "fc": true,
    "name": "Mastering tape",
    "d": [
     "Mastering 2-track at 30 ips, transparent, wide low end",
     "2 tracce da mastering a 30 ips, trasparente, bassi ampi"
    ],
    "p": {
     "machine": 3,
     "drive": 1,
     "wow": 40
    }
   },
   {
    "name": "Mastering tape, warmer",
    "d": [
     "Mastering 2-track at 15 ips: lower bump, softer top",
     "2 tracce da mastering a 15 ips: bump più basso, acuti più morbidi"
    ],
    "p": {
     "machine": 3,
     "speed": 0,
     "drive": 2,
     "wow": 40
    }
   }
  ]
 },
 {
  "name": [
   "Drums",
   "Batteria"
  ],
  "items": [
   {
    "fc": true,
    "name": "Drum bus tape",
    "d": [
     "Studio 16-track pushed hard: rounder transients, fat low end",
     "16 tracce da studio spinto: transienti arrotondati, bassi pieni"
    ],
    "p": {
     "machine": 4,
     "drive": 8,
     "tapeType": 0
    }
   },
   {
    "name": "Kick and snare thump",
    "d": [
     "24-track, low bump, a bit of compression after tape",
     "24 tracce, bump sui bassi, un po' di compressione dopo il nastro"
    ],
    "p": {
     "machine": 1,
     "drive": 6,
     "compOn": 1,
     "compPos": 1,
     "compThresh": -16,
     "compRatio": 4,
     "compAttack": 15,
     "compRelease": 120
    }
   },
   {
    "name": "Parallel crush",
    "d": [
     "Tape driven hard, half wet",
     "Nastro spinto forte, a metà bagnato"
    ],
    "p": {
     "machine": 4,
     "drive": 14,
     "mix": 50,
     "tapeType": 0
    }
   }
  ]
 },
 {
  "name": [
   "Bass",
   "Basso"
  ],
  "items": [
   {
    "fc": true,
    "name": "Round bass",
    "d": [
     "Vintage 8-track: warm, round, sits in the mix",
     "8 tracce vintage: caldo, rotondo, sta nel mix"
    ],
    "p": {
     "machine": 2,
     "drive": 5,
     "eqOn": 1,
     "eqHpf": 30
    }
   }
  ]
 },
 {
  "name": [
   "Vocals",
   "Voce"
  ],
  "items": [
   {
    "fc": true,
    "name": "Vocal tape",
    "d": [
     "Swiss 2-track, gentle drive, air from the console EQ",
     "2 tracce svizzero, drive leggero, aria dall'EQ da console"
    ],
    "p": {
     "machine": 0,
     "drive": 3,
     "eqOn": 1,
     "eqModel": 1,
     "eqPos": 1,
     "eqHpf": 80,
     "eqHighGain": 2,
     "eqHighFreq": 10000
    }
   },
   {
    "name": "Vintage vocal",
    "d": [
     "8-track at 7.5 ips: dark and thick",
     "8 tracce a 7,5 ips: scura e densa"
    ],
    "p": {
     "machine": 2,
     "speed": 0,
     "drive": 4,
     "eqOn": 1,
     "eqHpf": 100
    }
   }
  ]
 },
 {
  "name": [
   "Guitars and keys",
   "Chitarre e tastiere"
  ],
  "items": [
   {
    "name": "Electric guitar tape",
    "d": [
     "Studio 16-track, mids forward",
     "16 tracce da studio, medi in avanti"
    ],
    "p": {
     "machine": 4,
     "drive": 6,
     "eqOn": 1,
     "eqModel": 0,
     "eqMidGain": 2,
     "eqMidFreq": 1800,
     "eqHpf": 90
    }
   },
   {
    "name": "Keys in the room",
    "d": [
     "Semi-pro 4-track: soft, a little wow",
     "4 tracce semi-pro: morbido, un po' di wow"
    ],
    "p": {
     "machine": 5,
     "drive": 3,
     "wow": 120
    }
   }
  ]
 },
 {
  "name": [
   "Lo-fi",
   "Lo-fi"
  ],
  "items": [
   {
    "fc": true,
    "name": "Cassette demo",
    "d": [
     "4-track cassette: rolled-off highs, wobble, hiss",
     "Cassetta 4 tracce: acuti tagliati, oscillazione, fruscio"
    ],
    "p": {
     "machine": 6,
     "drive": 4,
     "noise": 80,
     "wow": 130
    }
   },
   {
    "name": "Worn cassette",
    "d": [
     "Cassette at half speed, lots of wow and hiss",
     "Cassetta a mezza velocità, tanto wow e fruscio"
    ],
    "p": {
     "machine": 6,
     "speed": 0,
     "drive": 6,
     "noise": 140,
     "wow": 200,
     "tapeType": 0
    }
   },
   {
    "name": "Home 4-track",
    "d": [
     "Semi-pro 4-track with hiss: a bedroom record",
     "4 tracce semi-pro con fruscio: un disco fatto in camera"
    ],
    "p": {
     "machine": 5,
     "drive": 5,
     "noise": 100,
     "wow": 150
    }
   }
  ]
 }
];
