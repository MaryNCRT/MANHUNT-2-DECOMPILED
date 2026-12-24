// The colour ramp: starting a fade from the grade on screen now to another ramp slice.
#include "mh2/types.h"
#include "mh2/classes/Texture_t.h"
#include "mh2/classes/TextureManager_t.h"

enum { kRampSize = 32, kNumChannels = 3, kNumLevels = 256 };

extern "C" {
// @abi 0x00569630 eax(ecx,s0)
Texture_t* TextureManager_t_FindTexture_00569630(TextureManager_t* self, const char* name);

extern TextureManager_t g_TextureManager_0075BDB8;
extern float g_ColourRampFadeFrom_00797FF0[kNumChannels][kNumLevels][4];
extern bool g_ColourRampDirty_0079AFF0;
extern Texture_t* g_ColourRampTexture_0079AFF8;
extern int32_t g_ColourRampSlice_0079AFFC;  // counted from 0
extern Texture_t* g_DefaultRampTexture_0079B000;
extern int32_t g_DefaultRampSlice_0079B004;
extern float g_ColourRampFadeTime_0079B008;
extern float g_ColourRampFadeLeft_0079B00C;
extern float g_ColourRampLayerFadeFrom_0079B014[3];
extern float g_FlashTimeLeft_0079B02C;
extern uint32_t g_ColourRampCurrent_0079B200[kNumChannels][kNumLevels];  // packed bytes, as last shown
extern uint32_t g_ColourRampLayerColour_0079BF54;  // its average is the opacity of the extra back buffer layer
}

// One byte of a packed colour as 0..1.
static float ColourByteToFloat(uint32_t colour, int32_t shift)
{
    return (float)((double)((colour >> shift) & 0xFF) / 255.0);
}

// Starts fading from the ramp on screen now to a slice (counted from 1) of the named texture.
// Without a name or slice, or if the texture is not a 32 wide, 32 bit one, it goes to the
// default ramp and returns false. Also ends a running flash.
// @fn 0x00605C90 al(s0,s1,s2)
extern "C" bool CColourRamp_t_SetRamp_00605C90(const char* textureName, int32_t slice, float fadeTime)
{
    g_ColourRampFadeTime_0079B008 = fadeTime;
    g_ColourRampFadeLeft_0079B00C = fadeTime;
    g_ColourRampDirty_0079AFF0 = true;
    g_FlashTimeLeft_0079B02C = 0.0f;

    for (int32_t channel = 0; channel < kNumChannels; channel++) {
        for (int32_t level = 0; level < kNumLevels; level++) {
            uint32_t colour = g_ColourRampCurrent_0079B200[channel][level];
            float* from = g_ColourRampFadeFrom_00797FF0[channel][level];
            for (int32_t i = 0; i < 4; i++)
                from[i] = ColourByteToFloat(colour, i * 8);
        }
    }

    for (int32_t i = 0; i < 3; i++)
        g_ColourRampLayerFadeFrom_0079B014[i] = ColourByteToFloat(g_ColourRampLayerColour_0079BF54, i * 8);

    if (textureName && slice > 0) {
        Texture_t* texture = TextureManager_t_FindTexture_00569630(&g_TextureManager_0075BDB8, textureName);
        // The height is not checked here, unlike in FindRampTexture.
        if (texture && texture->width == kRampSize && texture->depth == 32) {
            g_ColourRampSlice_0079AFFC = slice - 1;
            g_ColourRampTexture_0079AFF8 = texture;
            return true;
        }
    }

    g_ColourRampTexture_0079AFF8 = g_DefaultRampTexture_0079B000;
    g_ColourRampSlice_0079AFFC = g_DefaultRampSlice_0079B004;
    return false;
}
