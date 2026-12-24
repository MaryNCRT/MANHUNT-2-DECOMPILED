// The colour ramp: the full-screen colour grade. A 32x32 texture holds eight ramps
// ("slices" of four rows each); the game keeps a small stack of them and fades between them.
#include "mh2/types.h"
#include "mh2/crt.h"
#include "mh2/classes/Texture_t.h"
#include "mh2/classes/TextureManager_t.h"

struct ColourRampEntry {
    Texture_t* texture;  // null when the level is empty
    int32_t slice;       // counted from 1
};

enum { kRampSize = 32, kNumRampTextures = 3, kNumBackBufferSurfaces = 2 };

extern "C" {
// @abi 0x00569630 eax(ecx,s0)
Texture_t* TextureManager_t_FindTexture_00569630(TextureManager_t* self, const char* name);
// @abi 0x005CA810 al(ecx)
bool Texture_t_DestroyRaster_005CA810(Texture_t* self);
// @abi 0x005CA6C0 al(ecx,s0,s1,s2,s3)
bool Texture_t_CreateRaster_005CA6C0(Texture_t* self, int32_t width, int32_t height, int32_t depth, uint32_t flags);
// @abi 0x005CA850 eax(ecx)
void* Texture_t_Construct_005CA850(Texture_t* self);
// @abi 0x005CA880 void(ecx)
void Texture_t_Destruct_005CA880(Texture_t* self);
// Shared by every class with a name at +8.
// @abi 0x0042AD60 void(ecx,s0)
void cAI_Goal_t_SetName_0042AD60(Texture_t* self, const char* name);
// @abi 0x00605C90 al(s0,s1,s2)
bool CColourRamp_t_SetRamp_00605C90(const char* textureName, int32_t slice, float fadeTime);
// @abi 0x00606270 void()
void CColourRamp_t_Update_00606270();

void StaticDtorColourRampTextures_00637390();
void StaticDtorBackBufferSurfaces_006373C0();

extern TextureManager_t g_TextureManager_0075BDB8;
extern int32_t g_ColourRampTop_006DA17C;  // highest stack level allowed to show (set by Restore)
extern ColourRampEntry g_ColourRampStack_00797FC8[];
extern bool g_ColourRampDirty_0079AFF0;
extern float g_ColourRampBlend_0079AFF4;
extern Texture_t* g_ColourRampTexture_0079AFF8;
extern int32_t g_ColourRampSlice_0079AFFC;  // counted from 0
extern Texture_t* g_DefaultRampTexture_0079B000;
extern int32_t g_DefaultRampSlice_0079B004;
extern Texture_t* g_FlashSavedTexture_0079B024;
extern int32_t g_FlashSavedSlice_0079B028;
extern float g_FlashTimeLeft_0079B02C;
extern float g_FlashRestoreFadeTime_0079B030;
extern uint32_t g_ColourRampTextureIndex_0079B034;
extern Texture_t g_ColourRampTextures_0079B038[kNumRampTextures];
extern Texture_t g_BackBufferSurfaces_0079BF78[kNumBackBufferSurfaces];
}

// Finds a ramp texture by name; null if it is missing or is not 32x32 at 32 bits.
// @fn 0x00605BD0 eax(s0)
extern "C" Texture_t* CColourRamp_t_FindRampTexture_00605BD0(const char* name)
{
    Texture_t* texture = TextureManager_t_FindTexture_00569630(&g_TextureManager_0075BDB8, name);
    if (texture && texture->depth == 32 && texture->width == kRampSize && texture->height == kRampSize)
        return texture;
    return nullptr;
}

// Sets the mix between the current slice (0) and the one after it (1), clamped to 0..1.
// Update uses it only for slices marked as having such a partner.
// @fn 0x00605C00 void(s0)
extern "C" void CColourRamp_t_SetBlend_00605C00(float blend)
{
    if (blend < 0.0f)
        blend = 0.0f;
    else if (blend > 1.0f)
        blend = 1.0f;
    g_ColourRampDirty_0079AFF0 = true;
    g_ColourRampBlend_0079AFF4 = blend;
}

// Frees the D3D side of the ramp textures (device lost or destroyed).
// @fn 0x00605C50 al()
extern "C" bool CColourRamp_t_ReleaseRampTextures_00605C50()
{
    for (int i = 0; i < kNumRampTextures; i++)
        Texture_t_DestroyRaster_005CA810(&g_ColourRampTextures_0079B038[i]);
    return true;
}

// Chooses the ramp used when no other is set. The slice counts from 1.
// @fn 0x00605DD0 al(s0,s1)
extern "C" bool CColourRamp_t_SetDefaultRamp_00605DD0(const char* textureName, int32_t slice)
{
    if (!textureName || slice <= 0)
        return false;

    Texture_t* texture = TextureManager_t_FindTexture_00569630(&g_TextureManager_0075BDB8, textureName);
    if (!texture || texture->depth != 32 || texture->width != kRampSize || texture->height != kRampSize)
        return false;

    g_DefaultRampTexture_0079B000 = texture;
    g_DefaultRampSlice_0079B004 = slice - 1;
    return true;
}

// Shows a ramp for a while; Update then fades back to the current one. Refused while an
// earlier flash is still running.
// @fn 0x00605E20 al(s0,s1,s2,s3,s4)
extern "C" bool CColourRamp_t_FlashRamp_00605E20(const char* textureName, int32_t slice, float fadeTime,
                                                 float holdTime, float restoreFadeTime)
{
    if (g_FlashTimeLeft_0079B02C > 0.0f)
        return false;

    g_FlashRestoreFadeTime_0079B030 = restoreFadeTime;
    g_FlashSavedTexture_0079B024 = g_ColourRampTexture_0079AFF8;
    g_FlashSavedSlice_0079B028 = g_ColourRampSlice_0079AFFC;
    bool found = CColourRamp_t_SetRamp_00605C90(textureName, slice, fadeTime);
    // After SetRamp, which clears the timer.
    g_FlashTimeLeft_0079B02C = (float)((double)fadeTime + holdTime);
    return found;
}

// Fades to the highest ramp on the stack that can be set, starting at the highest allowed level.
// @fn 0x00605EA0 void(s0)
extern "C" void CColourRamp_t_RestoreTopRamp_00605EA0(float fadeTime)
{
    for (int32_t level = g_ColourRampTop_006DA17C; level >= 0; level--) {
        const ColourRampEntry& entry = g_ColourRampStack_00797FC8[level];
        if (entry.texture && CColourRamp_t_SetRamp_00605C90(entry.texture->name, entry.slice, fadeTime))
            return;
    }
}

// Creates the 256x4 textures the blended ramp is uploaded to, then updates at once.
// @fn 0x00606210 al()
extern "C" bool CColourRamp_t_Init_00606210()
{
    CColourRamp_t_ReleaseRampTextures_00605C50();
    for (int i = 0; i < kNumRampTextures; i++) {
        Texture_t* texture = &g_ColourRampTextures_0079B038[i];
        cAI_Goal_t_SetName_0042AD60(texture, "Color Ramp X");
        Texture_t_CreateRaster_005CA6C0(texture, 256, 4, 32, 0x20001);
    }
    g_ColourRampTextureIndex_0079B034 = 0;
    g_ColourRampDirty_0079AFF0 = true;
    CColourRamp_t_Update_00606270();
    return true;
}

// Puts a ramp on a level of the stack and fades to it, unless a higher allowed level is in use
// or this level is above the highest allowed one.
// With no name, empties the level and fades to the highest ramp left.
// @fn 0x00606B80 void(s0,s1,s2,s3)
extern "C" void CColourRamp_t_PushRamp_00606B80(int32_t level, const char* textureName, int32_t slice, float fadeTime)
{
    if (!textureName) {
        g_ColourRampStack_00797FC8[level].texture = nullptr;
        g_ColourRampStack_00797FC8[level].slice = 0;
        CColourRamp_t_RestoreTopRamp_00605EA0(fadeTime);
        return;
    }

    g_ColourRampStack_00797FC8[level].texture = CColourRamp_t_FindRampTexture_00605BD0(textureName);
    int32_t top = g_ColourRampTop_006DA17C;
    g_ColourRampStack_00797FC8[level].slice = slice;
    if (top < level)
        return;
    for (; top > level; top--) {
        if (g_ColourRampStack_00797FC8[top].texture)
            return;
    }
    CColourRamp_t_SetRamp_00605C90(textureName, slice, fadeTime);
}

// Constructs the ramp textures at program start.
// @fn 0x00635590 void()
extern "C" void StaticInitColourRampTextures_00635590()
{
    for (int i = 0; i < kNumRampTextures; i++)
        Texture_t_Construct_005CA850(&g_ColourRampTextures_0079B038[i]);
    atexit(StaticDtorColourRampTextures_00637390);
}

// Constructs the "BackBuffer X" textures at program start.
// @fn 0x006355D0 void()
extern "C" void StaticInitBackBufferSurfaces_006355D0()
{
    for (int i = 0; i < kNumBackBufferSurfaces; i++)
        Texture_t_Construct_005CA850(&g_BackBufferSurfaces_0079BF78[i]);
    atexit(StaticDtorBackBufferSurfaces_006373C0);
}

// Destroys the ramp textures at exit, last one first.
// @fn 0x00637390 void()
extern "C" void StaticDtorColourRampTextures_00637390()
{
    for (int i = kNumRampTextures - 1; i >= 0; i--)
        Texture_t_Destruct_005CA880(&g_ColourRampTextures_0079B038[i]);
}

// Destroys the back buffer textures at exit, last one first.
// @fn 0x006373C0 void()
extern "C" void StaticDtorBackBufferSurfaces_006373C0()
{
    for (int i = kNumBackBufferSurfaces - 1; i >= 0; i--)
        Texture_t_Destruct_005CA880(&g_BackBufferSurfaces_0079BF78[i]);
}
