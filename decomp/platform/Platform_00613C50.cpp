// Plays Bink movies: opens the file, decodes each frame into Direct3D textures, draws them.
#include "mh2/types.h"
#include "mh2/call.h"
#include "mh2/crt.h"
#include "mh2/classes/BinkTexContext_t.h"
#include "mh2/classes/BinkTextureSet_t.h"

// Virtual functions of the Direct3D 9 interfaces (byte offsets).
enum D3D9Virtual {
    kD3D9_GetAdapterDisplayMode = 0x20,
    kD3D9_CheckDeviceFormat = 0x28,
    kDevice_GetDeviceCaps = 0x1C,
    kDevice_CreateTexture = 0x5C,
    kDevice_SetRenderState = 0xE4,
    kDevice_SetTextureStageState = 0x10C,
    kDevice_DrawPrimitiveUP = 0x14C,
    kDevice_SetFVF = 0x164,
    kDevice_SetVertexShader = 0x170,
    kDevice_SetPixelShader = 0x1AC,
    kTexture_LockRect = 0x4C,
    kTexture_UnlockRect = 0x50,
};

enum {
    kD3DDEVTYPE_HAL = 1,
    kD3DRTYPE_TEXTURE = 3,
    kD3DPOOL_MANAGED = 1,
    kD3DPT_TRIANGLESTRIP = 5,
    kD3DPTEXTURECAPS_NONPOW2CONDITIONAL_SHIFT = 8,
    kD3DFVF_MovieVertex = 0x1C4,  // XYZRHW | DIFFUSE | SPECULAR | TEX1
};

enum D3DFormat {
    kD3DFMT_R8G8B8 = 20,
    kD3DFMT_A8R8G8B8 = 21,
    kD3DFMT_X8R8G8B8 = 22,
    kD3DFMT_R5G6B5 = 23,
    kD3DFMT_X1R5G5B5 = 24,
    kD3DFMT_A1R5G5B5 = 25,
    kD3DFMT_A4R4G4B4 = 26,
};

enum {
    kD3DRS_SRCBLEND = 19,
    kD3DRS_DESTBLEND = 20,
    kD3DBLEND_SRCALPHA = 5,
    kD3DBLEND_INVSRCALPHA = 6,
};

enum {
    kD3DTSS_COLOROP = 1,
    kD3DTSS_COLORARG1 = 2,
    kD3DTSS_COLORARG2 = 3,
    kD3DTSS_ALPHAOP = 4,
    kD3DTSS_ALPHAARG1 = 5,
    kD3DTOP_SELECTARG1 = 2,
    kD3DTOP_MODULATE = 4,
    kD3DTA_DIFFUSE = 0,
    kD3DTA_TEXTURE = 2,
};

enum {
    kSampler_AddressU = 0,  // the game's own numbering, see SetSamplerState (0060BCB0)
    kSampler_AddressV = 1,
    kD3DTADDRESS_CLAMP = 3,
    kState_AlphaBlend = 12,  // the game's own numbering, see SetRenderState (0060BFC0)
};

enum : uint32_t {
    kBINKCOPYALL = 0x80000000,
    kBINKNOSKIP = 0x80000,
    kBinkOpenFlags = 0x84000,
};

// The start of RAD's BINK structure.
struct BinkMovie {
    int32_t width;
    int32_t height;
    uint32_t frames;
    uint32_t frameNumber;  // from 1
};

struct D3DDisplayMode {
    uint32_t width;
    uint32_t height;
    uint32_t refreshRate;
    uint32_t format;
};

struct D3DLockedRect {
    int32_t pitch;
    uint8_t* bits;
};

struct D3DCaps9 {
    uint32_t unused_00[15];
    uint32_t textureCaps;
    uint32_t unused_40[60];
};
MH2_OFFSET(D3DCaps9, textureCaps, 0x3C);
MH2_SIZE(D3DCaps9, 0x130);

struct MovieVertex {
    float x, y, z, rhw;
    uint32_t diffuse;
    uint32_t specular;
    float u, v;
};
MH2_SIZE(MovieVertex, 0x20);

struct ShaderManager_t;
struct Shader;

extern "C" {
extern int32_t g_SfxVolume_007605E8;
extern bool g_MoviePlaying_007064D4;
extern uint32_t g_MovieFirstFrame_007064D8;  // the movie's frame number just after opening
extern uint8_t g_SubtitleText_0075FCB0[];
extern uint32_t g_MovieDecodeMicros_0079E5B0;  // total time spent decoding
extern uint32_t g_BinkSurfaceTypes_0079E5BC[];  // BINKSURFACE flags by the index the texture set holds
extern uint32_t g_MovieCopyMicros_0079E5E4;    // total time spent copying to textures
extern BinkTexContext_t* g_MovieContext_0079E600;
extern uint32_t g_MovieSkipTime_0079E60C;
extern BinkMovie* g_Movie_0079E708;

int32_t imp_BinkDoFrame(BinkMovie* movie);
int32_t imp_BinkShouldSkip(BinkMovie* movie);
void imp_BinkNextFrame(BinkMovie* movie);
int32_t imp_BinkCopyToBufferRect(BinkMovie* movie, void* dest, int32_t destPitch, int32_t destHeight, int32_t destX,
                                 int32_t destY, int32_t srcX, int32_t srcY, int32_t srcWidth, int32_t srcHeight,
                                 uint32_t flags);
void* imp_BinkOpenDirectSound(word_t directSound);
int32_t imp_BinkSetSoundSystem(void* open, word_t param);
BinkMovie* imp_BinkOpen(const char* name, uint32_t flags);
void imp_BinkSetVolume(BinkMovie* movie, int32_t trackId, int32_t volume);
void imp_BinkClose(BinkMovie* movie);
word_t imp_SetTimer(void* window, word_t id, uint32_t milliseconds, void* callback);
uint32_t imp_timeBeginPeriod(uint32_t period);

// @abi 0x00613BA0 void(eax)
void Movie_TimerStart_00613BA0(int64_t* timer);
// @abi 0x00613C10 eax(esi)
uint32_t Movie_GetDirtyPercent_00613C10(BinkMovie* movie);
// @abi 0x0042BB16 edxeax(esi)
uint64_t Movie_TimerElapsedMicros_0042BB16(int64_t* timer);
// @abi 0x00615100 eax(s0,s1,s2,s3,s4,s5,s6,s7,s8)
int32_t BinkTextures_LockNext_00615100(BinkTextureSet_t* self, void** bits, int32_t* pitch, int32_t* binkSurface,
                                       int32_t* x, int32_t* y, int32_t* width, int32_t* height, int32_t copyAll);
// @abi 0x00615130 void(s0)
void BinkTextures_Unlock_00615130(BinkTextureSet_t* self);
// @abi 0x0056B5A0 void(ecx)
void CSubtitleText_Start_0056B5A0(void* self);
// @abi 0x0060D7D0 eax()
ShaderManager_t* ShaderManager_t_GetInstance_0060D7D0();
// @abi 0x0060D520 eax(ecx,s0,s1)
Shader* ShaderManager_t_SetShader_0060D520(ShaderManager_t* self, int32_t index, int32_t skinned);
// @abi 0x0060D4F0 void(ecx)
void ShaderManager_t_EndCurrent_0060D4F0(ShaderManager_t* self);
// @abi 0x00613E00 void()
void SetDefault2DRenderStates_00613E00();
// @abi 0x00408620 eax()
void* DXUTGetHWND_00408620();
// @abi 0x00613DB0 void(esi,s0,s1)
void Window_GetBorderSize_00613DB0(void* window, int32_t* width, int32_t* height);
// @abi 0x0054A770 al(s0:b)
bool CheckDiscStatus_0054A770(bool a1);
// @abi 0x00613B20 st0()
float Movie_GetVolume_00613B20();
// @abi 0x00404010 eax()
void* GetD3DDevice_00404010();
// @abi 0x0041E650 eax()
void* DXUTGetD3D9Object_0041E650();
// @abi 0x00613B30 void()
void Movie_InitBinkSurfaceMap_00613B30();
// @abi 0x00614060 eax()
int32_t Movie_CreateTextures_00614060();
// @abi 0x00614510 void(s0)
void BinkTextures_FreeContext_00614510(BinkTexContext_t* context);
// @abi 0x006140C0 al()
bool Movie_Update_006140C0();
// @abi 0x0060BCB0 eax(s0,s1,s2)
int32_t SetSamplerState_0060BCB0(uint32_t sampler, uint32_t state, int32_t value);
// @abi 0x0060BFC0 eax(s0,s1)
int32_t SetRenderState_0060BFC0(int32_t state, word_t value);

// Defined below.
BinkTexContext_t* BinkTextures_CreateContext_00614460(void* window, void* d3d, void* device);
int32_t BinkTextures_ChooseFormats_006142D0(void* d3d, uint32_t adapterFormat, BinkTexContext_t* context);
void* BinkTextures_CreateCleared_00614590(void* device, int32_t format, int32_t pitch, int32_t bytesPerPixel,
                                          int32_t width, uint32_t height);
}

// Decodes the current frame, copies it into the textures and moves on to the next frame.
// Unless noSkip is set, frames that are already late are decoded but not shown. Only the changed
// parts are copied, unless copyAll is set or at least 75% of the picture changed.
// @fn 0x00613C50 void(s0,s1,s2,s3)
extern "C" void Movie_DecodeFrame_00613C50(BinkMovie* movie, BinkTextureSet_t* textures, int32_t copyAll,
                                           int32_t noSkip)
{
    int64_t timer;
    Movie_TimerStart_00613BA0(&timer);

    imp_BinkDoFrame(movie);
    if (noSkip == 0) {
        while (imp_BinkShouldSkip(movie) != 0) {
            imp_BinkNextFrame(movie);
            imp_BinkDoFrame(movie);
        }
    }
    if (copyAll == 0 && (int32_t)Movie_GetDirtyPercent_00613C10(movie) >= 75) {
        copyAll = 1;
    }
    g_MovieDecodeMicros_0079E5B0 += (uint32_t)Movie_TimerElapsedMicros_0042BB16(&timer);

    void* bits;
    int32_t pitch;
    int32_t binkSurface;
    int32_t x, y, width, height;
    while (BinkTextures_LockNext_00615100(textures, &bits, &pitch, &binkSurface, &x, &y, &width, &height, copyAll) !=
           0) {
        uint32_t flags = g_BinkSurfaceTypes_0079E5BC[binkSurface] | (copyAll != 0 ? kBINKCOPYALL : 0) | kBINKNOSKIP;
        // The height given is the picture's, not the texture's.
        imp_BinkCopyToBufferRect(movie, bits, pitch, movie->height, 0, 0, x, y, width, height, flags);
        BinkTextures_Unlock_00615130(textures);
    }
    g_MovieCopyMicros_0079E5E4 += (uint32_t)Movie_TimerElapsedMicros_0042BB16(&timer);

    imp_BinkNextFrame(movie);
    g_MovieDecodeMicros_0079E5B0 += (uint32_t)Movie_TimerElapsedMicros_0042BB16(&timer);
}

// Opens a movie and shows its first frames. While the file cannot be opened it keeps asking for
// the disc and trying again. Returns false if the textures could not be set up.
// @fn 0x00614160 al(s0)
extern "C" bool Movie_Play_00614160(const char* fileName)
{
    g_MoviePlaying_007064D4 = true;
    g_MovieSkipTime_0079E60C = 0;
    CSubtitleText_Start_0056B5A0(g_SubtitleText_0075FCB0);

    ShaderManager_t* shaders = ShaderManager_t_GetInstance_0060D7D0();
    ShaderManager_t_SetShader_0060D520(shaders, 4, 0);
    ShaderManager_t_EndCurrent_0060D4F0(shaders);
    SetDefault2DRenderStates_00613E00();

    imp_BinkSetSoundSystem((void*)imp_BinkOpenDirectSound, 0);
    void* window = DXUTGetHWND_00408620();
    int32_t borderWidth;  // both unused
    int32_t borderHeight;
    Window_GetBorderSize_00613DB0(window, &borderWidth, &borderHeight);

    BinkMovie* movie = imp_BinkOpen(fileName, kBinkOpenFlags);
    g_Movie_0079E708 = movie;
    while (movie == nullptr) {
        CheckDiscStatus_0054A770(true);
        movie = imp_BinkOpen(fileName, kBinkOpenFlags);
        g_Movie_0079E708 = movie;
    }

    float volume = (float)((double)Movie_GetVolume_00613B20() * g_SfxVolume_007605E8);
    int32_t firstTrackId = *AT(int32_t*, movie, 0x250);
    imp_BinkSetVolume(movie, firstTrackId, (int32_t)volume);
    g_MovieFirstFrame_007064D8 = g_Movie_0079E708->frameNumber;

    void* device = GetD3DDevice_00404010();
    void* d3d = DXUTGetD3D9Object_0041E650();
    g_MovieContext_0079E600 = BinkTextures_CreateContext_00614460(window, d3d, device);
    if (g_MovieContext_0079E600 == nullptr) {
        imp_BinkClose(g_Movie_0079E708);
        g_Movie_0079E708 = nullptr;
        return false;
    }
    Movie_InitBinkSurfaceMap_00613B30();
    if (Movie_CreateTextures_00614060() == 0) {
        // The freed context stays in 0079E600.
        BinkTextures_FreeContext_00614510(g_MovieContext_0079E600);
        imp_BinkClose(g_Movie_0079E708);
        g_Movie_0079E708 = nullptr;
        return false;
    }
    if (g_Movie_0079E708 == nullptr) {
        return false;
    }
    imp_SetTimer(window, 0, 1000, nullptr);
    imp_timeBeginPeriod(1);
    Movie_Update_006140C0();
    return true;
}

// Picks the first texture format the card supports, once for opaque movies (any format will do)
// and once for movies with alpha. Returns 0 if either is missing.
// @fn 0x006142D0 eax(edi,s0,s1)
extern "C" int32_t BinkTextures_ChooseFormats_006142D0(void* d3d, uint32_t adapterFormat, BinkTexContext_t* context)
{
    struct TextureFormat {
        int32_t format;
        int32_t binkSurface;  // index into 0079E5BC
        int32_t bytesPerPixel;
        int32_t hasAlpha;
    };
    const uint32_t kNumFormats = 7;
    const TextureFormat formats[kNumFormats] = {
        {kD3DFMT_X8R8G8B8, 0, 4, 0}, {kD3DFMT_R8G8B8, 8, 3, 0},   {kD3DFMT_R5G6B5, 3, 2, 0},
        {kD3DFMT_X1R5G5B5, 2, 2, 0}, {kD3DFMT_A8R8G8B8, 1, 4, 1}, {kD3DFMT_A4R4G4B4, 5, 2, 1},
        {kD3DFMT_A1R5G5B5, 4, 2, 1},
    };

    uint32_t i;
    for (i = 0; i < kNumFormats; i++) {
        if (CallStd<int32_t>(VFUNC(d3d, kD3D9_CheckDeviceFormat), d3d, 0, kD3DDEVTYPE_HAL, adapterFormat, 0,
                             kD3DRTYPE_TEXTURE, formats[i].format) >= 0) {
            context->opaqueFormat = formats[i].format;
            context->opaqueBinkSurface = formats[i].binkSurface;
            context->opaqueBytesPerPixel = formats[i].bytesPerPixel;
            break;
        }
    }
    if (i == kNumFormats) {
        return 0;
    }

    for (i = 0; i < kNumFormats; i++) {
        if (formats[i].hasAlpha != 0 &&
            CallStd<int32_t>(VFUNC(d3d, kD3D9_CheckDeviceFormat), d3d, 0, kD3DDEVTYPE_HAL, adapterFormat, 0,
                             kD3DRTYPE_TEXTURE, formats[i].format) >= 0) {
            context->alphaFormat = formats[i].format;
            context->alphaBytesPerPixel = formats[i].bytesPerPixel;
            context->alphaBinkSurface = formats[i].binkSurface;
            break;
        }
    }
    return i != kNumFormats;
}

// Finds out what textures the device can do, and turns its shaders off. Null on failure.
// @fn 0x00614460 eax(s0,s1,s2)
extern "C" BinkTexContext_t* BinkTextures_CreateContext_00614460(void* window, void* d3d, void* device)
{
    D3DDisplayMode mode;
    if (CallStd<int32_t>(VFUNC(d3d, kD3D9_GetAdapterDisplayMode), d3d, 0, &mode) < 0) {
        return nullptr;
    }
    BinkTexContext_t* context = (BinkTexContext_t*)malloc(sizeof(BinkTexContext_t));
    if (context == nullptr) {
        return nullptr;
    }
    if (BinkTextures_ChooseFormats_006142D0(d3d, mode.format, context) == 0) {
        return nullptr;  // the original does not free the context here
    }
    D3DCaps9 caps;
    CallStd<int32_t>(VFUNC(device, kDevice_GetDeviceCaps), device, &caps);
    context->nonPow2Supported = (caps.textureCaps >> kD3DPTEXTURECAPS_NONPOW2CONDITIONAL_SHIFT) & 1;
    context->d3d = d3d;
    context->device = device;
    context->createArg = (int32_t)(word_t)window;  // never read back (?)
    CallStd<int32_t>(VFUNC(device, kDevice_SetVertexShader), device, (void*)nullptr);
    CallStd<int32_t>(VFUNC(device, kDevice_SetPixelShader), device, (void*)nullptr);
    return context;
}

// Creates a texture without mipmaps and fills it with zeros. If it cannot be locked it is
// returned as it is.
// @fn 0x00614590 eax(s0,s1,s2,s3,s4,s5)
extern "C" void* BinkTextures_CreateCleared_00614590(void* device, int32_t format, int32_t /*pitch*/,
                                                     int32_t bytesPerPixel, int32_t width, uint32_t height)
{
    void* texture = nullptr;
    if (CallStd<int32_t>(VFUNC(device, kDevice_CreateTexture), device, width, height, 1, 0, format, kD3DPOOL_MANAGED,
                         &texture, (void*)nullptr) < 0) {
        return texture;
    }
    D3DLockedRect locked;
    if (CallStd<int32_t>(VFUNC(texture, kTexture_LockRect), texture, 0, &locked, (void*)nullptr, 0) >= 0) {
        uint8_t* row = locked.bits;
        uint32_t rowBytes = (uint32_t)bytesPerPixel * (uint32_t)width;
        for (uint32_t y = 0; y < height; y++) {
            memset(row, 0, rowBytes);
            row += locked.pitch;
        }
        CallStd<int32_t>(VFUNC(texture, kTexture_UnlockRect), texture, 0);
    }
    return texture;
}

// Draws the current texture as a rectangle on the screen, white with the given alpha.
// Moved by half a pixel so that texels and pixels line up.
// @fn 0x00614630 void(ebx,s0,s1,s2,s3,s4,s5,s6)
extern "C" void BinkTextures_DrawQuad_00614630(void* device, float x, float y, float scaleX, float scaleY,
                                               int32_t width, int32_t height, float alpha)
{
    uint32_t colour = ((uint32_t)(int64_t)((double)alpha * 255.0) << 24) | 0xFFFFFF;
    float left = (float)((double)x - 0.5);
    float top = (float)((double)y - 0.5);
    float right = (float)((double)width * scaleX + x - 0.5);
    float bottom = (float)((double)height * scaleY + y - 0.5);

    MovieVertex vertices[4] = {
        {left, top, 0.0f, 1.0f, colour, colour, 0.0f, 0.0f},
        {right, top, 0.0f, 1.0f, colour, colour, 1.0f, 0.0f},
        {left, bottom, 0.0f, 1.0f, colour, colour, 0.0f, 1.0f},
        {right, bottom, 0.0f, 1.0f, colour, colour, 1.0f, 1.0f},
    };
    CallStd<int32_t>(VFUNC(device, kDevice_SetVertexShader), device, (void*)nullptr);
    CallStd<int32_t>(VFUNC(device, kDevice_SetFVF), device, kD3DFVF_MovieVertex);
    CallStd<int32_t>(VFUNC(device, kDevice_DrawPrimitiveUP), device, kD3DPT_TRIANGLESTRIP, 2, &vertices[0],
                     (uint32_t)sizeof(MovieVertex));
}

static void SetTextureStage0(BinkTextureSet_t* self, int32_t state, int32_t value)
{
    CallStd<int32_t>(VFUNC(self->device, kDevice_SetTextureStageState), self->device, 0, state, value);
}

// Sets the device up for drawing the movie: blended if it is translucent or has an alpha
// channel, else opaque.
// @fn 0x00614770 void(eax,s0)
extern "C" void BinkTextures_SetDrawStates_00614770(BinkTextureSet_t* self, float alpha)
{
    SetSamplerState_0060BCB0(0, kSampler_AddressU, kD3DTADDRESS_CLAMP);
    SetSamplerState_0060BCB0(0, kSampler_AddressV, kD3DTADDRESS_CLAMP);
    if ((double)alpha >= 0.9999 && self->hasAlpha == 0) {
        SetRenderState_0060BFC0(kState_AlphaBlend, 0);
        SetTextureStage0(self, kD3DTSS_ALPHAOP, kD3DTOP_SELECTARG1);
        SetTextureStage0(self, kD3DTSS_COLORARG1, kD3DTA_TEXTURE);
    } else {
        SetRenderState_0060BFC0(kState_AlphaBlend, 1);
        CallStd<int32_t>(VFUNC(self->device, kDevice_SetRenderState), self->device, kD3DRS_SRCBLEND,
                         kD3DBLEND_SRCALPHA);
        CallStd<int32_t>(VFUNC(self->device, kDevice_SetRenderState), self->device, kD3DRS_DESTBLEND,
                         kD3DBLEND_INVSRCALPHA);
        SetTextureStage0(self, kD3DTSS_ALPHAOP, kD3DTOP_MODULATE);
        SetTextureStage0(self, kD3DTSS_COLORARG1, kD3DTA_TEXTURE);
        SetTextureStage0(self, kD3DTSS_COLORARG2, kD3DTA_DIFFUSE);
    }
    SetTextureStage0(self, kD3DTSS_ALPHAARG1, kD3DTA_TEXTURE);
    SetTextureStage0(self, kD3DTSS_COLOROP, kD3DTOP_MODULATE);
}

// Creates a set that holds the whole picture in one texture.
// @fn 0x00614FD0 eax(s0,s1,s2,s3,s4)
extern "C" BinkTextureSet_t* BinkTextures_CreateSingle_00614FD0(BinkTexContext_t* context, int32_t width,
                                                                int32_t height, int32_t hasAlpha,
                                                                int32_t /*tileSize*/)
{
    BinkTextureSet_t* self = (BinkTextureSet_t*)malloc(sizeof(BinkTextureSet_t));
    if (self == nullptr) {
        return nullptr;
    }
    memset(self, 0, sizeof(BinkTextureSet_t));
    self->device = context->device;
    self->width = width;
    self->height = height;
    self->hasAlpha = hasAlpha;
    self->bytesPerPixel = hasAlpha != 0 ? context->alphaBytesPerPixel : context->opaqueBytesPerPixel;
    self->binkSurface = hasAlpha != 0 ? context->alphaBinkSurface : context->opaqueBinkSurface;
    self->format = hasAlpha != 0 ? context->alphaFormat : context->opaqueFormat;
    self->lockIndex = 0;
    self->texture = BinkTextures_CreateCleared_00614590(self->device, self->format, self->pitch, self->bytesPerPixel,
                                                        width, (uint32_t)height);
    if (self->texture == nullptr) {
        free(self);
        self = nullptr;
    }
    // The original writes this even after a failure, which crashes on the null pointer.
    // volatile keeps the crash.
    ((volatile BinkTextureSet_t*)self)->isSingle = 1;
    return self;
}
