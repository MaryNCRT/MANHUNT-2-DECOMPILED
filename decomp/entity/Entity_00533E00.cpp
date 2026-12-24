// Useable objects (CUseable: update, focus and hotspot, highlight), the scripted helicopter (constructor,
// spawning, flight paths, searchlight), the entity base pre-update, model lists, removing an entity from
// a script, and the setup of scripted searchlights.
#include "mh2/types.h"
#include "mh2/call.h"
#include "mh2/crt.h"
#include "mh2/math.h"
#include "mh2/classes/CAnimBlendAssociation.h"
#include "mh2/classes/CCharacterPhysics.h"
#include "mh2/classes/CColData.h"
#include "mh2/classes/CEntity.h"
#include "mh2/classes/CEntityLight.h"
#include "mh2/classes/CHangingPhysics.h"
#include "mh2/classes/CPed.h"
#include "mh2/classes/CPhysicsTypeData.h"
#include "mh2/classes/CPointMassPhysics.h"
#include "mh2/classes/CTypeData.h"
#include "mh2/classes/CUseable.h"
#include "mh2/classes/CUseableTypeData.h"
#include "mh2/classes/Clump_t.h"
#include "mh2/classes/ColArchetype_t.h"
#include "mh2/classes/ColLineList_t.h"
#include "mh2/classes/ColLine_t.h"
#include "mh2/classes/Frame_t.h"
#include "mh2/classes/HeliDetector_t.h"
#include "mh2/classes/HeliPath_t.h"
#include "mh2/classes/HeliPoint_t.h"
#include "mh2/classes/HeliSearchlight_t.h"
#include "mh2/classes/InputState_t.h"
#include "mh2/classes/LightCone_t.h"
#include "mh2/classes/Light_t.h"
#include "mh2/classes/ModelEntry_t.h"
#include "mh2/classes/ModelList_t.h"
#include "mh2/classes/PtrListNode_t.h"
#include "mh2/classes/PtrList_t.h"
#include "mh2/classes/SearchLight_t.h"
#include "mh2/classes/String_t.h"
#include "mh2/classes/neo_CHelicopter.h"

// An entry of the two helicopter maps (paths and points) and one bucket, a std::vector of them.
struct HeliMapEntry {
    void* item;  // HeliPath_t or HeliPoint_t
    const char* name;
};
MH2_SIZE(HeliMapEntry, 0x8);

struct HeliMapBucket {
    uint32_t unused;
    HeliMapEntry* begin;
    HeliMapEntry* end;
    HeliMapEntry* capacityEnd;
};
MH2_SIZE(HeliMapBucket, 0x10);

enum { kHeliMapBuckets = 16 };

// Walks every entry of a map.
struct HeliMapIterator {
    HeliMapBucket* buckets;
    int32_t bucket;
    int32_t item;
};
MH2_SIZE(HeliMapIterator, 0xC);

// An axis-aligned box as Clump_t_ComputeBounds fills it.
struct ClumpBounds {
    Vec4 min;
    Vec4 max;
};
MH2_SIZE(ClumpBounds, 0x20);

extern "C" {
extern uint8_t vt_CUseable_006614EC[];
extern uint8_t vt_neo_CHelicopter_00661B34[];
extern CEntity* g_Player_00789490;
extern float g_FrameTime_006ECE68;  // seconds
extern uint32_t g_GameTimeMs_006ECE6C;
extern int32_t g_GameState_006D3834;  // 1 while playing (?)
extern int32_t g_FrameCounter_00697ED4;
extern bool g_IsLevelStreamed_00789461;
extern InputState_t g_InputState_0076BE7C;
extern float g_UseableTurnSpeed_006978D4;   // -18
extern float g_GroundProbeLength_00698C7C;  // 1
extern HeliMapBucket g_HeliPoints_00759320[kHeliMapBuckets];
extern HeliMapBucket g_HeliPaths_00759420[kHeliMapBuckets];
extern PtrList_t g_StaticEntities_007575EC;
extern PtrList_t g_DynamicEntities_00757624;
extern uint8_t g_AiManager_006E5F78[];
extern TextureDictionary_t* g_SharedTexDictionary_0078B2B0;
extern const Vec4 g_AxisY_006B3228;

// @abi 0x00580ED0 eax(s0)
void* Mem_Alloc_00580ED0(uint32_t size);
// @abi 0x00580EF0 void(s0)
void Mem_Free_00580EF0(void* memory);
// @abi 0x00618954 void()
void _invalid_parameter_noinfo_00618954();
// @abi 0x004149D0 void(s0,s1,s2,s3)
void VectorConstructorIterator_004149D0(void* array, uint32_t stride, int32_t count, void* constructor);

// @abi 0x0060D800 void(s0,s1,s2)
void Vec3_Add_0060D800(float* out, const float* a, const float* b);
// @abi 0x0060D830 void(s0,s1,s2)
void Vec3_Sub_0060D830(float* out, const float* a, const float* b);
// @abi 0x0060D860 void(s0,s1,s2)
void Vec3_Scale_0060D860(float* out, const float* a, float scale);
// @abi 0x0060D8E0 st0(s0,s1)
float Vec3_Dot_0060D8E0(const float* a, const float* b);
// @abi 0x0060DA30 st0(s0)
float Vec3_LengthSquared_0060DA30(const float* v);
// @abi 0x0060DA40 st0(s0)
float Vec3_Length_0060DA40(const float* v);
// @abi 0x00415CA0 eax(s0,s1,s2)
void* Vec3Sub_00415CA0(float* out, const float* a, const float* b);
// @abi 0x0057E390 void(ecx)
void Matrix_SetIdentity_0057E390(Matrix* self);
// @abi 0x0057E440 void(ecx,s0,s1)
void Matrix_SetRotateAxisAngle_0057E440(Matrix* self, const Vec4* axis, float degrees);
// @abi 0x0057EF20 void(ecx,s0)
void Matrix_Orthonormalise_0057EF20(Matrix* self, const Matrix* source);
// @abi 0x0057F5A0 void(ecx,s0)
void Matrix_PreMultiply_0057F5A0(Matrix* self, const Matrix* other);
// @abi 0x0057F6A0 void(ecx,s0,s1)
void Matrix_Rotate_0057F6A0(Matrix* self, const float* axis, float angle);
// @abi 0x004ADEE0 eax(ecx,s0)
void* Matrix_t_operatorAssign_004ADEE0(Matrix* self, const Matrix* other);

// @abi 0x005FDA60 eax(ecx)
void* String_t_String_t_005FDA60(String_t* self);
// @abi 0x005FDE50 eax(ecx,s0)
String_t* String_t_String_t_005FDE50(String_t* self, const char* text);
// @abi 0x005FDB40 void(ecx)
void String_t_Dtor_005FDB40(String_t* self);
// @abi 0x005FDA80 al(ecx,s0)
bool String_t_Equals_005FDA80(String_t* self, const char* other);
// @abi 0x005FDD40 eax(ecx,s0)
void* String_t_AssignString_005FDD40(String_t* self, const String_t* other);
// @abi 0x005FDD60 eax(ecx,s0)
String_t* CStrId_t_SetString_005FDD60(String_t* self, const char* text);
// @abi 0x005FDE90 eax(s0,s1,s2)
void* ConcatStringString_005FDE90(String_t* out, const String_t* first, const String_t* second);

// @abi 0x005C0820 void(ecx)
void Frame_t_MarkDirty_005C0820(Frame_t* self);
// @abi 0x005C0880 void(ecx)
void Frame_t_UpdateIfDirty_005C0880(Frame_t* self);
// @abi 0x005BB600 eax(ecx,s0)
Frame_t* FindFrame_005BB600(Clump_t* self, const char* name);
// @abi 0x005BBF00 eax(ecx,s0)
ClumpBounds* Clump_t_ComputeBounds_005BBF00(Clump_t* self, ClumpBounds* bounds);
// @abi 0x005CBF20 eax(s0,s1)
TextureDictionary_t* TextureDictionary_t_Load_005CBF20(const char* fileName, void* allocator);
// @abi 0x005CA4C0 void(s0)
void TextureDictionary_t_SetCurrent_005CA4C0(TextureDictionary_t* dictionary);
// @abi 0x005CC010 eax(s0,s1)
void* LoadClumpFile_005CC010(const char* fileName, PtrList_t* list);
// @abi 0x00605A80 void(ecx)
void PtrList_t_Clear_00605A80(PtrList_t* self);

// @abi 0x004AC860 void(ecx,s0,s1,s2)
void CAnimBlendClumpData_t_UpdateAnims_004AC860(void* self, Hierarchy_t* hierarchy, float timeStep, int32_t a3);
// @abi 0x004AAEF0 eax(ecx,s0,s1,s2,s3)
int32_t CAnimBlendAssociation_ProcessEvents_004AAEF0(void* self, CEntity* entity, int32_t a2, int32_t a3, int32_t a4);
// @abi 0x004CD580 void(ecx)
void CAnimBlendClumpData_t_UnlinkAll_004CD580(void* self);
// @abi 0x007D1270 void(s0)
void QueueAnimDelete_007D1270(CAnimBlendAssociation* anim);
// @abi 0x004891D0 eax(ecx)
int32_t CPedBodyAnim_t_IsSprinting_004891D0(CPedBodyAnim_t* self);
// @abi 0x00489520 eax(s0)
const char* CPedBodyAnim_t_GetBodyAnimName_00489520(int32_t animId);

// @abi 0x004D1FE0 eax(ecx)
int32_t CColData_UpdateFromMatrix_004D1FE0(CColData* self);
// @abi 0x004D30A0 void(ecx,s0)
void CColData_ResetToMatrix_004D30A0(CColData* self, const Matrix* matrix);
// @abi 0x004DB020 eax(ecx,s0)
ColLine_t* ColLineList_t_GetLine_004DB020(ColLineList_t* self, uint32_t index);
// @abi 0x00494630 eax(ecx,s0)
ColLine_t* CopyStruct48_00494630(ColLine_t* self, const ColLine_t* other);
// @abi 0x0042E020 void(ecx,s0)
void ColLine_t_SetEnd_0042E020(ColLine_t* self, const Vec4* end);
// @abi 0x004D6730 eax(ecx,s0)
word_t ColLine_t_TestLineClear_004D6730(ColLine_t* self, uint32_t mask);
// @abi 0x004D1040 void(s0)
void MarkIgnoreEntity_004D1040(CEntity* entity);
// @abi 0x004D1030 void()
void PopIgnoreEntity_004D1030();
// @abi 0x0058B8D0 void(ecx)
void CCharacterPhysics_DampHorizontalVelocity_0058B8D0(CCharacterPhysics* self);

// @abi 0x004E6750 eax(ecx,s0)
void* CEntity_Constructor_004E6750(CEntity* self, word_t instanceData);
// @abi 0x004E8890 void(ecx)
void CEntity_Update_004E8890(CEntity* self);
// @abi 0x004E5D90 void(ecx)
void CEntity_Render_004E5D90(CEntity* self);
// @abi 0x004E8350 void(ecx,s0)
void CEntity_PlaceInWorld_004E8350(CEntity* self, const Matrix* matrix);
// @abi 0x004E3300 void(ecx)
void CEntity_UpdateDecals_004E3300(CEntity* self);
// @abi 0x004E3450 void(ecx)
void CEntity_UpdateBoundingCentre_004E3450(CEntity* self);
// @abi 0x004E8280 void(ecx)
void CEntity_UpdateSectorAndGrid_004E8280(CEntity* self);
// @abi 0x004E20E0 void(ecx)
void CEntity_UpdateAnimation_004E20E0(CEntity* self);
// @abi 0x004E2280 eax(ecx,s0)
word_t CEntity_LockDamageState_004E2280(CEntity* self, word_t state);
// @abi 0x004E86D0 void(ecx,s0)
void CEntity_SetGridExcluded_004E86D0(CEntity* self, int32_t excluded);
// @abi 0x004E1CE0 void(ecx,s0:b)
void CEntity_SetForceVisible_004E1CE0(CEntity* self, bool force);
// @abi 0x004E1990 void(ecx,s0)
void CEntity_ToggleFlags_004E1990(CEntity* self, uint32_t mask);
// @abi 0x00429450 void(ecx,s0,s1)
void CEntity_SetFlags74_00429450(CEntity* self, uint32_t mask, int32_t set);
// @abi 0x004E1D20 void(ecx,s0)
void CEntity_SetHealth_004E1D20(CEntity* self, float health);
// @abi 0x004E4A00 void(ecx)
void CEntity_OnRemoved_004E4A00(CEntity* self);
// @abi 0x0051D600 void(ecx)
void CAutoPed_DropDeadStop_0051D600(CEntity* self);
// @abi 0x004C69E0 void(ecx,s0)
void cAI_Manager_t_OnEntityRemoved_004C69E0(void* self, CEntity* entity);
// @abi 0x004033CC void(ecx,s0)
void CEntityAnim_Update_004033CC(void* self, CEntity* entity);
// @abi 0x005DFCC0 eax(s0,s1)
int32_t TriggerEntityEvent_005DFCC0(CEntity* entity, int32_t eventId);
// @abi 0x004EC530 eax(s0)
CEntity* FindEntityByName_004EC530(const char* name);
// @abi 0x004E18E0 eax(s0,s1)
CEntity* CreateEntityByName_004E18E0(const char* name, const char* typeName);
// @abi 0x004040A2 eax(s0,s1)
int32_t IsActionActive_004040A2(int32_t action, int32_t a2);
// @abi 0x004894C0 eax(s0,s1)
int32_t CUseable_IsUseAnimLoaded_004894C0(CUseable* useable, int32_t* missingType);
// @abi 0x004CFA50 eax(s0)
int32_t FindLevelIndexByName_004CFA50(const char* name);

// @abi 0x0052D810 void(ecx,s0)
void CEntityLight_SetLightType_0052D810(CEntityLight* self, int32_t type);
// @abi 0x0052D100 void(ecx,s0)
void CEntityLight_SetConeAngle_0052D100(CEntityLight* self, float degrees);
// @abi 0x0052D0E0 void(ecx,s0)
void CEntityLight_SetRadius_0052D0E0(CEntityLight* self, float radius);
// @abi 0x00403201 void(ecx,s0)
void CEntityLight_SetColour_00403201(CEntityLight* self, const Vec4* colour);
// @abi 0x0052D410 void(ecx)
void CEntityLight_TurnOn_0052D410(CEntityLight* self);

// @abi 0x005373F0 eax(ecx)
void* HeliDetector_t_ClearDetector_005373F0(HeliDetector_t* self);
// @abi 0x00537AE0 eax(ecx)
HeliSearchlight_t* HeliSearchlight_t_HeliSearchlight_t_00537AE0(HeliSearchlight_t* self);
// @abi 0x00539AB0 eax(ecx)
void* Sub_00539AB0(void* self);
// @abi 0x00539E40 eax(s0)
HeliPath_t* FindHeliPath_00539E40(const char* name);
// @abi 0x00539E20 eax(s0)
HeliPoint_t* FindHeliPoint_00539E20(const char* name);
// @abi 0x00537AC0 eax(ecx,s0)
char* HeliPath_t_GetPointName_00537AC0(HeliPath_t* self, uint32_t index);
// @abi 0x00537A80 void(ecx)
void HeliPath_t_FreePoints_00537A80(HeliPath_t* self);
// @abi 0x00537880 void(ecx,s0)
void CHelicopter_SetSearchlightLookAt_00537880(neo_CHelicopter* self, const float* position);
// @abi 0x00539ED0 al(ecx,s0,s1:b,s2:b)
bool CHelicopter_FlyToPoint_00539ED0(neo_CHelicopter* self, const char* pointName, bool snap, bool slowDown);
// @abi 0x0053A3E0 eax(ecx)
word_t CHelicopter_UpdateAll_0053A3E0(neo_CHelicopter* self);
// @abi 0x005F9030 void(ecx)
void StringHashMap_t_First_005F9030(HeliMapIterator* self);
// @abi 0x005F9D40 al(ecx)
bool StringHashMap_t_Next_005F9D40(HeliMapIterator* self);
// @abi 0x0053A600 void(ecx)
void StringHashMap_t_ClearBuckets_0053A600(HeliMapBucket* self);

// @abi 0x005FC110 eax(ecx,s0,s1,s2,s3,s4,s5)
LightCone_t* LightCone_t_LightCone_t_005FC110(LightCone_t* self, CEntity* entity, Matrix* matrix, const char* name,
    float length, float angle, const Matrix* localMatrix);
}

enum : uint32_t {
    // CEntity::flags
    kEntityFlag200 = 0x200,          // attach to the entity named in the type data
    kEntityFlag800 = 0x800,          // the base pre-update skips animation and physics
    kEntityFlag400000 = 0x400000,    // the player can turn it with the stick
    kEntityFlag800000 = 0x800000,
    kEntityFlag1000000 = 0x1000000,
    // CEntity::classFlags
    kPedClassMask = 3,
    kHunterClassMask = 0xF  // (?)
};

enum {
    kAnimPlaying = 2,       // CAnimBlendAssociation::flags
    kPedFlag8 = 8,          // CPed::pedFlags
    kPhysicsClassHanging = 5,
    kEventUseAnimEnded = 0x41,
    kLightTypeSpot = 2,
    kFirstUseAnim = 0x69A
};

enum SearchLightMode { kSearchLightOff = 0, kSearchLightTrack = 1, kSearchLightFreeze = 4 };

// ---- Helpers -------------------------------------------------------------------------------------

static inline Clump_t* ClumpOf(CEntity* self)
{
    return (Clump_t*)self->clump;
}

static inline Frame_t* RootFrame(CEntity* self)
{
    return ClumpOf(self)->rootFrame;
}

static inline float* PositionOf(CEntity* self)
{
    return RootFrame(self)->local.m[3];
}

static inline void BringUpToDate(Frame_t* frame)
{
    if (frame->root->dirty) {
        Frame_t_UpdateIfDirty_005C0880(frame);
    }
}

// Length of this frame in seconds, never zero.
static inline float NonZeroFrameTime()
{
    return g_FrameTime_006ECE68 > 0.0f ? g_FrameTime_006ECE68 : 0.0001f;
}

static inline void CopyVec4(float* to, const float* from)
{
    to[0] = from[0];
    to[1] = from[1];
    to[2] = from[2];
    to[3] = from[3];
}

// Size of `new T[count]` without the count in front; sticks at 0xFFFFFFFF when it overflows.
static inline uint32_t ArrayBytes(uint32_t count, uint32_t stride)
{
    uint64_t bytes = (uint64_t)count * stride;
    return bytes > 0xFFFFFFFFu ? 0xFFFFFFFFu : (uint32_t)bytes;
}

// ---- CUseable ------------------------------------------------------------------------------------

// Before the update: lets the player turn an object he examines, and runs the object's use animation.
// @fn 0x00533E00 void(ecx)
extern "C" void CUseable_PreUpdate_00533E00(CUseable* self)
{
    BringUpToDate(RootFrame(self));

    if ((self->flags & kEntityFlag400000) != 0 && g_Player_00789490->health > 0.0f) {
        float axis[4] = {0.0f, 1.0f, 0.0f, 0.0f};
        float frameTime = NonZeroFrameTime();
        float angle = (float)((double)g_InputState_0076BE7C.moveX * g_UseableTurnSpeed_006978D4 * frameTime);
        Matrix_Rotate_0057F6A0(&RootFrame(self)->local, axis, angle);
        Matrix* matrix = &RootFrame(self)->local;
        Matrix_Orthonormalise_0057EF20(matrix, matrix);
        if (self->collisionObject) {
            CColData_ResetToMatrix_004D30A0((CColData*)self->collisionObject, &RootFrame(self)->local);
        }
        CEntity_UpdateBoundingCentre_004E3450(self);
    }

    Clump_t* clump = ClumpOf(self);
    if (!clump->hierarchy) {
        return;
    }
    CAnimBlendClumpData_t_UpdateAnims_004AC860(clump->extraData, clump->hierarchy, NonZeroFrameTime(), 1);

    CAnimBlendAssociation* anim = (CAnimBlendAssociation*)self->animAssociation;
    if (((CUseableTypeData*)self->typeData)->switchModel != 0 && (uint32_t)self->numLods > 2 && anim
        && (anim->flags & kAnimPlaying) == 0 && self->state == 1) {
        CEntity_LockDamageState_004E2280(self, 2);
    }

    anim = (CAnimBlendAssociation*)self->animAssociation;
    if (!anim || !self->user) {
        return;
    }
    if ((anim->flags & kAnimPlaying) != 0) {
        CAnimBlendAssociation_ProcessEvents_004AAEF0(anim, self, 1, 0, 0);
        return;
    }
    CAnimBlendClumpData_t_UnlinkAll_004CD580(ClumpOf(self)->extraData);
    QueueAnimDelete_007D1270((CAnimBlendAssociation*)self->animAssociation);
    self->animAssociation = nullptr;
    TriggerEntityEvent_005DFCC0(self, kEventUseAnimEnded);
    CallThis<void>(VFUNC(self, 0x4C), self);
}

// Moves the computed hotspot by the distances of the type data, forwards and down, and uses it.
static void OffsetHotspot(CUseable* self, const CUseableTypeData* typeData)
{
    float* hotspot = self->computedHotspot;

    Frame_t* frame = RootFrame(self);
    BringUpToDate(frame);
    float forward[4] = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Scale_0060D860(forward, frame->world.m[2], typeData->hotspotHorizDist);
    Vec3_Add_0060D800(hotspot, hotspot, forward);

    frame = RootFrame(self);
    BringUpToDate(frame);
    float up[4] = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Scale_0060D860(up, frame->world.m[1], typeData->hotspotVertDist);
    Vec3_Sub_0060D830(hotspot, hotspot, up);

    self->hotspot = (Vec3*)hotspot;
}

// Follows the entity it is attached to, then does the normal entity update.
// @fn 0x00533FC0 void(ecx)
extern "C" void CUseable_Update_00533FC0(CUseable* self)
{
    CEntity* parent = (CEntity*)self->parent;
    if (parent) {
        Matrix_t_operatorAssign_004ADEE0(&RootFrame(self)->local, &RootFrame(parent)->local);
        Matrix_PreMultiply_0057F5A0(&RootFrame(self)->local, self->parentOffset);
        Frame_t_MarkDirty_005C0820(RootFrame(self));

        const CUseableTypeData* typeData = (const CUseableTypeData*)self->typeData;
        if (typeData->hotspotHorizDist != 0.0f || typeData->hotspotVertDist != 0.0f) {
            Frame_t* frame = RootFrame(self);
            BringUpToDate(frame);
            CopyVec4(self->computedHotspot, frame->world.m[3]);
            OffsetHotspot(self, typeData);
        }
        CEntity_UpdateSectorAndGrid_004E8280(self);
        CColData_UpdateFromMatrix_004D1FE0((CColData*)self->collisionObject);
    }
    CEntity_Update_004E8890(self);
}

// Draws the object, pulsing once a second while it is highlighted and the player is within 4 metres.
// @fn 0x00534160 void(ecx)
extern "C" void CUseable_Render_00534160(CUseable* self)
{
    if (self->highlighted) {
        float difference[4] = {0.0f, 0.0f, 0.0f, 0.0f};
        Vec3_Sub_0060D830(difference, PositionOf(g_Player_00789490), PositionOf(self));
        float toPlayer[4];
        CopyVec4(toPlayer, difference);
        if (Vec3_LengthSquared_0060DA30(toPlayer) < 16.0f) {
            float seconds = (float)((double)g_GameTimeMs_006ECE6C / 1000.0);
            float pulse = (float)((double)seconds - (int32_t)seconds);
            if (pulse > 0.5f) {
                pulse = (float)(1.0 - (double)pulse);
            }
            pulse = (float)((double)pulse * pulse);
            pulse = (float)((double)pulse * pulse);
            float scale = (float)pow(2.0, 4.0);  // brings 0.5 ^ 4 back to 1
            float brightness = (float)((double)pulse * 0.75 * scale + 0.25);
            self->ambientColour.x = brightness;
            self->ambientColour.y = brightness;
            self->ambientColour.z = brightness;
            AT(float, self, 0xE0) = toPlayer[3];  // the colour's fourth component
        }
    }
    self->highlighted = false;
    CEntity_Render_004E5D90(self);
}

// Makes the object use the given focus point; the hotspot is worked out from it when the type has offsets.
// @fn 0x005343A0 void(ecx,s0)
extern "C" void CUseable_SetFocusOverride_005343A0(CUseable* self, Vec4* focus)
{
    const CUseableTypeData* typeData = (const CUseableTypeData*)self->typeData;
    self->focus = (Vec3*)focus;
    if (typeData->hotspotHorizDist != 0.0f || typeData->hotspotVertDist != 0.0f) {
        CopyVec4(self->computedHotspot, &focus->x);
        OffsetHotspot(self, typeData);
    }
}

// Constructor: finds the hotspot and focus bones and checks that the animation for using it is loaded.
// @fn 0x00535980 eax(ecx,s0)
extern "C" CUseable* CUseable_CUseable_00535980(CUseable* self, word_t instanceData)
{
    CEntity_Constructor_004E6750(self, instanceData);
    self->vtable = (void**)vt_CUseable_006614EC;
    self->user = nullptr;
    self->hotspot = nullptr;
    self->focus = nullptr;
    self->computedHotspot[3] = 0.0f;
    self->computedHotspot[2] = 0.0f;
    self->computedHotspot[1] = 0.0f;
    self->computedHotspot[0] = 0.0f;
    self->state = 0;
    self->highlighted = false;
    self->canToggle = false;
    self->parent = nullptr;
    self->parentOffset = nullptr;
    self->animAssociation = nullptr;
    self->weaponHidden = 0;
    // begin, end and capacity of the vector of AI use flags
    AT(void*, self, 0x1F0) = nullptr;
    AT(void*, self, 0x1F4) = nullptr;
    AT(void*, self, 0x1F8) = nullptr;

    Frame_t* frame = FindFrame_005BB600(ClumpOf(self), "hotspot");
    if (frame) {
        BringUpToDate(frame);
        self->hotspot = (Vec3*)frame->world.m[3];
    } else {
        self->hotspot = (Vec3*)PositionOf(self);
    }

    frame = FindFrame_005BB600(ClumpOf(self), "focus");
    if (!frame) {
        frame = RootFrame(self);
    }
    BringUpToDate(frame);
    self->focus = (Vec3*)frame->world.m[3];

    if (g_GameState_006D3834 == 1) {
        int32_t missingType = 0;
        if (CUseable_IsUseAnimLoaded_004894C0(self, &missingType) == 0) {
            // The message is built but never shown.
            char message[200];
            const char* animName = CPedBodyAnim_t_GetBodyAnimName_00489520(missingType + kFirstUseAnim);
            _snprintf(message, sizeof(message),
                "Anim %s is not loaded for %s : see JohnG about updating the makeallanims.bat file for this level",
                animName, self->name);
        }
    }
    if (!((CTypeData*)self->typeData)->hasModel) {
        CEntity_SetGridExcluded_004E86D0(self, 1);
    }
    return self;
}

// ---- Helicopter ----------------------------------------------------------------------------------

static inline HeliSearchlight_t* SearchlightOf(neo_CHelicopter* heli)
{
    return (HeliSearchlight_t*)heli->searchlight;
}

// Creates the light entity of the searchlight and places it at the matrix.
// @fn 0x005372D0 void(ecx,s0)
extern "C" void HeliSearchlight_t_CreateLight_005372D0(HeliSearchlight_t* self, const Matrix* matrix)
{
    CEntityLight* created = (CEntityLight*)CreateEntityByName_004E18E0(self->lightName, "Flipperlight_(L)");
    self->light = created;
    CEntityLight_SetLightType_0052D810(created, kLightTypeSpot);
    AT(uint8_t, self->light, 0x226) = 1;  // a real light
    CEntityLight_SetConeAngle_0052D100(self->light, 14.0f);
    CEntityLight_SetRadius_0052D0E0(self->light, 25.0f);
    Vec4 colour = {0.95f, 0.95f, 1.0f, 1.0f};
    CEntityLight_SetColour_00403201(self->light, &colour);

    self->light->affectsMask = 1;
    self->light->affectsMaskDefault = 1;
    self->light->hasLensFlare = false;
    self->light->lightFog = false;
    self->light->lensFlareSize = 1.0f;
    self->light->lensFlareIntensity = 0xC4;
    self->light->hasSearchlightCone = true;

    CEntityLight* light = self->light;
    light->effectType = 0;
    light->effectTimeLeft = 0;
    light->effectDuration = 0;
    light->flickerOnTime = 0;
    light->flickerOffTime = 0;
    AT(int32_t, light, 0x1D8) = 0;
    light->switchOffAfterDuration = false;
    AT(uint8_t, light, 0x229) = 1;
    CEntityLight_TurnOn_0052D410(self->light);
    CallThis<void>(VFUNC(self->light, 0x40), self->light, matrix);  // Spawn
}

// Is the entity inside the cone of the searchlight? Nothing is tested for obstacles in between.
// @fn 0x00538580 al(ecx,s0)
extern "C" bool HeliSearchlight_t_IsEntityInBeam_00538580(HeliSearchlight_t* self, CEntity* entity)
{
    if (!self->light->isOn) {
        return false;
    }
    float toEntity[4] = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Sub_0060D830(toEntity, PositionOf(entity), &AT(float, self->light, 0x240));
    const Frame_t* lightFrame = ((Light_t*)self->light->light)->frame;
    float distance = Vec3_Dot_0060D8E0(toEntity, lightFrame->local.m[2]);
    if (!(distance > 0.0f)) {
        return false;
    }

    const Light_t* light = (const Light_t*)self->light->light;
    float radius = light ? light->radius : 0.0f;
    if (!((double)radius + 1.0 > (double)distance)) {
        return false;
    }
    float coneAngle = light ? light->coneAngle : 0.0f;
    float cosine = (float)((double)distance / Vec3_Length_0060DA40(toEntity));
    float third = (float)((double)coneAngle / 3.0);
    float limit = (float)cos(third);
    return cosine > limit;
}

// Constructor.
// @fn 0x00539B00 eax(ecx,s0)
extern "C" neo_CHelicopter* CHelicopter_CHelicopter_00539B00(neo_CHelicopter* self, word_t instanceData)
{
    CEntity_Constructor_004E6750(self, instanceData);
    self->vtable = (void**)vt_neo_CHelicopter_00661B34;
    HeliDetector_t_ClearDetector_005373F0((HeliDetector_t*)self->detector);
    HeliSearchlight_t_HeliSearchlight_t_00537AE0(SearchlightOf(self));

    for (int i = 3; i >= 0; --i) {
        self->targetPosition[i] = 0.0f;
    }
    for (int i = 3; i >= 0; --i) {
        self->currentPosition[i] = 0.0f;
    }
    self->heading = 0.0f;
    self->targetHeading = 0.0f;
    self->yawRate = 0.0f;
    AT(float, self, 0x298) = 0.0f;
    self->speedSetting = 0.5f;
    for (int i = 0; i < 4; ++i) {
        self->acceleration[i] = 0.0f;
    }
    for (int i = 0; i < 4; ++i) {
        self->smoothedVelocity[i] = 0.0f;
    }
    for (int i = 3; i >= 0; --i) {
        self->velocity[i] = 0.0f;
    }
    self->isMoving = false;
    self->targetSpotted = false;
    AT(float, self, 0x2D8) = 0.2f;  // time until the next shot
    self->snapToTarget = false;
    AT(float, self, 0x2DC) = 0.2f;  // time between shots
    self->slowAtTarget = false;
    self->approachOption = false;
    self->thrust = 1.0f;
    self->mass = 1.0f;
    self->maxTurnAngle = 180.0f;
    for (int i = 0; i < 4; ++i) {
        self->wind[i] = 0.0f;
    }
    AT(uint8_t, self, 0x2FC) = 0;
    AT(float, self, 0x300) = 0.3f;

    const int kNumParts = 40;  // records of 0x5C bytes, purpose unknown
    for (int i = 0; i < kNumParts; ++i) {
        Sub_00539AB0(&AT(uint8_t, self, 0x304 + i * 0x5C));
    }

    AT(float, self, 0x1164) = 5.0f;
    self->spotlightBone = nullptr;
    self->topRotorBone = nullptr;
    AT(float, self, 0x1168) = 25.0f;
    self->pathActive = 0;
    AT(float, self, 0x116C) = 10.0f;
    AT(float, self, 0x1170) = 0.6f;
    AT(float, self, 0x1174) = 0.4f;
    AT(float, self, 0x1178) = 0.4f;
    AT(float, self, 0x15A4) = 0.0f;
    AT(float, self, 0x15A8) = 0.0f;
    String_t_String_t_005FDA60((String_t*)&self->pointName);
    String_t_String_t_005FDA60((String_t*)&self->pathName);
    for (int i = 3; i >= 0; --i) {
        self->pathLookAt[i] = 0.0f;
    }
    return self;
}

// Continues a paused path. It means to go on from the nearest point, but the comparison is the wrong
// way round in the original: it picks the point that is farthest away. Returns whether it was paused.
// @fn 0x0053A000 al(ecx)
extern "C" bool CHelicopter_ResumePath_0053A000(neo_CHelicopter* self)
{
    bool resumed = false;
    if (self->pathPaused == 1) {
        self->pathActive = 1;
        HeliPath_t* path = FindHeliPath_00539E40(self->pathName);
        if (path) {
            float best = 0.0f;
            for (uint32_t i = 0; i < path->count; ++i) {
                HeliPoint_t* point = FindHeliPoint_00539E20(HeliPath_t_GetPointName_00537AC0(path, i));
                float toPoint[4] = {0.0f, 0.0f, 0.0f, 0.0f};
                Vec3_Sub_0060D830(toPoint, point->position, PositionOf(self));
                float distance = Vec3_Length_0060DA40(toPoint);
                if (best < distance) {
                    best = distance;
                    self->pathIndex = (int32_t)i;
                }
            }
        }
        self->isMoving = false;
        CHelicopter_SetSearchlightLookAt_00537880(self, self->pathLookAt);
        resumed = true;
    }
    self->pathPaused = 0;
    return resumed;
}

// Follows the active path: aims the searchlight along the way while flying, and flies to the next
// point after arriving.
// @fn 0x0053A0E0 void(ecx)
extern "C" void CHelicopter_UpdatePath_0053A0E0(neo_CHelicopter* self)
{
    if (self->pathActive != 1) {
        return;
    }
    String_t* pointName = (String_t*)&self->pointName;

    if (self->isMoving && pointName->length != 0) {
        HeliPoint_t* point = FindHeliPoint_00539E20(pointName->text);
        if (point) {
            float direction[4];
            Vec3Sub_00415CA0(direction, point->position, PositionOf(self));
            // the level flight direction, kept in the searchlight at +7C
            AT(float, self, 0x240) = direction[0];
            AT(float, self, 0x244) = 0.0f;
            AT(float, self, 0x248) = direction[2];
            AT(float, self, 0x24C) = direction[3];
        }
        return;
    }

    HeliPath_t* path = FindHeliPath_00539E40(self->pathName);
    self->pathIndex += 1;
    if ((uint32_t)self->pathIndex == path->count) {
        self->pathIndex = self->pathLoops ? 0 : self->pathIndex - 1;
    }
    const char* nextName = HeliPath_t_GetPointName_00537AC0(path, (uint32_t)self->pathIndex);
    if (String_t_Equals_005FDA80(pointName, nextName)) {
        HeliPoint_t* point = FindHeliPoint_00539E20(pointName->text);
        float toPoint[4] = {0.0f, 0.0f, 0.0f, 0.0f};
        Vec3_Sub_0060D830(toPoint, point->position, PositionOf(self));
        float arriveDistance = self->slowAtTarget ? 1.5f : 2.0f;
        if (arriveDistance > Vec3_Length_0060DA40(toPoint)) {
            return;  // already there
        }
    }
    bool isLastPoint = (!self->pathLoops && (uint32_t)self->pathIndex == path->count - 1) || path->count == 1;
    CHelicopter_FlyToPoint_00539ED0(self, nextName, false, isLastPoint);
}

// Fills the path from a comma-separated list of point names. Returns false at the first unknown name.
// Original bugs, kept: the old array is freed without its count word (and only its first string is
// destroyed), and the copy of the list leaks when a name is unknown.
// @fn 0x0053A270 al(ecx,s0)
extern "C" bool HeliPath_t_Parse_0053A270(HeliPath_t* self, const char* pointNames)
{
    String_t* oldPoints = self->points;
    if (oldPoints) {
        String_t_Dtor_005FDB40(oldPoints);
        Mem_Free_00580EF0(oldPoints);
        self->points = nullptr;
        self->count = 0;
    }
    if (!pointNames || pointNames[0] == '\0') {
        return true;
    }

    uint32_t size = (uint32_t)strlen(pointNames) + 1;
    char* names = (char*)Mem_Alloc_00580ED0(size);
    memcpy(names, pointNames, size);
    self->count = 1;
    for (const char* c = names; *c != '\0'; ++c) {
        if (*c == ',') {
            self->count += 1;
        }
    }

    // new String_t[count]: the count is stored in front of the array
    uint32_t count = self->count;
    uint32_t bytes = ArrayBytes(count, 8);
    bytes = bytes > 0xFFFFFFFFu - 4 ? 0xFFFFFFFFu : bytes + 4;
    uint32_t* block = (uint32_t*)Mem_Alloc_00580ED0(bytes);
    String_t* points = nullptr;
    if (block) {
        points = (String_t*)(block + 1);
        block[0] = count;
        VectorConstructorIterator_004149D0(points, 8, (int32_t)count, (void*)&String_t_String_t_005FDA60);
    }
    self->points = points;
    for (uint32_t i = 0; i < self->count; ++i) {
        String_t_Dtor_005FDB40(&self->points[i]);
    }

    char* name = names;
    char* cursor = names;
    int32_t index = 0;
    for (;;) {
        ++cursor;
        bool atEnd = *cursor == '\0';
        if (*cursor != ',' && !atEnd) {
            continue;
        }
        *cursor = '\0';
        if (!FindHeliPoint_00539E20(name)) {
            return false;
        }
        CStrId_t_SetString_005FDD60(&self->points[index], name);
        ++index;
        if (atEnd) {
            break;
        }
        name = cursor + 1;
    }
    Mem_Free_00580EF0(names);
    return true;
}

// Places the helicopter in the world, creates its searchlight and looks up its moving parts.
// @fn 0x0053A450 void(ecx,s0)
extern "C" void CHelicopter_Spawn_0053A450(neo_CHelicopter* self, const Matrix* matrix)
{
    CEntity_PlaceInWorld_004E8350(self, matrix);
    CallThis<void>(VFUNC(self, 0x10), self);
    CEntity_SetForceVisible_004E1CE0(self, true);
    self->flags |= 0x200010;
    self->forcedRenderFrame = g_FrameCounter_00697ED4;
    CopyVec4(self->targetPosition, PositionOf(self));
    CopyVec4(self->currentPosition, PositionOf(self));

    HeliSearchlight_t* searchlight = SearchlightOf(self);
    searchlight->owner = self;
    String_t suffix;
    String_t lightName;
    String_t* suffixText = String_t_String_t_005FDE50(&suffix, "_Searchlight");
    ConcatStringString_005FDE90(&lightName, (String_t*)&self->name, suffixText);
    String_t_AssignString_005FDD40((String_t*)&searchlight->lightName, &lightName);
    String_t_Dtor_005FDB40(&lightName);
    String_t_Dtor_005FDB40(&suffix);

    Matrix lightMatrix = {};
    lightMatrix.m[3][3] = 1.0f;
    Matrix_SetIdentity_0057E390(&lightMatrix);
    HeliSearchlight_t_CreateLight_005372D0(searchlight, &lightMatrix);

    self->topRotorBone = FindFrame_005BB600(ClumpOf(self), "toprotor");
    self->spotlightBone = FindFrame_005BB600(ClumpOf(self), "SPOTLIGHT");
    // level numbers, stored as whole words
    AT(int32_t, self, 0x15DC) = FindLevelIndexByName_004CFA50("A03_Neighbourhood");
    AT(int32_t, self, 0x15E0) = FindLevelIndexByName_004CFA50("A12_Plaza");
    AT(int32_t, self, 0x15E4) = FindLevelIndexByName_004CFA50("A14_SugarFactory");
    CHelicopter_UpdateAll_0053A3E0(self);
}

// True while the iterator stands on an entry.
static inline bool IsValid(const HeliMapIterator* it)
{
    if (!it->buckets || it->bucket >= kHeliMapBuckets) {
        return false;
    }
    const HeliMapBucket* bucket = &it->buckets[it->bucket];
    int32_t size = bucket->begin ? (int32_t)(bucket->end - bucket->begin) : 0;
    return it->item < size;
}

// The item the iterator stands on, with the checked vector's range test.
static inline void* CurrentItem(const HeliMapIterator* it)
{
    const HeliMapBucket* bucket = &it->buckets[it->bucket];
    if (!bucket->begin || (uint32_t)it->item >= (uint32_t)(bucket->end - bucket->begin)) {
        _invalid_parameter_noinfo_00618954();
    }
    return bucket->begin[it->item].item;
}

// Deletes every helicopter path and point and empties both maps.
// @fn 0x0053A6E0 void()
extern "C" void ClearHeliPathsAndPoints_0053A6E0()
{
    HeliMapIterator it = {g_HeliPaths_00759420, 0, 0};
    StringHashMap_t_First_005F9030(&it);
    while (IsValid(&it)) {
        HeliPath_t* path = (HeliPath_t*)CurrentItem(&it);
        if (path) {
            HeliPath_t_FreePoints_00537A80(path);
            Mem_Free_00580EF0(path);
        }
        StringHashMap_t_Next_005F9D40(&it);
    }
    StringHashMap_t_ClearBuckets_0053A600(g_HeliPaths_00759420);

    it.buckets = g_HeliPoints_00759320;
    it.bucket = 0;
    it.item = 0;
    StringHashMap_t_First_005F9030(&it);
    while (IsValid(&it)) {
        void* point = CurrentItem(&it);
        if (point) {
            Mem_Free_00580EF0(point);
        }
        StringHashMap_t_Next_005F9D40(&it);
    }
    StringHashMap_t_ClearBuckets_0053A600(g_HeliPoints_00759320);
}

// ---- CEntity -------------------------------------------------------------------------------------

// Keeps flags 0x800000 and 0x1000000 of an entity hanging from one the player can turn: the action
// button toggles between them, and the first is dropped once the other entity cannot be turned.
static void UpdateHangingFlags(CEntity* self)
{
    CPointMassPhysics* physics = (CPointMassPhysics*)self->physics;
    if (physics && ((CPhysicsTypeData*)physics->typeData)->physicsClass == kPhysicsClassHanging
        && ((CHangingPhysics*)physics)->attachedEntity) {
        CEntity* attached = (CEntity*)((CHangingPhysics*)physics)->attachedEntity;
        if ((attached->flags & kEntityFlag400000) != 0 && IsActionActive_004040A2(7, 0) != 0
            && g_Player_00789490->health > 0.0f) {
            CEntity_ToggleFlags_004E1990(self, kEntityFlag800000);
            CEntity_SetFlags74_00429450(self, kEntityFlag1000000, (self->flags & kEntityFlag800000) == 0);
            return;
        }
        attached = (CEntity*)((CHangingPhysics*)self->physics)->attachedEntity;
        if ((attached->flags & kEntityFlag400000) == 0 && (self->flags & kEntityFlag800000) != 0) {
            self->flags = (self->flags & ~kEntityFlag800000) | kEntityFlag1000000;
        }
    } else if ((self->flags & kEntityFlag800000) != 0) {
        self->flags &= ~(kEntityFlag800000 | kEntityFlag1000000);
    }
}

// Slows a sprinting ped without ground contact when its first collision line, with the end lowered by
// the probe length, hits nothing: he is running over an edge. (TestLineClear returns nonzero on a hit.)
static void DampSprintOverEdge(CPed* self)
{
    CCharacterPhysics* physics = (CCharacterPhysics*)self->physics;
    if (CPedBodyAnim_t_IsSprinting_004891D0((CPedBodyAnim_t*)self->m_pBodyAnim) == 0
        || (self->pedFlags & kPedFlag8) != 0 || physics->hasGroundContact != 0) {
        return;
    }
    ColLineList_t* lines = (ColLineList_t*)((CColData*)self->collisionObject)->instance->lines;
    if (!lines) {
        return;
    }
    ColLine_t line;
    CopyStruct48_00494630(&line, ColLineList_t_GetLine_004DB020(lines, 0));
    Vec4 end;
    end.x = line.End.x;
    end.z = line.End.z;
    end.w = AT(float, &line, 0x1C);
    end.y = line.End.y - g_GroundProbeLength_00698C7C;
    ColLine_t_SetEnd_0042E020(&line, &end);
    MarkIgnoreEntity_004D1040(self);
    if (ColLine_t_TestLineClear_004D6730(&line, 0xFBFFFFFE) == 0) {
        CCharacterPhysics_DampHorizontalVelocity_0058B8D0(physics);
    }
    PopIgnoreEntity_004D1030();
}

// Before the update of any entity: decals, animation, physics, and the attachment its type asks for.
// @fn 0x004E4B20 void(ecx)
extern "C" void CEntity_PreUpdate_004E4B20(CEntity* self)
{
    CEntity_UpdateDecals_004E3300(self);
    if (g_IsLevelStreamed_00789461) {
        CEntity_UpdateBoundingCentre_004E3450(self);
    }
    UpdateHangingFlags(self);
    if ((self->flags & kEntityFlag800) != 0) {
        return;
    }

    if (self->entityAnim) {
        CEntityAnim_Update_004033CC(self->entityAnim, self);
    }
    CPointMassPhysics* physics = (CPointMassPhysics*)self->physics;
    if (physics && physics->isAwake != 0) {
        CallThis<void>(VFUNC(physics, 0x48), physics);
        CallThis<void>(VFUNC(self->physics, 0x8), self->physics);
        if ((self->classFlags & kPedClassMask) != kPedClassMask) {
            CallThis<void>(VFUNC(self->physics, 0xC), self->physics);
        } else {
            DampSprintOverEdge((CPed*)self);
        }
    }

    CEntity_UpdateAnimation_004E20E0(self);
    self->flags &= 0xFFF8FFFF;
    if ((self->flags & kEntityFlag200) != 0) {
        self->attachParent = FindEntityByName_004EC530(((CTypeData*)self->typeData)->attachEntityName);
        // the bone is looked up in this entity's own model
        Frame_t* bone = FindFrame_005BB600(ClumpOf(self), ((CTypeData*)self->typeData)->attachEntityToHelper);
        self->flags &= ~kEntityFlag200;
        self->attachFrame = bone;
    }
}

// ---- Model lists ---------------------------------------------------------------------------------

// Loads a texture dictionary and, if given, a file of models that use it. "_USE_WORLD_TXD_" stands for
// the dictionary of the level. Returns 1 on success.
// @fn 0x005BC3D0 eax(ecx,s0,s1)
extern "C" int32_t ModelList_t_Load_005BC3D0(ModelList_t* self, const char* texturesName, const char* modelsName)
{
    TextureDictionary_t* dictionary;
    if (strcmp(texturesName, "_USE_WORLD_TXD_") == 0) {
        dictionary = g_SharedTexDictionary_0078B2B0;
    } else {
        dictionary = TextureDictionary_t_Load_005CBF20(texturesName, nullptr);
    }
    self->texDictionary = dictionary;
    if (!dictionary) {
        return 0;
    }
    TextureDictionary_t_SetCurrent_005CA4C0(dictionary);
    if (!modelsName) {
        return 1;
    }

    PtrList_t clumps = {0, nullptr, nullptr, nullptr};
    self->clumpData = LoadClumpFile_005CC010(modelsName, &clumps);
    if (!self->clumpData) {
        PtrList_t_Clear_00605A80(&clumps);
        return 0;
    }
    clumps.cursor = clumps.head;
    self->count = clumps.count;
    if (clumps.count == 0) {
        PtrList_t_Clear_00605A80(&clumps);
        return 0;
    }

    self->entries = (ModelEntry_t*)Mem_Alloc_00580ED0(ArrayBytes((uint32_t)clumps.count, 0x28));
    for (int32_t i = 0; clumps.cursor && clumps.cursor->data; ++i) {
        Clump_t* clump = (Clump_t*)clumps.cursor->data;
        Matrix_SetIdentity_0057E390(&clump->rootFrame->local);
        self->entries[i].clump = clump;
        ClumpBounds bounds;
        const ClumpBounds* filled = Clump_t_ComputeBounds_005BBF00(clump, &bounds);
        memcpy(self->entries[i].bounds, filled, sizeof(ClumpBounds));
        AT(uint8_t, &self->entries[i], 0x24) = 0;
        clumps.cursor = clumps.cursor->next;
    }
    PtrList_t_Clear_00605A80(&clumps);
    return 1;
}

// ---- Removing entities ---------------------------------------------------------------------------

// Returns the entity at the list's cursor and moves the cursor on.
static inline CEntity* TakeNext(PtrList_t* list)
{
    PtrListNode_t* node = list->cursor;
    if (!node) {
        return nullptr;
    }
    CEntity* entity = (CEntity*)node->data;
    list->cursor = node->next;
    return entity;
}

static inline CEntity* CurrentEntity(const PtrList_t* list)
{
    return list->cursor ? (CEntity*)list->cursor->data : nullptr;
}

static inline bool IsHunterClass(const CEntity* entity)
{
    return (entity->classFlags & kHunterClassMask) == kHunterClassMask;
}

// Removes an entity of the dynamic list: at once, or by letting it drop dead.
static void RemoveDynamicEntity(CEntity* entity, int32_t immediately)
{
    if (immediately == 0) {
        CAutoPed_DropDeadStop_0051D600(entity);
        return;
    }
    if (IsHunterClass(entity)) {
        cAI_Manager_t_OnEntityRemoved_004C69E0(g_AiManager_006E5F78, entity);
    }
    CEntity_OnRemoved_004E4A00(entity);
}

// Destroys an entity for a script: looks for it in the dynamic and then in the static list, keeping the
// list's cursor on the entity it was at. Returns 1 if it was found.
// @fn 0x005E0FF0 eax(s0,s1)
extern "C" int32_t DestroyEntity_005E0FF0(CEntity* entity, int32_t immediately)
{
    CEntity_SetHealth_004E1D20(entity, -1.0f);

    PtrList_t* list = &g_DynamicEntities_00757624;
    CEntity* current = CurrentEntity(list);
    if (current == entity) {
        RemoveDynamicEntity(current, immediately);
        return 1;
    }
    list->cursor = list->head;
    for (CEntity* other = TakeNext(list); other; other = TakeNext(list)) {
        if (other == entity) {
            if (current) {
                list->cursor = (PtrListNode_t*)current->listNode;
            }
            RemoveDynamicEntity(other, immediately);
            return 1;
        }
    }

    list = &g_StaticEntities_007575EC;
    current = CurrentEntity(list);
    if (current == entity) {
        CAutoPed_DropDeadStop_0051D600(current);
        return 1;
    }
    list->cursor = list->head;
    for (CEntity* other = TakeNext(list); other; other = TakeNext(list)) {
        if (other == entity) {
            if (current) {
                list->cursor = (PtrListNode_t*)current->listNode;
            }
            if (IsHunterClass(other)) {
                CAutoPed_DropDeadStop_0051D600(other);
            } else {
                CallThis<void>(VFUNC(other, 0x58), other, (int32_t)0);
            }
            return 1;
        }
    }
    return 0;
}

// ---- Scripted searchlights -----------------------------------------------------------------------

static inline void SetConeEnabled(SearchLight_t* self, uint8_t enabled)
{
    if (self->cone) {
        AT(uint8_t, self->cone, 0x0) = enabled;
    }
}

// Switches the search light to a mode by name: "Off", "Track" or "Freeze". Other names do nothing.
// @fn 0x005F8E50 void(ecx,s0)
extern "C" void SearchLight_t_SetMode_005F8E50(SearchLight_t* self, const char* modeName)
{
    String_t mode;
    String_t_String_t_005FDE50(&mode, modeName);
    if (String_t_Equals_005FDA80(&mode, "Off")) {
        SetConeEnabled(self, 0);
        self->mode = kSearchLightOff;
    } else if (String_t_Equals_005FDA80(&mode, "Track")) {
        SetConeEnabled(self, 1);
        self->mode = kSearchLightTrack;
        CopyVec4(self->moveStartPosition, self->aimPosition);
        self->moveStartTime = (float)((double)g_GameTimeMs_006ECE6C / 1000.0);
    } else if (String_t_Equals_005FDA80(&mode, "Freeze")) {
        SetConeEnabled(self, 1);
        self->mode = kSearchLightFreeze;
    }
    String_t_Dtor_005FDB40(&mode);
}

// Ties the search light to an entity and creates its light cone.
// @fn 0x005F9090 void(ecx,s0,s1,s2)
extern "C" void SearchLight_t_Init_005F9090(SearchLight_t* self, CEntity* entity, float angle, float length)
{
    self->angle = angle;
    self->mode = kSearchLightOff;
    if (!entity) {
        return;
    }
    self->entity = entity;
    CallThis<void>(VFUNC(entity, 0x10), entity);
    CEntity_SetForceVisible_004E1CE0((CEntity*)self->entity, true);

    Matrix rotation = {};
    rotation.m[3][3] = 1.0f;
    Matrix_SetRotateAxisAngle_0057E440(&rotation, &g_AxisY_006B3228, -90.0f);

    LightCone_t* cone = (LightCone_t*)Mem_Alloc_00580ED0(0x84);
    if (cone) {
        CEntity* owner = (CEntity*)self->entity;
        cone = LightCone_t_LightCone_t_005FC110(cone, owner, &RootFrame(owner)->local, "scripted", length, angle,
            &rotation);
    }
    self->cone = cone;
    AT(uint8_t, cone, 0x0) = 1;  // enabled; not checked for null in the original
    CopyVec4(&AT(float, self, 0x8), PositionOf((CEntity*)self->entity));
}
