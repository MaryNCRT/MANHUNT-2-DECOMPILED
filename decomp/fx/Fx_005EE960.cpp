// Ambient effects: crows and rats, windblown rubbish, particle effects and debris, weather,
// light cones, and the start-up constructors of the corona and fog patch arrays.
#include "mh2/call.h"
#include "mh2/crt.h"
#include "mh2/math.h"
#include "mh2/classes/CAnimBlendAssociation.h"
#include "mh2/classes/CDebris_t.h"
#include "mh2/classes/CEntity.h"
#include "mh2/classes/CFogPatch_t.h"
#include "mh2/classes/CIniFileHandler.h"
#include "mh2/classes/CParticleEffect.h"
#include "mh2/classes/CStreakEffect.h"
#include "mh2/classes/CTrailEffect.h"
#include "mh2/classes/Clump_t.h"
#include "mh2/classes/ColLine_t.h"
#include "mh2/classes/Corona_t.h"
#include "mh2/classes/Crow_t.h"
#include "mh2/classes/FloatRange_t.h"
#include "mh2/classes/FxManager_t.h"
#include "mh2/classes/FxSystem_t.h"
#include "mh2/classes/JitterEffect_t.h"
#include "mh2/classes/LevelSettings_t.h"
#include "mh2/classes/LightCone_t.h"
#include "mh2/classes/PtrHashMap_t.h"
#include "mh2/classes/PtrListNode_t.h"
#include "mh2/classes/PtrList_t.h"
#include "mh2/classes/QueuedCorona_t.h"
#include "mh2/classes/Rat_t.h"
#include "mh2/classes/RubbishSheet_t.h"
#include "mh2/classes/SearchSphere_t.h"
#include "mh2/classes/String_t.h"

struct TextureDictionary_t;

enum { MAX_CROWS = 6, MAX_RATS = 16, NUM_RUBBISH_SHEETS = 32 };
enum { CROW_FLYING_AWAY = 2 };
enum { NUM_LIGHT_CONE_BUCKETS = 16 };

// One entry of the light cone map, and one of its buckets (a vector of entries).
struct LightConeEntry {
    LightCone_t* cone;
    void* key;  // the owning entity (?)
};
struct LightConeBucket {
    uint8_t unk_0[4];
    LightConeEntry* begin;
    LightConeEntry* end;
    LightConeEntry* capacityEnd;
};

// Walks every entry of a hash map, bucket by bucket.
struct LightConeIterator {
    PtrHashMap_t* map;
    int32_t bucket;
    int32_t item;
};

// The static object at 797720: the two models of the bookend execution screens, with their
// animations, and a table of random half turns.
struct BookendModels {
    int32_t unk_0;
    int32_t randomAngles[512];  // degrees, 0 or 180
    int32_t unk_804;
    float unk_808;
    float unk_80C;
    float unk_810;
    uint8_t unk_814;
    Clump_t* clumps[2];
    CAnimBlendAssociation* anims[2];
};
MH2_OFFSET(BookendModels, clumps, 0x818);
MH2_SIZE(BookendModels, 0x828);

extern "C" {
// @abi 0x00580ED0 eax(s0)
void* Mem_Alloc_00580ED0(uint32_t size);
// @abi 0x00580EF0 void(s0)
void Mem_Free_00580EF0(void* memory);
// @abi 0x00401000 eax()
int32_t Random_00401000();
// @abi 0x004149D0 void(s0,s1,s2,s3)
void VectorConstructorIterator_004149D0(void* array, uint32_t stride, uint32_t count, void* constructor);
// @abi 0x00618954 void()
void _invalid_parameter_noinfo_00618954();

// Strings and ini files
// @abi 0x005FDDF0 eax(ecx,s0)
void* String_t_String_t_005FDDF0(String_t* self, int32_t capacity);
// @abi 0x005FDB40 void(ecx)
void String_t_Dtor_005FDB40(String_t* self);
// @abi 0x005FDD40 eax(ecx,s0)
void* String_t_AssignString_005FDD40(String_t* self, const String_t* other);
// @abi 0x005FE050 eax(ecx,s0)
void* String_t_AppendString_005FE050(String_t* self, const String_t* other);
// @abi 0x005FDA80 al(ecx,s0)
bool String_t_Equals_005FDA80(String_t* self, const char* other);
// @abi 0x0053B6D0 void(ecx,s0)
void CIniFileHandler_ReadInt_0053B6D0(CIniFileHandler* self, int32_t* value);
// @abi 0x0053B260 void(ecx,s0)
void CIniFileHandler_ReadFloat_0053B260(CIniFileHandler* self, float* value);

// Pointer lists
// @abi 0x00476DB0 eax(ecx,s0)
int32_t CNavigation_IsNodeInPath_00476DB0(PtrList_t* self, void* data);  // true if the list holds data
// @abi 0x004EBA80 void(ecx,s0)
void LinkedList_t_Remove_004EBA80(PtrList_t* self, PtrListNode_t* node);
// @abi 0x005F4450 void(ecx,s0)
void PtrList_t_RemoveData_005F4450(PtrList_t* self, void* data);
// @abi 0x00556F10 eax(ecx,s0)
PtrListNode_t* PtrList_t_PushFront_00556F10(PtrList_t* self, void* data);

// Models and animations
// @abi 0x005BC140 void(s0)
void Clump_t_Destroy_005BC140(Clump_t* clump);
// @abi 0x004CD580 void(ecx)
void CAnimBlendClumpData_t_UnlinkAll_004CD580(void* self);
// @abi 0x004AA9E0 void(ecx)
void CAnimBlendAssociation_Unlink_004AA9E0(CAnimBlendAssociation* self);
// @abi 0x007D1270 void(s0)
void QueueAnimDelete_007D1270(CAnimBlendAssociation* anim);
// @abi 0x004AA840 void()
void FlushDeletedAnims_004AA840();

// Collision
// @abi 0x00415CF0 eax(ecx,s0,s1)
ColLine_t* ColLine_t_ColLine_t_00415CF0(ColLine_t* self, const Vec4* start, const Vec4* end);
// @abi 0x0043EA00 eax(ecx,s0,s1)
SearchSphere_t* SearchSphere_t_Constructor_0043EA00(SearchSphere_t* self, const Vec4* centre, float radius);
// @abi 0x004D7D00 eax(s0,s1)
int32_t Line_TestSphere_004D7D00(ColLine_t* line, SearchSphere_t* sphere);

// Vermin
// @abi 0x005EEE50 eax(ecx)
Crow_t* Crow_t_Crow_t_005EEE50(Crow_t* self);
// @abi 0x005EFAE0 void(s0,s1)
void CVermin_t_ShootCrows_005EFAE0(const Vec4* start, const Vec4* end);
// @abi 0x005EED00 void(ecx)
void Rat_t_Kill_005EED00(Rat_t* self);

// Rendering
// @abi 0x005CBF20 eax(s0,s1)
TextureDictionary_t* TextureDictionary_t_Load_005CBF20(const char* path, int32_t a2);
// @abi 0x005CA4C0 void(s0)
void TextureDictionary_t_SetCurrent_005CA4C0(TextureDictionary_t* dictionary);
// @abi 0x0060B790 void(s0,s1)
void GetRenderState_0060B790(int32_t state, void* value);
// @abi 0x0060BFC0 void(s0,s1)
void SetRenderState_0060BFC0(int32_t state, uint32_t value);
// @abi 0x00608AD0 void()
void CIm_t_Flush3D_00608AD0();
// @abi 0x00609AF0 void(s0,s1,s2)
void CIm_t_BeginTriangles3D_00609AF0(void* texture, int32_t a2, int32_t a3);
// @abi 0x00609020 void(s0)
void CIm_t_DrawQuadVertices3D_00609020(void* vertices);

// Effects and debris
// @abi 0x005EAAE0 void(ecx,s0)
void CParticleEffect_Render_005EAAE0(CParticleEffect* self, word_t a1);
// @abi 0x005EC000 void(ecx)
void CParticleEffect_Destructor_005EC000(CParticleEffect* self);
// @abi 0x005EC2D0 void(ecx,s0)
void CParticleEffect_ReadParameter_005EC2D0(CParticleEffect* self, String_t* key);
// @abi 0x005ECA30 void(ecx)
void CParticleEffect_Start_005ECA30(CParticleEffect* self);
// @abi 0x005F54B0 void(ecx)
void CTrailEffect_AllocateTrails_005F54B0(CTrailEffect* self);
// @abi 0x005F3870 eax(s0)
CSpecialEffect* CEffectManager_t_CreateFromTemplate_005F3870(CSpecialEffect* effectTemplate);
// @abi 0x005F3DD0 void(s0)
void CEffectManager_t_LoadEffectFile_005F3DD0(String_t* path);
// @abi 0x0045EC60 eax(ecx)
int32_t cAI_GoalDefinition_t_GetType_0045EC60(void* self);  // shared code: reads the int at 2C
// @abi 0x00417546 eax(ecx)
void* CDebris_t_GetOwner_00417546(CDebris_t* self);
// @abi 0x005ECC40 void(ecx,s0)
void CDebris_t_SetAlpha_005ECC40(CDebris_t* self, float alpha);
// @abi 0x005ECCB0 void(ecx)
void CDebris_t_Destructor_005ECCB0(CDebris_t* self);
// @abi 0x005ECE90 void(ecx)
void CDebris_t_UpdateAttached_005ECE90(CDebris_t* self);
// @abi 0x005EDCC0 void(ecx,s0)
void CDebris_t_Update_005EDCC0(CDebris_t* self, float deltaTime);
// @abi 0x0057B880 void(ecx,s0)
void FxManager_t_DestroyFxSystem_0057B880(FxManager_t* self, FxSystem_t* system);
// @abi 0x005C96E0 eax(ecx,s0)
void* LevelSettings_t_PickRandomFx_005C96E0(LevelSettings_t* self, int32_t kind);
// @abi 0x004DF8C0 st0(ecx)
float FloatRange_t_GetRandom_004DF8C0(const FloatRange_t* self);
// @abi 0x005E6790 void(ecx)
void CFogPatch_t_CFogPatch_t_005E6790(CFogPatch_t* self);

// Light cones
// @abi 0x005F9030 void(ecx)
void StringHashMap_t_First_005F9030(LightConeIterator* self);
// @abi 0x005F9D40 al(ecx)
bool StringHashMap_t_Next_005F9D40(LightConeIterator* self);
// @abi 0x005FB950 eax(ecx,s0)
LightConeEntry* PtrHashMap_t_Find_005FB950(PtrHashMap_t* self, void* const* key);
// @abi 0x005FC010 void(ecx,s0)
void PtrHashMap_t_Erase_005FC010(PtrHashMap_t* self, void* const* key);
// @abi 0x005FAB30 void(ecx)
void LightCone_t_Update_005FAB30(LightCone_t* self);
// @abi 0x005FAFA0 void(ecx)
void LightCone_t_Render_005FAFA0(LightCone_t* self);

// Empty destructors registered with atexit
// @abi 0x00637340 void()
void StaticDtorBookendModels_00637340();
// @abi 0x006365E0 void()
void StaticDtorQueuedCoronas_006365E0();
// @abi 0x00637170 void()
void StaticDtorFogPatches_00637170();
// @abi 0x00637180 void()
void StaticDtorCoronas_00637180();

extern uint8_t vt_CTrailEffect_0066CDBC[];

extern int32_t g_MaxCrows_007942A8;
extern int32_t g_NumRats_007942AC;
extern uint8_t g_CrowWasShot_007942B0;
extern uint8_t g_RatWasKilled_007942B1;
extern uint8_t g_RatsHaveBody_007942B2;  // set by the rat update
extern int32_t g_MaxRats_007942B4;
extern int32_t g_NumCrows_007942B8;
extern Crow_t* g_Crows_007942BC;  // new[]: the count is stored in front
extern Rat_t g_Rats_007942F0[MAX_RATS];

// Rubbish sheets: three doubly linked lists (free, at rest, moving), each with a head and a tail node of its own.
extern RubbishSheet_t g_FreeSheetsHead_00795380;
extern uint8_t g_FrontendFlagBefore_007953D4;
extern uint8_t g_RubbishHidden_007953D5;
extern RubbishSheet_t g_RubbishSheets_007953D8[NUM_RUBBISH_SHEETS];
extern RubbishSheet_t g_RestingSheetsTail_00795E58;
extern int32_t g_RubbishAlpha_00795EAC;
extern RubbishSheet_t g_MovingSheetsTail_00795EB0;
extern RubbishSheet_t g_MovingSheetsHead_00795F08;
extern RubbishSheet_t g_RestingSheetsHead_00795F60;
extern RubbishSheet_t g_FreeSheetsTail_00795FB8;

extern TextureDictionary_t* g_EffectTextures_0079600C;
extern PtrList_t g_CreatedEffects_00796010;
extern PtrList_t g_StartedEffects_00796020;
extern PtrList_t g_EffectTemplates_00796030;
extern PtrList_t g_Debris_00796040;
extern String_t g_GlobalDataFolder_0075961C;
extern String_t g_EffectFileName_00759644;
extern String_t g_EffectTexturePath_007597A4;
extern CIniFileHandler g_IniFileHandler_006ECD10;

extern FxManager_t g_FxManager_0076BF38;
extern FxSystem_t* g_RainFx_00796264;
extern LevelSettings_t g_LevelSettings_00789510;
extern float g_FrameTime_006ECE68;
extern PtrHashMap_t g_LightCones_00796F90;

extern String_t g_BookendExecutionNamesA_007976D8[2];
extern String_t g_BookendExecutionNamesB_007976E8[2];
extern Vec4 g_BookendExecutionVectors_007976F8[2];
extern String_t g_ExecutionRampTexture_00797718;
extern BookendModels g_BookendModels_00797720;
extern uint32_t g_BookendModelsInit_00797F48;  // bit 0: constructed
extern Vec4 g_ZeroVector_0076CAC0;

extern QueuedCorona_t g_QueuedCoronas_0075B938[32];
extern CFogPatch_t g_FogPatches_00790148[32];
extern Corona_t g_Coronas_00791D00[96];
}

// ---------------------------------------------------------------------------------------------
// Crows and rats

// Sends the crow off in a random direction, rising.
// @fn 0x005EE960 void(ecx)
extern "C" void Crow_t_FlyAway_005EE960(Crow_t* self)
{
    int32_t randomZ = (Random_00401000() & 0xFF) - 128;
    int32_t randomX = (Random_00401000() & 0xFF) - 128;
    self->velocity[0] = (float)(randomX * (double)0.03f);
    self->velocity[1] = 1.0f;
    self->velocity[2] = (float)(randomZ * (double)0.03f);
    self->velocity[3] = 0.0f;
    self->state = CROW_FLYING_AWAY;
}

// Limits how many rats may be alive at once (never more than the array holds).
// @fn 0x005EE9D0 void(s0)
extern "C" void CVermin_t_SetMaxRats_005EE9D0(int32_t maxRats)
{
    g_MaxRats_007942B4 = maxRats;
    if (maxRats >= MAX_RATS) {
        g_MaxRats_007942B4 = MAX_RATS;
    }
}

// Destroys the crows' models and the crow array itself.
// @fn 0x005EFA70 void()
extern "C" void CVermin_t_DestroyCrows_005EFA70()
{
    for (int32_t i = 0; i < MAX_CROWS; i++) {
        if (g_Crows_007942BC[i].active) {
            g_Crows_007942BC[i].active = 0;
        }
        if (g_Crows_007942BC[i].clump) {
            Clump_t_Destroy_005BC140((Clump_t*)g_Crows_007942BC[i].clump);
            g_Crows_007942BC[i].clump = nullptr;
        }
    }
    if (g_Crows_007942BC) {
        Mem_Free_00580EF0((int32_t*)g_Crows_007942BC - 1);
    }
    g_NumCrows_007942B8 = 0;
    g_Crows_007942BC = nullptr;
}

// Removes all crows and rats.
// @fn 0x005F0020 void()
extern "C" void CVermin_t_Shutdown_005F0020()
{
    CVermin_t_DestroyCrows_005EFA70();
    for (int32_t i = 0; i < MAX_RATS; i++) {
        Rat_t* rat = &g_Rats_007942F0[i];
        if (rat->active) {
            rat->active = 0;
        }
        if (rat->clump) {
            Clump_t_Destroy_005BC140((Clump_t*)rat->clump);
            rat->clump = nullptr;
        }
    }
    g_NumRats_007942AC = 0;
}

// A shot was fired from start to end: kills every crow and rat it passes within 0.5 units of.
// @fn 0x005F0070 void(s0,s1)
extern "C" void CVermin_t_ShootAlongLine_005F0070(const Vec4* start, const Vec4* end)
{
    ColLine_t line;
    ColLine_t_ColLine_t_00415CF0(&line, start, end);
    CVermin_t_ShootCrows_005EFAE0(start, end);
    for (int32_t i = 0; i < MAX_RATS; i++) {
        Rat_t* rat = &g_Rats_007942F0[i];
        if (rat->active) {
            SearchSphere_t sphere;
            SearchSphere_t_Constructor_0043EA00(&sphere, (const Vec4*)rat->position, 0.5f);
            if (Line_TestSphere_004D7D00(&line, &sphere)) {
                Rat_t_Kill_005EED00(rat);
            }
        }
    }
}

// Allocates the six crows, all inactive.
// @fn 0x005F00E0 void()
extern "C" void CVermin_t_AllocateCrows_005F00E0()
{
    int32_t* block = (int32_t*)Mem_Alloc_00580ED0(sizeof(int32_t) + MAX_CROWS * sizeof(Crow_t));
    if (block) {
        Crow_t* crows = (Crow_t*)(block + 1);
        *block = MAX_CROWS;
        VectorConstructorIterator_004149D0(crows, sizeof(Crow_t), MAX_CROWS, (void*)Crow_t_Crow_t_005EEE50);
        g_Crows_007942BC = crows;
    } else {
        g_Crows_007942BC = nullptr;  // the loop below then writes through null, as in the original
    }
    for (int32_t i = 0; i < MAX_CROWS; i++) {
        Crow_t* crow = &g_Crows_007942BC[i];
        crow->clump = nullptr;
        crow->heading = 0.0f;
        AT(int32_t, crow, 0x38) = 0;
        AT(int32_t, (&AT(uint8_t, crow, 0x38)), 4) = 0;
        AT(int32_t, (&AT(uint8_t, crow, 0x38)), 8) = 0;
        crow->state = 0;
        crow->active = 0;
    }
    g_NumCrows_007942B8 = 0;
    g_CrowWasShot_007942B0 = 0;
    g_MaxCrows_007942A8 = MAX_CROWS;
}

// Prepares the crows and rats for a level.
// @fn 0x005F0EA0 void()
extern "C" void CVermin_t_Init_005F0EA0()
{
    CVermin_t_AllocateCrows_005F00E0();
    for (int32_t i = 0; i < MAX_RATS; i++) {
        g_Rats_007942F0[i].active = 0;
        g_Rats_007942F0[i].clump = nullptr;
    }
    g_NumRats_007942AC = 0;
    g_MaxRats_007942B4 = MAX_RATS;
    g_RatWasKilled_007942B1 = 0;
    g_RatsHaveBody_007942B2 = 0;
}

// ---------------------------------------------------------------------------------------------
// Rubbish blowing about

// Refreshes the sine and cosine kept beside the sheet's heading.
// @fn 0x005F1E60 void(ecx)
extern "C" void CRubbish_t_UpdateSinCos_005F1E60(RubbishSheet_t* self)
{
    self->sinHeading = (float)sin(AT(float, self, 0x3C));
    self->cosHeading = (float)cos(AT(float, self, 0x3C));
}

// Puts all 32 sheets in the free list and empties the resting and moving lists.
// @fn 0x005F1E90 void()
extern "C" void CRubbish_t_Init_005F1E90()
{
    RubbishSheet_t* sheets = g_RubbishSheets_007953D8;
    for (int32_t i = 0; i < NUM_RUBBISH_SHEETS; i++) {
        sheets[i].state = 0;
        sheets[i].next = i < NUM_RUBBISH_SHEETS - 1 ? &sheets[i + 1] : &g_FreeSheetsTail_00795FB8;
        sheets[i].prev = i > 0 ? &sheets[i - 1] : &g_FreeSheetsHead_00795380;
    }
    g_FreeSheetsHead_00795380.next = &sheets[0];
    g_FreeSheetsHead_00795380.prev = nullptr;
    g_FreeSheetsTail_00795FB8.next = nullptr;
    g_FreeSheetsTail_00795FB8.prev = &sheets[NUM_RUBBISH_SHEETS - 1];

    g_RestingSheetsHead_00795F60.next = &g_RestingSheetsTail_00795E58;
    g_RestingSheetsHead_00795F60.prev = nullptr;
    g_RestingSheetsTail_00795E58.next = nullptr;
    g_RestingSheetsTail_00795E58.prev = &g_RestingSheetsHead_00795F60;

    g_MovingSheetsHead_00795F08.next = &g_MovingSheetsTail_00795EB0;
    g_MovingSheetsHead_00795F08.prev = nullptr;
    g_MovingSheetsTail_00795EB0.next = nullptr;
    g_MovingSheetsTail_00795EB0.prev = &g_MovingSheetsHead_00795F08;

    g_RubbishHidden_007953D5 = 0;
    g_RubbishAlpha_00795EAC = 255;
    g_FrontendFlagBefore_007953D4 = 0;
}

// ---------------------------------------------------------------------------------------------
// Effect manager

// Deleting destructor (flags bit 0: also free the memory).
// @fn 0x005F37F0 eax(ecx,s0:b)
extern "C" void* CParticleEffect_DeletingDtor_005F37F0(CParticleEffect* self, uint8_t flags)
{
    CParticleEffect_Destructor_005EC000(self);
    if (flags & 1) {
        Mem_Free_00580EF0(self);
    }
    return self;
}

// Steps a list's own cursor: returns the data under it and moves on, or null at the end.
static void* NextInList(PtrList_t* list)
{
    PtrListNode_t* node = list->cursor;
    if (!node) {
        return nullptr;
    }
    void* data = node->data;
    list->cursor = node->next;
    return data;
}

// Finds an effect template by name; null if there is none.
// @fn 0x0043094C eax(s0)
extern "C" CSpecialEffect* CEffectManager_t_FindTemplate_0043094C(const char* name)
{
    PtrList_t* templates = &g_EffectTemplates_00796030;
    templates->cursor = templates->head;
    CSpecialEffect* effect;
    while ((effect = (CSpecialEffect*)NextInList(templates)) != nullptr) {
        if (String_t_Equals_005FDA80(&effect->name, name)) {
            return effect;
        }
    }
    return nullptr;
}

// Loads the effect textures and the file with the effect templates.
// @fn 0x005F3F30 void()
extern "C" void CEffectManager_t_Init_005F3F30()
{
    String_t path;
    String_t unused;
    String_t_String_t_005FDDF0(&path, 64);
    String_t_String_t_005FDDF0(&unused, 64);
    g_EffectTextures_0079600C = TextureDictionary_t_Load_005CBF20(g_EffectTexturePath_007597A4.text, 0);
    TextureDictionary_t_SetCurrent_005CA4C0(g_EffectTextures_0079600C);
    String_t_AssignString_005FDD40(&path, &g_GlobalDataFolder_0075961C);
    String_t_AppendString_005FE050(&path, &g_EffectFileName_00759644);
    CEffectManager_t_LoadEffectFile_005F3DD0(&path);
    String_t_Dtor_005FDB40(&unused);
    String_t_Dtor_005FDB40(&path);
}

// Creates an effect from the template of that name; null if the name is unknown.
// @fn 0x005F3FB0 eax(s0)
extern "C" CSpecialEffect* CEffectManager_t_CreateEffect_005F3FB0(const char* name)
{
    CSpecialEffect* effectTemplate = CEffectManager_t_FindTemplate_0043094C(name);
    if (!effectTemplate) {
        return nullptr;
    }
    return CEffectManager_t_CreateFromTemplate_005F3870(effectTemplate);
}

// Deletes all debris of type 10.
// @fn 0x005F3FD0 void()
extern "C" void CEffectManager_t_RemoveLevelDebris_005F3FD0()
{
    PtrListNode_t* node = g_Debris_00796040.head;
    while (node) {
        CDebris_t* debris = (CDebris_t*)node->data;
        if (cAI_GoalDefinition_t_GetType_0045EC60(debris) != 10) {
            node = node->next;
            continue;
        }
        PtrListNode_t* next = node->next;
        LinkedList_t_Remove_004EBA80(&g_Debris_00796040, node);
        if (debris) {
            CDebris_t_Destructor_005ECCB0(debris);
            Mem_Free_00580EF0(debris);
        }
        node = next;
    }
}

// Updates the active debris attached to an entity. While the entity has health left the debris is
// then deleted; otherwise it is made fully opaque.
// @fn 0x005F4030 void(s0,s1)
extern "C" void CEffectManager_t_UpdateDebrisOfOwner_005F4030(CEntity* owner, float deltaTime)
{
    if (g_Debris_00796040.count == 0) {
        return;
    }
    PtrListNode_t* node = g_Debris_00796040.head;
    while (node) {
        CDebris_t* debris = (CDebris_t*)node->data;
        if (CDebris_t_GetOwner_00417546(debris) == owner && debris->active) {
            CDebris_t_Update_005EDCC0(debris, deltaTime);
            CDebris_t_UpdateAttached_005ECE90(debris);
            if (0.0f < owner->health) {
                PtrListNode_t* next = node->next;
                LinkedList_t_Remove_004EBA80(&g_Debris_00796040, node);
                CDebris_t_Destructor_005ECCB0(debris);
                Mem_Free_00580EF0(debris);
                node = next;
                continue;
            }
            CDebris_t_SetAlpha_005ECC40(debris, 1.0f);
        }
        node = node->next;
    }
}

// Deletes all debris attached to an entity (it is about to be destroyed).
// @fn 0x005F40D0 void(s0)
extern "C" void CEffectManager_t_RemoveDebrisOfOwner_005F40D0(void* owner)
{
    if (g_Debris_00796040.count == 0 || !owner) {
        return;
    }
    PtrListNode_t* node = g_Debris_00796040.head;
    while (node) {
        CDebris_t* debris = (CDebris_t*)node->data;
        if (CDebris_t_GetOwner_00417546(debris) != owner) {
            node = node->next;
            continue;
        }
        PtrListNode_t* next = node->next;
        LinkedList_t_Remove_004EBA80(&g_Debris_00796040, node);
        if (debris) {
            CDebris_t_Destructor_005ECCB0(debris);
            Mem_Free_00580EF0(debris);
        }
        node = next;
    }
}

// The effect has started: moves it from the created list to the started list. Returns 1 if added.
// @fn 0x005F44A0 eax(s0)
extern "C" int32_t CEffectManager_t_AddToSecondList_005F44A0(CSpecialEffect* effect)
{
    if (CNavigation_IsNodeInPath_00476DB0(&g_CreatedEffects_00796010, effect)) {
        PtrList_t_RemoveData_005F4450(&g_CreatedEffects_00796010, effect);
    }
    return PtrList_t_PushFront_00556F10(&g_StartedEffects_00796020, effect) != nullptr;
}

// Takes the effect out of both lists and, if asked, deletes it. Returns 0 only for a null effect.
// @fn 0x005F44E0 eax(s0,s1)
extern "C" int32_t CEffectManager_t_DestroyEffect_005F44E0(CSpecialEffect* effect, int32_t deleteIt)
{
    if (!effect) {
        return 0;
    }
    if (CNavigation_IsNodeInPath_00476DB0(&g_CreatedEffects_00796010, effect)) {
        PtrList_t_RemoveData_005F4450(&g_CreatedEffects_00796010, effect);
    }
    PtrList_t_RemoveData_005F4450(&g_StartedEffects_00796020, effect);
    if (deleteIt) {
        CallThis<void>(VFUNC(effect, 0x00), effect, (int32_t)1);  // deleting destructor
    }
    return 1;
}

// ---------------------------------------------------------------------------------------------
// Streak and trail effects

// Draws the streak additively with render state 8 (depth writes (?)) off, then restores it.
// @fn 0x005F4740 void(ecx,s0)
extern "C" void CStreakEffect_Render_005F4740(CStreakEffect* self, word_t a1)
{
    uint8_t savedState;
    self->srcBlend = 5;
    self->destBlend = 2;
    GetRenderState_0060B790(8, &savedState);
    SetRenderState_0060BFC0(8, 0);
    CParticleEffect_Render_005EAAE0(self, a1);
    CIm_t_Flush3D_00608AD0();
    CIm_t_BeginTriangles3D_00609AF0(self->texture, 0, 0);
    SetRenderState_0060BFC0(8, savedState);
}

// Draws the particles, then the quads of their trails.
// @fn 0x005F4C60 void(ecx,s0)
extern "C" void CTrailEffect_Render_005F4C60(CTrailEffect* self, word_t a1)
{
    const uint32_t QUAD_SIZE = 0x60;
    CParticleEffect_Render_005EAAE0(self, a1);
    if (self->numTrails > 0) {
        for (uint32_t i = 0; i < self->numTrailParticles; i++) {
            CIm_t_DrawQuadVertices3D_00609020((uint8_t*)self->trailVertices + i * QUAD_SIZE);
        }
    }
}

// Reads one line of the effect file: the trail's own two keys, then the particle effect's.
// @fn 0x005F4CB0 void(ecx,s0)
extern "C" void CTrailEffect_ReadParameter_005F4CB0(CTrailEffect* self, String_t* key)
{
    if (String_t_Equals_005FDA80(key, "NUM_TRAILS")) {
        CIniFileHandler_ReadInt_0053B6D0(&g_IniFileHandler_006ECD10, (int32_t*)&self->numTrails);
    }
    if (String_t_Equals_005FDA80(key, "STEP_TIME")) {
        CIniFileHandler_ReadFloat_0053B260(&g_IniFileHandler_006ECD10, &self->stepTime);
    }
    CParticleEffect_ReadParameter_005EC2D0(self, key);
}

// Frees the trail particles and their vertices, then destroys the base.
// @fn 0x005F5430 void(ecx)
extern "C" void CTrailEffect_Dtor_005F5430(CTrailEffect* self)
{
    self->vtable = (void**)vt_CTrailEffect_0066CDBC;
    if (self->trailParticles) {
        for (uint32_t i = 0; i < self->numTrailParticles; i++) {
            void* particle = ((void**)self->trailParticles)[i];
            if (particle) {
                Mem_Free_00580EF0(particle);
            }
        }
        Mem_Free_00580EF0(self->trailParticles);
    }
    if (self->trailVertices) {
        Mem_Free_00580EF0(self->trailVertices);
        self->trailVertices = nullptr;
    }
    CParticleEffect_Destructor_005EC000(self);
}

// Deleting destructor (flags bit 0: also free the memory).
// @fn 0x005F5640 eax(ecx,s0:b)
extern "C" void* CTrailEffect_DeletingDtor_005F5640(CTrailEffect* self, uint8_t flags)
{
    CTrailEffect_Dtor_005F5430(self);
    if (flags & 1) {
        Mem_Free_00580EF0(self);
    }
    return self;
}

// Allocates the trails, starts the effect and sets up each particle (virtual 1C).
// @fn 0x005F5660 void(ecx)
extern "C" void CTrailEffect_Start_005F5660(CTrailEffect* self)
{
    CTrailEffect_AllocateTrails_005F54B0(self);
    CParticleEffect_Start_005ECA30(self);
    for (uint32_t i = 0; i < self->numParticles; i++) {
        CallThis<void>(VFUNC(self, 0x1C), self, i);
    }
}

// ---------------------------------------------------------------------------------------------
// Weather

// Destroys the rain effect.
// @fn 0x005F5690 void()
extern "C" void CWeather_t_Shutdown_005F5690()
{
    if (g_RainFx_00796264) {
        FxManager_t_DestroyFxSystem_0057B880(&g_FxManager_0076BF38, g_RainFx_00796264);
        g_RainFx_00796264 = nullptr;
    }
}

// Groups the weather types (numbered as in CWeather_t_ParseType); 0 for an unknown type.
// @fn 0x005F56C0 eax(s0:w)
extern "C" int32_t CWeather_t_GetTypeGroup_005F56C0(int16_t type)
{
    switch (type) {
    case 0:  // cloudy
    case 1:  // windy
    case 6:  // thunder without rain
        return 1;
    case 2:  // rainy
    case 3:  // thunderstorm
        return 2;
    case 4:  // foggy
        return 3;
    case 5:  // clear
        return 4;
    default:
        return 0;
    }
}

// Weather type from its name in the level settings; -1 if unknown.
// @fn 0x005F5BB0 eax(s0)
extern "C" int32_t CWeather_t_ParseType_005F5BB0(String_t* name)
{
    if (String_t_Equals_005FDA80(name, "CLOUDY")) {
        return 0;
    }
    if (String_t_Equals_005FDA80(name, "WINDY")) {
        return 1;
    }
    if (String_t_Equals_005FDA80(name, "RAINY")) {
        return 2;
    }
    if (String_t_Equals_005FDA80(name, "THUNDERSTORM")) {
        return 3;
    }
    if (String_t_Equals_005FDA80(name, "FOGGY")) {
        return 4;
    }
    if (String_t_Equals_005FDA80(name, "CLEAR")) {
        return 5;
    }
    return String_t_Equals_005FDA80(name, "THUNDERNORAIN") ? 6 : -1;
}

// ---------------------------------------------------------------------------------------------
// Jitter effect

// Counts down the timer; when it runs out, picks the next effect record at random and how long
// it lasts.
// @fn 0x005F7EA0 void(ecx)
extern "C" void JitterEffect_t_Update_005F7EA0(JitterEffect_t* self)
{
    float frameTime = g_FrameTime_006ECE68;
    if (!(frameTime > 0.0f)) {
        frameTime = 0.0001f;
    }
    self->timer = self->timer - frameTime;
    if (self->timer < 0.0f) {
        self->effect = LevelSettings_t_PickRandomFx_005C96E0(&g_LevelSettings_00789510, self->kind);
        if (self->effect) {
            self->timer = FloatRange_t_GetRandom_004DF8C0(&AT(FloatRange_t, self->effect, 4));
        } else {
            self->timer = 0.0f;
        }
    }
}

// ---------------------------------------------------------------------------------------------
// Light cones

// The map entry the iterator stands on, or null past the last one.
static LightConeEntry* CurrentLightCone(const LightConeIterator* it)
{
    if (!it->map || it->bucket >= NUM_LIGHT_CONE_BUCKETS) {
        return nullptr;
    }
    const LightConeBucket* bucket = (const LightConeBucket*)it->map + it->bucket;
    int32_t count = bucket->begin ? (int32_t)(bucket->end - bucket->begin) : 0;
    if (it->item >= count) {
        return nullptr;
    }
    if (!bucket->begin || (uint32_t)it->item >= (uint32_t)count) {
        _invalid_parameter_noinfo_00618954();  // checked vector access
    }
    return &bucket->begin[it->item];
}

// Updates every light cone that is switched on.
// @fn 0x005FB660 void()
extern "C" void UpdateLightCones_005FB660()
{
    LightConeIterator it = {&g_LightCones_00796F90, 0, 0};
    StringHashMap_t_First_005F9030(&it);
    while (LightConeEntry* entry = CurrentLightCone(&it)) {
        LightCone_t* cone = entry->cone;
        if (cone->enabled) {
            LightCone_t_Update_005FAB30(cone);
        }
        StringHashMap_t_Next_005F9D40(&it);
    }
}

// Draws every light cone that is switched on.
// @fn 0x005FB6F0 void()
extern "C" void RenderLightCones_005FB6F0()
{
    LightConeIterator it = {&g_LightCones_00796F90, 0, 0};
    StringHashMap_t_First_005F9030(&it);
    while (LightConeEntry* entry = CurrentLightCone(&it)) {
        LightCone_t* cone = entry->cone;
        if (cone->enabled) {
            LightCone_t_Render_005FAFA0(cone);
        }
        StringHashMap_t_Next_005F9D40(&it);
    }
}

// Switches on the light cone of an entity. False if it has none.
// @fn 0x005FB9E0 al(s0)
extern "C" bool EnableLightCone_005FB9E0(void* entity)
{
    LightConeEntry* entry = PtrHashMap_t_Find_005FB950(&g_LightCones_00796F90, &entity);
    if (!entry) {
        return false;
    }
    entry->cone->enabled = 1;
    return true;
}

// Switches off the light cone of an entity. False if it has none.
// @fn 0x005FBA00 al(s0)
extern "C" bool DisableLightCone_005FBA00(void* entity)
{
    LightConeEntry* entry = PtrHashMap_t_Find_005FB950(&g_LightCones_00796F90, &entity);
    if (!entry) {
        return false;
    }
    entry->cone->enabled = 0;
    return true;
}

// Whether the entity has a light cone that is switched on.
// @fn 0x005FBA20 al(s0)
extern "C" uint8_t IsLightConeEnabled_005FBA20(void* entity)
{
    LightConeEntry* entry = PtrHashMap_t_Find_005FB950(&g_LightCones_00796F90, &entity);
    return entry ? entry->cone->enabled : 0;
}

// Destructor: frees the cone's own matrix and takes the cone out of the map.
// @fn 0x005FC3A0 void(ecx)
extern "C" void LightCone_t_Dtor_005FC3A0(LightCone_t* self)
{
    if (self->localMatrix) {
        Mem_Free_00580EF0(self->localMatrix);
    }
    PtrHashMap_t_Erase_005FC010(&g_LightCones_00796F90, &self->entity);
    String_t_Dtor_005FDB40(&AT(String_t, self, 0x5C));
}

// ---------------------------------------------------------------------------------------------
// Bookend models

// Constructor. The clump and animation pointers are not set: the only object is static, so zero.
// @fn 0x005FD760 eax(ecx)
extern "C" BookendModels* BookendModels_Ctor_005FD760(BookendModels* self)
{
    self->unk_808 = 0.0f;
    self->unk_80C = 0.0f;
    self->unk_0 = -1;
    self->unk_810 = 0.0f;
    self->unk_804 = -1;
    self->unk_814 = 0;
    for (int32_t i = 0; i < 512; i++) {
        self->randomAngles[i] = (Random_00401000() & 1) * 180;
    }
    return self;
}

// Frees both models with their animations, and clears the names and vectors they came from.
// @fn 0x005FD7C0 void(ecx)
extern "C" void BookendModels_Unload_005FD7C0(BookendModels* self)
{
    for (int32_t i = 0; i < 2; i++) {
        if (self->anims[i]) {
            CAnimBlendClumpData_t_UnlinkAll_004CD580(self->clumps[i]->extraData);
            self->anims[i]->speed = 0.0f;
            CAnimBlendAssociation_Unlink_004AA9E0(self->anims[i]);
            QueueAnimDelete_007D1270(self->anims[i]);
            self->anims[i] = nullptr;
        }
        if (self->clumps[i]) {
            Clump_t_Destroy_005BC140(self->clumps[i]);
            self->clumps[i] = nullptr;
        }
        String_t_Dtor_005FDB40(&g_BookendExecutionNamesB_007976E8[i]);
        String_t_Dtor_005FDB40(&g_BookendExecutionNamesA_007976D8[i]);
        g_BookendExecutionVectors_007976F8[i] = g_ZeroVector_0076CAC0;
    }
    FlushDeletedAnims_004AA840();
    String_t_Dtor_005FDB40(&g_ExecutionRampTexture_00797718);
}

// The one BookendModels object, constructed on first use.
// @fn 0x005FDA30 eax()
extern "C" BookendModels* GetBookendModels_005FDA30()
{
    if (!(g_BookendModelsInit_00797F48 & 1)) {
        g_BookendModelsInit_00797F48 |= 1;
        BookendModels_Ctor_005FD760(&g_BookendModels_00797720);
        atexit(StaticDtorBookendModels_00637340);
    }
    return &g_BookendModels_00797720;
}

// ---------------------------------------------------------------------------------------------
// Start-up constructors

// Clears the first vector of each queued corona.
// @fn 0x00634270 void()
extern "C" void StaticInitQueuedCoronas_00634270()
{
    for (int32_t i = 0; i < 32; i++) {
        AT(Vec4, &g_QueuedCoronas_0075B938[i], 0) = {0.0f, 0.0f, 0.0f, 0.0f};
    }
    atexit(StaticDtorQueuedCoronas_006365E0);
}

// Constructs the fog patches.
// @fn 0x00635230 void()
extern "C" void StaticInitFogPatches_00635230()
{
    for (int32_t i = 0; i < 32; i++) {
        CFogPatch_t_CFogPatch_t_005E6790(&g_FogPatches_00790148[i]);
    }
    atexit(StaticDtorFogPatches_00637170);
}

// Clears the position of each corona.
// @fn 0x00635270 void()
extern "C" void StaticInitCoronas_00635270()
{
    for (int32_t i = 0; i < 96; i++) {
        AT(Vec4, g_Coronas_00791D00[i].position, 0) = {0.0f, 0.0f, 0.0f, 0.0f};
    }
    atexit(StaticDtorCoronas_00637180);
}
