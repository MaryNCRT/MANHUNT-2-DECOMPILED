// CPed: destructor, collision shapes, death, landing after a fall, the search for a wall to take
// cover at, the ground slope angle, and the world triangles that receive the ped's shadow.
#include "mh2/call.h"
#include "mh2/crt.h"
#include "mh2/math.h"
#include "mh2/types.h"
#include "mh2/classes/CAutoPed.h"
#include "mh2/classes/CCharColData.h"
#include "mh2/classes/CColData.h"
#include "mh2/classes/CPed.h"
#include "mh2/classes/CPedActController.h"
#include "mh2/classes/CPedActGunCoverCombat.h"
#include "mh2/classes/CPedActPeek.h"
#include "mh2/classes/CPedBodyAnim_t.h"
#include "mh2/classes/CPedHead.h"
#include "mh2/classes/CPlayer.h"
#include "mh2/classes/CTypeData.h"
#include "mh2/classes/CUseable.h"
#include "mh2/classes/Clump_t.h"
#include "mh2/classes/ColResult_t.h"
#include "mh2/classes/ColSphere_t.h"
#include "mh2/classes/FixedPool_t.h"
#include "mh2/classes/Frame_t.h"
#include "mh2/classes/HierarchyBone_t.h"
#include "mh2/classes/Hierarchy_t.h"
#include "mh2/classes/SearchSphere_t.h"
#include "mh2/classes/StreamedLevelSector.h"
#include "mh2/classes/StreamedLevelSectorManager.h"

enum { kMaxShadowTriangles = 900 };

// The triangles near a ped that receive its shadow (Vec4Table_F620).
struct ShadowTriangles {
    Vec4 vertices[kMaxShadowTriangles * 3];
    Vec4 planes[kMaxShadowTriangles];
    int16_t materials[kMaxShadowTriangles];
    void* worlds[kMaxShadowTriangles];
    int32_t numVertices;
    int32_t numTriangles;
};
MH2_SIZE(ShadowTriangles, 0xF620);
MH2_OFFSET(ShadowTriangles, planes, 0xA8C0);
MH2_OFFSET(ShadowTriangles, materials, 0xE100);
MH2_OFFSET(ShadowTriangles, numVertices, 0xF618);

extern "C" {
extern uint8_t vt_CPed_0065EBBC[];
extern CPlayer* g_Player_00789490;
extern FixedPool_t g_FramePool_00788BC4;
extern uint8_t g_AiSoundManager_006E4B28[];
extern float g_FallHeightDeadly_00698BFC;  // 8
extern float g_GroundProbeLength_00698C7C;    // 1
extern uint8_t g_MemPhaseFlag_006B324C;
extern ShadowTriangles* g_ShadowTriangles_00758690;
extern int32_t g_MostShadowTriangles_00699340;
extern int32_t g_GameState_006D3834;
extern int32_t g_CutsceneRunning_0078D584;
extern bool g_IsLevelStreamed_00789461;
extern StreamedLevelSectorManager* g_SectorManager_00789464;
extern StreamedLevelSector* g_LevelSector_00789468;  // the only sector when not streaming

// @abi 0x0060D830 void(s0,s1,s2)
void Vec3_Sub_0060D830(void* out, const void* a, const void* b);
// @abi 0x0060D800 void(s0,s1,s2)
void Vec3_Add_0060D800(void* out, const void* a, const void* b);
// @abi 0x0060D8C0 void(s0,s1)
void Vec3_Negate_0060D8C0(void* out, const void* v);
// @abi 0x0060DA40 st0(s0)
float Vec3_Length_0060DA40(const void* v);
// @abi 0x0060DA30 st0(s0)
float Vec3_LengthSquared_0060DA30(const void* v);
// @abi 0x0041A840 void(ecx)
void Vec3Normalise_0041A840(void* self);
// @abi 0x00415CA0 eax(s0,s1,s2)
void* Vec3Sub_00415CA0(void* out, const void* a, const void* b);
// @abi 0x0043E9D0 eax(s0,s1)
void* Vec3Negate_0043E9D0(void* out, const void* v);
// @abi 0x00414C60 eax(ecx,s0)
void* Vec3ScaleAssign_00414C60(void* self, float scale);
// @abi 0x004308D0 eax(s0,s1,s2)
void* VectorAdd_004308D0(void* out, const void* a, const void* b);
// @abi 0x0057F6A0 void(ecx,s0,s1)
void Matrix_Rotate_0057F6A0(Matrix* self, const Vec4* axis, float angle);

// @abi 0x00580ED0 eax(s0)
void* Mem_Alloc_00580ED0(uint32_t size);
// @abi 0x00580EF0 void(s0)
void Mem_Free_00580EF0(void* memory);
// @abi 0x00580E30 eax()
Heap_t* GetHeap_00580E30();
// @abi 0x00580D80 void(ecx,s0)
void Heap_t_Free_00580D80(Heap_t* self, void* memory);
// @abi 0x00580C30 eax(ecx,s0)
void* Heap_t_Alloc_00580C30(Heap_t* self, int32_t size);
// @abi 0x005810C0 al(ecx,s0)
bool FixedPool_t_Free_005810C0(FixedPool_t* self, void* memory);

// @abi 0x0042EAD0 eax(ecx,s0)
CCharColData* CCharColData_Constructor_0042EAD0(CCharColData* self, const Matrix* matrix);
// @abi 0x004E9190 eax(s0)
ColArchetype_t* FindCollisionArchetype_004E9190(const char* name);
// @abi 0x007D8DA0 void(ecx,s0)
void CColData_SetArchetype_007D8DA0(CColData* self, ColArchetype_t* archetype);
// @abi 0x004D0F00 void(ecx)
void CColData_CollideAllEntities_004D0F00(CColData* self);
// @abi 0x004DEB10 eax(ecx)
void* ColResult_t_Constructor_004DEB10(ColResult_t* self);

// @abi 0x005C0750 void(ecx)
void Frame_t_Destruct_005C0750(Frame_t* self);
// @abi 0x005C0820 void(ecx)
void Frame_t_MarkDirty_005C0820(Frame_t* self);
// @abi 0x005BC140 eax(s0)
int32_t Clump_t_Destroy_005BC140(Clump_t* clump);
// @abi 0x004670B0 void(s0:b)
void aAI_EntityInterface_NullStub_ret4_004670B0(uint8_t a1);
// @abi 0x0057D780 void(ecx)
void FxSystem_t_Kill_0057D780(FxSystem_t* self);
// @abi 0x005F40D0 void(s0)
void CEffectManager_t_RemoveDebrisOfOwner_005F40D0(void* owner);

// @abi 0x004E1A40 void(ecx)
void CEntity_RemoveAllDecals_004E1A40(CEntity* self);
// @abi 0x004F62B0 void(ecx)
void CCharacter_Dtor_004F62B0(CCharacter* self);
// @abi 0x004F6350 void(ecx,s0:b)
void CCharacter_Kill_004F6350(CCharacter* self, bool tryEvent55);
// @abi 0x004F6630 void(ecx)
void CCharacter_ReleaseGraphLink_004F6630(CCharacter* self);
// @abi 0x00421A6F eax(ecx)
CCollectable* CCharacter_GetCurrentInventoryItem_00421A6F(CCharacter* self);
// @abi 0x005A7200 void(ecx,s0)
void CPlayer_OnEntityDeleted_005A7200(CPlayer* self, void* entity);
// @abi 0x00533880 eax(ecx,s0)
int32_t CUseable_TryAbortUse_00533880(CUseable* self, int32_t force);
// @abi 0x00533720 void(ecx)
void CUseable_ReleaseUser_00533720(CUseable* self);
// @abi 0x004265E6 void(ecx)
void AiSenses_t_ClearActive_004265E6(void* self);
// @abi 0x0051C4D0 void(ecx)
void CObstacleProbe_t_Destroy_0051C4D0(CObstacleProbe_t* self);

// @abi 0x004F9130 void(ecx,s0)
void CPed_SetCollisionShape_004F9130(CPed* self, int32_t shape);
// @abi 0x004F7B20 void(ecx)
void CPed_RestoreOriginalHead_004F7B20(CPed* self);
// @abi 0x004F8F30 void(ecx)
void CPed_RemoveFromDeadPedList_004F8F30(CPed* self);
// @abi 0x004F8DE0 void(ecx)
void CPed_AddToDeadPedList_004F8DE0(CPed* self);
// @abi 0x004FF260 void(ecx,s0)
void CPed_EndMatrixBlend_004FF260(CPed* self, int32_t blendBack);
// @abi 0x004F95C0 void(ecx,s0,s1)
void CPed_SetPedFlag_004F95C0(CPed* self, uint32_t mask, int32_t on);
// @abi 0x004F8020 void(ecx,s0)
void CPed_TurnBy180_004F8020(CPed* self, int32_t a1);
// @abi 0x004F8F50 void(ecx)
void CPed_ClearTranqEffect_004F8F50(CPed* self);
// Hurts the ped; the first argument is the damage in health points, the second its kind (4 = fall).
// @abi 0x00503330 eax(ecx,s0,s1,s2,s3)
int32_t CPed_ReactToImpact_00503330(CPed* self, uint32_t damage, int32_t kind, const Vec4* direction, const Vec4* position);
// @abi 0x004FFA90 void(ecx)
void CPed_CalcGroundSlope_004FFA90(CPed* self);
// @abi 0x004FF6D0 void(ecx)
void CPed_EndSeparateCollisionMatrix_004FF6D0(CPed* self);
// @abi 0x00505140 void(ecx,s0,s1)
void CPed_EnterWallCover_00505140(CPed* self, int32_t crouched, int32_t otherSide);
// @abi 0x00500DB0 eax(ecx,s0)
int32_t CPed_IsStandingOnEntity_00500DB0(CPed* self, ColResult_t* result);

// @abi 0x007CD3B0 void(ecx)
void CPedBodyAnim_t_DeleteAnims_007CD3B0(CPedBodyAnim_t* self);
// @abi 0x007CE530 void(ecx)
void CPedTorsoAnim_t_DeleteAnims_007CE530(CPedTorsoAnim_t* self);
// @abi 0x007CDA90 void(ecx)
void CPedBodyAnim_t_SetStateGrappleBreakDeath_007CDA90(CPedBodyAnim_t* self);
// @abi 0x0046D780 void(ecx,s0)
void CPedBodyAnim_t_SetStateDie_0046D780(CPedBodyAnim_t* self, int32_t animId);
// @abi 0x0048CB70 void(ecx)
void CPedBodyAnim_t_SetStateDieFromDamage_0048CB70(CPedBodyAnim_t* self);
// @abi 0x0048CE50 void(ecx,s0)
void CPedBodyAnim_t_SetStateFallLaunch_0048CE50(CPedBodyAnim_t* self, int32_t animId);
// @abi 0x0048CF40 void(ecx,s0)
void CPedBodyAnim_t_SetStateFallDie_0048CF40(CPedBodyAnim_t* self, int32_t animId);
// @abi 0x0048BFC0 void(ecx,s0,s1)
void CPedBodyAnim_t_SetAnimForState_0048BFC0(CPedBodyAnim_t* self, int32_t state, int32_t animId);
// @abi 0x0048E970 void(ecx,s0)
void CPedBodyAnim_t_ChangeState_0048E970(CPedBodyAnim_t* self, int32_t toRequested);
// @abi 0x00427261 eax(ecx)
int32_t CPedBodyAnim_t_IsFallenOrDying_00427261(CPedBodyAnim_t* self);
// @abi 0x00402680 eax(ecx)
int32_t CPedBodyAnim_t_IsInState22To26_00402680(CPedBodyAnim_t* self);

// @abi 0x0048D3C0 void(s0)
void cAI_Manager_t_StopEntityPerforming_0048D3C0(CEntity* entity);
// @abi 0x007AF940 void(ecx,s0,s1,s2,s3)
void cAI_SoundManager_t_TriggerSound_007AF940(void* self, int32_t sound, CEntity* source, int32_t tag,
                                              int32_t updatePlayerVolume);
// @abi 0x004C5400 eax(s0,s1,s2)
word_t cDMAudio_PlayOneShot_004C5400(word_t soundEntityId, word_t sound, float volume);
// @abi 0x004CB2A0 eax()
cSpeechManager* cSpeechManager_GetInstance_004CB2A0();
// @abi 0x004CB3A0 void(ecx,s0)
void cSpeechManager_ReleaseChannel_004CB3A0(cSpeechManager* self, word_t channel);

// @abi 0x00474A70 eax(ecx)
CPedActGunCoverCombat* CPedActController_GetGunCoverCombatAct_00474A70(CPedActController* self);
// @abi 0x004770C0 eax(ecx,s0,s1,s2)
int32_t CPedActPeek_IsTargetInView_004770C0(CPedActPeek* self, const Vec4* target, const Vec4* position,
                                            const Vec4* wallDirection);
// @abi 0x00475B80 void(ecx)
void CPedActPeek_Abort_00475B80(CPedActPeek* self);
// @abi 0x004A5E90 void(ecx)
void CPedSpace_UpdateGeometry_004A5E90(CPedSpace* self);

// @abi 0x004B08C0 eax(ecx)
ShadowTriangles* Vec4Table_F620_Construct_004B08C0(ShadowTriangles* self);
// @abi 0x0043EA00 eax(ecx,s0,s1)
SearchSphere_t* SearchSphere_t_Constructor_0043EA00(SearchSphere_t* self, const Vec4* centre, float radius);
// @abi 0x00585060 eax(ecx,s0)
int32_t StreamedLevelSector_IntersectsSphere_00585060(StreamedLevelSector* self, const float* sphere);
// @abi 0x0060EBE0 al(s0,s1,s2,s3,s4)
bool Sphere_ForAllWorldTriangles_0060EBE0(void* world, StreamedLevelSector* sector, ColSphere_t* sphere,
                                          void* callback, void* userData);
// Callback of the function above: adds the triangle to g_ShadowTriangles.
bool GatherShadowTriangle_00509060(ColSphere_t* sphere, void* hit, void* ped);
}

enum : uint32_t {
    // CEntity::classFlags
    kClassPed = 0xF,
    kClassAutoPed = 0x1F,
    kClassPlayer = 0x20F,

    // CEntity::flags
    kEntityDead = 0x2000000,

    // CPed::pedFlags
    kPedFlag4 = 4,
    kPedFalling = 8,
    kPedGrappled = 0x80000,
    kPedDeadAndSettled = 0x4000000,
};

enum : int32_t {
    // CPedBodyAnim_t states
    kBodyDie = 0x0E,
    kBodyFallLaunch = 0x27,
    kBodyFallLand = 0x2A,
    kBodyFallDie = 0x2D,
    kBodyFallDieDamage = 0x2E,
    kBodyWallFirst = 0x31,
    kBodyWallFire = 0x37,
    kBodyDiveUp = 0x42,

    kAnimNone = 0x820,  // keep the state's present animation

    // the ped's bloodPoolMode (+240)
    kBloodPoolNone = 0,
    kBloodPoolAtHead = 1,
    kBloodPoolOther = 2,

    kNoSpeechChannel = -1,
    kHitEntity = 8,  // ColResult_t::hitKind

    // cDMAudio_PlayOneShot
    kSoundBodyFall = 0x13,
    kSoundPlayerDeath = 0x4D,  // (?)

    kDamageFall = 4,
    kNumWallProbes = 5,
    kSectorReady = 4,
};

static inline Frame_t* RootFrame(CEntity* entity) { return ((Clump_t*)entity->clump)->rootFrame; }
static inline const Vec4* Row(CEntity* entity, int32_t row) { return (const Vec4*)RootFrame(entity)->local.m[row]; }
static inline CColData* Collision(CEntity* entity) { return (CColData*)entity->collisionObject; }
static inline bool IsPed(CEntity* entity) { return (entity->classFlags & kClassPed) == kClassPed; }
// Virtual destructor, slot 0; 1 = also free the memory.
static inline void DeleteObject(void* object) { CallThis<void*>(VFUNC(object, 0), object, (int32_t)1); }

// The angle in degrees between the horizontal and the slope through three ground points, the
// middle one being b. Normally the slope from a to c; when that drops more than 0.3 or climbs more
// than 1.2 and b is not roughly halfway up, the flatter of the two halves counts.
// @fn 0x004FF7D0 st0(ecx,s0,s1,s2)
extern "C" float CPed_CalcSlopeAngle_004FF7D0(CPed* self, const Vec3* a, const Vec3* b, const Vec3* c)
{
    (void)self;
    float riseAB = b->y - a->y;
    float riseBC = c->y - b->y;
    float riseAC = c->y - a->y;
    float heightAB = riseAB < 0.0f ? -riseAB : riseAB;
    float heightBC = riseBC < 0.0f ? -riseBC : riseBC;
    float heightAC = riseAC < 0.0f ? -riseAC : riseAC;

    bool useWhole = true;
    if (riseAC < -0.3f || riseAC > 1.2f) {
        float share = heightAB / heightAC;
        useWhole = share >= 0.25f && share <= 0.75f;
    }

    const Vec3* from;
    const Vec3* to;
    float rise;
    if (useWhole) {
        from = a;
        to = c;
        rise = riseAC;
    } else if (heightBC > heightAB) {
        from = a;
        to = b;
        rise = riseAB;
    } else {
        from = b;
        to = c;
        rise = riseBC;
    }

    Vec4 slope = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Sub_0060D830(&slope, to, from);
    float sine = (float)((double)rise / Vec3_Length_0060DA40(&slope));
    float cosineSq = (float)(1.0 - (double)sine * sine);
    float cosine = (float)sqrt(cosineSq);
    float angle = (float)atan2(sine, cosine);
    return (float)((double)angle * 180.0 / 3.1415927410125732);
}

static CCharColData* NewCollisionShape(CPed* self)
{
    CCharColData* shape = (CCharColData*)Mem_Alloc_00580ED0(sizeof(CCharColData));
    return shape ? CCharColData_Constructor_0042EAD0(shape, &RootFrame(self)->local) : nullptr;
}

static void SetShapeArchetype(CPed* self, void** slot, ColArchetype_t* archetype)
{
    CColData_SetArchetype_007D8DA0((CCharColData*)*slot, archetype);
    if (IsPed(self)) {
        ((CCharColData*)*slot)->owner = self;
    }
}

static void CreateShape(CPed* self, void** slot, const char* archetypeName)
{
    *slot = NewCollisionShape(self);
    SetShapeArchetype(self, slot, FindCollisionArchetype_004E9190(archetypeName));
}

// The same, but looks the archetype up before it allocates.
static void CreateShapeLookupFirst(CPed* self, void** slot, const char* archetypeName)
{
    ColArchetype_t* archetype = FindCollisionArchetype_004E9190(archetypeName);
    *slot = NewCollisionShape(self);
    SetShapeArchetype(self, slot, archetype);
}

// Creates the collision shapes for the ped's postures (and the player's crouch and crawl
// transitions) and starts with the standing one. An object passed in is deleted first.
// @fn 0x005014C0 void(ecx,s0)
extern "C" void CPed_CreateCollisionShapes_005014C0(CPed* self, CColData* oldShape)
{
    if (oldShape != nullptr) {
        DeleteObject(oldShape);
    }

    CreateShape(self, &self->collisionShapes[0], "stand");
    CreateShapeLookupFirst(self, &self->collisionShapes[5], "grabledge");
    if (IsPed(self)) {
        CreateShape(self, &self->collisionShapes[1], "crawl");
        CreateShape(self, &self->collisionShapes[2], "crouch");
        CreateShapeLookupFirst(self, &self->collisionShapes[4], "jump");
    }
    CreateShape(self, &self->collisionShapes[3], "climb");

    if ((self->classFlags & kClassPlayer) == kClassPlayer) {
        CreateShape(self, &self->transitionShapes[0], "crouch_to_crawl1");
        CreateShape(self, &self->transitionShapes[1], "crouch_to_crawl2");
        CreateShape(self, &self->transitionShapes[2], "crouch_to_crawl1_small");
        CreateShape(self, &self->transitionShapes[3], "crouch_to_crawl2_small");
        CreateShape(self, &self->transitionShapes[4], "crawl_to_crouch");
        CreateShape(self, &self->transitionShapes[5], "crawl_to_crouch_small");
        CreateShape(self, &self->transitionShapes[6], "crouch_to_stand");
    }
    CPed_SetCollisionShape_004F9130(self, 0);
}

static void FreeIfSet(void* memory)
{
    if (memory != nullptr) {
        Mem_Free_00580EF0(memory);
    }
}

// Frees one of the ped's shadow geometry arrays (+288 vertices, +28C planes, +290 materials).
static void FreeShadowArray(CPed* self, uint32_t offset)
{
    void* array = AT(void*, self, offset);
    Heap_t_Free_00580D80(GetHeap_00580E30(), array);
    AT(void*, self, offset) = nullptr;
}

// Deletes the bone's own frame and takes it off the skeleton.
static void DeleteBoneFrame(CPed* self, void* CPed::*nodes, Clump_t* clump, int32_t bone)
{
    Frame_t* frame = ((Frame_t**)(self->*nodes))[bone];
    if (frame != nullptr) {
        Frame_t_Destruct_005C0750(frame);
        FixedPool_t_Free_005810C0(&g_FramePool_00788BC4, frame);
        ((Frame_t**)(self->*nodes))[bone] = nullptr;
        clump->hierarchy->bones[bone].attachedFrame = nullptr;
    }
}

// @fn 0x00502B50 void(ecx)
extern "C" void CPed_Dtor_00502B50(CPed* self)
{
    self->vtable = (void**)vt_CPed_0065EBBC;
    CEntity_RemoveAllDecals_004E1A40(self);
    if (self->objectF20 != nullptr && AT(CPed*, self->objectF20, 0x1C4) == self) {
        AT(CPed*, self->objectF20, 0x1C4) = nullptr;
    }
    for (void*& fx : self->footprintFx) {
        if (fx != nullptr) {
            FxSystem_t_Kill_0057D780((FxSystem_t*)fx);
            fx = nullptr;
        }
    }
    if (g_Player_00789490 != nullptr) {
        CPlayer_OnEntityDeleted_005A7200(g_Player_00789490, self);
    }
    CUseable* useable = (CUseable*)self->useable;
    if (useable != nullptr && useable->user == self) {
        CUseable_TryAbortUse_00533880(useable, 1);
    }
    if (self->headSwapped) {
        CPed_RestoreOriginalHead_004F7B20(self);
    }
    if (self->headSwappedByAll) {
        CPed_RestoreOriginalHead_004F7B20(self);
        self->headSwappedByAll = false;
    }

    FreeIfSet(self->collisionMatrix);
    CPedBodyAnim_t* bodyAnim = self->m_pBodyAnim;
    if (bodyAnim != nullptr) {
        CPedBodyAnim_t_DeleteAnims_007CD3B0(bodyAnim);
        Mem_Free_00580EF0(bodyAnim);
    }
    CPedTorsoAnim_t* torsoAnim = self->m_pTorsoAnim;
    if (torsoAnim != nullptr) {
        CPedTorsoAnim_t_DeleteAnims_007CE530(torsoAnim);
        Mem_Free_00580EF0(torsoAnim);
    }
    FreeIfSet(self->blendFromMatrix);
    FreeIfSet(self->blendToMatrix);
    if (self->head != nullptr) {
        DeleteObject(self->head);
    }
    FreeIfSet(self->headDriver);

    if (AT(void*, self, 0x288) != nullptr) {
        FreeShadowArray(self, 0x288);
        FreeShadowArray(self, 0x28C);
        FreeShadowArray(self, 0x290);
    }
    AT(Vec4, self, 0x278) = {-99999.0f, -99999.0f, -99999.0f, 0.0f};  // where the shadow geometry was gathered
    AT(int32_t, self, 0x294) = 0;
    AT(int32_t, self, 0x298) = 0;
    AT(bool, self, 0x29C) = false;

    // The two clumps are swapped while the low detail one is in use.
    Clump_t* fullClump;
    Clump_t* lowClump;
    if (self->useLowDetail == 0) {
        lowClump = (Clump_t*)self->lowDetailClump;
        fullClump = (Clump_t*)self->clump;
    } else {
        lowClump = (Clump_t*)self->clump;
        fullClump = (Clump_t*)self->lowDetailClump;
    }
    if (self->boneNodes != nullptr) {
        for (int32_t i = 0; i < fullClump->hierarchy->numBones; i++) {
            DeleteBoneFrame(self, &CPed::boneNodes, fullClump, i);
        }
        Mem_Free_00580EF0(self->boneNodes);
    }
    if (lowClump != nullptr) {
        if (self->lowDetailBoneNodes != nullptr) {
            int32_t numBones = lowClump->hierarchy->numBones;
            for (int32_t i = 0; i < numBones; i++) {
                DeleteBoneFrame(self, &CPed::lowDetailBoneNodes, lowClump, i);
            }
            Mem_Free_00580EF0(self->lowDetailBoneNodes);
        }
        aAI_EntityInterface_NullStub_ret4_004670B0((word_t)self->lowDetailClump);
        Clump_t_Destroy_005BC140((Clump_t*)self->lowDetailClump);
    }

    for (HitZone_t*& zone : self->hitZones) {
        if (zone != nullptr) {
            Mem_Free_00580EF0(zone);
            zone = nullptr;
        }
    }
    CPed_RemoveFromDeadPedList_004F8F30(self);
    for (void*& shape : self->collisionShapes) {
        if (shape != nullptr) {
            DeleteObject(shape);
            shape = nullptr;
        }
    }
    for (void*& shape : self->transitionShapes) {
        if (shape != nullptr) {
            DeleteObject(shape);
            shape = nullptr;
        }
    }

    int32_t speechChannel = AT(int32_t, self, 0x690);
    if (speechChannel != kNoSpeechChannel) {
        cSpeechManager_ReleaseChannel_004CB3A0(cSpeechManager_GetInstance_004CB2A0(), (word_t)speechChannel);
        AT(int32_t, self, 0x690) = kNoSpeechChannel;
    }
    FreeIfSet(self->aimTwist);
    CEffectManager_t_RemoveDebrisOfOwner_005F40D0(self);
    Mem_Free_00580EF0(self->jitterEffect);
    CPedPushback_t* pushback = self->pushback;
    if (pushback != nullptr) {
        AiSenses_t_ClearActive_004265E6(pushback);
        Mem_Free_00580EF0(pushback);
    }
    CObstacleProbe_t_Destroy_0051C4D0(&self->obstacleProbe);
    CCharacter_Dtor_004F62B0(self);
}

// Where the blood pool goes for a death that began with this damage animation.
static int32_t BloodPoolForDamageAnim(int32_t animId)
{
    switch (animId) {
    case 0x385: case 0x391: case 0x392: case 0x39E: case 0x3A7: case 0x3A9:
    case 0x3AA: case 0x3F3: case 0x41B: case 0x41E: case 0x439:
        return kBloodPoolOther;
    case 0x393: case 0x394: case 0x43F: case 0x442:
        return kBloodPoolAtHead;
    default:
        break;
    }
    bool atHead = (animId >= 0x381 && animId <= 0x390) || (animId >= 0x396 && animId <= 0x3A8) ||
                  (animId >= 0x3AF && animId <= 0x3E2) || (animId >= 0x3EF && animId <= 0x3FA) ||
                  (animId >= 0x417 && animId <= 0x41D);
    return atHead ? kBloodPoolAtHead : kBloodPoolNone;
}

// The head is there and neither blown off nor hidden.
static bool HasVisibleHead(CPed* self)
{
    CPedHead* head = self->head;
    return head != nullptr && AT(int32_t, head, 0x1C0) == 0 && head->hidden == 0;
}

// Picks the body state and animation of a death that has no special case.
static void StartDeathAnim(CPed* self)
{
    CPedBodyAnim_t* bodyAnim = self->m_pBodyAnim;
    if (CPedBodyAnim_t_IsFallenOrDying_00427261(bodyAnim) != 0 ||
        self->m_pBodyAnim->currentState == kBodyFallLaunch) {
        // Already falling or on the ground.
        bodyAnim = self->m_pBodyAnim;
        if (bodyAnim->currentState == kBodyFallLaunch &&
            (bodyAnim->animIds[kBodyFallLaunch] == 0x566 || bodyAnim->animIds[kBodyFallLaunch] == 0x567)) {
            CPedBodyAnim_t_SetAnimForState_0048BFC0(bodyAnim, kBodyFallLand, 0x594);
        }
        CPedBodyAnim_t_SetStateFallDie_0048CF40(self->m_pBodyAnim, kAnimNone);
        if (!HasVisibleHead(self)) {
            return;
        }
        bodyAnim = self->m_pBodyAnim;
        if (bodyAnim->currentState == kBodyFallLaunch &&
            (bodyAnim->animIds[kBodyFallLaunch] == 0x564 || bodyAnim->animIds[kBodyFallLaunch] == 0x565)) {
            self->events328 |= 8;
        } else if (AT(int32_t, self, 0x240) == kBloodPoolAtHead) {
            cAI_Manager_t_StopEntityPerforming_0048D3C0(self);
        } else {
            self->events328 |= 0x20;
        }
        return;
    }

    bodyAnim = self->m_pBodyAnim;
    if (CPedBodyAnim_t_IsInState22To26_00402680(bodyAnim) != 0) {
        // Holding on to a ledge (?): let go and fall.
        CPedBodyAnim_t_SetAnimForState_0048BFC0(bodyAnim, kBodyFallLaunch, 0x574);
        CPedBodyAnim_t_SetAnimForState_0048BFC0(self->m_pBodyAnim, kBodyFallLand, 0x5A1);
        CPedBodyAnim_t_SetStateFallLaunch_0048CE50(self->m_pBodyAnim, kAnimNone);
        CPedBodyAnim_t_ChangeState_0048E970(self->m_pBodyAnim, 0);
        AT(int32_t, self->physics, 0x88) = 0;  // climbing
        CColData* collision = Collision(self);
        collision->disabled &= 0xFE;
        collision->ignoreEntities = 0;
        CColData_CollideAllEntities_004D0F00(Collision(self));
        self->ledgeShapeForced = 0;
        CCharacter_ReleaseGraphLink_004F6630(self);
        if (self->useable != nullptr) {
            CUseable_ReleaseUser_00533720((CUseable*)self->useable);
        }
        return;
    }

    CCharacter* attacker = AT(CCharacter*, self, 0x32C);
    if (attacker != nullptr) {
        CCharacter_GetCurrentInventoryItem_00421A6F(attacker);  // the original ignores the result
        CPedBodyAnim_t_SetStateDieFromDamage_0048CB70(self->m_pBodyAnim);
        AT(int32_t, self, 0x240) = BloodPoolForDamageAnim(self->m_pBodyAnim->animIds[kBodyDie]);
        return;
    }

    if ((self->pedFlags & kPedFalling) == 0 && AT(int32_t, self, 0x21C) == 0) {
        CPedBodyAnim_t_SetStateDie_0046D780(bodyAnim, kAnimNone);
    }
    if (!HasVisibleHead(self)) {
        return;
    }
    if (AT(int32_t, self, 0x240) == kBloodPoolAtHead) {
        cAI_Manager_t_StopEntityPerforming_0048D3C0(self);
    } else if (AT(void*, self, 0x454) != nullptr) {  // an effect system
        self->events328 |= 8;
    } else {
        self->events328 |= 0x20;
    }
}

// Kills the ped (virtual, slot 58): the character part, the death animation, then what it was
// using, the sound and the drug effect. While the physics byte +94 is set the death only gets noted.
// @fn 0x005049E0 void(ecx,s0:b)
extern "C" void CPed_Die_005049E0(CPed* self, bool tryEvent55)
{
    if ((self->flags & kEntityDead) != 0) {
        return;
    }
    if (AT(uint8_t, self->physics, 0x94) != 0) {
        AT(bool, self, 0x2A8) = true;  // die later
        return;
    }
    AT(bool, self, 0x2A8) = false;
    CPed_EndMatrixBlend_004FF260(self, 1);
    CCharacter_Kill_004F6350(self, tryEvent55);
    CPed_SetPedFlag_004F95C0(self, kPedFlag4, 0);
    self->inputs[31] = 0;

    CPedBodyAnim_t* bodyAnim = self->m_pBodyAnim;
    int32_t state = bodyAnim->currentState;
    if (state >= kBodyWallFirst && state < kBodyWallFire && bodyAnim->animIds[state] == 0x7B4) {
        CPed_TurnBy180_004F8020(self, 1);
    }

    if ((self->pedFlags & kPedGrappled) != 0) {
        CPedBodyAnim_t_SetStateGrappleBreakDeath_007CDA90(self->m_pBodyAnim);
    } else if (AT(int32_t, self, 0x424) != 0) {  // tranquillised (?)
        CPedBodyAnim_t_SetStateDie_0046D780(self->m_pBodyAnim, 0x459);
        self->events328 |= 0x20;
    } else {
        StartDeathAnim(self);
    }

    CUseable* useable = (CUseable*)self->useable;
    if (useable != nullptr && useable->user == self) {
        CUseable_TryAbortUse_00533880(useable, 1);
    }
    if (self->classFlags == kClassPlayer && (self->pedFlags & kPedFalling) == 0) {
        cDMAudio_PlayOneShot_004C5400(self->soundEntityId, kSoundPlayerDeath, -1.0f);
    }
    if (AT(int32_t, self, 0x21C) == 0) {
        CPedBodyAnim_t_ChangeState_0048E970(self->m_pBodyAnim, 0);
    }
    self->deathTimer = 240.0f;
    CPed_ClearTranqEffect_004F8F50(self);
}

// Ends a fall. A living ped is hurt by the height it fell, which is returned. A dead one is laid
// along the ground slope and its collision switched off; that returns 0, as does a ped not falling.
// @fn 0x00504E20 st0(ecx)
extern "C" float CPed_LandFromFall_00504E20(CPed* self)
{
    if ((self->pedFlags & kPedFalling) == 0) {
        return 0.0f;
    }

    int32_t state = self->m_pBodyAnim->currentState;
    if (state == kBodyDie || state == kBodyFallDie) {
        CPed_CalcGroundSlope_004FFA90(self);
        float slopeX = AT(float, self, 0x43C);
        float slopeZ = AT(float, self, 0x448);
        CPed_EndSeparateCollisionMatrix_004FF6D0(self);

        // Turn about the ped's own position.
        Matrix* matrix = &RootFrame(self)->local;
        Vec4 position = *(const Vec4*)matrix->m[3];
        Vec4 axis = {1.0f, 0.0f, 0.0f, 0.0f};
        Matrix_Rotate_0057F6A0(matrix, &axis, -slopeX);
        axis = {0.0f, 0.0f, 1.0f, 0.0f};
        Matrix_Rotate_0057F6A0(matrix, &axis, -slopeZ);
        *(Vec4*)matrix->m[3] = position;
        Frame_t_MarkDirty_005C0820(RootFrame(self));

        CallThis<void>(VFUNC(self, 0x50), self, (int32_t)1);
        Collision(self)->useBoxTest = 1;
        Collision(self)->disabled |= 1;
        CallThis<void>(VFUNC(self->physics, 0x38), self->physics);

        CPedBodyAnim_t* bodyAnim = self->m_pBodyAnim;
        state = bodyAnim->currentState;
        if (state == kBodyDie || state == kBodyFallDie || state == kBodyFallDieDamage) {
            void* anim = bodyAnim->m_pCurAnim;
            if (anim == nullptr || (AT(uint8_t, anim, 0x2E) & 2) == 0) {
                CPed_AddToDeadPedList_004F8DE0(self);
                CPed_SetPedFlag_004F95C0(self, kPedDeadAndSettled, 1);
            }
        }
        cDMAudio_PlayOneShot_004C5400(self->soundEntityId, kSoundBodyFall, 0.0f);
        CPed_SetPedFlag_004F95C0(self, kPedFalling, 0);
        return 0.0f;
    }

    float height = AT(float, self, 0x31C) - Row(self, 3)->y;  // +31C: height at which the fall began
    Vec4 damageDirection = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec4 damagePosition = {0.0f, 0.0f, 0.0f, 0.0f};
    if (g_FallHeightDeadly_00698BFC <= height) {
        uint32_t hitPoints = (uint32_t)((CTypeData*)self->typeData)->hitPoints;
        CPed_ReactToImpact_00503330(self, hitPoints, kDamageFall, &damageDirection, &damagePosition);
        if (self->classFlags == kClassPlayer) {
            cAI_SoundManager_t_TriggerSound_007AF940(g_AiSoundManager_006E4B28, 5, self, 1, 1);
        }
        cDMAudio_PlayOneShot_004C5400(self->soundEntityId, kSoundBodyFall, 0.0f);
        if (self->classFlags == kClassPlayer) {
            cDMAudio_PlayOneShot_004C5400(self->soundEntityId, kSoundPlayerDeath, -1.0f);
        }
    } else {
        if (g_GroundProbeLength_00698C7C <= height) {
            uint32_t hitPoints = (uint32_t)((CTypeData*)self->typeData)->hitPoints;
            CPed_ReactToImpact_00503330(self, (uint32_t)(hitPoints * 0.5), kDamageFall, &damageDirection, &damagePosition);
            if (self->classFlags == kClassPlayer &&
                (double)g_GroundProbeLength_00698C7C + g_GroundProbeLength_00698C7C <= height) {
                cAI_SoundManager_t_TriggerSound_007AF940(g_AiSoundManager_006E4B28, 5, self, 1, 1);
            }
        } else {
            CPed_ReactToImpact_00503330(self, 0, kDamageFall, &damageDirection, &damagePosition);
            if (self->classFlags == kClassPlayer) {
                cAI_SoundManager_t_TriggerSound_007AF940(g_AiSoundManager_006E4B28, 6, self, 1, 1);
            }
        }
        cDMAudio_PlayOneShot_004C5400(self->soundEntityId, kSoundBodyFall, 0.0f);
    }
    CPed_SetPedFlag_004F95C0(self, kPedFalling, 0);
    return height;
}

// CPed_FindWallCover (virtual): is there a wall to take cover at in that direction?
static inline int32_t FindWallCover(CPed* self, int32_t* crouched, const Vec4* direction)
{
    return CallThis<int32_t>(VFUNC(self, 0x1A8), self, crouched, direction);
}

// Looks for a wall ahead, then at both sides, then at both diagonals, and with `enter` takes cover
// at the one found. An AI ped does so only if it could see its target from there. Returns 1 if there is one.
// @fn 0x00506470 eax(ecx,s0)
extern "C" int32_t CPed_FindWallToHug_00506470(CPed* self, int32_t enter)
{
    if (self->m_pBodyAnim->currentState != kBodyDiveUp &&
        CallThis<int32_t>(VFUNC(self, 0x1D8), self, (int32_t)1, (int32_t)0) == 0) {
        return 0;
    }

    int32_t crouched;  // set by FindWallCover
    int32_t otherSide = 0;
    AT(int32_t, self, 0x3B4) = 0;
    if (!FindWallCover(self, &crouched, Row(self, 2)) && !FindWallCover(self, &crouched, Row(self, 0))) {
        Vec4 result = {0.0f, 0.0f, 0.0f, 0.0f};
        Vec3_Negate_0060D8C0(&result, Row(self, 0));
        Vec4 direction = result;
        if (FindWallCover(self, &crouched, &direction)) {
            otherSide = 1;
        } else {
            result = {0.0f, 0.0f, 0.0f, 0.0f};
            Vec3_Add_0060D800(&result, Row(self, 2), Row(self, 0));
            direction = result;
            Vec3Normalise_0041A840(&direction);
            if (!FindWallCover(self, &crouched, &direction)) {
                direction = *(const Vec4*)Vec3Sub_00415CA0(&result, Row(self, 2), Row(self, 0));
                Vec3Normalise_0041A840(&direction);
                if (!FindWallCover(self, &crouched, &direction)) {
                    return 0;
                }
                otherSide = 1;
            }
        }
    }

    if ((self->classFlags & kClassAutoPed) == kClassAutoPed) {
        CAutoPed* autoPed = (CAutoPed*)self;
        if (autoPed->target == nullptr) {
            return 0;
        }
        Vec4 targetHead = *Row(autoPed->target, 3);
        targetHead.y = (float)(targetHead.y + 1.7000000476837158);
        CPedActPeek* peek = CPedActController_GetGunCoverCombatAct_00474A70(autoPed->actController)->m_pPeek;
        if (!CPedActPeek_IsTargetInView_004770C0(peek, &targetHead, &AT(Vec4, self, 0x374), &AT(Vec4, self, 0x364))) {
            CPedActPeek_Abort_00475B80(
                CPedActController_GetGunCoverCombatAct_00474A70(autoPed->actController)->m_pPeek);
            return 0;
        }
    }

    if (enter != 0) {
        CPed_EnterWallCover_00505140(self, crouched, otherSide);
    }
    return 1;
}

// Does one of five wall probes per call (ahead, both sides, both diagonals; the player skips the
// sides) and moves *step on. found[] keeps the last answers; returns 1 if any of them is set.
// @fn 0x00506700 eax(ecx,s0,s1)
extern "C" int32_t CPed_TestWallProbe_00506700(CPed* self, uint8_t* found, int32_t* step)
{
    ColResult_t ground;
    ColResult_t_Constructor_004DEB10(&ground);
    if (self->m_pBodyAnim->currentState == kBodyDiveUp) {
        *step = 0;
    } else if (CallThis<int32_t>(VFUNC(self, 0x1D8), self, (int32_t)1, (int32_t)0) == 0) {
        return 0;
    }

    // No cover while standing on an object, unless it is the lift.
    if (CPed_IsStandingOnEntity_00500DB0(self, &ground) != 0 &&
        (ground.hitKind != kHitEntity || strcmp(ground.entity->name, "liftcabin") != 0)) {
        return 0;
    }

    const bool isPlayer = self->classFlags == kClassPlayer;
    Vec4 direction;
    Vec4 side;
    Vec4 result;
    switch (*step) {
    case 0:
        found[0] = FindWallCover(self, nullptr, Row(self, 2)) != 0;
        break;
    case 1:
        found[1] = !isPlayer && FindWallCover(self, nullptr, Row(self, 0)) != 0;
        break;
    case 2:
        direction = *(const Vec4*)Vec3Negate_0043E9D0(&result, Row(self, 0));
        found[2] = !isPlayer && FindWallCover(self, nullptr, &direction) != 0;
        break;
    case 3:
        side = *Row(self, 0);
        if (isPlayer) {
            Vec3ScaleAssign_00414C60(&side, 0.95f);
        }
        direction = *(const Vec4*)VectorAdd_004308D0(&result, Row(self, 2), &side);
        Vec3Normalise_0041A840(&direction);
        found[3] = FindWallCover(self, nullptr, &direction) != 0;
        break;
    case 4:
        side = *Row(self, 0);
        if (isPlayer) {
            Vec3ScaleAssign_00414C60(&side, 0.95f);
        }
        direction = *(const Vec4*)Vec3Sub_00415CA0(&result, Row(self, 2), &side);
        Vec3Normalise_0041A840(&direction);
        found[4] = FindWallCover(self, nullptr, &direction) != 0;
        break;
    default:
        break;
    }

    *step += 1;
    if (*step >= kNumWallProbes) {
        *step = 0;
    }
    for (int32_t i = 0; i < kNumWallProbes; i++) {
        if (found[i] != 0) {
            return 1;
        }
    }
    return 0;
}

// Gathers the world triangles within 3.5 of the ped again once it has moved more than 1 (or with
// `force`) and keeps its own copy of them at +288 to +298, reallocated only when it no longer
// fits or is more than 200 vertices too big. Nothing is gathered anew while the ped stays put.
// @fn 0x00509180 void(ecx,s0:b)
extern "C" void CPed_UpdateShadowGeometry_00509180(CPed* self, bool force)
{
    uint8_t savedPhaseFlag = g_MemPhaseFlag_006B324C;
    g_MemPhaseFlag_006B324C = 0;
    if (g_ShadowTriangles_00758690 == nullptr) {
        ShadowTriangles* created = (ShadowTriangles*)Mem_Alloc_00580ED0(sizeof(ShadowTriangles));
        if (created != nullptr) {
            created = Vec4Table_F620_Construct_004B08C0(created);
        }
        g_ShadowTriangles_00758690 = created;
    }
    ShadowTriangles* triangles = g_ShadowTriangles_00758690;

    const Vec4* position = nullptr;
    if (g_GameState_006D3834 != 1 || g_CutsceneRunning_0078D584 != 0) {
        position = CallThis<const Vec4*>(VFUNC(self, 0x74), self, (bool*)nullptr, (int32_t)0);  // head position
    }
    if (position == nullptr) {
        position = Row(self, 3);
    }

    Vec4* gatheredAt = &AT(Vec4, self, 0x278);
    Vec4 moved = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Sub_0060D830(&moved, position, gatheredAt);
    bool changed = force || Vec3_LengthSquared_0060DA30(&moved) > 1.0f;
    AT(bool, self, 0x29C) = changed;
    AT(bool, self, 0x29D) = changed;
    if (!changed) {
        g_MemPhaseFlag_006B324C = savedPhaseFlag;
        return;
    }

    *gatheredAt = *position;
    SearchSphere_t sphere;
    SearchSphere_t_Constructor_0043EA00(&sphere, position, 3.5f);
    triangles->numVertices = 0;
    triangles->numTriangles = 0;
    if (g_IsLevelStreamed_00789461) {
        StreamedLevelSectorManager* manager = g_SectorManager_00789464;
        for (int32_t i = 0; i < manager->numSlots; i++) {
            StreamedLevelSector* sector = &manager->slots[i];
            if (sector->state == kSectorReady &&
                (uint8_t)StreamedLevelSector_IntersectsSphere_00585060(sector, (const float*)&sphere) != 0) {
                Sphere_ForAllWorldTriangles_0060EBE0(sector->firstWorld, sector, (ColSphere_t*)&sphere,
                                                     (void*)GatherShadowTriangle_00509060, self);
            }
        }
    } else {
        Sphere_ForAllWorldTriangles_0060EBE0(g_LevelSector_00789468->firstWorld, g_LevelSector_00789468,
                                             (ColSphere_t*)&sphere, (void*)GatherShadowTriangle_00509060, self);
    }
    if (triangles->numTriangles > g_MostShadowTriangles_00699340) {
        g_MostShadowTriangles_00699340 = triangles->numTriangles;
    }

    int32_t oldNumVertices = AT(int32_t, self, 0x294);
    bool reallocate = triangles->numVertices > oldNumVertices || oldNumVertices - triangles->numVertices > 200;
    AT(int32_t, self, 0x294) = triangles->numVertices;
    AT(int32_t, self, 0x298) = triangles->numTriangles;
    if (triangles->numVertices != 0 && triangles->numTriangles != 0) {
        if (reallocate) {
            if (AT(void*, self, 0x288) != nullptr) {
                FreeShadowArray(self, 0x288);
                FreeShadowArray(self, 0x28C);
                FreeShadowArray(self, 0x290);
            }
            int32_t size = triangles->numVertices * (int32_t)sizeof(Vec4);
            AT(void*, self, 0x288) = Heap_t_Alloc_00580C30(GetHeap_00580E30(), size);
            size = triangles->numTriangles * (int32_t)sizeof(Vec4);
            AT(void*, self, 0x28C) = Heap_t_Alloc_00580C30(GetHeap_00580E30(), size);
            size = triangles->numTriangles * (int32_t)sizeof(int16_t);
            AT(void*, self, 0x290) = Heap_t_Alloc_00580C30(GetHeap_00580E30(), size);
        }
        memcpy(AT(void*, self, 0x288), triangles->vertices, triangles->numVertices * sizeof(Vec4));
        memcpy(AT(void*, self, 0x28C), triangles->planes, triangles->numTriangles * sizeof(Vec4));
        memcpy(AT(void*, self, 0x290), triangles->materials, triangles->numTriangles * sizeof(int16_t));
    } else {
        for (uint32_t offset = 0x288; offset <= 0x290; offset += 4) {
            if (AT(void*, self, offset) != nullptr) {
                FreeShadowArray(self, offset);
            }
        }
    }

    if (IsPed(self)) {
        CPedSpace_UpdateGeometry_004A5E90(((CAutoPed*)self)->pedSpace);
    }
    g_MemPhaseFlag_006B324C = savedPhaseFlag;
}
