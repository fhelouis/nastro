// FCP NASTRO - codici dell'Audio Unit (devono coincidere con Info.plist del bundle .component).
// Copyright (C) 2026 Feliciano Chiriaco - AGPL-3.0-only
#pragma once

#define kNastroAUType 'aufx'
#define kNastroAUSubtype 'Nstr'
#define kNastroAUManufacturer 'Fcpl'
#define NASTRO_AU_BUNDLE_ID "it.felicianochiriaco.nastro.au"
#define NASTRO_AU_VIEW_CLASS "FCPNastroAUViewFactory"
// Proprieta' privata: puntatore al nucleo, per la finestra (stesso processo)
#define kNastroAUPropertyCore 64000
