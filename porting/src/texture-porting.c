//
//  texture-porting.c
//  scrcpy-module
//
//  Up to v4.0 this hijacked SDL_UpdateYUVTexture inside texture.c so
//  the hardware-decoded path could skip the CPU-side SDL upload (the
//  frame is rendered through AVSampleBufferDisplayLayer in the iOS
//  app layer, fed by decoder-porting.c).
//
//  v5.0 split texture upload into interop backends
//  (interop/interop_software.c etc.): SDL_UpdateYUVTexture is no
//  longer called from texture.c, and sc_texture_prepare() rejects
//  VideoToolbox frames when the active interop is the software one
//  (which is what the iOS build uses, meson -Dvideotoolbox=false).
//
//  So hijack at the texture level instead: when hardware decoding is
//  enabled, prepare/update are no-ops reporting success — the display
//  layer already has the frame. When it is disabled, fall through to
//  upstream, which uploads YUV frames via the software interop.
//

int ScrcpyEnableHardwareDecoding(void);

#define sc_texture_prepare(...) sc_texture_prepare_orig(__VA_ARGS__)
#define sc_texture_update(...)  sc_texture_update_orig(__VA_ARGS__)

#include "texture.c"

#undef sc_texture_prepare
#undef sc_texture_update

bool
sc_texture_prepare_orig(struct sc_texture *tex, const AVFrame *frame);
bool
sc_texture_prepare(struct sc_texture *tex, const AVFrame *frame) {
    if (ScrcpyEnableHardwareDecoding() >= 1) {
        return true;
    }
    return sc_texture_prepare_orig(tex, frame);
}

bool
sc_texture_update_orig(struct sc_texture *tex, const AVFrame *frame);
bool
sc_texture_update(struct sc_texture *tex, const AVFrame *frame) {
    if (ScrcpyEnableHardwareDecoding() >= 1) {
        return true;
    }
    return sc_texture_update_orig(tex, frame);
}
