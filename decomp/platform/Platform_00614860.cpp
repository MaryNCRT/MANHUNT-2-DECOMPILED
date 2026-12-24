// Bink movie pictures split into tiles: creating, drawing and locking them. Also the Direct3D
// device reset callback.
#include "mh2/types.h"
#include "mh2/call.h"
#include "mh2/crt.h"
#include "mh2/classes/BinkTexContext_t.h"
#include "mh2/classes/BinkTextureSet_t.h"

// Virtual functions of the Direct3D 9 interfaces (byte offsets).
enum D3D9Virtual {
    kUnknown_Release = 0x8,
    kDevice_SetTexture = 0x104,
    kTexture_LockRect = 0x4C,
};

struct D3DLockedRect {
    int32_t pitch;
    void* bits;
};

struct ShaderManager_t;
struct CharDamage_t;
struct EntityShadowManager;

extern "C" {
// @abi 0x00614530 eax(eax)
uint32_t RoundUpPow2_00614530(uint32_t value);
// @abi 0x00614590 eax(s0,s1,s2,s3,s4,s5)
void* BinkTextures_CreateCleared_00614590(void* device, int32_t format, int32_t pitch, int32_t bytesPerPixel,
                                          int32_t width, uint32_t height);
// @abi 0x00614630 void(ebx,s0,s1,s2,s3,s4,s5,s6)
void BinkTextures_DrawQuad_00614630(void* device, float x, float y, float scaleX, float scaleY, int32_t width,
                                    int32_t height, float alpha);
// @abi 0x00614770 void(eax,s0)
void BinkTextures_SetDrawStates_00614770(BinkTextureSet_t* self, float alpha);

// @abi 0x0060D7D0 eax()
ShaderManager_t* ShaderManager_t_GetInstance_0060D7D0();
// @abi 0x0060D490 al(ecx)
bool ShaderManager_t_CreateAll_0060D490(ShaderManager_t* self);
// @abi 0x0060D020 void()
void InitRenderStateCache_0060D020();
// @abi 0x0053F020 void()
void ResetIdleTimeout_0053F020();
// @abi 0x00606CF0 al()
bool CVideo_t_CreateBackBuffers_00606CF0();
// @abi 0x005B8D00 eax()
CharDamage_t* CharDamage_t_GetInstance_005B8D00();
// @abi 0x005B9B50 al(ecx)
bool CharDamage_t_CreateSurfaces_005B9B50(CharDamage_t* self);
// @abi 0x00403076 eax()
EntityShadowManager* EntityShadowManager_GetInstance_00403076();
// @abi 0x005BF5C0 al(ecx)
bool EntityShadowManager_CreateTextures_005BF5C0(EntityShadowManager* self);
// @abi 0x00606210 al()
bool CColourRamp_t_Init_00606210();
}

static void* CreateTile(const BinkTexContext_t* context, const BinkTextureSet_t* self, uint32_t width, uint32_t height)
{
    return BinkTextures_CreateCleared_00614590(context->device, self->format, self->pitch, self->bytesPerPixel,
                                               (int32_t)width, height);
}

// Creates a set that splits the picture into square tiles. What is left over at the right and at
// the bottom gets narrower tiles, rounded up to a power of two. Returns null if anything fails.
// @fn 0x00614860 eax(s0,s1,s2,s3,s4)
extern "C" BinkTextureSet_t* BinkTextures_CreateTiled_00614860(BinkTexContext_t* context, int32_t width,
                                                               int32_t height, int32_t hasAlpha, int32_t tileSize)
{
    uint32_t w = (uint32_t)width;
    uint32_t h = (uint32_t)height;
    uint32_t tile = (uint32_t)tileSize;

    int32_t bytesPerPixel = hasAlpha != 0 ? context->alphaBytesPerPixel : context->opaqueBytesPerPixel;
    uint32_t pitch = ((uint32_t)bytesPerPixel * w + 15) & ~15u;
    uint32_t tilesX = w / tile;
    uint32_t edgeWidth = w % tile;
    uint32_t edgeWidthPow2 = RoundUpPow2_00614530(edgeWidth);
    uint32_t tilesY = h / tile;
    uint32_t edgeHeight = h % tile;
    uint32_t edgeHeightPow2 = RoundUpPow2_00614530(edgeHeight);
    uint32_t numTiles = ((w + tile - 1) / tile) * ((h + tile - 1) / tile);

    BinkTextureSet_t* self =
        (BinkTextureSet_t*)malloc(numTiles * (uint32_t)sizeof(void*) + (uint32_t)sizeof(BinkTextureSet_t));
    if (self == nullptr) {
        return nullptr;
    }
    memset(self, 0, sizeof(BinkTextureSet_t));
    void** nextTile = (void**)(self + 1);
    self->tiles = nextTile;
    self->device = context->device;
    self->pitch = (int32_t)pitch;
    self->bytesPerPixel = bytesPerPixel;
    self->tilesX = tilesX;
    self->tilesY = tilesY;
    self->edgeWidthPow2 = edgeWidthPow2;
    self->edgeHeightPow2 = edgeHeightPow2;
    self->edgeWidth = edgeWidth;
    self->edgeHeight = edgeHeight;
    self->width = width;
    self->height = height;
    self->numTiles = numTiles;
    self->hasAlpha = hasAlpha;
    self->tileSize = tileSize;
    self->binkSurface = hasAlpha != 0 ? context->alphaBinkSurface : context->opaqueBinkSurface;
    self->format = hasAlpha != 0 ? context->alphaFormat : context->opaqueFormat;

    for (uint32_t row = 0; row < self->tilesY; row++) {
        for (uint32_t column = 0; column < self->tilesX; column++) {
            *nextTile++ = CreateTile(context, self, tile, tile);
        }
        if (self->edgeWidthPow2 != 0) {
            *nextTile++ = CreateTile(context, self, self->edgeWidthPow2, tile);
        }
    }
    if (self->edgeHeightPow2 != 0) {
        for (uint32_t column = 0; column < self->tilesX; column++) {
            *nextTile++ = CreateTile(context, self, tile, self->edgeHeightPow2);
        }
        if (self->edgeWidthPow2 != 0) {
            *nextTile = CreateTile(context, self, self->edgeWidthPow2, self->edgeHeightPow2);
        }
    }

    void** tiles = (void**)self->tiles;
    for (uint32_t i = 0; i < self->numTiles; i++) {
        if (tiles[i] != nullptr) {
            continue;
        }
        // One is missing: give all of them back.
        for (uint32_t j = 0; j < self->numTiles; j++) {
            if (tiles[j] != nullptr) {
                CallStd<uint32_t>(VFUNC(tiles[j], kUnknown_Release), tiles[j]);
                tiles[j] = nullptr;
            }
        }
        free(self);
        return nullptr;
    }
    self->isSingle = 0;
    return self;
}

static void SetTileTexture(BinkTextureSet_t* self, void* texture)
{
    CallStd<int32_t>(VFUNC(self->device, kDevice_SetTexture), self->device, 0, texture);
}

// Draws a movie that is split into tiles, row by row.
// @fn 0x00614C50 void(s0,s1,s2,s3,s4,s5)
extern "C" void BinkTextures_DrawTiled_00614C50(BinkTextureSet_t* self, float x, float y, float scaleX, float scaleY,
                                                float alpha)
{
    BinkTextures_SetDrawStates_00614770(self, alpha);

    void** nextTile = (void**)self->tiles;
    float tileSize = (float)(uint32_t)self->tileSize;
    float stepX = (float)((double)tileSize * scaleX);
    float stepY = (float)((double)tileSize * scaleY);

    for (uint32_t row = 0; row < self->tilesY; row++) {
        float tileX = x;
        for (uint32_t column = 0; column < self->tilesX; column++) {
            SetTileTexture(self, *nextTile++);
            BinkTextures_DrawQuad_00614630(self->device, tileX, y, scaleX, scaleY, self->tileSize, self->tileSize,
                                           alpha);
            tileX = (float)((double)tileX + stepX);
        }
        if (self->edgeWidthPow2 != 0) {
            SetTileTexture(self, *nextTile++);
            BinkTextures_DrawQuad_00614630(self->device, tileX, y, scaleX, scaleY, (int32_t)self->edgeWidthPow2,
                                           self->tileSize, alpha);
        }
        y = (float)((double)y + stepY);
    }

    if (self->edgeHeightPow2 != 0) {
        float tileX = x;
        for (uint32_t column = 0; column < self->tilesX; column++) {
            SetTileTexture(self, *nextTile++);
            BinkTextures_DrawQuad_00614630(self->device, tileX, y, scaleX, scaleY, self->tileSize,
                                           (int32_t)self->edgeHeightPow2, alpha);
            tileX = (float)((double)tileX + stepX);
        }
        if (self->edgeWidthPow2 != 0) {
            SetTileTexture(self, *nextTile);
            BinkTextures_DrawQuad_00614630(self->device, tileX, y, scaleX, scaleY, (int32_t)self->edgeWidthPow2,
                                           (int32_t)self->edgeHeightPow2, alpha);
        }
    }
}

template <typename T>
static void StoreIfWanted(T* out, T value)
{
    if (out != nullptr) {
        *out = value;
    }
}

// The single texture is locked by the first call; the second one returns 0 and starts over.
static int32_t LockSingle(BinkTextureSet_t* self, void** bits, int32_t* pitch, int32_t* binkSurface, int32_t* x,
                          int32_t* y, int32_t* width, int32_t* height)
{
    if (self->lockIndex != 0) {
        self->lockIndex = 0;
        return 0;
    }
    if (bits != nullptr || pitch != nullptr) {
        D3DLockedRect locked;
        if (CallStd<int32_t>(VFUNC(self->texture, kTexture_LockRect), self->texture, 0, &locked, (void*)nullptr, 0) <
            0) {
            return 0;
        }
        StoreIfWanted(bits, locked.bits);
        StoreIfWanted(pitch, locked.pitch);
        StoreIfWanted(x, 0);
        StoreIfWanted(y, 0);
        StoreIfWanted(width, self->width);
        StoreIfWanted(height, self->height);
    }
    StoreIfWanted(binkSurface, self->binkSurface);
    self->lockIndex = 1;
    return 1;
}

static int32_t LockNextTile(BinkTextureSet_t* self, void** bits, int32_t* pitch, int32_t* binkSurface, int32_t* x,
                            int32_t* y, int32_t* width, int32_t* height)
{
    if (self->lockIndex >= self->numTiles) {
        self->lockIndex = 0;
        return 0;
    }
    void* texture = ((void**)self->tiles)[self->lockIndex];
    D3DLockedRect locked;
    if (CallStd<int32_t>(VFUNC(texture, kTexture_LockRect), texture, 0, &locked, (void*)nullptr, 0) < 0) {
        self->lockIndex = 0;
        return 0;
    }
    StoreIfWanted(bits, locked.bits);
    StoreIfWanted(pitch, locked.pitch);
    StoreIfWanted(binkSurface, self->binkSurface);

    uint32_t tilesPerRow = self->tilesX + (self->edgeWidthPow2 != 0 ? 1 : 0);
    uint32_t row = self->lockIndex / tilesPerRow;
    uint32_t column = self->lockIndex % tilesPerRow;
    StoreIfWanted(x, (int32_t)((uint32_t)self->tileSize * column));
    StoreIfWanted(y, (int32_t)((uint32_t)self->tileSize * row));
    StoreIfWanted(width, column < self->tilesX ? self->tileSize : (int32_t)self->edgeWidthPow2);
    StoreIfWanted(height, row < self->tilesY ? self->tileSize : (int32_t)self->edgeHeightPow2);
    self->lockIndex++;
    return 1;
}

// Locks the next texture of the set and tells where its pixels are and which part of the picture
// it holds. Every output may be null. Returns 0 after the last one (and starts over) or on failure.
// @fn 0x00615100 eax(s0,s1,s2,s3,s4,s5,s6,s7,s8)
extern "C" int32_t BinkTextures_LockNext_00615100(BinkTextureSet_t* self, void** bits, int32_t* pitch,
                                                  int32_t* binkSurface, int32_t* x, int32_t* y, int32_t* width,
                                                  int32_t* height, int32_t /*copyAll*/)
{
    if (self == nullptr) {
        return 0;
    }
    if (self->isSingle != 0) {
        return LockSingle(self, bits, pitch, binkSurface, x, y, width, height);
    }
    return LockNextTile(self, bits, pitch, binkSurface, x, y, width, height);
}

// Called by the DXUT framework after the device was reset: creates again everything that lived in
// video memory. Failures are ignored; always returns 0 (S_OK).
// @fn 0x00615270 eax(s0,s1,s2)
extern "C" int32_t OnD3D9ResetDevice_00615270(void* /*device*/, const void* /*backBufferDesc*/, void* /*userContext*/)
{
    ShaderManager_t_CreateAll_0060D490(ShaderManager_t_GetInstance_0060D7D0());
    InitRenderStateCache_0060D020();
    ResetIdleTimeout_0053F020();
    CVideo_t_CreateBackBuffers_00606CF0();
    CharDamage_t_CreateSurfaces_005B9B50(CharDamage_t_GetInstance_005B8D00());
    EntityShadowManager_CreateTextures_005BF5C0(EntityShadowManager_GetInstance_00403076());
    CColourRamp_t_Init_00606210();
    return 0;
}
