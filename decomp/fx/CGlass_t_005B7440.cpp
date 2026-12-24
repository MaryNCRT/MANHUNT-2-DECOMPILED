// Blood splats on the screen, the choice of characters that get a damage texture, breaking glass
// and the table of decal types.
#include "mh2/types.h"
#include "mh2/call.h"
#include "mh2/crt.h"
#include "mh2/math.h"
#include "mh2/classes/Atomic_t.h"
#include "mh2/classes/CEntity.h"
#include "mh2/classes/CPlayer.h"
#include "mh2/classes/Camera_t.h"
#include "mh2/classes/CharDamageEntry_t.h"
#include "mh2/classes/CharDamageSplat_t.h"
#include "mh2/classes/CharDamage_t.h"
#include "mh2/classes/Clump_t.h"
#include "mh2/classes/ColLine_t.h"
#include "mh2/classes/ColResult_t.h"
#include "mh2/classes/DecalType_t.h"
#include "mh2/classes/Frame_t.h"
#include "mh2/classes/Geometry_t.h"
#include "mh2/classes/MaterialList_t.h"
#include "mh2/classes/Material_t.h"
#include "mh2/classes/Mesh_t.h"
#include "mh2/classes/ScreenSplatPool_t.h"
#include "mh2/classes/Texture_t.h"
#include "mh2/classes/aGEN_Array.h"

// One splat of blood on the screen, linked into either the active or the free list.
struct ScreenSplat_t {
    float x;
    float y;
    float unk_8[2];
    int16_t age;  // frames
    uint8_t unk_12[0x2];
    float size;
    uint8_t red;
    uint8_t green;
    uint8_t blue;
    uint8_t alpha;
    ScreenSplat_t* next;
    ScreenSplat_t* prev;
};
MH2_OFFSET(ScreenSplat_t, size, 0x14);
MH2_OFFSET(ScreenSplat_t, next, 0x1C);
MH2_SIZE(ScreenSplat_t, 0x24);

// The settings at the end of ScreenSplatPool_t, from 0xE84.
struct ScreenSplatSettings {
    float slideSpeed;
    int32_t unk_E88;
    int32_t unk_E8C;
    int32_t unk_E90;
    int32_t unk_E94;
    float slideScale;
    int32_t minAlpha;  // a splat that has faded this far is removed
    float cameraRadius;
    float unk_EA4;
    float bottomMargin;  // how far below the screen a splat may slide
    float unk_EAC;
    float stretch;         // how much longer a splat gets while it slides
    int32_t slideAge;      // the age at which it starts to slide
};
MH2_OFFSET(ScreenSplatSettings, slideScale, 0x14);
MH2_OFFSET(ScreenSplatSettings, slideAge, 0x30);
MH2_SIZE(ScreenSplatSettings, 0x34);

struct SortEntry {
    float key;
    word_t value1;
    word_t value2;
};
MH2_SIZE(SortEntry, 0xC);

// The whole of a GlassShard_t: one triangle of a broken pane.
struct GlassShardData {
    Matrix* matrix;
    Vec4 vertices[3];
    Vec4 spin;  // axis and speed of the rotation added every frame
    Vec2 texCoords[3];
    int32_t falling;
    float groundY;  // the shard stops here
    uint32_t startTime;
    bool probesGround;  // looks for the ground again and again while it falls
    bool hasBounced;
    bool visible;
    uint8_t unk_6B;
    Vec4 velocity;
    void* texture;
};
MH2_OFFSET(GlassShardData, spin, 0x34);
MH2_OFFSET(GlassShardData, texCoords, 0x44);
MH2_OFFSET(GlassShardData, falling, 0x5C);
MH2_OFFSET(GlassShardData, startTime, 0x64);
MH2_OFFSET(GlassShardData, probesGround, 0x68);
MH2_OFFSET(GlassShardData, velocity, 0x6C);
MH2_OFFSET(GlassShardData, texture, 0x7C);
MH2_SIZE(GlassShardData, 0x80);

enum {
    kSplatLifetime = 300,  // frames

    kNumDamageEntries = 100,
    kNumDamageSurfaces = 8,

    kEntryRedraw = 1,  // CharDamageEntry_t::flags
    kEntryForgetSplats = 2,
    kEntryRemoved = 4,

    kEntityOnScreen = 0x11,  // CEntity::flags, either bit (?)

    kState_2 = 2,  // the game's own numbering of the render states
    kState_DepthTest = 6,
    kState_DepthWrite = 8,
    kState_AlphaBlend = 12,
    kState_Fog = 21,
    kState_CullMode = 41,

    kNumGlassPanes = 5,
    kMaxGlassCells = 10,  // along each side of a pane
    kShardsPerCell = 5,

    kDebugLineClumpTriangles = 20,
    kDebugLineShards = 21,

    kDeleteMemory = 1,  // flags of the deleting destructors
    kDeleteArray = 2,

    kNumDecalTypes = 39,
};

const float kFarAway = 9999999.0f;

extern "C" {
extern bool g_Unknown_0076E5B3;  // like g_Paused, stops the game clock
extern int32_t g_Paused_0078949C;
extern uint32_t g_GameTimeMs_006ECE6C;
extern int32_t g_ClockUnknown_006ECE74;  // frames since the clock was reset
extern Camera_t* g_Camera_00789488;
extern Camera_t* g_FrontendCamera_0075B6F0;
extern CPlayer* g_Player_00789490;

extern void* g_ScreenSplatTexture_0075BF38;

extern int32_t g_GlassUpdateEnabled_006D7854;  // (?)

// The arguments of CGlass_t_BreakEntity, for the functions it calls.
extern int32_t g_GlassGreen_0078FB58;
extern int32_t g_GlassAlpha_0078FB5C;
extern int32_t g_GlassRed_0078FB60;
extern int32_t g_GlassBlue_0078FB90;
extern int32_t g_GlassIsMesh_0078FBA0;
extern int32_t g_GlassUseTexture_0078FBA4;

extern CEntity* g_LastBrokenGlass_0078FB8C;
extern int32_t g_GlassDebugPrint_0078FB94;
extern int32_t g_CurrentGlassPane_0078FBA8;
extern GlassShardData* g_GlassPanes_0078FBAC[kNumGlassPanes];
extern int32_t g_GlassShardCounts_0078FBC0[kNumGlassPanes];
extern int32_t g_GlassPaneRed_0078FBE8[kNumGlassPanes];
extern int32_t g_GlassPaneGreen_0078FBFC[kNumGlassPanes];
extern int32_t g_GlassPaneBlue_0078FC10[kNumGlassPanes];
extern int32_t g_GlassPaneAlpha_0078FC24[kNumGlassPanes];
extern Vec4 g_GlassCentre_0078FC38;      // of the pane broken last
extern Vec4 g_GlassCorners_0078FC48[3];  // one corner of it and the two next to that

extern DecalType_t g_DecalTypes_0078FCA0[kNumDecalTypes];
extern void* g_DecalTexture_0075BFFC;
extern void* g_DecalTexture_0075C000;
extern void* g_DecalTexture_0075C004;
extern void* g_DecalTexture_0075C008;
extern void* g_DecalTexture_0075C00C;
extern void* g_DecalTexture_0075C010;
extern void* g_DecalTexture_0075C014;
extern void* g_DecalTexture_0075C018;
extern void* g_DecalTexture_0075C01C;
extern void* g_DecalTexture_0075C020;
extern void* g_DecalTexture_0075C024;
extern void* g_DecalTexture_0075C028;
extern void* g_DecalTexture_0075C02C;
extern void* g_DecalTexture_0075C030;
extern void* g_DecalTexture_0075C034;
extern void* g_DecalTexture_0075C038;
extern void* g_DecalTexture_0075C03C;
extern void* g_DecalTexture_0075C040;
extern void* g_DecalTexture_0075C044;
extern void* g_DecalTexture_0075C048;
extern void* g_DecalTexture_0075C04C;
extern void* g_DecalTexture_0075C050;
extern void* g_DecalTexture_0075C054;
extern void* g_DecalTexture_0075C058;
extern void* g_DecalTexture_0075C05C;
extern void* g_DecalTexture_0075C060;
extern void* g_DecalTexture_0075C064;

// @abi 0x00580ED0 eax(s0)
void* Mem_Alloc_00580ED0(uint32_t size);
// @abi 0x004149D0 void(s0,s1,s2,s3)
void VectorConstructorIterator_004149D0(void* array, uint32_t stride, int32_t count, void* constructor);
// @abi 0x004892F0 st0()
float GetFrameDelta_004892F0();
// @abi 0x0053D8D0 void(s0,s1)
void DebugLines_Print_0053D8D0(uint32_t line, const char* format, ...);

// @abi 0x0060D800 void(s0,s1,s2)
void Vec3_Add_0060D800(void* out, const void* a, const void* b);
// @abi 0x0060D830 void(s0,s1,s2)
void Vec3_Sub_0060D830(void* out, const void* a, const void* b);
// @abi 0x0060D860 void(s0,s1,s2)
void Vec3_Scale_0060D860(void* out, const void* a, float scale);
// @abi 0x0060D8E0 st0(s0,s1)
float Vec3_Dot_0060D8E0(const void* a, const void* b);
// @abi 0x0060D910 void(s0,s1,s2)
void Vec3_Cross_0060D910(void* out, const void* a, const void* b);
// @abi 0x0060DA30 st0(s0)
float Vec3_LengthSquared_0060DA30(const void* v);
// @abi 0x0060DA40 st0(s0)
float Vec3_Length_0060DA40(const void* v);
// @abi 0x00415CA0 eax(s0,s1,s2)
void* Vec3Sub_00415CA0(void* out, const void* a, const void* b);
// @abi 0x004308D0 eax(s0,s1,s2)
void* VectorAdd_004308D0(void* out, const void* a, const void* b);
// @abi 0x00430900 eax(s0,s1,s2)
void* VectorScale_00430900(void* out, const void* a, float scale);
// @abi 0x00414C60 eax(ecx,s0)
void* Vec3ScaleAssign_00414C60(void* self, float scale);
// @abi 0x004D0DA0 st0(s0,s1)
float Float_Max_004D0DA0(float a, float b);
// @abi 0x00580410 void(ecx,s0,s1)
void Vec3_TransformBy_00580410(Vec4* self, const Vec4* v, const Matrix* matrix);
// @abi 0x005804B0 void(s0,s1,s2,s3)
void TransformPoints_005804B0(Vec4* out, const Vec4* in, uint32_t count, const Matrix* matrix);
// @abi 0x0057EF20 void(ecx,s0)
void Matrix_Orthonormalise_0057EF20(Matrix* self, const Matrix* source);

// @abi 0x00415CF0 eax(ecx,s0,s1)
ColLine_t* ColLine_t_ColLine_t_00415CF0(ColLine_t* self, const Vec4* start, const Vec4* end);
// @abi 0x004DEB10 eax(ecx)
void* ColResult_t_Constructor_004DEB10(ColResult_t* self);
// @abi 0x00414C80 void(ecx)
void ColResult_t_Reset_00414C80(ColResult_t* self);
// @abi 0x004D5BC0 eax(ecx,s0,s1)
int32_t ColLine_t_FindWorldHit_004D5BC0(ColLine_t* self, ColResult_t* result, float* distance);

// @abi 0x005C0880 void(ecx)
void Frame_t_UpdateIfDirty_005C0880(Frame_t* self);
// @abi 0x005BBFE0 eax(ecx)
Atomic_t* Clump_t_GetFirstAtomic_005BBFE0(Clump_t* self);
// @abi 0x005BBC40 eax(ecx,s0,s1)
Clump_t* Clump_t_ForAllAtomics_005BBC40(Clump_t* self, void* callback, void* data);
// @abi 0x00541EC0 eax(s0)
word_t CountClumpTriangles_00541EC0(Clump_t* clump);
// @abi 0x005C0BA0 eax(ecx)
void* Geometry_t_GetMeshData_005C0BA0(Geometry_t* self);
// @abi 0x0056A9C0 eax(ecx)
word_t aGEN_Array_IsAllocated_0056A9C0(aGEN_Array* self);
// @abi 0x005C2E30 eax(ecx,s0)
Material_t* MaterialList_t_GetMaterial_005C2E30(MaterialList_t* self, uint32_t index);
// @abi 0x00607220 eax(ecx)
int32_t Mesh_t_GetVertexStride_00607220(Mesh_t* self);

// @abi 0x0060B610 void(s0)
void Begin2D_0060B610(int32_t action);
// @abi 0x0053F5F0 void(s0,s1,s2,s3,s4:b,s5:b)
void AdjustRectForAspect_0053F5F0(float* x, float* y, float* width, float* height, bool keepReference,
                                  bool centreVertically);
// @abi 0x00609AE0 void(s0)
void CIm_t_BeginQuads2D_00609AE0(void* texture);
// @abi 0x0060ACD0 eax(s0,s1,s2,s3,s4,s5,s6,s7)
int32_t CIm_t_AddSprite_0060ACD0(float x, float y, float width, float height, int32_t red, int32_t green,
                                 int32_t blue, int32_t alpha);
// @abi 0x00608730 void(s0,s1)
void CIm_t_Flush2D_00608730(word_t useSpecialShader, word_t shaderArgument);
// @abi 0x006094C0 void()
void PushBlendState_006094C0();
// @abi 0x006094B0 void()
void SetAlphaBlendDefault_006094B0();
// @abi 0x006094F0 eax()
word_t PopBlendState_006094F0();
// @abi 0x00609600 void(s0,s1)
void PushSetRenderState_00609600(word_t state, word_t value);
// @abi 0x006095E0 void()
void PopAllRenderStates_006095E0();
// @abi 0x00609AF0 void(s0,s1,s2)
void CIm_t_BeginTriangles3D_00609AF0(void* texture, const Matrix* matrix, word_t a3);
// @abi 0x00608AD0 void()
void CIm_t_Flush3D_00608AD0();
// @abi 0x00609A30 void(s0,s1,s2,s3,s4,s5,s6,s7,s8,s9,s10,s11,s12)
void CIm_t_DrawTriangle3DColour_00609A30(float x1, float y1, float z1, float x2, float y2, float z2, float x3,
                                         float y3, float z3, int32_t red, int32_t green, int32_t blue,
                                         int32_t alpha);
// @abi 0x00608F20 eax(s0,s1,s2,s3,s4,s5,s6,s7,s8,s9,s10,s11,s12,s13,s14,s15,s16,s17,s18,s19,s20,s21,s22,s23,s24,s25,s26)
int32_t CIm_t_DrawTriangle3D_00608F20(float x1, float y1, float z1, float x2, float y2, float z2, float x3, float y3,
                                      float z3, float u1, float v1, float u2, float v2, float u3, float v3,
                                      int32_t r1, int32_t g1, int32_t b1, int32_t a1, int32_t r2, int32_t g2,
                                      int32_t b2, int32_t a2, int32_t r3, int32_t g3, int32_t b3, int32_t a3);

// @abi 0x005B7300 void(ecx,s0)
void ScreenSplatPool_t_MoveToFree_005B7300(ScreenSplatPool_t* self, ScreenSplat_t* splat);
// @abi 0x005BAAF0 void(s0,s1,s2,s3)
void Sort_005BAAF0(SortEntry* first, SortEntry* last, int32_t ideal, word_t compare);
// @abi 0x005BAC30 void(s0,s1,s2,s3)
void SortDesc_005BAC30(SortEntry* first, SortEntry* last, int32_t ideal, word_t compare);
// @abi 0x005E1660 void(s0,s1,s2:b)
void CGlass_t_PlayBreakSound_005E1660(const Vec4* position, CEntity* source, bool isPane);
// @abi 0x005E16C0 eax(ecx)
GlassShardData* GlassShard_t_GlassShard_t_005E16C0(GlassShardData* self);
// @abi 0x0041C966 eax(ecx,s0)
void* GlassShard_t_DeletingDestructor_0041C966(GlassShardData* self, int32_t flags);
// @abi 0x005E2760 void(s0,s1,s2)
void CGlass_t_BuildShards_005E2760(Clump_t* clump, int32_t rows, int32_t columns);
}

// Vectors are often four floats of which the last is only carried along.
static Vec4* RowOf(Matrix* matrix, int32_t row)
{
    return (Vec4*)matrix->m[row];
}

static const Vec4* CameraPosition(const Camera_t* camera)
{
    return RowOf(&((Frame_t*)camera->frame)->local, 3);
}

static void UpdateFrame(Frame_t* frame)
{
    if (frame->root->dirty) {
        Frame_t_UpdateIfDirty_005C0880(frame);
    }
}

// ---------------------------------------------------------------- blood on the screen

// Draws the splats and ages them by one frame. They fade, and after a while slide down the screen,
// slower when the camera looks up or down; when the player is dead they slide at once.
// @fn 0x005B7440 void(ecx)
extern "C" void ScreenSplatPool_t_Render_005B7440(ScreenSplatPool_t* self)
{
    const ScreenSplatSettings* settings = &AT(
        ScreenSplatSettings, self,
        offsetof(ScreenSplatPool_t, cameraRadius) - offsetof(ScreenSplatSettings, cameraRadius));
    ScreenSplat_t* splat = (ScreenSplat_t*)self->activeFirst;
    const Camera_t* camera = g_Camera_00789488;
    if (camera == nullptr) {
        camera = g_FrontendCamera_0075B6F0;
    }
    if (splat == nullptr) {
        return;
    }
    bool playerIsDead = g_Player_00789490 != nullptr && g_Player_00789490->health <= 0.0f;

    Begin2D_0060B610(0);
    CIm_t_BeginQuads2D_00609AE0(g_ScreenSplatTexture_0075BF38);
    while (splat != nullptr) {
        ScreenSplat_t* next = splat->next;
        if (splat->age >= kSplatLifetime) {
            ScreenSplatPool_t_MoveToFree_005B7300(self, splat);
            splat = next;
            continue;
        }

        float width = (float)((double)splat->size * 0.1f);
        float height = (float)((double)splat->size * 0.1f);
        float lifeUsed = (float)(splat->age / 300.0);
        float slide = (float)((double)(splat->age - settings->slideAge) / (kSplatLifetime - settings->slideAge));
        float cameraTilt = (float)fabs(((const Frame_t*)camera->frame)->local.m[2][1]);
        float speed = (float)((1.0 - cameraTilt) * settings->slideSpeed);
        if (playerIsDead) {
            splat->y = (float)(splat->y - (double)settings->slideScale * speed);
            slide = 0.0f;
        } else if (slide < 0.0f) {
            slide = 0.0f;
        } else {
            splat->y = (float)(splat->y - (double)settings->slideScale * speed);
        }

        int32_t alpha = (uint8_t)(int32_t)(splat->alpha * (1.0 - lifeUsed));
        if (alpha <= settings->minAlpha || !((double)settings->bottomMargin + 1.0 > splat->y)) {
            ScreenSplatPool_t_MoveToFree_005B7300(self, splat);
            splat = next;
            continue;
        }

        float x = 0.0f;
        float y = 0.0f;
        AdjustRectForAspect_0053F5F0(&x, &y, &width, &height, false, false);
        float drawnHeight =
            (float)((double)slide * height * settings->stretch * (splat->size + 1.0) + height);
        CIm_t_AddSprite_0060ACD0((float)(splat->x - width * 0.5), (float)(splat->y - height * 0.5), width, drawnHeight,
                                 splat->red, splat->green, splat->blue, alpha);
        splat->age++;
        splat = next;
    }
    CIm_t_Flush2D_00608730(0, 0);
    Begin2D_0060B610(1);
}

// ---------------------------------------------------------------- blood on characters

// The textures the active characters are drawn on.
static Texture_t* DamageSurfaces(CharDamage_t* self)
{
    return (Texture_t*)&self->activeEntries[kNumDamageSurfaces];
}

// Squared distance to the camera. Entities that are not on the screen come after all that are, and
// entries without a model last.
static float DamagePriority(const CharDamageEntry_t* entry, const Vec4* cameraPosition)
{
    const CEntity* entity = (const CEntity*)entry->entity;
    if ((entry->flags & kEntryRemoved) || entity->clump == nullptr) {
        return kFarAway;
    }
    Vec4 toCamera = {};
    Frame_t* frame = ((const Clump_t*)entity->clump)->rootFrame;
    Vec3_Sub_0060D830(&toCamera, cameraPosition, RowOf(&frame->local, 3));
    float distance = Vec3_LengthSquared_0060DA30(&toCamera);
    if (!(entity->flags & kEntityOnScreen)) {
        distance = (float)(distance + 999999.0);
    }
    return distance;
}

static int32_t CountLimitedToSurfaces(const CharDamage_t* self)
{
    return self->entryCount > kNumDamageSurfaces ? kNumDamageSurfaces : self->entryCount;
}

// Shares out the eight damage textures. The player always keeps the first. While there are more
// characters than textures, those near the camera take them from those farthest away.
// @fn 0x005BAD70 void(ecx)
extern "C" void CharDamage_t_AssignSurfaces_005BAD70(CharDamage_t* self)
{
    CharDamageEntry_t* playerEntry = &self->entries[0];
    if (playerEntry->surface == nullptr && g_Player_00789490 != nullptr) {
        playerEntry->entity = g_Player_00789490;
        playerEntry->flags |= kEntryRedraw;
        playerEntry->drawnCount = 0;
        playerEntry->surface = &DamageSurfaces(self)[0];
        playerEntry->flags |= kEntryForgetSplats;
        playerEntry->flags &= (uint8_t)~kEntryRedraw;
        self->activeEntries[0] = playerEntry;
        self->entryCount++;
        self->activeCount++;
    }
    if (self->activeCount >= self->entryCount) {
        return;
    }

    if (self->activeCount < kNumDamageSurfaces) {
        for (int32_t i = self->activeCount; i < CountLimitedToSurfaces(self); i++) {
            CharDamageEntry_t* entry = &self->entries[i];
            entry->flags |= kEntryRedraw;
            entry->surface = &DamageSurfaces(self)[i];
            entry->drawnCount = 0;
            self->activeEntries[i] = entry;
            self->activeCount++;
        }
        if (self->entryCount <= self->activeCount) {
            return;
        }
    }
    // The original also checks the address of the frame's matrix, which is never null.
    if (g_Camera_00789488 == nullptr || g_Camera_00789488->frame == nullptr) {
        return;
    }
    const Vec4* cameraPosition = CameraPosition(g_Camera_00789488);

    // All characters but the player, nearest first.
    SortEntry wanting[kNumDamageEntries];
    for (uint32_t i = 1; i < self->entryCount; i++) {
        CharDamageEntry_t* entry = &self->entries[i];
        wanting[i].key = DamagePriority(entry, cameraPosition);
        wanting[i].value1 = (word_t)entry;
    }
    Sort_005BAAF0(&wanting[1], &wanting[self->entryCount], self->entryCount - 1, 0);

    // Those that have a texture, farthest first, with the number of the texture.
    SortEntry owning[kNumDamageSurfaces];
    for (uint32_t i = 1; i < self->activeCount; i++) {
        owning[i].key = DamagePriority(self->activeEntries[i], cameraPosition);
        owning[i].value1 = (word_t)self->activeEntries[i];
        owning[i].value2 = (uint16_t)i;
    }
    SortDesc_005BAC30(&owning[1], &owning[self->activeCount], self->activeCount - 1, 0);

    const SortEntry* loser = &owning[1];
    for (int32_t i = 1; i < CountLimitedToSurfaces(self); i++) {
        CharDamageEntry_t* entry = (CharDamageEntry_t*)wanting[i].value1;
        if ((entry->flags & kEntryRemoved) || !(((const CEntity*)entry->entity)->flags & kEntityOnScreen) ||
            entry->surface != nullptr) {
            continue;
        }
        CharDamageEntry_t* previous = (CharDamageEntry_t*)loser->value1;
        void* surface = previous->surface;
        previous->surface = nullptr;
        previous->distance = 0.0f;
        entry->flags |= kEntryRedraw;
        entry->surface = surface;
        entry->drawnCount = 0;
        self->activeEntries[(uint16_t)loser->value2] = entry;
        loser++;
    }
}

// ---------------------------------------------------------------- glass

// What is used of the header of a mesh here: positions are stored relative to an offset.
struct MeshPlacement {
    Vec3 scale;
    int32_t numVertices;
    Vec3 offset;
};
MH2_OFFSET(MeshPlacement, offset, 0x10);

static const MeshPlacement* PlacementOf(const Mesh_t* mesh)
{
    return &AT(const MeshPlacement, mesh, offsetof(Mesh_t, numVertices) - sizeof(Vec3));
}

// The offset of a mesh's vertices. The scale for compressed positions is worked out too, but not
// used: glass has float positions.
static Vec4 VertexOffset(const Mesh_t* mesh)
{
    const MeshPlacement* placement = PlacementOf(mesh);
    Vec4 scale = {placement->scale.x, placement->scale.y, placement->scale.z, 0.0f};
    Vec4 offset = {placement->offset.x, placement->offset.y, placement->offset.z, 0.0f};
    Vec3_Scale_0060D860(&scale, &scale, 3.0517578125e-05f);  // 1 / 32768
    return offset;
}

// Draws the shards of all panes near the camera. They fade out between 8.5 and 17 from it.
// @fn 0x005E1810 void()
extern "C" void CGlass_t_RenderShards_005E1810()
{
    const float EPSILON = 1e-5f;

    Frame_t* cameraFrame = (Frame_t*)g_Camera_00789488->frame;
    UpdateFrame(cameraFrame);
    Vec4 viewDirection = *RowOf(&cameraFrame->world, 2);
    bool isZero = (float)fabs(viewDirection.x) <= EPSILON && (float)fabs(viewDirection.y) <= EPSILON &&
                  (float)fabs(viewDirection.z) <= EPSILON;
    if (!isZero) {
        float inverseLength = (float)(1.0 / Vec3_Length_0060DA40(&viewDirection));
        Vec3_Scale_0060D860(&viewDirection, &viewDirection, inverseLength);
    }

    Vec4 corners[3] = {};
    bool started = false;
    void* texture = nullptr;
    for (int32_t pane = 0; pane < kNumGlassPanes; pane++) {
        if (g_GlassPanes_0078FBAC[pane] == nullptr) {
            continue;
        }
        // The distance is that of the pane broken last, whichever pane is drawn.
        Vec4 fromCamera = {};
        Vec3_Sub_0060D830(&fromCamera, &g_GlassCentre_0078FC38, CameraPosition(g_Camera_00789488));
        float distance = Vec3_Length_0060DA40(&fromCamera);
        if (distance > 17.0f) {
            continue;
        }
        float fade = distance < 8.5f ? 1.0f : (float)(1.0 - (distance - 8.5) / 8.5);

        if (!started) {
            PushBlendState_006094C0();
            SetAlphaBlendDefault_006094B0();
            PushSetRenderState_00609600(kState_AlphaBlend, 1);
            PushSetRenderState_00609600(kState_Fog, 1);
            PushSetRenderState_00609600(kState_CullMode, 1);
            PushSetRenderState_00609600(kState_DepthWrite, 0);
            PushSetRenderState_00609600(kState_DepthTest, 1);
            PushSetRenderState_00609600(kState_2, 1);
            texture = g_GlassPanes_0078FBAC[pane]->texture;
            CIm_t_BeginTriangles3D_00609AF0(texture, nullptr, 0);
            started = true;
        }

        const GlassShardData* shard = g_GlassPanes_0078FBAC[pane];
        for (int32_t i = 0; i < g_GlassShardCounts_0078FBC0[pane]; i++, shard++) {
            if (!shard->visible) {
                continue;
            }
            if (shard->texture != texture) {
                texture = shard->texture;
                CIm_t_Flush3D_00608AD0();
                CIm_t_BeginTriangles3D_00609AF0(texture, nullptr, 0);
            }
            TransformPoints_005804B0(corners, shard->vertices, 3, shard->matrix);
            int32_t red = g_GlassPaneRed_0078FBE8[pane];
            int32_t green = g_GlassPaneGreen_0078FBFC[pane];
            int32_t blue = g_GlassPaneBlue_0078FC10[pane];
            int32_t alpha = (int32_t)((double)g_GlassPaneAlpha_0078FC24[pane] * fade);

            if (shard->texture == nullptr) {
                float light = Vec3_Dot_0060D8E0(shard->matrix->m[1], &viewDirection);
                if (light > 1.0f) {
                    light = 1.0f;
                }
                if (light < 0.5f) {
                    light = 0.5f;
                }
                CIm_t_DrawTriangle3DColour_00609A30(
                    corners[0].x, corners[0].y, corners[0].z, corners[1].x, corners[1].y, corners[1].z, corners[2].x,
                    corners[2].y, corners[2].z, (int32_t)((double)light * red), (int32_t)((double)light * green),
                    (int32_t)((double)light * blue), (int32_t)(0.5 * alpha));
            } else {
                const Vec2* uv = shard->texCoords;
                CIm_t_DrawTriangle3D_00608F20(corners[0].x, corners[0].y, corners[0].z, corners[1].x, corners[1].y,
                                              corners[1].z, corners[2].x, corners[2].y, corners[2].z, uv[0].x, uv[0].y,
                                              uv[1].x, uv[1].y, uv[2].x, uv[2].y, red, green, blue, alpha, red, green,
                                              blue, alpha, red, green, blue, alpha);
            }
        }
    }

    if (started) {
        CIm_t_Flush3D_00608AD0();
        PopAllRenderStates_006095E0();
        PopBlendState_006094F0();
    }
}

// Clump_t_ForAllAtomics callback: finds the corners of a flat pane from the bounds of its vertices.
// Returns null, so only the first atomic is looked at.
// @fn 0x005E1E30 eax(s0,s1)
extern "C" Atomic_t* CGlass_t_ComputeGeometryBounds_005E1E30(Atomic_t* atomic, void* /*data*/)
{
    const float FLOAT_MAX = 3.4028234663852886e+38f;

    Mesh_t* mesh = (Mesh_t*)Geometry_t_GetMeshData_005C0BA0(atomic->geometry);
    Vec4 offset = VertexOffset(mesh);
    Vec4 min = {FLOAT_MAX, FLOAT_MAX, FLOAT_MAX, 0.0f};
    Vec4 max = {-FLOAT_MAX, -FLOAT_MAX, -FLOAT_MAX, 0.0f};

    const uint8_t* vertex = (const uint8_t*)mesh->vertices;
    int32_t stride = Mesh_t_GetVertexStride_00607220(mesh);
    Vec4 position = {};
    for (uint32_t i = 0; i < (uint32_t)mesh->numVertices; i++) {
        const Vec3* stored = (const Vec3*)vertex;
        position.x = stored->x;
        position.y = stored->y;
        position.z = stored->z;
        Vec3_Add_0060D800(&position, &position, &offset);
        max.x = position.x < max.x ? max.x : position.x;
        max.y = position.y < max.y ? max.y : position.y;
        max.z = position.z < max.z ? max.z : position.z;
        min.x = min.x < position.x ? min.x : position.x;
        min.y = min.y < position.y ? min.y : position.y;
        min.z = min.z < position.z ? min.z : position.z;
        vertex += stride;
    }

    Frame_t* frame = atomic->frame;
    UpdateFrame(frame);
    Vec4 worldMin = {};
    Vec4 worldMax = {};
    Vec3_TransformBy_00580410(&worldMin, &min, &frame->world);
    Vec3_TransformBy_00580410(&worldMax, &max, &frame->world);

    // The pane stands upright: above worldMin, worldMin itself, and across from it.
    g_GlassCorners_0078FC48[0] = Vec4{worldMin.x, worldMax.y, worldMin.z, 0.0f};
    g_GlassCorners_0078FC48[1] = worldMin;
    g_GlassCorners_0078FC48[2] = worldMax;
    return nullptr;
}

// Clump_t_ForAllAtomics callback: makes a shard of every triangle of the first atomic, whose
// vertices form a strip. The shards get no texture coordinates.
// @fn 0x005E2110 eax(s0,s1)
extern "C" Atomic_t* CGlass_t_CopyGeometryVertices_005E2110(Atomic_t* atomic, void* /*data*/)
{
    Geometry_t* geometry = atomic->geometry;
    void* texture = nullptr;
    // IsAllocated is any function that returns the word at 4, here the number of materials.
    if (g_GlassUseTexture_0078FBA4 != 0 && aGEN_Array_IsAllocated_0056A9C0((aGEN_Array*)geometry)) {
        const Material_t* material = MaterialList_t_GetMaterial_005C2E30((MaterialList_t*)geometry, 0);
        texture = material->isResolved ? material->texture : nullptr;
    }

    Mesh_t* mesh = (Mesh_t*)Geometry_t_GetMeshData_005C0BA0(geometry);
    int32_t numTriangles = mesh->numVertices - 2;
    Vec4 offset = VertexOffset(mesh);
    Frame_t* frame = atomic->frame;
    UpdateFrame(frame);
    g_GlassShardCounts_0078FBC0[g_CurrentGlassPane_0078FBA8] = numTriangles;

    const uint8_t* vertex = (const uint8_t*)mesh->vertices;
    int32_t stride = Mesh_t_GetVertexStride_00607220(mesh);
    Vec4 position = {};
    for (int32_t i = 0; i < mesh->numVertices; i++) {
        const Vec3* stored = (const Vec3*)vertex;
        position.x = stored->x;
        position.y = stored->y;
        position.z = stored->z;
        Vec3_Add_0060D800(&position, &position, &offset);
        Vec3_TransformBy_00580410(&position, &position, &frame->world);

        // Vertex i is the first of triangle i, the second of the one before and the third of the
        // one before that.
        GlassShardData* shards = g_GlassPanes_0078FBAC[g_CurrentGlassPane_0078FBA8];
        if (i < numTriangles) {
            shards[i].vertices[0] = position;
            shards[i].texCoords[0] = Vec2{0.0f, 0.0f};
            shards[i].texture = texture;
        }
        if (i >= 1 && i - 1 < numTriangles) {
            shards[i - 1].vertices[1] = position;
            shards[i - 1].texCoords[1] = Vec2{0.0f, 0.0f};
        }
        if (i >= 2) {
            shards[i - 2].vertices[2] = position;
            shards[i - 2].texCoords[2] = Vec2{0.0f, 0.0f};
        }
        vertex += stride;
    }
    return nullptr;
}

// Adds spin x axis to one axis of a shard's matrix.
static void TurnAxis(GlassShardData* shard, Vec4* change, int32_t row)
{
    Vec3_Cross_0060D910(change, &shard->spin, shard->matrix->m[row]);
    Vec4* axis = RowOf(shard->matrix, row);
    axis->x = (float)((double)axis->x + change->x);
    axis->y = (float)((double)axis->y + change->y);
    axis->z = (float)((double)axis->z + change->z);
}

// The height of the ground up to 10 below a shard, or else its own height.
static float FindGroundBelow(const GlassShardData* shard)
{
    const Vec4* position = RowOf(shard->matrix, 3);
    Vec4 start = *position;
    Vec4 end = *position;
    start.y = (float)((double)start.y + 0.4f);
    end.y = (float)(end.y - 10.0);
    ColLine_t line;
    ColLine_t_ColLine_t_00415CF0(&line, &start, &end);
    float distance = 11.0f;
    ColResult_t result;
    ColResult_t_Constructor_004DEB10(&result);
    ColResult_t_Reset_00414C80(&result);
    if (ColLine_t_FindWorldHit_004D5BC0(&line, &result, &distance)) {
        return (float)((double)result.point.y + 0.13f);
    }
    return shard->matrix->m[3][1];
}

static bool HasHitGround(const GlassShardData* shard)
{
    return shard->groundY > shard->matrix->m[3][1] && shard->falling == 1 && shard->velocity.y < 0.0f;
}

// The upward speed after a bounce.
static float BounceSpeed(const GlassShardData* shard)
{
    return (float)((float)fabs(shard->velocity.y) * 0.5);
}

// Moves the shards of all panes. Each bounces once and is gone when it hits the ground again. A
// pane is freed when none of its shards is falling any more.
// @fn 0x005E2350 void()
extern "C" void CGlass_t_Update_005E2350()
{
    if (g_GlassUpdateEnabled_006D7854 == 0 || g_Paused_0078949C != 0 || g_Unknown_0076E5B3) {
        return;
    }
    for (int32_t pane = 0; pane < kNumGlassPanes; pane++) {
        GlassShardData* shard = g_GlassPanes_0078FBAC[pane];
        if (shard == nullptr) {
            continue;
        }
        int32_t count = g_GlassShardCounts_0078FBC0[pane];
        int32_t numStopped = 0;
        for (int32_t i = 0; i < count; i++, shard++) {
            if (g_GameTimeMs_006ECE6C > shard->startTime && shard->falling == 1) {
                double speed = shard->velocity.y;
                shard->velocity.y = (float)(speed - GetFrameDelta_004892F0() * 8.0);
                float frameDelta = GetFrameDelta_004892F0();
                Vec4 step = {};
                Vec3_Scale_0060D860(&step, &shard->velocity, frameDelta);
                Vec3_Add_0060D800(shard->matrix->m[3], shard->matrix->m[3], &step);

                Vec4 change = {};
                TurnAxis(shard, &change, 0);
                TurnAxis(shard, &change, 2);
                TurnAxis(shard, &change, 1);
                Matrix_Orthonormalise_0057EF20(shard->matrix, shard->matrix);

                if (shard->probesGround) {
                    // Every fourth frame, not all shards in the same one.
                    if (shard->falling == 1 && ((g_ClockUnknown_006ECE74 ^ i) & 3) == 0) {
                        shard->groundY = FindGroundBelow(shard);
                    }
                    if (HasHitGround(shard)) {
                        if (shard->hasBounced) {
                            shard->falling = 0;
                            shard->visible = false;
                        } else {
                            shard->hasBounced = true;
                            shard->velocity.y = Float_Max_004D0DA0(1.0f, BounceSpeed(shard));
                            Vec3ScaleAssign_00414C60(&shard->vertices[0], 0.7f);
                            Vec3ScaleAssign_00414C60(&shard->vertices[1], 0.7f);
                            Vec3ScaleAssign_00414C60(&shard->vertices[2], 0.7f);
                        }
                    }
                }
            }

            if (!shard->probesGround && HasHitGround(shard)) {
                if (shard->hasBounced) {
                    shard->falling = 0;
                    shard->visible = false;
                    shard->matrix->m[3][1] = shard->groundY;
                } else {
                    shard->hasBounced = true;
                    shard->velocity.y = BounceSpeed(shard);
                }
            }

            if (shard->falling == 0) {
                numStopped++;
                if (numStopped == count) {
                    // This is the last shard, so the freed array is not read again.
                    if (g_GlassPanes_0078FBAC[pane] != nullptr) {
                        GlassShard_t_DeletingDestructor_0041C966(g_GlassPanes_0078FBAC[pane],
                                                                 kDeleteMemory | kDeleteArray);
                    }
                    g_GlassPanes_0078FBAC[pane] = nullptr;
                }
            }
        }
    }
}

// new GlassShard_t[count], with the length in the word before the array.
static GlassShardData* NewShards(uint32_t count)
{
    uint64_t size = (uint64_t)count * sizeof(GlassShardData) + sizeof(uint32_t);
    uint32_t* block = (uint32_t*)Mem_Alloc_00580ED0(size > 0xFFFFFFFF ? 0xFFFFFFFF : (uint32_t)size);
    if (block == nullptr) {
        return nullptr;
    }
    block[0] = count;
    GlassShardData* shards = (GlassShardData*)(block + 1);
    VectorConstructorIterator_004149D0(shards, sizeof(GlassShardData), (int32_t)count,
                                       (void*)GlassShard_t_GlassShard_t_005E16C0);
    return shards;
}

static void DeleteCurrentPane()
{
    if (g_GlassPanes_0078FBAC[g_CurrentGlassPane_0078FBA8] != nullptr) {
        GlassShard_t_DeletingDestructor_0041C966(g_GlassPanes_0078FBAC[g_CurrentGlassPane_0078FBA8],
                                                 kDeleteMemory | kDeleteArray);
    }
    g_GlassPanes_0078FBAC[g_CurrentGlassPane_0078FBA8] = nullptr;
}

// How many cells of 0.3 a side of the pane is cut into.
static int32_t CountCells(float length)
{
    int32_t count = (int32_t)((double)length / 0.3f);
    if (count < 1) {
        return 1;
    }
    return count > kMaxGlassCells ? kMaxGlassCells : count;
}

// Breaks the glass of an entity into falling shards, in the next pane slot. A flat pane is cut into
// a grid, whose size is worked out here (rows and columns are then ignored); a mesh into its triangles.
// Returns 1 if it broke.
// @fn 0x005E3670 eax(s0,s1,s2,s3,s4,s5,s6,s7,s8)
extern "C" int32_t CGlass_t_BreakEntity_005E3670(CEntity* entity, int32_t isMesh, int32_t useTexture, int32_t rows,
                                                 int32_t columns, int32_t red, int32_t green, int32_t blue, int32_t alpha)
{
    if (entity == nullptr || entity == g_LastBrokenGlass_0078FB8C) {
        return 0;
    }
    Clump_t* clump = (Clump_t*)entity->clump;
    if (clump == nullptr || Clump_t_GetFirstAtomic_005BBFE0(clump) == nullptr) {
        return 0;
    }

    g_GlassUseTexture_0078FBA4 = useTexture;
    g_GlassIsMesh_0078FBA0 = isMesh;
    g_GlassRed_0078FB60 = red;
    g_GlassBlue_0078FB90 = blue;
    g_GlassGreen_0078FB58 = green;
    g_GlassAlpha_0078FB5C = alpha;
    g_LastBrokenGlass_0078FB8C = entity;
    Clump_t_ForAllAtomics_005BBC40(clump, (void*)CGlass_t_ComputeGeometryBounds_005E1E30, nullptr);

    if (g_GlassIsMesh_0078FBA0 == 0) {
        Vec4 side;
        float height = Vec3_Length_0060DA40(
            Vec3Sub_00415CA0(&side, &g_GlassCorners_0078FC48[1], &g_GlassCorners_0078FC48[0]));
        float width = Vec3_Length_0060DA40(
            Vec3Sub_00415CA0(&side, &g_GlassCorners_0078FC48[2], &g_GlassCorners_0078FC48[0]));
        rows = CountCells(height);
        columns = CountCells(width);
    }

    if (g_CurrentGlassPane_0078FBA8 >= kNumGlassPanes) {
        g_CurrentGlassPane_0078FBA8 = 0;
    }
    DeleteCurrentPane();

    GlassShardData* shards = nullptr;
    if (g_GlassIsMesh_0078FBA0 == 0) {
        shards = NewShards((uint32_t)(rows * columns * kShardsPerCell));
    } else {
        uint32_t numTriangles = (uint32_t)CountClumpTriangles_00541EC0(clump);
        if (g_GlassDebugPrint_0078FB94 != 0) {
            DebugLines_Print_0053D8D0(kDebugLineClumpTriangles, "Num. clump triangles : %d", numTriangles);
        }
        if (numTriangles != 0) {
            shards = NewShards(numTriangles);
        }
    }
    g_GlassPanes_0078FBAC[g_CurrentGlassPane_0078FBA8] = shards;
    if (g_GlassPanes_0078FBAC[g_CurrentGlassPane_0078FBA8] == nullptr) {
        return 0;
    }

    if (Clump_t_GetFirstAtomic_005BBFE0(clump) == nullptr ||
        Clump_t_GetFirstAtomic_005BBFE0(clump)->geometry == nullptr) {
        DeleteCurrentPane();
        return 0;
    }
    CGlass_t_BuildShards_005E2760(clump, rows, columns);

    Vec4 sum;
    Vec4 centre;
    VectorScale_00430900(
        &centre, VectorAdd_004308D0(&sum, &g_GlassCorners_0078FC48[0], &g_GlassCorners_0078FC48[2]), 0.5f);
    g_GlassCentre_0078FC38 = centre;
    CGlass_t_PlayBreakSound_005E1660(&centre, entity, isMesh == 0);
    if (g_GlassDebugPrint_0078FB94 != 0) {
        DebugLines_Print_0053D8D0(kDebugLineShards, "Used glass obj. source tri's : %d",
                                  g_GlassShardCounts_0078FBC0[g_CurrentGlassPane_0078FBA8]);
    }
    g_CurrentGlassPane_0078FBA8++;
    return 1;
}

// ---------------------------------------------------------------- decals

// The last word of a DecalType_t chooses the blend states in CDecals_t_Render.
enum DecalBlend {
    kBlend0 = 0,
    kBlend3 = 3,
};

static void SetDecalType(int32_t type, void* texture, float minSize, float maxSize, float depth, int32_t alpha,
                         DecalBlend blend)
{
    DecalType_t* entry = &g_DecalTypes_0078FCA0[type];
    entry->texture = texture;
    entry->minSize = minSize;
    entry->maxSize = maxSize;
    entry->depth = depth;
    entry->alpha = alpha;
    AT(int32_t, entry, sizeof(DecalType_t) - 4) = blend;
}

// Fills in the table of decal types, except for the numbers of decals.
// @fn 0x005E4400 void()
extern "C" void CDecals_t_InitTypes_005E4400()
{
    SetDecalType(0, g_DecalTexture_0075BFFC, 0.0f, 0.0f, 1.5f, 255, kBlend0);
    SetDecalType(1, g_DecalTexture_0075C000, 0.0f, 0.0f, 1.0f, 255, kBlend3);
    SetDecalType(2, g_DecalTexture_0075C004, 0.0f, 0.0f, 1.0f, 255, kBlend3);
    SetDecalType(3, g_DecalTexture_0075C008, 0.0f, 0.0f, 1.0f, 255, kBlend3);
    SetDecalType(4, g_DecalTexture_0075C00C, 0.0f, 0.0f, 1.0f, 255, kBlend3);
    SetDecalType(5, g_DecalTexture_0075C010, 0.0f, 0.0f, 1.5f, 255, kBlend0);
    SetDecalType(6, g_DecalTexture_0075C014, 0.0f, 0.0f, 1.5f, 255, kBlend0);
    SetDecalType(7, g_DecalTexture_0075C018, 0.0f, 0.0f, 1.5f, 255, kBlend0);
    SetDecalType(8, g_DecalTexture_0075C01C, 0.06f, 0.1f, 1.0f, 255, kBlend0);
    SetDecalType(9, g_DecalTexture_0075C020, 0.0f, 0.0f, 1.0f, 255, kBlend3);
    SetDecalType(10, g_DecalTexture_0075C024, 0.0f, 0.0f, 1.0f, 255, kBlend3);
    SetDecalType(11, g_DecalTexture_0075C028, 0.0f, 0.0f, 1.0f, 255, kBlend3);
    SetDecalType(12, g_DecalTexture_0075C02C, 0.0f, 0.0f, 1.0f, 255, kBlend3);
    SetDecalType(13, g_DecalTexture_0075C030, 0.0f, 0.0f, 1.0f, 255, kBlend3);
    SetDecalType(14, g_DecalTexture_0075C034, 0.0f, 0.0f, 1.0f, 255, kBlend3);
    SetDecalType(15, g_DecalTexture_0075C038, 0.0f, 0.0f, 1.0f, 255, kBlend3);
    SetDecalType(16, g_DecalTexture_0075C03C, 0.0f, 0.0f, 1.0f, 255, kBlend3);
    SetDecalType(17, g_DecalTexture_0075C040, 0.0f, 0.0f, 1.0f, 255, kBlend3);
    SetDecalType(18, g_DecalTexture_0075C044, 0.0f, 0.0f, 1.0f, 255, kBlend3);
    SetDecalType(19, g_DecalTexture_0075C048, 0.0f, 0.0f, 1.0f, 255, kBlend3);
    SetDecalType(20, g_DecalTexture_0075C04C, 0.0f, 0.0f, 1.0f, 255, kBlend3);
    SetDecalType(21, g_DecalTexture_0075BFFC, 0.06f, 0.1f, 1.0f, 200, kBlend0);
    SetDecalType(22, g_DecalTexture_0075C058, 0.06f, 0.1f, 1.0f, 200, kBlend0);
    SetDecalType(23, g_DecalTexture_0075C05C, 0.03f, 0.07f, 1.0f, 200, kBlend0);
    SetDecalType(24, g_DecalTexture_0075C050, 0.06f, 0.1f, 1.0f, 200, kBlend0);
    SetDecalType(25, g_DecalTexture_0075C058, 0.06f, 0.1f, 1.0f, 200, kBlend0);
    SetDecalType(26, g_DecalTexture_0075C05C, 0.06f, 0.1f, 1.0f, 200, kBlend0);
    SetDecalType(27, g_DecalTexture_0075C058, 0.06f, 0.1f, 1.0f, 200, kBlend0);
    SetDecalType(28, g_DecalTexture_0075C054, 0.2f, 0.26f, 1.0f, 128, kBlend0);
    SetDecalType(29, g_DecalTexture_0075C05C, 0.03f, 0.07f, 1.0f, 200, kBlend0);
    SetDecalType(30, g_DecalTexture_0075C058, 0.06f, 0.1f, 1.0f, 200, kBlend0);
    SetDecalType(31, g_DecalTexture_0075C050, 0.06f, 0.1f, 1.0f, 200, kBlend0);
    SetDecalType(32, g_DecalTexture_0075C060, 0.06f, 0.1f, 1.0f, 200, kBlend0);
    SetDecalType(33, g_DecalTexture_0075C05C, 0.06f, 0.1f, 1.0f, 200, kBlend0);
    SetDecalType(34, g_DecalTexture_0075C060, 0.06f, 0.1f, 1.0f, 200, kBlend0);
    SetDecalType(35, g_DecalTexture_0075C060, 0.06f, 0.1f, 1.0f, 200, kBlend0);
    SetDecalType(36, g_DecalTexture_0075C060, 0.06f, 0.1f, 1.0f, 200, kBlend0);
    SetDecalType(37, g_DecalTexture_0075C060, 0.06f, 0.1f, 1.0f, 200, kBlend0);
    SetDecalType(38, g_DecalTexture_0075C064, 0.0f, 0.0f, 1.5f, 255, kBlend0);
}
