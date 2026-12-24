// The colour ramp's frame update: ends flashes, fades from the old ramp to the new one and
// uploads the result for the full-screen shader.
#include "mh2/types.h"
#include "mh2/call.h"
#include "mh2/crt.h"
#include "mh2/classes/Texture_t.h"

enum { kRampSize = 32, kNumChannels = 3, kNumLevels = 256, kNumRampTextures = 3, kLastSlice = 7 };

// IDirect3DTexture9 vtable offsets
enum { kTexture_LockRect = 0x4C, kTexture_UnlockRect = 0x50 };

// D3DLOCKED_RECT
struct LockedRect {
    int32_t pitch;
    uint8_t* bits;
};

// Four rows of a ramp texture: one ramp per channel, then a row of settings, in which pixel 0 is
// the layer colour and a bright pixel 1 means "can be mixed with the next slice" (see SetBlend).
struct RampSlice {
    uint8_t ramps[kNumChannels][kRampSize][4];
    uint8_t layerColour[4];
    uint8_t hasPartner[4];
    uint8_t unused[kRampSize - 2][4];
};

extern "C" {
// @abi 0x00605C90 al(s0,s1,s2)
bool CColourRamp_t_SetRamp_00605C90(const char* textureName, int32_t slice, float fadeTime);
// @abi 0x00606210 al()
bool CColourRamp_t_Init_00606210();
// @abi 0x005CA690 eax(ecx)
void* Texture_t_GetPixels_005CA690(Texture_t* self);
// Shared code: reads the D3D texture at 2C of a texture.
// @abi 0x0045EC60 eax(ecx)
void* cAI_GoalDefinition_t_GetType_0045EC60(Texture_t* self);

extern float g_FrameTime_006ECE68;  // seconds
extern float g_ColourRampFadeFrom_00797FF0[kNumChannels][kNumLevels][4];
extern bool g_ColourRampDirty_0079AFF0;
extern float g_ColourRampBlend_0079AFF4;  // towards the partner slice
extern Texture_t* g_ColourRampTexture_0079AFF8;
extern int32_t g_ColourRampSlice_0079AFFC;  // counted from 0
extern float g_ColourRampFadeTime_0079B008;
extern float g_ColourRampFadeLeft_0079B00C;
extern float g_ColourRampFadeDone_0079B010;  // 0..1
extern float g_ColourRampLayerFadeFrom_0079B014[3];
extern Texture_t* g_FlashSavedTexture_0079B024;
extern int32_t g_FlashSavedSlice_0079B028;
extern float g_FlashTimeLeft_0079B02C;
extern float g_FlashRestoreFadeTime_0079B030;
extern uint32_t g_ColourRampTextureIndex_0079B034;
extern Texture_t g_ColourRampTextures_0079B038[kNumRampTextures];
extern uint32_t g_ColourRampCurrent_0079B200[kNumChannels][kNumLevels];  // packed bytes
extern uint32_t g_ColourRampLayerColour_0079BF54;
}

static float GetTimeStep()
{
    return g_FrameTime_006ECE68 > 0.0f ? g_FrameTime_006ECE68 : 0.0001f;
}

static uint8_t ToByte(double value)
{
    return (uint8_t)(int32_t)(value * 255.0);
}

static uint32_t PackColour(uint8_t byte0, uint8_t byte1, uint8_t byte2, uint8_t byte3)
{
    return (uint32_t)byte3 << 24 | (uint32_t)byte2 << 16 | (uint32_t)byte1 << 8 | byte0;
}

// Fades towards the neutral ramp (every level stays as it is) and no layer.
static void BlendToNeutral(float oldWeight, float newWeight)
{
    for (uint32_t level = 0; level < kNumLevels; level++) {
        float neutral = (float)((double)level / 255.0);
        for (int32_t channel = 0; channel < kNumChannels; channel++) {
            // Each ramp keeps only its own channel.
            uint8_t bytes[3] = {0, 0, 0};
            bytes[channel] = ToByte((double)g_ColourRampFadeFrom_00797FF0[channel][level][channel] * oldWeight +
                                    (double)neutral * newWeight);
            g_ColourRampCurrent_0079B200[channel][level] = PackColour(bytes[0], bytes[1], bytes[2], 0xFF);
        }
    }

    uint8_t layer[3];
    for (int32_t i = 0; i < 3; i++)
        layer[i] = ToByte((double)g_ColourRampLayerFadeFrom_0079B014[i] * oldWeight);
    g_ColourRampLayerColour_0079BF54 = PackColour(layer[0], layer[1], layer[2], 0);
}

// One component between two neighbouring pixels of a 32 pixel ramp.
static float SampleRamp(const uint8_t (*ramp)[4], uint32_t pixel, uint32_t nextPixel, int32_t component,
                        float weight, float nextWeight)
{
    return (float)((double)ramp[pixel][component] / 255.0 * weight +
                   (double)ramp[nextPixel][component] / 255.0 * nextWeight);
}

// Fades towards the chosen slice, mixed with the one after it if it is marked as having a partner.
static void BlendToSlice(float oldWeight, float newWeight)
{
    const uint8_t* pixels = (const uint8_t*)Texture_t_GetPixels_005CA690(g_ColourRampTexture_0079AFF8);
    const RampSlice* slice = (const RampSlice*)(pixels + g_ColourRampSlice_0079AFFC * (int32_t)sizeof(RampSlice));
    const RampSlice* partner = nullptr;
    if (g_ColourRampSlice_0079AFFC != kLastSlice && slice->hasPartner[2] > 127 && slice->hasPartner[1] > 127 &&
        slice->hasPartner[0] > 127)
        partner = slice + 1;
    float blend = g_ColourRampBlend_0079AFF4;

    float blended[4];
    for (int32_t i = 0; i < 3; i++) {
        float target = (float)((double)slice->layerColour[i] / 255.0);
        if (partner)
            target = (float)((1.0 - blend) * target + (double)partner->layerColour[i] / 255.0 * blend);
        blended[i] = (float)((double)target * newWeight + (double)g_ColourRampLayerFadeFrom_0079B014[i] * oldWeight);
    }
    uint8_t layer[3];
    for (int32_t i = 0; i < 3; i++)
        layer[i] = ToByte(blended[i]);
    g_ColourRampLayerColour_0079BF54 = PackColour(layer[0], layer[1], layer[2], 0);

    for (uint32_t level = 0; level < kNumLevels; level++) {
        uint32_t pixel = level / 8;
        uint32_t nextPixel = pixel < kRampSize - 1 ? pixel + 1 : kRampSize - 1;
        float nextWeight = (float)((level % 8) * 0.125);
        float weight = (float)(1.0 - nextWeight);

        for (int32_t channel = 0; channel < kNumChannels; channel++) {
            for (int32_t i = 0; i < 4; i++) {
                float target = SampleRamp(slice->ramps[channel], pixel, nextPixel, i, weight, nextWeight);
                if (partner) {
                    float other = SampleRamp(partner->ramps[channel], pixel, nextPixel, i, weight, nextWeight);
                    target = (float)((double)other * blend + (1.0 - blend) * target);
                }
                blended[i] = (float)((double)g_ColourRampFadeFrom_00797FF0[channel][level][i] * oldWeight +
                                     (double)target * newWeight);
            }

            uint8_t bytes[4];
            for (int32_t i = 0; i < 4; i++)
                bytes[i] = ToByte(blended[i]);
            // With a layer, each ramp's alpha carries the layer colour's channel instead.
            uint8_t alpha = g_ColourRampLayerColour_0079BF54 != 0 ? layer[channel] : bytes[3];
            g_ColourRampCurrent_0079B200[channel][level] = PackColour(bytes[0], bytes[1], bytes[2], alpha);
        }
    }
}

// Copies the ramps to the next of the three textures, taken in turn. The fourth row is black.
static void UploadRamps()
{
    if (!cAI_GoalDefinition_t_GetType_0045EC60(&g_ColourRampTextures_0079B038[0]))
        CColourRamp_t_Init_00606210();  // comes back here through Update, once

    g_ColourRampTextureIndex_0079B034 = (g_ColourRampTextureIndex_0079B034 + 1) % kNumRampTextures;
    void* texture =
        cAI_GoalDefinition_t_GetType_0045EC60(&g_ColourRampTextures_0079B038[g_ColourRampTextureIndex_0079B034]);

    LockedRect locked;
    if (CallStd<int32_t>(VFUNC(texture, kTexture_LockRect), texture, (uint32_t)0, &locked, (void*)nullptr,
                         (uint32_t)0) != 0)
        return;
    for (int32_t channel = 0; channel < kNumChannels; channel++) {
        uint32_t* row = (uint32_t*)(locked.bits + locked.pitch * channel);
        for (int32_t level = 0; level < kNumLevels; level++)
            row[level] = g_ColourRampCurrent_0079B200[channel][level];
    }
    memset(locked.bits + locked.pitch * 3, 0, kNumLevels * 4);
    CallStd<int32_t>(VFUNC(texture, kTexture_UnlockRect), texture, (uint32_t)0);
}

// Runs once a frame. When a flash is over, starts the fade back to the ramp it replaced. While the
// ramp is changing, works out this frame's mix of the old and the new ramp and uploads it.
// @fn 0x00606270 void()
extern "C" void CColourRamp_t_Update_00606270()
{
    if (g_FlashTimeLeft_0079B02C > 0.0f) {
        g_FlashTimeLeft_0079B02C = (float)((double)g_FlashTimeLeft_0079B02C - GetTimeStep());
        if (g_FlashTimeLeft_0079B02C <= 0.0f) {
            Texture_t* saved = g_FlashSavedTexture_0079B024;
            if (saved)
                CColourRamp_t_SetRamp_00605C90(saved->name, g_FlashSavedSlice_0079B028 + 1,
                                               g_FlashRestoreFadeTime_0079B030);
            else
                CColourRamp_t_SetRamp_00605C90(nullptr, 0, g_FlashRestoreFadeTime_0079B030);
        }
    }

    if (!g_ColourRampDirty_0079AFF0)
        return;

    g_ColourRampFadeLeft_0079B00C = (float)((double)g_ColourRampFadeLeft_0079B00C - GetTimeStep());
    if (g_ColourRampFadeLeft_0079B00C < 0.0f) {
        g_ColourRampFadeLeft_0079B00C = 0.0f;
        g_ColourRampDirty_0079AFF0 = false;
    }

    float oldWeight = 0.0f;
    if (g_ColourRampFadeTime_0079B008 != 0.0f)
        oldWeight = (float)((double)g_ColourRampFadeLeft_0079B00C / g_ColourRampFadeTime_0079B008);
    float newWeight = (float)(1.0 - oldWeight);
    g_ColourRampFadeDone_0079B010 = newWeight;

    if (g_ColourRampTexture_0079AFF8)
        BlendToSlice(oldWeight, newWeight);
    else
        BlendToNeutral(oldWeight, newWeight);

    UploadRamps();
}
