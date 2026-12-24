// Entity type data (models, bounds), the base entity update, character rendering and collision,
// conveyors, doors and lifts.
#include "mh2/types.h"
#include "mh2/call.h"
#include "mh2/crt.h"
#include "mh2/math.h"
#include "mh2/classes/Atomic_t.h"
#include "mh2/classes/Bouquet_t.h"
#include "mh2/classes/CAutoPed.h"
#include "mh2/classes/CCharColData.h"
#include "mh2/classes/CCharacter.h"
#include "mh2/classes/CCharacterPhysics.h"
#include "mh2/classes/CColData.h"
#include "mh2/classes/CCollectable.h"
#include "mh2/classes/CConveyor.h"
#include "mh2/classes/CDoor.h"
#include "mh2/classes/CDoorPhysTypeData.h"
#include "mh2/classes/CDoorPhysics.h"
#include "mh2/classes/CEntity.h"
#include "mh2/classes/CEntityLight.h"
#include "mh2/classes/CInstanceDataWriter_t.h"
#include "mh2/classes/CInstanceData_t.h"
#include "mh2/classes/CLift.h"
#include "mh2/classes/CPed.h"
#include "mh2/classes/CPedBodyAnim_t.h"
#include "mh2/classes/CPedHeadTypeData.h"
#include "mh2/classes/CPedTypeData.h"
#include "mh2/classes/CPointMassPhysics.h"
#include "mh2/classes/CTypeData.h"
#include "mh2/classes/CUseable.h"
#include "mh2/classes/Clump_t.h"
#include "mh2/classes/ColArchetype_t.h"
#include "mh2/classes/ColResult_t.h"
#include "mh2/classes/Frame_t.h"
#include "mh2/classes/Geometry_t.h"
#include "mh2/classes/Light_t.h"
#include "mh2/classes/MaterialList_t.h"
#include "mh2/classes/Material_t.h"
#include "mh2/classes/ModelEntry_t.h"
#include "mh2/classes/ModelList_t.h"
#include "mh2/classes/String_t.h"
#include "mh2/classes/TextureAnimLink_t.h"
#include "mh2/classes/TextureDictionary_t.h"
#include "mh2/classes/Texture_t.h"
#include "mh2/classes/cDMAudio.h"
#include "mh2/classes/neo_CShadowPlane.h"

extern "C" {
extern uint8_t vt_CDoor_00660E7C[];
extern ModelList_t g_ModelList_006ECE38;
extern ModelList_t g_PlayerModels_007575A4;
extern ModelList_t g_LevelModels_007575B4;
extern char g_PlayerModelName_00757560[];
extern Clump_t* g_HeadExplodeBits_00758668[4];
extern int32_t g_GameState_006D3834;  // 1 while playing (?)
extern uint32_t g_GameTimeMs_006ECE6C;
extern int32_t g_ActiveCheats_0076BE40;
extern ColResult_t** g_LineContacts_00705138;
extern uint32_t g_LineContactCount_0070513C;
extern ColResult_t** g_MeshContacts_0070525C;
extern uint32_t g_MeshContactCount_00705260;
extern ColResult_t g_ScratchResultA_00706420;  // the cylinder functions leave their hit here
extern cDMAudio g_DMAudio_00696ED8;

void Vec3_Add_0060D800(Vec4* out, const Vec4* a, const Vec4* b);
void Vec3_Sub_0060D830(Vec4* out, const Vec4* a, const Vec4* b);
void Vec3_Scale_0060D860(Vec4* out, const Vec4* a, float scale);
void Vec3_Negate_0060D8C0(Vec4* out, const Vec4* v);
float Vec3_Dot_0060D8E0(const Vec4* a, const Vec4* b);
float Vec3_LengthSquared_0060DA30(const Vec4* v);
float Vec3_Length_0060DA40(const Vec4* v);
void Vec3_RotateBy_00580390(Vec4* self, const Vec4* v, const Matrix* matrix);
void* Vec4Zero_00414A50(void* self);
void VectorConstructorIterator_004149D0(void* array, uint32_t stride, int32_t count, void* constructor);
void Matrix_SetIdentity_0057E390(Matrix* self);
void Matrix_Assign_0057E6F0(Matrix* self, const Matrix* other);
void* Matrix_t_operatorAssign_004ADEE0(Matrix* self, const Matrix* other);
void* Mem_Alloc_00580ED0(uint32_t size);
void NullStub_004E1150();

String_t* String_t_String_t_005FDA60(String_t* self);
String_t* String_t_String_t_005FDE50(String_t* self, const char* text);
String_t* String_t_AppendCString_005FE000(String_t* self, const char* text);
void String_t_Dtor_005FDB40(String_t* self);

ModelEntry_t* ModelList_t_FindByName_005BC2B0(ModelList_t* self, const char* name);
void LoadModel_004135C0(Clump_t** clump, const char* name);
void Clump_t_ForAllAtomicsNoOpValue_005BBEA0(Clump_t* self, float value);
void Clump_t_ApplyUvAnimList_005BBCD0(Clump_t* self, TextureAnimLink_t* links);
Atomic_t* Clump_t_GetFirstAtomic_005BBFE0(Clump_t* self);
Material_t* MaterialList_t_GetMaterial_005C2E30(MaterialList_t* self, uint32_t index);
Texture_t* TextureDictionary_t_FindTexture_005CA510(TextureDictionary_t* self, const char* name);
Frame_t* FindFrame_005BB600(Clump_t* self, const char* name);
void Frame_t_UpdateIfDirty_005C0880(Frame_t* self);

void PushSetRenderState_00609600(word_t state, word_t value);
word_t PopRenderState_006095B0();
void CEntity_Render_004E5D90(CEntity* self);
void AddTransparentEntity_00402FB6(CEntity* entity);
CCollectable* CCharacter_GetCurrentInventoryItem_00421A6F(CCharacter* self);
int32_t CCollectable_GetType_00526960(CCollectable* self);
void* Bouquet_t_GetItemForEntity_00596C10(Bouquet_t* self, CEntity* entity);
Matrix* CEntity_GetWorldMatrix_00434B3C(CEntity* self);

word_t AiGoal_t_GetType_0046BAC0(CColData* self);
int32_t CPedBodyAnim_t_IsJumping_00402500(CPedBodyAnim_t* self);
void ResetScratchCollisionHit_004F60E0();
int32_t HasLineContacts_004DB030();
void ClearLineContacts_004DAFA0();
int32_t HasAnyContacts_004D0E70();
void CEntity_FilterContact_004E1DE0(CEntity* self, ColResult_t* contact);
int32_t CCharacterPhysics_HandleGroundContact_0058EA80(CCharacterPhysics* self, ColResult_t* contact);
void CCharacter_SetGroundFromCollision_004F7100(CCharacter* self, const ColResult_t* hit);
int32_t CCharColData_CollideCylinders_004D2610(CCharColData* self);
int32_t CColData_UpdateFromMatrix_004D1FE0(CColData* self);
void CColData_SavePreviousPosition_004D2FB0(CColData* self);
int32_t CColData_RestorePreviousPosition_004D3000(CColData* self);
int32_t CEntity_OnPhysicsStuck_004E2020(CEntity* self);
void CEntity_ResolveMeshContacts_004E1F80(CEntity* self, int32_t* hardContacts, int32_t* softContacts);
void CEntity_ResolveSphereContacts_004E2D80(CEntity* self, int32_t* hardContacts, int32_t* softContacts);

void* CInstanceDataWriter_t_CInstanceDataWriter_t_00588CA0(CInstanceDataWriter_t* self, void** cursor);
int32_t CInstanceDataWriter_t_WriteIntParam_005877A0(CInstanceDataWriter_t* self, const char* name, uint32_t value);
int32_t CInstanceDataWriter_t_WriteFloatParam_005877E0(CInstanceDataWriter_t* self, const char* name, float value);
int32_t CInstanceDataWriter_t_WriteBoolParam_00587820(CInstanceDataWriter_t* self, const char* name, bool value);
bool CInstanceData_t_GetBool_00586D50(CInstanceData_t* self, const char* name, bool* value);
bool CInstanceData_t_GetFloat_00586E80(CInstanceData_t* self, const char* name, float* value);
bool CInstanceData_t_GetString_00586F20(CInstanceData_t* self, const char* name, String_t* value);

void CEntity_LoadSettings_004E1A70(CEntity* self, CInstanceData_t* settings);
void CEntity_UpdateBoundingCentre_004E3450(CEntity* self);
void CEntity_UpdateSectorAndGrid_004E8280(CEntity* self);
void CEntity_UpdateAmbientLight_0041CDE6(CEntity* self);
void CEntity_SetDynamic_004E60D0(CEntity* self);
void CEntity_SetRotation_004E35F0(CEntity* self, Vec4* position, const Quat* rotation);
void CEntity_PlaceInWorld_004E8350(CEntity* self, const Matrix* matrix);
word_t CAutoPed_GetCurrentNavNode_0051D480(CAutoPed* self);
void CPointMassPhysics_SetVelocity_0058B470(CPointMassPhysics* self, const Vec4* velocity);

CUseable* CUseable_CUseable_00535980(CUseable* self, word_t instanceData);
int32_t CUseable_CanBeUsed_00534BC0(CUseable* self, CEntity* user, word_t a2);
CPhysicsTypeData* FindPhysicsTypeData_00421D36(const char* name);
bool CDoorPhysics_IsClosed_0052B660(CDoorPhysics* self);
void CDoorPhysics_UpdateSwing_0058EF70(CDoorPhysics* self);
int32_t CDoorPhysics_CheckLimits_0058F0C0(CDoorPhysics* self);
void CDoorPhysics_SetRestMatrix_0058B9D0(CDoorPhysics* self, const Matrix* matrix);
void CDoor_InitCreakAngles_0052B6B0(CDoor* self);
void CDoor_ResetAutoOpen_0052B9E0(CDoor* self);
float CDoor_GetAngle_0052BC70(CDoor* self);
float CDoor_GetPrevAngle_0052BC80(CDoor* self);
void CDoor_SetPrevAngle_0052BC90(CDoor* self, float angle);
float CDoor_GetPhysicsSpeed_0052BCA0(CDoor* self);
word_t cDMAudio_PlayOneShot_004C5400(int32_t entityId, int32_t sound, float a3);
}
// @abi 0x0060D800 void(s0,s1,s2)
// @abi 0x0060D830 void(s0,s1,s2)
// @abi 0x0060D860 void(s0,s1,s2)
// @abi 0x0060D8C0 void(s0,s1)
// @abi 0x0060D8E0 st0(s0,s1)
// @abi 0x0060DA30 st0(s0)
// @abi 0x0060DA40 st0(s0)
// @abi 0x00580390 void(ecx,s0,s1)
// @abi 0x00414A50 eax(ecx)
// @abi 0x004149D0 void(s0,s1,s2,s3)
// @abi 0x0057E390 void(ecx)
// @abi 0x0057E6F0 void(ecx,s0)
// @abi 0x004ADEE0 eax(ecx,s0)
// @abi 0x00580ED0 eax(s0)
// @abi 0x004E1150 void()
// @abi 0x005FDA60 eax(ecx)
// @abi 0x005FDE50 eax(ecx,s0)
// @abi 0x005FE000 eax(ecx,s0)
// @abi 0x005FDB40 void(ecx)
// @abi 0x005BC2B0 eax(ecx,s0)
// @abi 0x004135C0 void(s0,s1)
// @abi 0x005BBEA0 void(ecx,s0)
// @abi 0x005BBCD0 void(ecx,s0)
// @abi 0x005BBFE0 eax(ecx)
// @abi 0x005C2E30 eax(ecx,s0)
// @abi 0x005CA510 eax(ecx,s0)
// @abi 0x005BB600 eax(ecx,s0)
// @abi 0x005C0880 void(ecx)
// @abi 0x00609600 void(s0,s1)
// @abi 0x006095B0 eax()
// @abi 0x004E5D90 void(ecx)
// @abi 0x00402FB6 void(s0)
// @abi 0x00421A6F eax(ecx)
// @abi 0x00526960 eax(ecx)
// @abi 0x00596C10 eax(ecx,s0)
// @abi 0x00434B3C eax(ecx)
// @abi 0x0046BAC0 eax(ecx)
// @abi 0x00402500 eax(ecx)
// @abi 0x004F60E0 void()
// @abi 0x004DB030 eax()
// @abi 0x004DAFA0 void()
// @abi 0x004D0E70 eax()
// @abi 0x004E1DE0 void(ecx,s0)
// @abi 0x0058EA80 eax(ecx,s0)
// @abi 0x004F7100 void(ecx,s0)
// @abi 0x004D2610 eax(ecx)
// @abi 0x004D1FE0 eax(ecx)
// @abi 0x004D2FB0 void(ecx)
// @abi 0x004D3000 eax(ecx)
// @abi 0x004E2020 eax(ecx)
// @abi 0x004E1F80 void(ecx,s0,s1)
// @abi 0x004E2D80 void(ecx,s0,s1)
// @abi 0x00588CA0 eax(ecx,s0)
// @abi 0x005877A0 eax(ecx,s0,s1)
// @abi 0x005877E0 eax(ecx,s0,s1)
// @abi 0x00587820 eax(ecx,s0,s1:b)
// @abi 0x00586D50 al(ecx,s0,s1)
// @abi 0x00586E80 al(ecx,s0,s1)
// @abi 0x00586F20 al(ecx,s0,s1)
// @abi 0x004E1A70 void(ecx,s0)
// @abi 0x004E3450 void(ecx)
// @abi 0x004E8280 void(ecx)
// @abi 0x0041CDE6 void(ecx)
// @abi 0x004E60D0 void(ecx)
// @abi 0x004E35F0 void(ecx,s0,s1)
// @abi 0x004E8350 void(ecx,s0)
// @abi 0x0051D480 eax(ecx)
// @abi 0x0058B470 void(ecx,s0)
// @abi 0x00535980 eax(ecx,s0)
// @abi 0x00534BC0 eax(ecx,s0,s1)
// @abi 0x00421D36 eax(s0)
// @abi 0x0052B660 al(ecx)
// @abi 0x0058EF70 void(ecx)
// @abi 0x0058F0C0 eax(ecx)
// @abi 0x0058B9D0 void(ecx,s0)
// @abi 0x0052B6B0 void(ecx)
// @abi 0x0052B9E0 void(ecx)
// @abi 0x0052BC70 st0(ecx)
// @abi 0x0052BC80 st0(ecx)
// @abi 0x0052BC90 void(ecx,s0)
// @abi 0x0052BCA0 st0(ecx)
// @abi 0x004C5400 eax(s0,s1,s2)

static const uint32_t CLASS_PLAYER = 0x20F;
static const uint32_t ENTITY_LOCKED = 8;            // flags: collides with its mesh, does not move (?)
static const uint32_t PED_HOLDS_DOOR = 0x200;       // autoPedFlags: this ped has just touched the door (?)
static const int32_t HIT_ENTITY = 8;
static const int32_t SHAPE_IGNORED = 0xC;

static inline bool IsClass(uint32_t classFlags, uint32_t mask) { return (classFlags & mask) == mask; }
static inline Frame_t* RootFrame(CEntity* entity) { return ((Clump_t*)entity->clump)->rootFrame; }
static inline Vec4* RowOf(Matrix* matrix, int row) { return (Vec4*)matrix->m[row]; }
static inline float GameSeconds() { return (float)(g_GameTimeMs_006ECE6C / 1000.0); }

// Turns a model's bounding box (maximum corner first, then minimum) into half extents, centre
// and radius. A few collision classes and materials get a box ten times as large.
// @fn 0x004F2950 void(ecx,s0)
extern "C" void CTypeData_SetBounds_004F2950(CTypeData* self, const Vec4* box)
{
    const Vec4* boxMax = &box[0];
    const Vec4* boxMin = &box[1];
    Vec4* halfExtents = &AT(Vec4, self, 0x10C);

    Vec4 size = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Sub_0060D830(&size, boxMax, boxMin);
    Vec4 half = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Scale_0060D860(&half, &size, 0.5f);
    *halfExtents = half;

    Vec4 centre = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Add_0060D800(&centre, boxMin, halfExtents);
    AT(Vec4, self, 0xFC) = centre;

    if (self->collisionMask == 0x1000000 || self->collisionMask == 0x400000 ||
        self->material == 0x20 || self->material == 0x1F || self->material == 0x1E) {
        Vec3_Scale_0060D860(halfExtents, halfExtents, 10.0f);
    }
    self->boundRadius = Vec3_Length_0060DA40(halfExtents);
}

// Finds the type's model (the player's has its own list) and sets the bounds from it.
// @fn 0x004F2A70 void(ecx)
extern "C" void CTypeData_LoadModels_004F2A70(CTypeData* self)
{
    if (self->modelLen <= 0) {
        return;
    }
    const char* modelName = self->model;
    if (!modelName || !*modelName) {
        return;
    }

    ModelEntry_t* entry;
    if (IsClass(self->classId, CLASS_PLAYER)) {
        entry = ModelList_t_FindByName_005BC2B0(&g_PlayerModels_007575A4, g_PlayerModelName_00757560);
    } else {
        entry = ModelList_t_FindByName_005BC2B0(&g_ModelList_006ECE38, modelName);
        if (!entry) {
            entry = ModelList_t_FindByName_005BC2B0(&g_LevelModels_007575B4, modelName);
        }
    }

    if (entry) {
        Vec4 box[2];  // maximum, minimum
        VectorConstructorIterator_004149D0(box, sizeof(Vec4), 2, (void*)&Vec4Zero_00414A50);
        self->clump = entry->clump;
        uint32_t classId = self->classId;
        if (IsClass(classId, 0x1F) || IsClass(classId, CLASS_PLAYER)) {
            box[0] = {1.125f, 2.2f, 1.125f, 0.0f};
            box[1] = {-1.125f, 0.0f, -1.125f, 0.0f};
        } else if (IsClass(classId, 0x1001) || IsClass(classId, 0x3001)) {
            box[0] = {0.5f, 0.5f, 0.5f, 0.0f};
            box[1] = {-0.5f, -0.5f, -0.5f, 0.0f};
        } else {
            box[0] = *(const Vec4*)&entry->bounds[4];
            box[1] = *(const Vec4*)&entry->bounds[0];
        }
        CTypeData_SetBounds_004F2950(self, box);
        Clump_t_ForAllAtomicsNoOpValue_005BBEA0((Clump_t*)self->clump, self->bndSphBoost);
        if (self->textureAnims) {
            Clump_t_ApplyUvAnimList_005BBCD0((Clump_t*)self->clump, self->textureAnims);
        }
    }

    if (!self->clump) {
        char message[152];  // built, then not shown anywhere
        sprintf(message, "Couldn't load model %s.", modelName);
    }
}

// The texture of the first material of a clump's first atomic; null while it is only a name.
static void* FirstTexture(void* clump)
{
    Atomic_t* atomic = Clump_t_GetFirstAtomic_005BBFE0((Clump_t*)clump);
    Material_t* material = MaterialList_t_GetMaterial_005C2E30((MaterialList_t*)atomic->geometry, 0);
    return material->isResolved ? material->texture : nullptr;
}

// Loads the ped's model and low detail model and looks up its alternative skins.
// @fn 0x004F39B0 void(ecx)
extern "C" void CPedTypeData_LoadModels_004F39B0(CPedTypeData* self)
{
    CTypeData* base = (CTypeData*)self;
    CTypeData_LoadModels_004F2A70(base);
    if (!base->clump) {
        const char* name = base->name;
        String_t message;  // built, then not shown anywhere
        String_t_String_t_005FDE50(&message, "Could not find clump for archetype: ");
        String_t_AppendCString_005FE000(&message, name);
        String_t_AppendCString_005FE000(&message,
            "\nThis may be caused by duplicate RECORDs in AllEntitiesTypeData.ini\n"
            "You will need to remove the duplicates and re-export your character and level data.");
        String_t_Dtor_005FDB40(&message);
    }
    if (self->lowLodModelLen != 0 && self->lowLodModel) {
        LoadModel_004135C0(&AT(Clump_t*, self, 0x19C), self->lowLodModel);
    }

    void** skinTextures = &AT(void*, self, 0x13DC);  // the model's own texture, then up to 3 others
    skinTextures[0] = FirstTexture(base->clump);
    for (uint32_t i = 0; i < AT(uint32_t, self, 0x13EC); i++) {
        skinTextures[1 + i] =
            TextureDictionary_t_FindTexture_005CA510(g_LevelModels_007575B4.texDictionary, self->strings_13C4[i].text);
    }
}

// Loads the head's model, the four pieces it explodes into and its alternative skins.
// @fn 0x004F3A80 void(ecx)
extern "C" void CPedHeadTypeData_LoadModels_004F3A80(CPedHeadTypeData* self)
{
    CTypeData_LoadModels_004F2A70(self);
    if (self->explodeable != 0) {
        LoadModel_004135C0(&g_HeadExplodeBits_00758668[0], self->explodeBitModel1);
        LoadModel_004135C0(&g_HeadExplodeBits_00758668[1], self->explodeBitModel2);
        LoadModel_004135C0(&g_HeadExplodeBits_00758668[2], self->explodeBitModel3);
        LoadModel_004135C0(&g_HeadExplodeBits_00758668[3], self->explodeBitModel4);
    }

    self->skinTextures[0] = FirstTexture(self->clump);
    for (uint32_t i = 0; i < self->skinTextureCount; i++) {
        self->skinTextures[1 + i] =
            TextureDictionary_t_FindTexture_005CA510(g_LevelModels_007575B4.texDictionary, self->strings_1B4[i].text);
    }
}

// The light that casts the shadow plane the character is in. UpdateLighting (004F67B0) stores the
// plane at +13C; its class is known only by the offset of its light (?).
static Light_t* ShadowPlaneLight(neo_CShadowPlane* shadowPlane)
{
    return (Light_t*)shadowPlane->light->light;
}

// Draws the item in the character's hand, or puts it on the transparent list when see-through.
static void RenderHeldItem(CEntity* item, bool opaque)
{
    if (opaque) {
        CallThis<void>(VFUNC(item, 0x30), item);  // Render
    } else {
        AddTransparentEntity_00402FB6(item);
    }
}

// Draws the character without the light of the shadow plane it is in, then the item in its hand.
// With cheat 0x20 the player holds a bouquet instead.
// @fn 0x004F6CB0 void(ecx)
extern "C" void CCharacter_Render_004F6CB0(CCharacter* self)
{
    uint32_t savedAffects = 0;
    if (AT(neo_CShadowPlane*, self, 0x13C)) {
        Light_t* light = ShadowPlaneLight(AT(neo_CShadowPlane*, self, 0x13C));
        savedAffects = light->flags & 3;
        light->flags &= ~3u;
    }
    PushSetRenderState_00609600(2, 0);
    CEntity_Render_004E5D90(self);
    PopRenderState_006095B0();
    if (AT(neo_CShadowPlane*, self, 0x13C) && savedAffects != 0) {
        ShadowPlaneLight(AT(neo_CShadowPlane*, self, 0x13C))->flags |= 3;  // sets both bits even if only one was set before
    }

    CCollectable* item = CCharacter_GetCurrentInventoryItem_00421A6F(self);
    if (!item) {
        return;
    }
    bool opaque = AT(uint8_t, self, 0xF8) >= 0x80 && AT(uint8_t, item, 0xF8) >= 0x80;  // low bytes of fadeAlpha

    if (self->classFlags == CLASS_PLAYER && CCollectable_GetType_00526960(item) != 0x10 &&
        g_ActiveCheats_0076BE40 == 0x20) {
        Bouquet_t* bouquet = &AT(Bouquet_t, self, 0x1160);  // CPlayer
        if (bouquet->ready) {
            CEntity* flowers = (CEntity*)Bouquet_t_GetItemForEntity_00596C10(bouquet, item);
            Matrix* itemMatrix = CEntity_GetWorldMatrix_00434B3C(item);
            Matrix_t_operatorAssign_004ADEE0(CEntity_GetWorldMatrix_00434B3C(flowers), itemMatrix);
            AT(Vec4, flowers, 0xD4) = AT(Vec4, self, 0xD4);  // ambient colour
            CallThis<void>(VFUNC(flowers, 0x50), flowers, (int32_t)1);
            flowers->fadeAlpha = AT(uint8_t, self, 0xF8);
            RenderHeldItem(flowers, opaque);
            return;
        }
    }

    item->fadeAlpha = AT(uint8_t, self, 0xF8);
    AT(Vec4, item, 0xD4) = AT(Vec4, self, 0xD4);  // ambient colour
    RenderHeldItem(item, opaque);
}

// Works out what the character stands on: first from the line contacts, then, for a player who
// is not jumping, from the collision cylinders. Returns 0 only when there is no ground and slot
// 0x1D0 reports a problem. Adds 1 to *blocked when the physics rejects the contact (?).
// @fn 0x004F7170 eax(ecx,s0,s1)
extern "C" int32_t CCharacter_ProcessGroundCollision_004F7170(CCharacter* self, int32_t* blocked, int32_t* unused)
{
    bool testCylinders = false;
    if (self->classFlags == CLASS_PLAYER) {
        CColData* colData = (CColData*)self->collisionObject;
        if (colData->disabled == 0 && AiGoal_t_GetType_0046BAC0(colData) == 0 &&
            ((CColData*)self->collisionObject)->instance->cylinders) {
            testCylinders = CPedBodyAnim_t_IsJumping_00402500(((CPed*)self)->m_pBodyAnim) == 0;
        }
    }

    ResetScratchCollisionHit_004F60E0();
    if (HasLineContacts_004DB030()) {
        bool found = true;
        ColResult_t* hit = g_LineContacts_00705138[0];
        CEntity_FilterContact_004E1DE0(self, hit);
        ColResult_t* contact = nullptr;
        if (hit->hitShapeType != SHAPE_IGNORED) {
            contact = g_LineContacts_00705138[0];
        } else if (g_LineContactCount_0070513C > 1) {
            hit = g_LineContacts_00705138[1];
            contact = hit;
        } else {
            found = false;
        }
        if (found) {
            if (CCharacterPhysics_HandleGroundContact_0058EA80((CCharacterPhysics*)self->physics, contact)) {
                *blocked += 1;
            }
            CCharacter_SetGroundFromCollision_004F7100(self, hit);
            if (IsClass(self->classFlags, 7)) {
                CallThis<float>(VFUNC(self, 0x1D4), self);
            }
        }
        ClearLineContacts_004DAFA0();
        if (found) {
            return 1;
        }
    }

    if (testCylinders && CCharColData_CollideCylinders_004D2610((CCharColData*)self->collisionObject)) {
        CCharacterPhysics_HandleGroundContact_0058EA80((CCharacterPhysics*)self->physics, &g_ScratchResultA_00706420);
        CCharacter_SetGroundFromCollision_004F7100(self, &g_ScratchResultA_00706420);
        if (IsClass(self->classFlags, 7)) {
            CallThis<float>(VFUNC(self, 0x1D4), self);
        }
        return 1;
    }
    return CallThis<int32_t>(VFUNC(self, 0x1D0), self) == 0;
}

// Accepts the entity's new position after its collision tests.
static int32_t AcceptMove(CEntity* self)
{
    CallThis<void>(VFUNC(self->physics, 0x28), self->physics);
    CColData_SavePreviousPosition_004D2FB0((CColData*)self->collisionObject);
    self->flags &= ~0x1000u;
    self->stuckCount = 0;
    return 1;
}

// Puts the entity back where it was before the move.
static int32_t RejectMove(CEntity* self)
{
    CallThis<void>(VFUNC(self->physics, 0x2C), self->physics);
    CColData_RestorePreviousPosition_004D3000((CColData*)self->collisionObject);
    return CEntity_OnPhysicsStuck_004E2020(self);
}

// Moves the character by its physics and tests the new position against the world, the ground
// and other entities. Returns the entity's collision result; 1 when there was nothing to do.
// @fn 0x004F72C0 eax(ecx,s0)
extern "C" int32_t CCharacter_ProcessCollision_004F72C0(CCharacter* self, int32_t contacts)
{
    if (g_GameState_006D3834 != 1 || !self->physics || ((CPointMassPhysics*)self->physics)->isAwake == 0) {
        return 1;
    }
    CallThis<void>(VFUNC(self->physics, 0x20), self->physics);
    if (!self->collisionObject || ((CPointMassPhysics*)self->physics)->isAwake == 0) {
        return 1;
    }

    CColData_UpdateFromMatrix_004D1FE0((CColData*)self->collisionObject);
    CallThis<void>(VFUNC(self->collisionObject, 0x4), self->collisionObject, (CEntity*)self, (int32_t)0);
    int32_t bodyOk = CallThis<int32_t>(VFUNC(self, 0x70), self, contacts);
    CallThis<void>(VFUNC(self->collisionObject, 0x4), self->collisionObject, (CEntity*)self, (int32_t)1);
    int32_t groundOk = CCharacter_ProcessGroundCollision_004F7170(self, &contacts, &contacts);

    int32_t result = bodyOk & groundOk;
    if (result != 0) {
        AcceptMove(self);
        return result;
    }
    return RejectMove(self);
}

// Writes the settings all entities share and returns the number of bytes written.
// @fn 0x004E1B80 eax(ecx,s0)
extern "C" int32_t CEntity_SaveSettings_004E1B80(CEntity* self, void** cursor)
{
    float health = self->health;
    if (!(health > 0.0f)) {
        health = 0.0f;
    }
    CInstanceDataWriter_t writer;
    CInstanceDataWriter_t_CInstanceDataWriter_t_00588CA0(&writer, cursor);
    uint32_t percent = (uint32_t)(int64_t)(health * 100.0 + 0.5);
    int32_t bytes = CInstanceDataWriter_t_WriteIntParam_005877A0(&writer, "HP%_", percent | 0x80000000u);
    bytes += CInstanceDataWriter_t_WriteFloatParam_005877E0(&writer, "LOD", self->lodDistance);
    bytes += CInstanceDataWriter_t_WriteFloatParam_005877E0(&writer, "LODNear", self->lodNearDistance);
    bool notClimbable = (self->flags & 0x80000) != 0;
    bytes += CInstanceDataWriter_t_WriteBoolParam_00587820(&writer, "Not Climbable", notClimbable);
    NullStub_004E1150();  // the writer's empty destructor
    return bytes;
}

// The per-frame work every entity shares: bounds, speed, sector and light, and what happens to
// things that fall out of the world.
// @fn 0x004E8890 void(ecx)
extern "C" void CEntity_Update_004E8890(CEntity* self)
{
    if (self->flags & 0x800) {
        return;
    }
    CEntity_UpdateBoundingCentre_004E3450(self);

    float& speed = AT(float, self, 0xCC);
    if (self->physics) {
        if (CallThis<int32_t>(VFUNC(self->physics, 0x40), self->physics) && !IsClass(self->classFlags, 0x1001)) {
            CallThis<void>(VFUNC(self, 0x4C), self);  // come to rest
        }
        if (!(self->flags & ENTITY_LOCKED)) {
            speed = Vec3_Length_0060DA40((const Vec4*)((CPointMassPhysics*)self->physics)->velocity);
        }
    }

    if (speed > 0.05000000074505806 || (self->physics && ((CPointMassPhysics*)self->physics)->isAwake != 0)) {
        if (!(self->flags & ENTITY_LOCKED)) {
            CEntity_UpdateSectorAndGrid_004E8280(self);
        }
        if (!IsClass(self->classFlags, 0x1001) && !IsClass(self->classFlags, 3)) {
            CEntity_UpdateAmbientLight_0041CDE6(self);
        }
    }

    if (!(RootFrame(self)->local.m[3][1] < -200.0f)) {
        return;
    }
    // Fell out of the world.
    if (IsClass(self->classFlags, CLASS_PLAYER)) {
        word_t node = CAutoPed_GetCurrentNavNode_0051D480((CAutoPed*)self);
        CallThis<void>(VFUNC(self, 0x3C), self, node, (int32_t)1);  // SetPosition
    } else if (IsClass(self->classFlags, 7)) {
        if (IsClass(self->classFlags, 0xF)) {
            ((CAutoPed*)self)->lastAttacker = nullptr;
        }
        CallThis<void>(VFUNC(self, 0x58), self, (int32_t)0);  // Die
        RootFrame(self)->local.m[3][1] = -199.0f;
        CallThis<void>(VFUNC(self->physics, 0x44), self->physics);
        CallThis<void>(VFUNC(self->physics, 0x38), self->physics);
    } else {
        CallThis<void>(VFUNC(self, 0x58), self, (int32_t)0);
    }
}

// Pushes an entity that rests on the belt along the belt's direction.
// @fn 0x0052B4D0 void(ecx,s0,s1)
extern "C" void CConveyor_OnContact_0052B4D0(CConveyor* self, const ColResult_t* contact, CEntity* other)
{
    if (!other || !other->physics) {
        return;
    }
    Vec4 up = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec4 yAxis = {0.0f, 1.0f, 0.0f, 0.0f};
    Vec3_RotateBy_00580390(&up, &yAxis, &RootFrame(self)->local);

    Vec4 normal = AT(const Vec4, contact, 0x10);
    CEntity* hitEntity = contact->hitKind == HIT_ENTITY ? contact->entity : nullptr;
    if (hitEntity == self) {
        Vec4 negated = {0.0f, 0.0f, 0.0f, 0.0f};
        Vec3_Negate_0060D8C0(&negated, &normal);
        normal = negated;
    }
    if (!(Vec3_Dot_0060D8E0(&normal, &up) < -0.949999988079071)) {
        return;
    }

    Vec4 velocity = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec4 localVelocity = {self->speed, 0.0f, 0.0f, 0.0f};
    Vec3_RotateBy_00580390(&velocity, &localVelocity, &RootFrame(self)->local);
    CEntity_SetDynamic_004E60D0(other);
    if (IsClass(other->classFlags, 3)) {
        AT(Vec4, other->entityAnim, 0x14) = velocity;
    } else {
        CPointMassPhysics_SetVelocity_0058B470((CPointMassPhysics*)other->physics, &velocity);
    }
}

// Reads the door's level settings. "Lockable" is read and then cleared, so it never takes effect.
// @fn 0x0052B760 void(ecx,s0)
extern "C" void CDoor_LoadSettings_0052B760(CDoor* self, CInstanceData_t* settings)
{
    CEntity_LoadSettings_004E1A70(self, settings);
    CInstanceData_t_GetBool_00586D50(settings, "Locked", &self->lockWhenClosed);
    CInstanceData_t_GetBool_00586D50(settings, "Lockable", &self->lockable);

    float angle = 0.0f;
    self->lockable = false;
    CInstanceData_t_GetFloat_00586E80(settings, "MaxOpenAngleIn", &angle);
    if (angle != 0.0f) {
        self->maxOpenAngleIn = angle;
    }
    angle = 0.0f;
    CInstanceData_t_GetFloat_00586E80(settings, "MaxOpenAngleOut", &angle);
    if (angle != 0.0f) {
        self->maxOpenAngleOut = angle;
    }
    CInstanceData_t_GetString_00586F20(settings, "AdjacentDoor", &AT(String_t, self, 0x2B4));
}

// Locks the door in place; the caller has checked that it should be locked and is not yet.
static void LockDoor(CDoor* self)
{
    self->flags |= ENTITY_LOCKED;
    if (self->collisionObject) {
        ((CColData*)self->collisionObject)->useBoxTest = 1;
    }
    CallThis<void>(VFUNC(self, 0x4C), self);  // come to rest
    self->lockWhenClosed = false;
}

// Locks the door once it has closed, swings it, and forgets the ped that last touched it after
// a second and a half.
// @fn 0x0052B890 void(ecx)
extern "C" void CDoor_Update_0052B890(CDoor* self)
{
    CEntity_Update_004E8890(self);
    if (self->lockWhenClosed && !(self->flags & ENTITY_LOCKED) &&
        CDoorPhysics_IsClosed_0052B660((CDoorPhysics*)self->physics)) {
        LockDoor(self);
    }
    CDoorPhysics_UpdateSwing_0058EF70((CDoorPhysics*)self->physics);

    CAutoPed* ped = (CAutoPed*)self->lastUser;
    if (ped) {
        // +0x260 is the time the player last touched the door
        if (GameSeconds() < self->lastUserTime + 1.5 && (ped->actState != 0x1B || (ped->flags & 6)) &&
            (float)fabs((float)(self->lastUserTime - AT(float, self, 0x260))) < 1.5f) {
            ped->autoPedFlags |= PED_HOLDS_DOOR;
            return;
        }
        ped->autoPedFlags &= ~PED_HOLDS_DOOR;
    }
    self->lastUser = nullptr;
    self->lastUserTime = 0.0f;
}

// True when the door's mesh touches something, not counting a single ignored contact.
static bool HasMeshContacts()
{
    if (g_MeshContactCount_00705260 == 1) {
        return g_MeshContacts_0070525C[0]->hitShapeType != SHAPE_IGNORED;
    }
    return g_MeshContactCount_00705260 != 0;
}

// Notes who touched the door and either keeps its new position or swings it back.
// @fn 0x0052B9F0 eax(ecx,s0)
extern "C" int32_t CDoor_HandleContacts_0052B9F0(CDoor* self, word_t unused)
{
    int32_t hardContacts = 0;
    int32_t softContacts = 0;
    if (CDoorPhysics_CheckLimits_0058F0C0((CDoorPhysics*)self->physics)) {
        hardContacts++;
    }
    if (hardContacts == 0 && !HasAnyContacts_004D0E70() && !HasMeshContacts()) {
        return AcceptMove(self);
    }

    if (HasMeshContacts()) {
        for (uint32_t i = 0; i < g_MeshContactCount_00705260; i++) {
            ColResult_t* contact = g_MeshContacts_0070525C[i];
            if (contact->hitShapeType == SHAPE_IGNORED) {
                continue;
            }
            if (contact->noResponse != 0) {
                hardContacts++;
                continue;
            }
            if (contact->hitKind == HIT_ENTITY && IsClass(contact->entity->classFlags, 0xF)) {
                if (IsClass(contact->entity->classFlags, CLASS_PLAYER)) {
                    AT(float, self, 0x260) = GameSeconds();
                } else {
                    if (self->lastUser) {
                        ((CAutoPed*)self->lastUser)->autoPedFlags &= ~PED_HOLDS_DOOR;
                    }
                    self->lastUser = contact->hitKind == HIT_ENTITY ? contact->entity : nullptr;
                    self->lastUserTime = GameSeconds();
                }
            }
            softContacts++;
        }
    }
    CEntity_ResolveMeshContacts_004E1F80(self, &hardContacts, &softContacts);
    CEntity_ResolveSphereContacts_004E2D80(self, &hardContacts, &softContacts);
    if (hardContacts == 0 && softContacts == 0) {
        return AcceptMove(self);
    }
    return RejectMove(self);
}

// Plays the creak when a slowly moving door passes one of its creak angles, and arms the move
// sound when the door leaves either end of its swing.
// @fn 0x0052BE20 void(ecx)
extern "C" void CDoor_UpdateCreakSound_0052BE20(CDoor* self)
{
    if (!self->soundsEnabled) {
        return;
    }
    if ((double)self->maxOpenAngleIn - -(double)self->maxOpenAngleOut < 0.6000000238418579) {
        return;  // hardly opens at all
    }
    float angle = CDoor_GetAngle_0052BC70(self);
    float previous = CDoor_GetPrevAngle_0052BC80(self);
    float nearIn = (float)(self->maxOpenAngleIn - 0.30000001192092896);
    float nearOut = (float)(0.30000001192092896 - self->maxOpenAngleOut);
    if ((nearIn < previous && angle < nearIn) || (nearOut > previous && angle > nearOut)) {
        self->moveSoundArmed = true;
    }

    if (CDoor_GetPhysicsSpeed_0052BCA0(self) < 100.0) {
        for (int32_t i = 0; i < self->creakAngleCount; i++) {
            float creak = self->creakAngles[i];
            if (creak < angle && creak > previous) {
                cDMAudio_PlayOneShot_004C5400(self->soundEntityId, 0x21, 0.0f);
            } else if (creak > angle && creak < previous) {
                cDMAudio_PlayOneShot_004C5400(self->soundEntityId, 0x21, 1.0f);
            }
        }
    }
    CDoor_SetPrevAngle_0052BC90(self, angle);
}

// Creates a door; how far it opens comes from its physics type.
// @fn 0x0052BF10 eax(ecx,s0)
extern "C" CDoor* CDoor_CDoor_0052BF10(CDoor* self, word_t instanceData)
{
    const Vec4 zero = {0.0f, 0.0f, 0.0f, 0.0f};
    CUseable_CUseable_00535980(self, instanceData);
    self->vtable = (void**)vt_CDoor_00660E7C;
    self->moveSoundArmed = true;
    self->soundsEnabled = true;
    AT(Vec4, self, 0x220) = zero;
    AT(Vec4, self, 0x230) = zero;
    self->swingState = 2;
    AT(float, self, 0x240) = 1.0f;
    *(Vec4*)self->hotspotPos = zero;
    *(Vec4*)self->hotspotMirror = zero;
    *(Vec4*)self->focusPos = zero;
    String_t_String_t_005FDA60(&AT(String_t, self, 0x2B4));
    self->adjacentDoor = nullptr;
    *(Vec4*)self->pairFocus = zero;

    CPhysicsTypeData* ownPhysics = ((CTypeData*)self->typeData)->physicsTypeData;
    CDoorPhysTypeData* doorPhysics = (CDoorPhysTypeData*)FindPhysicsTypeData_00421D36(ownPhysics->name);
    self->maxOpenAngleIn = doorPhysics->maxOpenAngleIn;
    self->maxOpenAngleOut = doorPhysics->maxOpenAngleOut;
    CDoor_InitCreakAngles_0052B6B0(self);
    self->lastUserTime = 0.0f;
    self->soundBArmed = false;
    AT(float, self, 0x260) = 0.0f;
    self->soundAArmed = false;
    self->lastTouchedBy = nullptr;
    self->lastUser = nullptr;

    Matrix* matrix = (Matrix*)Mem_Alloc_00580ED0(sizeof(Matrix));
    if (matrix) {
        *RowOf(matrix, 0) = zero;
        *RowOf(matrix, 1) = zero;
        *RowOf(matrix, 2) = zero;
        *RowOf(matrix, 3) = {0.0f, 0.0f, 0.0f, 1.0f};
    }
    Matrix_SetIdentity_0057E390(matrix);
    self->initialMatrix = matrix;
    Matrix_SetIdentity_0057E390(matrix);
    self->lockable = false;
    CDoor_ResetAutoOpen_0052B9E0(self);
    return self;
}

// A lockable door can be used while it is closed, from the side the user stands on.
// @fn 0x0052C160 eax(ecx,s0,s1)
extern "C" int32_t CDoor_CanBeUsed_0052C160(CDoor* self, CEntity* user, word_t a2)
{
    if (!self->lockable) {
        return 0;
    }
    CDoorPhysics* physics = (CDoorPhysics*)self->physics;
    if (!(0.01f > (float)fabs(physics->angle)) || !(0.01f > (float)fabs(physics->previousAngle))) {
        return 0;
    }

    Vec4* hotspot = (Vec4*)self->hotspotPos;
    Vec4* mirrored = (Vec4*)self->hotspotMirror;
    Vec4 toHotspot = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Sub_0060D830(&toHotspot, RowOf(&RootFrame(user)->local, 3), hotspot);
    float hotspotDistance = Vec3_LengthSquared_0060DA30(&toHotspot);
    Vec4 toMirrored = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Sub_0060D830(&toMirrored, RowOf(&RootFrame(user)->local, 3), mirrored);

    // +0x278 is the near side's hotspot, +0x27C the far side's
    if (Vec3_LengthSquared_0060DA30(&toMirrored) > hotspotDistance) {
        AT(Vec4*, self, 0x278) = hotspot;
        AT(Vec4*, self, 0x27C) = mirrored;
    } else {
        AT(Vec4*, self, 0x278) = mirrored;
        AT(Vec4*, self, 0x27C) = hotspot;
    }
    return CUseable_CanBeUsed_00534BC0(self, user, a2);
}

// Finds the hotspot's mirror image on the other side of the door, and the point between the two
// that lies in the door's plane.
// @fn 0x0052C290 void(ecx,s0)
extern "C" void CDoor_ComputeMirrorPoints_0052C290(CDoor* self, const Matrix* doorMatrix)
{
    Vec4 normal = *(const Vec4*)doorMatrix->m[2];
    const Vec4* position = CallThis<const Vec4*>(VFUNC(self, 0x84), self);
    const Vec4* hotspot = (const Vec4*)self->hotspotPos;

    Vec4 toDoor = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Sub_0060D830(&toDoor, position, hotspot);
    float distance = Vec3_Dot_0060D8E0(&normal, &toDoor);

    Vec4 offset = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Scale_0060D860(&offset, &normal, distance + distance);
    Vec4 point = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Add_0060D800(&point, hotspot, &offset);
    *(Vec4*)self->hotspotMirror = point;

    offset = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Scale_0060D860(&offset, &normal, distance);
    point = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Add_0060D800(&point, hotspot, &offset);
    *(Vec4*)self->pairFocus = point;
}

// World position of a named frame of the door's model; null if the model has no such frame.
static const Vec4* FramePosition(CDoor* self, const char* name)
{
    Frame_t* frame = FindFrame_005BB600((Clump_t*)self->clump, name);
    if (!frame) {
        return nullptr;
    }
    if (frame->root->dirty) {
        Frame_t_UpdateIfDirty_005C0880(frame);
    }
    return RowOf(&frame->world, 3);
}

// After the door was placed: makes this its closed position, reads the hotspot and focus points
// again and locks it if it has to be locked.
static void OnDoorPlaced(CDoor* self)
{
    CDoorPhysics_SetRestMatrix_0058B9D0((CDoorPhysics*)self->physics, &RootFrame(self)->local);
    const Vec4* hotspot = FramePosition(self, "hotspot");
    if (hotspot) {
        *(Vec4*)self->hotspotPos = *hotspot;
    }
    const Vec4* focus = FramePosition(self, "focus");
    if (focus) {
        *(Vec4*)self->focusPos = *focus;
        *(Vec4*)self->pairFocus = *(Vec4*)self->focusPos;
    }
    if (self->lockWhenClosed && !(self->flags & ENTITY_LOCKED)) {
        LockDoor(self);
    }
    CDoor_ComputeMirrorPoints_0052C290(self, self->initialMatrix);
}

// Moves and turns the door as a whole.
// @fn 0x0052CD70 void(ecx,s0,s1)
extern "C" void CDoor_SetMatrix_0052CD70(CDoor* self, Vec4* position, const Quat* rotation)
{
    CEntity_SetRotation_004E35F0(self, position, rotation);
    Matrix_Assign_0057E6F0(self->initialMatrix, &RootFrame(self)->local);
    OnDoorPlaced(self);
}

// Places the door in the level.
// @fn 0x0052CEE0 void(ecx,s0)
extern "C" void CDoor_Spawn_0052CEE0(CDoor* self, const Matrix* matrix)
{
    CEntity_PlaceInWorld_004E8350(self, matrix);
    Matrix_Assign_0057E6F0(self->initialMatrix, matrix);
    OnDoorPlaced(self);
}

// Moves the lift up or down at its speed. When it has a target height (baseHeight) it stops
// exactly there.
// @fn 0x0052EDD0 void(ecx)
extern "C" void CLift_Update_0052EDD0(CLift* self)
{
    enum { STOPPED = 0, UP = 1, DOWN = 2 };
    CPointMassPhysics* physics = (CPointMassPhysics*)self->physics;

    if (self->moving != 0 && self->baseHeight == RootFrame(self)->local.m[3][1]) {
        self->state = STOPPED;
        self->moving = 0;
    }

    if (self->state == DOWN || self->state == UP) {
        bool hasTarget = self->moving != 0;
        if (hasTarget && !(self->speed < (float)fabs((float)(self->baseHeight - RootFrame(self)->local.m[3][1])))) {
            // one more step would reach or pass the target
            Vec4 position = *RowOf(&RootFrame(self)->local, 3);
            position.y = self->baseHeight;
            CallThis<void>(VFUNC(self, 0x3C), self, &position, (int32_t)0);  // SetPosition
            self->state = STOPPED;
            self->moving = 0;
        } else {
            Vec4 velocity = {0.0f, self->state == DOWN ? -self->speed : self->speed, 0.0f, 0.0f};
            CPointMassPhysics_SetVelocity_0058B470(physics, &velocity);
            if (hasTarget) {
                CEntity_SetDynamic_004E60D0(self);
            }
        }
    }

    if (self->state == STOPPED) {
        Vec4 velocity = {0.0f, 0.0f, 0.0f, 0.0f};
        CPointMassPhysics_SetVelocity_0058B470((CPointMassPhysics*)self->physics, &velocity);
        CallThis<void>(VFUNC(self, 0x4C), self);  // come to rest
    }
    CEntity_Update_004E8890(self);
}
