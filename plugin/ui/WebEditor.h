// FCP NASTRO - finestra del plugin: l'interfaccia HTML (ui/) in una WKWebView collegata al nucleo (NastroCore).
// Copyright (C) 2026 Feliciano Chiriaco - AGPL-3.0-only
#pragma once

namespace nastro { class NastroCore; }

// Crea la vista (NSView*, +1: chi la riceve la rilascia con nastroReleaseEditor o CFRelease).
void* nastroCreateEditor(nastro::NastroCore* core, const char* uiDir, double width, double height);
void nastroReleaseEditor(void* view);
void nastroAttachEditor(void* view, void* parent);
void nastroResizeEditor(void* view, double width, double height);
// Cartella Resources/ui del bundle che contiene questo codice (vuota se non trovata).
const char* nastroUiDir();

// Dimensioni predefinite della finestra (il rack si scala sempre intero, vedi fit() in ui/app.js)
constexpr double kNastroEditorWidth = 958, kNastroEditorHeight = 828;  // 0,7 x il rack 1368 x 1172 (con NASTRO SCOPE) piu' il margine
