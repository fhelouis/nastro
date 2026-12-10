// FCP NASTRO - finestra dell'Audio Unit: l'host chiede la vista a questa classe (kAudioUnitProperty_CocoaUI).
// Copyright (C) 2026 Feliciano Chiriaco - AGPL-3.0-only
#import <AudioToolbox/AudioToolbox.h>
#import <AudioUnit/AUCocoaUIView.h>
#import <Cocoa/Cocoa.h>

#include "../ui/WebEditor.h"
#include "NastroAU.h"

@interface FCPNastroAUViewFactory : NSObject <AUCocoaUIBase>
@end

@implementation FCPNastroAUViewFactory
- (unsigned)interfaceVersion { return 0; }
- (NSString*)description { return @"FCP NASTRO"; }
- (NSView*)uiViewForAudioUnit:(AudioUnit)au withSize:(NSSize)size {
    void* core = nullptr;
    UInt32 sz = sizeof core;
    if (AudioUnitGetProperty(au, kNastroAUPropertyCore, kAudioUnitScope_Global, 0, &core, &sz) || !core) return nil;
    // il rack si scala da solo; sotto la misura predefinita le scritte diventano troppo piccole
    double w = size.width >= kNastroEditorWidth ? size.width : kNastroEditorWidth;
    double h = size.height >= kNastroEditorHeight ? size.height : kNastroEditorHeight;
    void* v = nastroCreateEditor((nastro::NastroCore*)core, nastroUiDir(), w, h);
    return (__bridge_transfer NSView*)v;
}
@end
