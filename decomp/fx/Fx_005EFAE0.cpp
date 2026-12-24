// Ambient effects: shooting the crows, the effect manager's lists, trail effects, the weather
// settings, rain drops, and the light cones.
#include "mh2/call.h"
#include "mh2/math.h"
#include "mh2/classes/CDebris_t.h"
#include "mh2/classes/CIniFileHandler.h"
#include "mh2/classes/CParticleEffect.h"
#include "mh2/classes/CPlayer.h"
#include "mh2/classes/CStreakEffect.h"
#include "mh2/classes/CTrailEffect.h"
#include "mh2/classes/Camera_t.h"
#include "mh2/classes/Clump_t.h"
#include "mh2/classes/ColLine_t.h"
#include "mh2/classes/Crow_t.h"
#include "mh2/classes/Frame_t.h"
#include "mh2/classes/FxManager_t.h"
#include "mh2/classes/FxSystem_t.h"
#include "mh2/classes/LightConeConfig_t.h"
#include "mh2/classes/LightCone_t.h"
#include "mh2/classes/Particle_t.h"
#include "mh2/classes/PtrListNode_t.h"
#include "mh2/classes/PtrList_t.h"
#include "mh2/classes/RainDrop_t.h"
#include "mh2/classes/SearchSphere_t.h"
#include "mh2/classes/String_t.h"

struct TextureDictionary_t;

enum { MAX_CROWS = 6, MAX_DEBRIS = 50 };
enum { EFFECT_PARTICLE = 0, EFFECT_STREAK = 1, EFFECT_TRAIL = 2 };
enum { DEBRIS_TYPE_10 = 10, DEBRIS_ARROW = 11 };
enum { NUM_WEATHER_TYPES = 7, NUM_ART_FILTERS = 5 };
enum { NUM_LIGHT_CONE_BUCKETS = 16 };
enum { SOUND_BANK_5 = 5, DECAL_TYPE_2 = 2 };

// One corner of a camera facing quad, as the effects draw them.
struct QuadVertex {
    float x, y, z;
    uint32_t colour;  // red in the low byte, alpha in the high one
    float u, v;
};
MH2_SIZE(QuadVertex, 0x18);

// One corner of a light cone triangle. Here red is in bits 16 to 23.
struct ConeVertex {
    float x, y, z;
    uint32_t colour;
    float u, v;
};
MH2_SIZE(ConeVertex, 0x18);

// One entry of the light cone map, and one of its buckets (a std::vector of entries).
struct LightConeEntry {
    LightCone_t* cone;
    void* key;
};
struct LightConeBucket {
    uint8_t unk_0[4];
    LightConeEntry* begin;
    LightConeEntry* end;
    LightConeEntry* capacityEnd;
};
MH2_SIZE(LightConeBucket, 0x10);

// Walks every entry of the light cone map, bucket by bucket.
struct LightConeIterator {
    LightConeBucket* buckets;
    int32_t bucket;
    int32_t item;
};
MH2_SIZE(LightConeIterator, 0xC);

// std::vector<LightConeConfig_t> and its checked iterator.
struct ConeConfigVector {
    uint8_t unk_0[4];
    LightConeConfig_t* begin;
    LightConeConfig_t* end;
    LightConeConfig_t* capacityEnd;
};
struct ConeConfigIterator {
    ConeConfigVector* container;
    LightConeConfig_t* position;
};
MH2_SIZE(ConeConfigIterator, 0x8);

extern "C" {
// @abi 0x00580ED0 eax(s0)
void* Mem_Alloc_00580ED0(uint32_t size);
// @abi 0x00580EF0 void(s0)
void Mem_Free_00580EF0(void* memory);
// @abi 0x00401000 eax()
int32_t Random_00401000();
// @abi 0x00618954 void()
void _invalid_parameter_noinfo_00618954();
// @abi 0x004E1150 void()
void NullStub_004E1150();

// Vectors and matrices
// @abi 0x0057E390 void(ecx)
void Matrix_SetIdentity_0057E390(Matrix* self);
// @abi 0x0060D800 void(s0,s1,s2)
void Vec3_Add_0060D800(void* out, const void* a, const void* b);
// @abi 0x0060D830 void(s0,s1,s2)
void Vec3_Sub_0060D830(void* out, const void* a, const void* b);
// @abi 0x0060D860 void(s0,s1,s2)
void Vec3_Scale_0060D860(void* out, const void* a, float scale);
// @abi 0x0060DA30 st0(s0)
float Vec3_LengthSquared_0060DA30(const void* v);

// Strings and ini files
// @abi 0x005FDDF0 eax(ecx,s0)
void* String_t_String_t_005FDDF0(String_t* self, word_t capacity);
// @abi 0x005FDB40 void(ecx)
void String_t_Dtor_005FDB40(String_t* self);
// @abi 0x005FDD40 eax(ecx,s0)
void* String_t_AssignString_005FDD40(String_t* self, const String_t* other);
// @abi 0x005FDA80 al(ecx,s0)
bool String_t_Equals_005FDA80(String_t* self, const char* other);
// @abi 0x0053BDE0 al(ecx,s0,s1)
bool CIniFileHandler_Open_0053BDE0(CIniFileHandler* self, const String_t* path, int32_t unused);
// @abi 0x0053AFA0 void(ecx)
void CIniFileHandler_Close_0053AFA0(CIniFileHandler* self);
// @abi 0x0053B0A0 al(ecx,s0)
bool CIniFileHandler_ReadSectionHeader_0053B0A0(CIniFileHandler* self, String_t* name);
// @abi 0x0053B190 al(ecx,s0)
bool CIniFileHandler_ReadKey_0053B190(CIniFileHandler* self, String_t* key);

// Pointer lists
// @abi 0x00476DB0 eax(ecx,s0)
int32_t CNavigation_IsNodeInPath_00476DB0(PtrList_t* self, void* data);  // true if the list holds data
// @abi 0x004EBA80 void(ecx,s0)
void LinkedList_t_Remove_004EBA80(PtrList_t* self, PtrListNode_t* node);
// @abi 0x005F4450 void(ecx,s0)
void PtrList_t_RemoveData_005F4450(PtrList_t* self, void* data);
// @abi 0x00556F10 eax(ecx,s0)
PtrListNode_t* PtrList_t_PushFront_00556F10(PtrList_t* self, void* data);

// Collision
// @abi 0x00415CF0 eax(ecx,s0,s1)
ColLine_t* ColLine_t_ColLine_t_00415CF0(ColLine_t* self, const Vec4* start, const Vec4* end);
// @abi 0x004D5630 eax(ecx)
int32_t ColLine_t_TestWorld_004D5630(ColLine_t* self);
// @abi 0x0043EA00 eax(ecx,s0,s1)
SearchSphere_t* SearchSphere_t_Constructor_0043EA00(SearchSphere_t* self, const Vec4* centre, float radius);
// @abi 0x004D7D00 eax(s0,s1)
int32_t Line_TestSphere_004D7D00(ColLine_t* line, SearchSphere_t* sphere);

// Sound, models, decals and the Fx system
// @abi 0x00420776 eax(s0,s1,s2,s3,s4)
int32_t cDMAudio_PlayEnvSoundAtPosition_00420776(const float* position, int32_t bank, const char* sample,
                                                 int32_t volume, int32_t radius);
// @abi 0x005BC140 eax(s0)
int32_t Clump_t_Destroy_005BC140(Clump_t* clump);
// @abi 0x005E6190 eax(s0,s1,s2,s3,s4,s5,s6,s7,s8,s9,s10,s11,s12,s13:b,s14,s15)
int32_t CDecals_t_Add_005E6190(const Vec4* position, const Vec4* direction, void* entity, float minSize,
                               float maxSize, float minAngle, float maxAngle, int32_t red, int32_t green, int32_t blue,
                               int32_t alpha, float depth, int32_t type, bool a14, float a15, float a16);
// @abi 0x0057A950 eax(ecx,s0,s1,s2,s3)
FxSystem_t* FxManager_t_CreateFxSystem_0057A950(FxManager_t* self, const char* name, const Matrix* matrix,
                                                word_t a3, word_t a4);
// @abi 0x0057C8C0 void(ecx)
void FxSystem_t_PlayAndKill2_0057C8C0(FxSystem_t* self);
// @abi 0x0057A4D0 void(ecx)
void FxMemoryPool_t_FreeRaw_0057A4D0(FxMemoryPool_t* self);
// @abi 0x0057A6C0 void(ecx)
void FxMemoryPool_t_FreeWithVirtualDtor_0057A6C0(FxMemoryPool_t* self);
// @abi 0x0057AAC0 void(ecx)
void FxMemoryPool_t_FreeSystemBPs_0057AAC0(FxMemoryPool_t* self);
// @abi 0x0057AB80 void(ecx)
void FxMemoryPool_t_FreeWithHeader_0057AB80(FxMemoryPool_t* self);

// Effects and debris
// @abi 0x005EB1A0 eax(ecx,s0)
CParticleEffect* CParticleEffect_CParticleEffect_005EB1A0(CParticleEffect* self, const CSpecialEffect* other);
// @abi 0x005EBC60 eax(ecx,s0)
CParticleEffect* CParticleEffect_CParticleEffect_005EBC60(CParticleEffect* self, int32_t type);
// @abi 0x005EBE30 eax(ecx)
CParticleEffect* CParticleEffect_CParticleEffect_005EBE30(CParticleEffect* self);
// @abi 0x005F4BD0 eax(ecx)
CTrailEffect* CTrailEffect_CTrailEffect_005F4BD0(CTrailEffect* self);
// @abi 0x005F4C10 eax(ecx,s0)
CTrailEffect* CTrailEffect_CTrailEffect_005F4C10(CTrailEffect* self, const CSpecialEffect* other);
// @abi 0x005EAB80 eax(ecx)
int32_t CParticleEffect_LoadFromIni_005EAB80(CParticleEffect* self);
// @abi 0x005EB840 void(ecx,s0)
void CParticleEffect_Update_005EB840(CParticleEffect* self, float deltaTime);
// @abi 0x005EB920 void(ecx)
void CParticleEffect_BuildQuads_005EB920(CParticleEffect* self);
// @abi 0x0045EC60 eax(ecx)
int32_t cAI_GoalDefinition_t_GetType_0045EC60(void* self);  // shared code: reads the int at 2C
// @abi 0x005ECCB0 void(ecx)
void CDebris_t_Destructor_005ECCB0(CDebris_t* self);
// @abi 0x0053E0C0 eax()
int32_t IsScopeOverlayShown_0053E0C0();
// @abi 0x005CA550 al(s0,s1)
bool TextureDictionary_t_Destroy_005CA550(TextureDictionary_t* dictionary, word_t unused);

// Drawing
// @abi 0x00609AF0 void(s0,s1,s2)
void CIm_t_BeginTriangles3D_00609AF0(void* texture, const Matrix* matrix, word_t a3);
// @abi 0x00608F20 eax(s0,s1,s2,s3,s4,s5,s6,s7,s8,s9,s10,s11,s12,s13,s14,s15,s16,s17,s18,s19,s20,s21,s22,s23,s24,s25,s26)
int32_t CIm_t_DrawTriangle3D_00608F20(float x1, float y1, float z1, float x2, float y2, float z2, float x3, float y3, float z3,
                                      float u1, float v1, float u2, float v2, float u3, float v3,
                                      int32_t r1, int32_t g1, int32_t b1, int32_t a1,
                                      int32_t r2, int32_t g2, int32_t b2, int32_t a2,
                                      int32_t r3, int32_t g3, int32_t b3, int32_t a3);
// @abi 0x00608AD0 void()
void CIm_t_Flush3D_00608AD0();

// Light cones
// @abi 0x005F9030 void(ecx)
void StringHashMap_t_First_005F9030(LightConeIterator* self);
// @abi 0x005F9D40 al(ecx)
bool StringHashMap_t_Next_005F9D40(LightConeIterator* self);
// @abi 0x0053A600 void(ecx)
void StringHashMap_t_ClearBuckets_0053A600(LightConeBucket* self);
// @abi 0x005FBAE0 eax(ecx,s0,s1:2,s3:2)
ConeConfigIterator* vector_t_EraseConeConfigs_005FBAE0(ConeConfigVector* self, ConeConfigIterator* result,
                                                       ConeConfigIterator first, ConeConfigIterator last);
// @abi 0x005FC3A0 void(ecx)
void LightCone_t_Dtor_005FC3A0(LightCone_t* self);

extern uint8_t vt_CStreakEffect_0066CD78[];

extern Camera_t* g_Camera_00789488;
extern CPlayer* g_Player_00789490;
extern CIniFileHandler g_IniFileHandler_006ECD10;
extern FxManager_t g_FxManager_0076BF38;
extern uint32_t g_GameTimeMs_006ECE6C;

extern uint8_t g_CrowWasShot_007942B0;
extern int32_t g_NumCrows_007942B8;
extern Crow_t* g_Crows_007942BC;
extern float g_ShotCrowPosition_007942E0[4];

extern TextureDictionary_t* g_EffectTextures_0079600C;
extern PtrList_t g_CreatedEffects_00796010;
extern PtrList_t g_StartedEffects_00796020;
extern PtrList_t g_EffectTemplates_00796030;
extern PtrList_t g_Debris_00796040;

// Weather settings, one per weather type (cloudy, windy, rainy, thunderstorm, foggy, clear,
// thunder without rain). "Config" is what the ini file says, "Live" what the weather code uses.
extern uint8_t g_AvoidWeather_00796050[NUM_WEATHER_TYPES];  // set by the level setting AVOID
extern int32_t g_ConfigCloudBlue_00796058[NUM_WEATHER_TYPES];
extern int32_t g_ConfigCloudRed_00796078[NUM_WEATHER_TYPES];
extern int32_t g_ConfigCloudGreen_007960B0[NUM_WEATHER_TYPES];
extern float g_ConfigFarClip_007960DC[NUM_WEATHER_TYPES];
extern int32_t g_ConfigSkyGreen_007960FC[NUM_WEATHER_TYPES];
extern int32_t g_ConfigSkyRed_00796118[NUM_WEATHER_TYPES];
extern int32_t g_ConfigSkyBlue_0079615C[NUM_WEATHER_TYPES];
extern float g_ConfigFogStart_007961C0[NUM_WEATHER_TYPES];
extern int32_t g_LiveSkyGreen_00796094[NUM_WEATHER_TYPES];
extern int32_t g_LiveCloudRed_0079613C[NUM_WEATHER_TYPES];
extern int32_t g_LiveCloudGreen_00796184[NUM_WEATHER_TYPES];
extern int32_t g_LiveSkyRed_007961A4[NUM_WEATHER_TYPES];
extern int32_t g_LiveCloudBlue_007961DC[NUM_WEATHER_TYPES];
extern int32_t g_LiveSkyBlue_007961F8[NUM_WEATHER_TYPES];
extern float g_LiveFogStart_0079621C[NUM_WEATHER_TYPES];
extern float g_LiveFarClip_00796238[NUM_WEATHER_TYPES];

// The art filter's settings: indoors, cloudy, rainy, foggy, clear.
extern float g_ConfigArtFilterRadius_0075B184[NUM_ART_FILTERS];
extern int32_t g_ConfigArtFilterRed_0075B198[NUM_ART_FILTERS];
extern int32_t g_ConfigArtFilterGreen_0075B1AC[NUM_ART_FILTERS];
extern int32_t g_ConfigArtFilterBlue_0075B1C0[NUM_ART_FILTERS];
extern float g_LiveArtFilterRadius_0075B1D4[NUM_ART_FILTERS];
extern int32_t g_LiveArtFilterRed_0075B1E8[NUM_ART_FILTERS];
extern int32_t g_LiveArtFilterGreen_0075B1FC[NUM_ART_FILTERS];
extern int32_t g_LiveArtFilterBlue_0075B210[NUM_ART_FILTERS];

extern uint8_t g_UnderCover_00796057;
extern float g_UnderCoverAmount_007960CC;  // 0 or 1 here; CWeather_t_Update changes it too
extern uint8_t g_UnderCover_0079617A;
extern float g_RainAngleSpread_006D8D5C;  // degrees: a drop leans by the base plus or minus the spread
extern float g_RainAngleBase_0079626C;

extern LightConeBucket g_LightCones_00796F90[NUM_LIGHT_CONE_BUCKETS];  // the PtrHashMap_t
extern ConeConfigVector g_LightConeConfigs_00797090;
}

// ---- Crows ----------------------------------------------------------------------------------------

// A shot was fired from start to end: kills every crow it passes within 0.5 units of, with a
// sound, a puff of the rat effect and blood on the ground.
// @fn 0x005EFAE0 void(s0,s1)
extern "C" void CVermin_t_ShootCrows_005EFAE0(const Vec4* start, const Vec4* end)
{
    ColLine_t line;
    ColLine_t_ColLine_t_00415CF0(&line, start, end);
    for (int32_t i = 0; i < MAX_CROWS; i++) {
        if (!g_Crows_007942BC[i].active) {
            continue;
        }
        SearchSphere_t sphere;
        SearchSphere_t_Constructor_0043EA00(&sphere, (const Vec4*)g_Crows_007942BC[i].position, 0.5f);
        if (!Line_TestSphere_004D7D00(&line, &sphere)) {
            continue;
        }

        cDMAudio_PlayEnvSoundAtPosition_00420776(g_Crows_007942BC[i].position, SOUND_BANK_5, "BRAIN_SPLAT", 40, 20);

        // As in the original, running out of memory here is not handled.
        Matrix* matrix = (Matrix*)Mem_Alloc_00580ED0(sizeof(Matrix));
        if (matrix) {
            for (int32_t row = 0; row < 4; row++) {
                for (int32_t column = 0; column < 4; column++) {
                    matrix->m[row][column] = 0.0f;
                }
            }
            matrix->m[3][3] = 1.0f;
        }
        Matrix_SetIdentity_0057E390(matrix);
        Matrix_SetIdentity_0057E390(matrix);
        matrix->m[3][0] = g_Crows_007942BC[i].position[0];
        matrix->m[3][1] = g_Crows_007942BC[i].position[1];
        matrix->m[3][2] = g_Crows_007942BC[i].position[2];
        FxSystem_t* system = FxManager_t_CreateFxSystem_0057A950(&g_FxManager_0076BF38, "FXRAT1", matrix, 0, 0);
        if (system) {
            FxSystem_t_PlayAndKill2_0057C8C0(system);
        }
        Mem_Free_00580EF0(matrix);

        CDecals_t_Add_005E6190((const Vec4*)g_Crows_007942BC[i].position, nullptr, nullptr, 0.7f, 0.9f, 0.0f, 359.0f,
                               -1, -1, -1, -1, -1.0f, DECAL_TYPE_2, true, 1.0f, 90.0f);

        Crow_t* crow = &g_Crows_007942BC[i];
        g_CrowWasShot_007942B0 = 1;
        for (int32_t axis = 0; axis < 4; axis++) {
            g_ShotCrowPosition_007942E0[axis] = crow->position[axis];
        }
        crow->active = 0;
        if (g_Crows_007942BC[i].clump) {
            Clump_t_Destroy_005BC140((Clump_t*)g_Crows_007942BC[i].clump);
            g_Crows_007942BC[i].clump = nullptr;
        }
        g_NumCrows_007942B8--;
    }
}

// ---- Effect manager -------------------------------------------------------------------------------

// Puts the list's cursor on its first node and returns that node's data (null: empty list).
static void* FirstItem(PtrList_t* list)
{
    list->cursor = list->head;
    return list->cursor ? list->cursor->data : nullptr;
}

static void* CurrentItem(const PtrList_t* list)
{
    return list->cursor ? list->cursor->data : nullptr;
}

// Calls the effect's virtual destructor, which also frees it.
static void DeleteEffect(CSpecialEffect* effect)
{
    CallThis<void>(VFUNC(effect, 0x0), effect, (int32_t)1);
}

static void DeleteEffects(PtrList_t* list)
{
    CSpecialEffect* effect = (CSpecialEffect*)FirstItem(list);
    while (effect) {
        DeleteEffect(effect);
        LinkedList_t_Remove_004EBA80(list, list->cursor);
        effect = (CSpecialEffect*)CurrentItem(list);
    }
}

// Deletes the running effects. One that is also in the list of created effects leaves that first,
// so that it is not deleted twice.
static void DeleteStartedEffects()
{
    CSpecialEffect* effect = (CSpecialEffect*)FirstItem(&g_StartedEffects_00796020);
    while (effect) {
        if (CNavigation_IsNodeInPath_00476DB0(&g_CreatedEffects_00796010, effect)) {
            PtrList_t_RemoveData_005F4450(&g_CreatedEffects_00796010, effect);
        }
        DeleteEffect(effect);
        LinkedList_t_Remove_004EBA80(&g_StartedEffects_00796020, g_StartedEffects_00796020.cursor);
        effect = (CSpecialEffect*)CurrentItem(&g_StartedEffects_00796020);
    }
}

static void DeleteAllDebris()
{
    CDebris_t* debris = (CDebris_t*)FirstItem(&g_Debris_00796040);
    while (debris) {
        LinkedList_t_Remove_004EBA80(&g_Debris_00796040, g_Debris_00796040.cursor);
        CDebris_t_Destructor_005ECCB0(debris);
        Mem_Free_00580EF0(debris);
        debris = (CDebris_t*)CurrentItem(&g_Debris_00796040);
    }
}

// Makes a copy of an effect template and adds it to the list of created effects. Returns null (and
// adds that to the list, as the original does) for an unknown type or when memory runs out.
// @fn 0x005F3870 eax(s0)
extern "C" CSpecialEffect* CEffectManager_t_CreateFromTemplate_005F3870(CSpecialEffect* effectTemplate)
{
    CSpecialEffect* effect = nullptr;
    switch (effectTemplate->type) {
    case EFFECT_PARTICLE: {
        CParticleEffect* memory = (CParticleEffect*)Mem_Alloc_00580ED0(sizeof(CParticleEffect));
        if (memory) {
            effect = CParticleEffect_CParticleEffect_005EB1A0(memory, effectTemplate);
        }
        break;
    }
    case EFFECT_STREAK: {
        CStreakEffect* streak = (CStreakEffect*)Mem_Alloc_00580ED0(sizeof(CStreakEffect));
        if (streak) {
            CParticleEffect_CParticleEffect_005EB1A0(streak, effectTemplate);
            streak->vtable = (void**)vt_CStreakEffect_0066CD78;
        }
        effect = streak;
        break;
    }
    case EFFECT_TRAIL: {
        CTrailEffect* memory = (CTrailEffect*)Mem_Alloc_00580ED0(sizeof(CTrailEffect));
        if (memory) {
            effect = CTrailEffect_CTrailEffect_005F4C10(memory, effectTemplate);
        }
        break;
    }
    }
    PtrList_t_PushFront_00556F10(&g_CreatedEffects_00796010, effect);
    return effect;
}

// Reads an effect file: every section is one effect, named by its header, and its first key
// (PARTICLE, TRAIL or STREAK) gives the type. Adds them to the list of templates.
// A section of another type reuses the effect of the section before it, as in the original
// (which crashes when there is none).
// @fn 0x005F3DD0 void(s0)
extern "C" void CEffectManager_t_LoadEffectFile_005F3DD0(String_t* path)
{
    String_t name;
    String_t_String_t_005FDDF0(&name, 32);
    if (CIniFileHandler_Open_0053BDE0(&g_IniFileHandler_006ECD10, path, 0)) {
        CParticleEffect* effect = nullptr;
        while (CIniFileHandler_ReadSectionHeader_0053B0A0(&g_IniFileHandler_006ECD10, &name)) {
            String_t type;
            String_t_String_t_005FDDF0(&type, 32);
            CIniFileHandler_ReadKey_0053B190(&g_IniFileHandler_006ECD10, &type);

            if (String_t_Equals_005FDA80(&type, "PARTICLE")) {
                effect = (CParticleEffect*)Mem_Alloc_00580ED0(sizeof(CParticleEffect));
                if (effect) {
                    effect = CParticleEffect_CParticleEffect_005EBE30(effect);
                }
            } else if (String_t_Equals_005FDA80(&type, "TRAIL")) {
                CTrailEffect* trail = (CTrailEffect*)Mem_Alloc_00580ED0(sizeof(CTrailEffect));
                if (trail) {
                    trail = CTrailEffect_CTrailEffect_005F4BD0(trail);
                }
                effect = trail;
            } else if (String_t_Equals_005FDA80(&type, "STREAK")) {
                effect = (CParticleEffect*)Mem_Alloc_00580ED0(sizeof(CStreakEffect));
                if (effect) {
                    CParticleEffect_CParticleEffect_005EBC60(effect, EFFECT_STREAK);
                    effect->vtable = (void**)vt_CStreakEffect_0066CD78;
                }
            }

            String_t_AssignString_005FDD40(&effect->name, &name);
            if (CParticleEffect_LoadFromIni_005EAB80(effect)) {
                PtrList_t_PushFront_00556F10(&g_EffectTemplates_00796030, effect);
            }
            String_t_Dtor_005FDB40(&type);
        }
        CIniFileHandler_Close_0053AFA0(&g_IniFileHandler_006ECD10);
    }
    String_t_Dtor_005FDB40(&name);
}

// Adds debris to the list and returns 1. Returns 0 without adding it if it is 20 units or more
// from the camera, unless the player looks through a scope or the debris is an arrow or of type
// 10. With 50 pieces or more in the list, the oldest one (at the tail) is deleted to make room.
// @fn 0x005F4140 eax(s0)
extern "C" int32_t CEffectManager_t_AddDebris_005F4140(CDebris_t* debris)
{
    if (cAI_GoalDefinition_t_GetType_0045EC60(debris) != DEBRIS_TYPE_10 &&
        cAI_GoalDefinition_t_GetType_0045EC60(debris) != DEBRIS_ARROW) {
        const Frame_t* debrisFrame = ((Clump_t*)debris->clump)->rootFrame;
        const Frame_t* cameraFrame = (const Frame_t*)g_Camera_00789488->frame;
        Vec4 offset = {0.0f, 0.0f, 0.0f, 0.0f};
        Vec3_Sub_0060D830(&offset, cameraFrame->local.m[3], debrisFrame->local.m[3]);
        if (Vec3_LengthSquared_0060DA30(&offset) >= 400.0 && IsScopeOverlayShown_0053E0C0() != 1) {
            return 0;
        }
    }

    if (g_Debris_00796040.count >= MAX_DEBRIS) {
        PtrListNode_t* node = g_Debris_00796040.tail;
        CDebris_t* removed = node ? (CDebris_t*)node->data : nullptr;
        LinkedList_t_Remove_004EBA80(&g_Debris_00796040, node);
        if (removed) {
            CDebris_t_Destructor_005ECCB0(removed);
            Mem_Free_00580EF0(removed);
        }
    }
    return PtrList_t_PushFront_00556F10(&g_Debris_00796040, debris) != nullptr;
}

// Frees everything the effect manager owns: textures, effects, debris and effect templates.
// @fn 0x005F4530 void()
extern "C" void CEffectManager_t_Shutdown_005F4530()
{
    if (g_EffectTextures_0079600C) {
        TextureDictionary_t_Destroy_005CA550(g_EffectTextures_0079600C, 0);
    }
    DeleteStartedEffects();
    DeleteEffects(&g_CreatedEffects_00796010);
    DeleteAllDebris();
    DeleteEffects(&g_EffectTemplates_00796030);
}

// Frees the effects and debris of a level; the textures and templates stay.
// @fn 0x005F4660 void()
extern "C" void CEffectManager_t_ClearLevel_005F4660()
{
    DeleteStartedEffects();
    DeleteEffects(&g_CreatedEffects_00796010);
    DeleteAllDebris();
}

// ---- Trail effects --------------------------------------------------------------------------------

static Particle_t* TrailParticle(const CTrailEffect* effect, uint32_t index)
{
    return ((Particle_t**)effect->trailParticles)[index];
}

// Moves one trail particle: air resistance, the effect's constant acceleration, then its speed.
// @fn 0x005F4F40 void(ecx,s0,s1)
extern "C" void CTrailEffect_UpdateTrailMotion_005F4F40(CTrailEffect* self, uint32_t index, float deltaTime)
{
    Particle_t* particle = TrailParticle(self, index);
    Vec3_Scale_0060D860(particle->velocity, particle->velocity, 1.0f - self->resistance);

    Vec4 change = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Scale_0060D860(&change, self->motion, deltaTime);
    particle = TrailParticle(self, index);
    Vec3_Add_0060D800(particle->velocity, particle->velocity, &change);

    change = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Scale_0060D860(&change, TrailParticle(self, index)->velocity, deltaTime);
    particle = TrailParticle(self, index);
    Vec3_Add_0060D800(particle->position, particle->position, &change);

    TrailParticle(self, index)->timeLeft -= deltaTime;
}

// One colour channel between end (fade 0) and start (fade 1), cut to a byte.
static uint8_t FadeChannel(uint8_t start, uint8_t end, double fade)
{
    return (uint8_t)(int32_t)((start - end) * fade + end);
}

// Moves the trail particles and fades their quads, then updates the particles themselves.
// @fn 0x005F5020 void(ecx,s0)
extern "C" void CTrailEffect_Update_005F5020(CTrailEffect* self, float deltaTime)
{
    if (self->numTrails > 0) {
        for (uint32_t i = 0; i < self->numTrailParticles; i++) {
            CTrailEffect_UpdateTrailMotion_005F4F40(self, i, deltaTime);
        }
        for (uint32_t i = 0; i < self->numTrailParticles; i++) {
            Particle_t* particle = TrailParticle(self, i);
            if (particle->timeLeft <= 0.0f) {
                particle->timeLeft = 0.0f;
            }
            double fade = (double)particle->timeLeft / particle->totalTime;
            uint32_t red = FadeChannel(self->startColour[0], self->endColour[0], fade);
            uint32_t green = FadeChannel(self->startColour[1], self->endColour[1], fade);
            uint32_t blue = FadeChannel(self->startColour[2], self->endColour[2], fade);
            uint32_t alpha = FadeChannel(self->startColour[3], self->endColour[3], fade);
            uint32_t colour = alpha << 24 | blue << 16 | green << 8 | red;

            QuadVertex* quad = (QuadVertex*)self->trailVertices + i * 4;
            for (int32_t corner = 0; corner < 4; corner++) {
                quad[corner].colour = colour;
            }
        }
    }
    CParticleEffect_Update_005EB840(self, deltaTime);
}

// Places the corners of every quad, particles and trails, so that they face the camera.
// @fn 0x005F5220 void(ecx)
extern "C" void CTrailEffect_BuildQuads_005F5220(CTrailEffect* self)
{
    CParticleEffect_BuildQuads_005EB920(self);

    const Matrix* camera = &((const Frame_t*)g_Camera_00789488->frame)->local;
    QuadVertex* quad = (QuadVertex*)self->trailVertices;
    for (uint32_t i = 0; i < self->numTrailParticles; i++, quad += 4) {
        Vec4 right = {camera->m[0][0], camera->m[0][1], camera->m[0][2], camera->m[0][3]};
        Vec4 up = {camera->m[1][0], camera->m[1][1], camera->m[1][2], camera->m[1][3]};
        Vec3_Scale_0060D860(&up, &up, TrailParticle(self, i)->height);
        Vec3_Scale_0060D860(&right, &right, TrailParticle(self, i)->width);

        const float* position = TrailParticle(self, i)->position;
        quad[0].x = (float)((double)position[0] + right.x + up.x);
        quad[0].y = (float)((double)position[1] + right.y + up.y);
        quad[0].z = (float)((double)position[2] + right.z + up.z);
        quad[1].x = (float)((double)position[0] + right.x - up.x);
        quad[1].y = (float)((double)position[1] + right.y - up.y);
        quad[1].z = (float)((double)position[2] + right.z - up.z);
        quad[2].x = (float)((double)position[0] - right.x - up.x);
        quad[2].y = (float)((double)position[1] - right.y - up.y);
        quad[2].z = (float)((double)position[2] - right.z - up.z);
        quad[3].x = (float)((double)position[0] - right.x + up.x);
        quad[3].y = (float)((double)position[1] - right.y + up.y);
        quad[3].z = (float)((double)position[2] - right.z + up.z);
    }
}

// The size operator new[] asks for: all ones, which cannot be allocated, on overflow.
static uint32_t ArrayBytes(uint32_t count, uint32_t elementSize)
{
    uint64_t bytes = (uint64_t)count * elementSize;
    return bytes >> 32 ? 0xFFFFFFFFu : (uint32_t)bytes;
}

// Allocates the trail particles (trails times particles) and their quads, and gives the quads
// their colour and texture coordinates. Trail particles from before are freed, but not the old
// quads: the original leaks those.
// @fn 0x005F54B0 void(ecx)
extern "C" void CTrailEffect_AllocateTrails_005F54B0(CTrailEffect* self)
{
    if (self->trailParticles) {
        for (uint32_t i = 0; i < self->numTrailParticles; i++) {
            Particle_t* particle = TrailParticle(self, i);
            if (particle) {
                Mem_Free_00580EF0(particle);
            }
        }
        Mem_Free_00580EF0(self->trailParticles);
    }

    self->numTrailParticles = self->numTrails * self->numParticles;
    self->trailParticles = Mem_Alloc_00580ED0(ArrayBytes(self->numTrailParticles, sizeof(Particle_t*)));
    for (uint32_t i = 0; i < self->numTrailParticles; i++) {
        Particle_t* particle = (Particle_t*)Mem_Alloc_00580ED0(sizeof(Particle_t));
        if (particle) {
            for (int32_t axis = 0; axis < 4; axis++) {
                particle->velocity[axis] = 0.0f;
                particle->position[axis] = 0.0f;
            }
        }
        ((Particle_t**)self->trailParticles)[i] = particle;
        if (!particle) {
            self->numTrailParticles = i;  // out of memory: make do with what there is
            break;
        }
    }

    QuadVertex* quad = (QuadVertex*)Mem_Alloc_00580ED0(ArrayBytes(self->numTrailParticles * 4, sizeof(QuadVertex)));
    self->trailVertices = quad;
    for (uint32_t i = 0; i < self->numTrailParticles; i++, quad += 4) {
        quad[0].u = 0.0f;
        quad[0].v = 0.0f;
        quad[0].colour = 0xFFFFFFFF;
        quad[1].u = 0.0f;
        quad[1].v = 1.0f;
        quad[1].colour = 0xFFFFFFFF;
        quad[2].u = 1.0f;
        quad[2].v = 1.0f;
        quad[2].colour = 0xFFFFFFFF;
        quad[3].u = 1.0f;
        quad[3].v = 0.0f;
        quad[3].colour = 0xFFFFFFFF;
    }
}

// ---- Weather --------------------------------------------------------------------------------------

// Copies the weather settings from the ini file to the ones in use, and clears the AVOID flags of the
// weather types. Despite its name it does not interpolate.
// @fn 0x005F5710 void()
extern "C" void CWeather_t_InterpolateSettings_005F5710()
{
    for (int32_t i = 0; i < NUM_WEATHER_TYPES; i++) {
        g_AvoidWeather_00796050[i] = 0;
    }
    for (int32_t i = 0; i < NUM_WEATHER_TYPES; i++) {
        g_LiveCloudRed_0079613C[i] = g_ConfigCloudRed_00796078[i];
        g_LiveCloudGreen_00796184[i] = g_ConfigCloudGreen_007960B0[i];
        g_LiveCloudBlue_007961DC[i] = g_ConfigCloudBlue_00796058[i];
        g_LiveSkyRed_007961A4[i] = g_ConfigSkyRed_00796118[i];
        g_LiveSkyGreen_00796094[i] = g_ConfigSkyGreen_007960FC[i];
        g_LiveSkyBlue_007961F8[i] = g_ConfigSkyBlue_0079615C[i];
        g_LiveFogStart_0079621C[i] = g_ConfigFogStart_007961C0[i];
        g_LiveFarClip_00796238[i] = g_ConfigFarClip_007960DC[i];
    }
    for (int32_t i = 0; i < NUM_ART_FILTERS; i++) {
        g_LiveArtFilterRadius_0075B1D4[i] = g_ConfigArtFilterRadius_0075B184[i];
        g_LiveArtFilterRed_0075B1E8[i] = g_ConfigArtFilterRed_0075B198[i];
        g_LiveArtFilterGreen_0075B1FC[i] = g_ConfigArtFilterGreen_0075B1AC[i];
        g_LiveArtFilterBlue_0075B210[i] = g_ConfigArtFilterBlue_0075B1C0[i];
    }
}

// A random number from -0.5 to 0.5.
static double RandomOffset()
{
    return (uint8_t)Random_00401000() / 255.0 - 0.5;
}

// Starts a rain drop at a random place in the 12 by 12 units around centre, height above it,
// falling at 15 units a second, with a random lifetime and lean.
// @fn 0x005F5AC0 void(ecx,s0,s1)
extern "C" void RainDrop_t_Spawn_005F5AC0(RainDrop_t* self, const Vec4* centre, float height)
{
    self->velocity[0] = 0.0f;
    self->velocity[1] = -15.0f;
    self->velocity[2] = 0.0f;
    self->velocity[3] = 0.0f;
    self->position[0] = centre->x;
    self->position[1] = centre->y;
    self->position[2] = centre->z;
    self->position[3] = centre->w;

    double offset = RandomOffset() * 12.0;
    self->position[0] = (float)(offset + self->position[0]);
    self->position[1] = height + self->position[1];
    offset = RandomOffset() * 12.0;
    self->position[2] = (float)(offset + self->position[2]);

    self->startTime = g_GameTimeMs_006ECE6C;
    offset = RandomOffset() * 0.5;
    self->lifetime = (float)(offset + offset + 1.0);  // 0.5 to 1.5
    offset = RandomOffset();
    // The angle in degrees that CWeather_t_RenderRainStreak turns the streak by.
    AT(float, self, 0x38) = (float)((offset + offset) * g_RainAngleSpread_006D8D5C + g_RainAngleBase_0079626C);
}

// Looks 100 units straight up from the camera, or from 2 units above the player's position, and
// notes whether there is a roof.
// @fn 0x005F63C0 void(s0:b)
extern "C" void CWeather_t_CheckUnderCover_005F63C0(bool fromCamera)
{
    Vec4 start;
    if (fromCamera) {
        const float* position = ((const Frame_t*)g_Camera_00789488->frame)->local.m[3];
        start = {position[0], position[1], position[2], position[3]};
    } else {
        const float* position = ((Clump_t*)g_Player_00789490->clump)->rootFrame->local.m[3];
        start = {position[0], position[1], position[2], position[3]};
        start.y = (float)(start.y + 2.0);
    }
    Vec4 end = {start.x, (float)(start.y + 100.0), start.z, start.w};

    ColLine_t line;
    ColLine_t_ColLine_t_00415CF0(&line, &start, &end);
    if (ColLine_t_TestWorld_004D5630(&line)) {
        g_UnderCoverAmount_007960CC = 1.0f;
        g_UnderCover_0079617A = 1;
        g_UnderCover_00796057 = 1;
    } else {
        g_UnderCover_0079617A = 0;
        g_UnderCoverAmount_007960CC = 0.0f;
        g_UnderCover_00796057 = 0;
    }
}

// ---- Light cones ----------------------------------------------------------------------------------

// Draws untextured triangles, three vertices each. With useGrey every colour channel, alpha too,
// is grey instead of the vertices' own colours.
// @fn 0x005F9830 void(s0,s1,s2:b,s3)
extern "C" void LightCone_t_RenderTriangles_005F9830(const ConeVertex* vertices, int32_t numTriangles, bool useGrey,
                                                    int32_t grey)
{
    CIm_t_BeginTriangles3D_00609AF0(nullptr, nullptr, 0);
    for (int32_t i = 0; i < numTriangles; i++) {
        const ConeVertex* v = &vertices[i * 3];
        int32_t channels[3][4];
        for (int32_t corner = 0; corner < 3; corner++) {
            uint32_t colour = v[corner].colour;
            channels[corner][0] = useGrey ? grey : (int32_t)(colour >> 16 & 0xFF);
            channels[corner][1] = useGrey ? grey : (int32_t)(colour >> 8 & 0xFF);
            channels[corner][2] = useGrey ? grey : (int32_t)(colour & 0xFF);
            channels[corner][3] = useGrey ? grey : (int32_t)(colour >> 24);
        }
        CIm_t_DrawTriangle3D_00608F20(v[0].x, v[0].y, v[0].z, v[1].x, v[1].y, v[1].z, v[2].x, v[2].y, v[2].z,
                                      v[0].u, v[0].v, v[1].u, v[1].v, v[2].u, v[2].v,
                                      channels[0][0], channels[0][1], channels[0][2], channels[0][3],
                                      channels[1][0], channels[1][1], channels[1][2], channels[1][3],
                                      channels[2][0], channels[2][1], channels[2][2], channels[2][3]);
    }
    CIm_t_Flush3D_00608AD0();
}

static int32_t BucketSize(const LightConeBucket* bucket)
{
    return bucket->begin ? (int32_t)(bucket->end - bucket->begin) : 0;
}

// Deletes every light cone and empties the map and the list of cone settings.
// @fn 0x005FC3D0 void()
extern "C" void DeleteLightCones_005FC3D0()
{
    LightConeIterator it = {g_LightCones_00796F90, 0, 0};
    StringHashMap_t_First_005F9030(&it);
    while (it.buckets && it.bucket < NUM_LIGHT_CONE_BUCKETS) {
        LightConeBucket* bucket = &it.buckets[it.bucket];
        int32_t item = it.item;
        if (item >= BucketSize(bucket)) {
            break;
        }
        if (!bucket->begin || (uint32_t)item >= (uint32_t)(bucket->end - bucket->begin)) {
            _invalid_parameter_noinfo_00618954();
        }
        LightCone_t* cone = bucket->begin[item].cone;
        if (cone) {
            LightCone_t_Dtor_005FC3A0(cone);
            Mem_Free_00580EF0(cone);
        }
        StringHashMap_t_Next_005F9D40(&it);
    }
    StringHashMap_t_ClearBuckets_0053A600(g_LightCones_00796F90);

    // configs.erase(configs.begin(), configs.end()), with the library's iterator checks
    ConeConfigVector* configs = &g_LightConeConfigs_00797090;
    ConeConfigIterator last = {configs, configs->end};
    if (configs->begin > configs->end) {
        _invalid_parameter_noinfo_00618954();
    }
    ConeConfigIterator first = {configs, configs->begin};
    if (configs->begin > configs->end) {
        _invalid_parameter_noinfo_00618954();
    }
    ConeConfigIterator result;
    vector_t_EraseConeConfigs_005FBAE0(configs, &result, first, last);

    // Swapping with an empty vector gives the memory back too.
    LightConeConfig_t* begin = configs->begin;
    LightConeConfig_t* end = configs->end;
    configs->begin = nullptr;
    configs->end = nullptr;
    configs->capacityEnd = nullptr;
    if (begin) {
        for (LightConeConfig_t* config = begin; config != end; config++) {
            String_t_Dtor_005FDB40(&config->name);
        }
        Mem_Free_00580EF0(begin);
    }
}

// ---- Fx manager -----------------------------------------------------------------------------------

// Runs at exit: the destructor of the Fx manager, which frees its 36 memory pools, last one first.
// @fn 0x00636A70 void()
extern "C" void StaticDtorFxManager_00636A70()
{
    FxMemoryPool_t* pools = g_FxManager_0076BF38.pools;
    for (int32_t i = 35; i >= 11; i--) {
        FxMemoryPool_t_FreeWithVirtualDtor_0057A6C0(&pools[i]);
    }
    FxMemoryPool_t_FreeWithHeader_0057AB80(&pools[10]);
    FxMemoryPool_t_FreeWithVirtualDtor_0057A6C0(&pools[9]);
    FxMemoryPool_t_FreeSystemBPs_0057AAC0(&pools[8]);
    for (int32_t i = 7; i >= 0; i--) {
        FxMemoryPool_t_FreeRaw_0057A4D0(&pools[i]);
    }
    // Empty destructors of the particle array and of the two lists.
    NullStub_004E1150();
    NullStub_004E1150();
    NullStub_004E1150();
}
