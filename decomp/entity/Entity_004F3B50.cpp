// Reading a collectable type's record, and the per-frame updates of sliding doors and triggers.
#include "mh2/types.h"
#include "mh2/call.h"
#include "mh2/crt.h"
#include "mh2/math.h"
#include "mh2/classes/CColData.h"
#include "mh2/classes/CCollectableTypeData.h"
#include "mh2/classes/CEntity.h"
#include "mh2/classes/CIniFileHandler.h"
#include "mh2/classes/CPlayer.h"
#include "mh2/classes/CPointMassPhysics.h"
#include "mh2/classes/CSlideDoor.h"
#include "mh2/classes/CSlideDoorTypeData.h"
#include "mh2/classes/CText.h"
#include "mh2/classes/CTrigger.h"
#include "mh2/classes/ColArchetype_t.h"
#include "mh2/classes/ColBox_t.h"
#include "mh2/classes/ColLine_t.h"
#include "mh2/classes/ColResult_t.h"
#include "mh2/classes/ColSphere_t.h"
#include "mh2/classes/Frame_t.h"
#include "mh2/classes/LinkedList_t.h"
#include "mh2/classes/PtrListNode_t.h"
#include "mh2/classes/PtrList_t.h"
#include "mh2/classes/String_t.h"
#include "mh2/classes/ViewFrustum_t.h"

typedef uint16_t wchar16;

extern "C" {
extern CIniFileHandler g_IniFileHandler_006ECD10;
extern CPlayer* g_Player_00789490;
extern CText g_GlobalText_0075FC9C;
extern ViewFrustum_t g_ViewFrustum_0077D6B0;
extern ColResult_t** g_QueryResults_00705268;
extern uint32_t g_QueryResultCount_0070526C;
extern uint32_t g_GameTimeMs_006ECE6C;
extern int32_t g_CutsceneRunning_0078D584;
extern int32_t g_Unknown_007894A4;  // set when a level starts without a player
extern const Vec4 g_AxisX_006B3218;
extern const Vec4 g_AxisY_006B3228;
extern const Vec4 g_AxisZ_006B3238;
extern Vec4 g_ZeroVector_0076CAC0;

// @abi 0x005FDA80 al(ecx,s0)
bool String_t_Equals_005FDA80(String_t* self, const char* other);
// @abi 0x005FDA60 eax(ecx)
void* String_t_String_t_005FDA60(String_t* self);
// @abi 0x005FDB40 void(ecx)
void String_t_Dtor_005FDB40(String_t* self);
// @abi 0x0053B8F0 void(ecx,s0)
void CIniFileHandler_ReadString_0053B8F0(CIniFileHandler* self, void* string);
// @abi 0x0053B6D0 void(ecx,s0)
void CIniFileHandler_ReadInt_0053B6D0(CIniFileHandler* self, int32_t* value);
// @abi 0x0053B260 eax(ecx,s0)
int32_t CIniFileHandler_ReadFloat_0053B260(CIniFileHandler* self, float* value);
// @abi 0x0053B490 eax(ecx,s0,s1,s2)
int32_t CIniFileHandler_ReadVec3_0053B490(CIniFileHandler* self, float* x, float* y, float* z);
// @abi 0x0053B640 void(ecx,s0,s1,s2,s3)
void CIniFileHandler_ReadFloat4_0053B640(CIniFileHandler* self, float* a, float* b, float* c, float* d);
// @abi 0x005250F0 eax(s0)
int32_t Collectable_TypeFromName_005250F0(String_t* name);
// @abi 0x004EF760 al(ecx,s0)
bool CUseableTypeData_ParseField_004EF760(CUseableTypeData* self, String_t* key);

// @abi 0x00414BF0 eax(ecx,s0)
void* Vec4_t_Set_00414BF0(void* self, const void* value);
// @abi 0x0060D800 void(s0,s1,s2)
void Vec3_Add_0060D800(void* out, const void* a, const void* b);
// @abi 0x0060D830 void(s0,s1,s2)
void Vec3_Sub_0060D830(void* out, const void* a, const void* b);
// @abi 0x0060D860 void(s0,s1,s2)
void Vec3_Scale_0060D860(void* out, const void* a, float scale);
// @abi 0x0060D8C0 void(s0,s1)
void Vec3_Negate_0060D8C0(void* out, const void* a);
// @abi 0x0060D8E0 st0(s0,s1)
float Vec3_Dot_0060D8E0(const void* a, const void* b);
// @abi 0x0060DA40 st0(s0)
float Vec3_Length_0060DA40(const void* v);
// @abi 0x00580390 void(ecx,s0,s1)
void Vec3_RotateBy_00580390(Vec4* self, const Vec4* v, const Matrix* matrix);
// @abi 0x00522EF0 eax(ecx,s0,s1)
Vec4* Vec4_RotatedBy_00522EF0(const Vec4* self, Vec4* out, const Matrix* matrix);
// @abi 0x004952D0 eax(s0,s1,s2)
Vec4* Vec4Scale_004952D0(Vec4* out, float scale, const Vec4* v);
// @abi 0x00414C60 eax(ecx,s0)
void* Vec3ScaleAssign_00414C60(void* self, float scale);
// @abi 0x00414C40 eax(ecx,s0)
void* Vec3AddAssign_00414C40(void* self, const void* other);
// @abi 0x00415CA0 eax(s0,s1,s2)
void* Vec3Sub_00415CA0(void* out, const void* a, const void* b);
// @abi 0x0041A840 void(ecx)
void Vec3Normalise_0041A840(void* self);
// @abi 0x004AFA00 eax(s0,s1,s2)
Vec4* VectorDivide_004AFA00(Vec4* out, const void* v, float divisor);
// @abi 0x004308D0 eax(s0,s1,s2)
Vec4* VectorAdd_004308D0(Vec4* out, const void* a, const void* b);
// @abi 0x0043E9D0 eax(s0,s1)
Vec4* Vec3Negate_0043E9D0(Vec4* out, const void* v);
// @abi 0x00430900 eax(s0,s1,s2)
Vec4* VectorScale_00430900(Vec4* out, const void* v, float scale);
// @abi 0x0057F6A0 void(ecx,s0,s1)
void Matrix_Rotate_0057F6A0(Matrix* self, const void* axis, float angle);
// @abi 0x005C0820 void(ecx)
void Frame_t_MarkDirty_005C0820(Frame_t* self);

// @abi 0x00414DA0 st0()
float GetGameTimeSeconds_00414DA0();
// @abi 0x004892F0 st0()
float GetFrameDelta_004892F0();

// @abi 0x004E8890 void(ecx)
void CEntity_Update_004E8890(CEntity* self);
// @abi 0x004E60D0 void(ecx)
void CEntity_SetDynamic_004E60D0(CEntity* self);
// @abi 0x004E8280 void(ecx)
void CEntity_UpdateSectorAndGrid_004E8280(CEntity* self);
// @abi 0x004E3450 void(ecx)
void CEntity_UpdateBoundingCentre_004E3450(CEntity* self);
// @abi 0x004E4A00 void(ecx)
void CEntity_OnRemoved_004E4A00(CEntity* self);
// @abi 0x0058B470 void(ecx,s0)
void CPointMassPhysics_SetVelocity_0058B470(CPointMassPhysics* self, const Vec4* velocity);
// @abi 0x004D30A0 void(ecx,s0)
void CColData_ResetToMatrix_004D30A0(CColData* self, Matrix* matrix);
// @abi 0x00530850 eax(ecx,s0)
int32_t CSlideDoor_SetState_00530850(CSlideDoor* self, int32_t state);

// @abi 0x00605A80 void(ecx)
void PtrList_t_Clear_00605A80(PtrList_t* self);
// @abi 0x0052D590 eax(ecx,s0,s1)
PtrListNode_t* PtrList_t_MoveNodeTo_0052D590(PtrList_t* self, PtrListNode_t* node, PtrList_t* dest);
// @abi 0x00556F10 eax(ecx,s0)
PtrListNode_t* PtrList_t_PushFront_00556F10(PtrList_t* self, void* data);
// @abi 0x004EBA80 void(ecx,s0)
void LinkedList_t_Remove_004EBA80(void* self, void* node);

// @abi 0x00414A60 eax(ecx)
ColLine_t* ColLine_t_ColLine_t_00414A60(ColLine_t* self);
// @abi 0x00415CF0 eax(ecx,s0,s1)
ColLine_t* ColLine_t_ColLine_t_00415CF0(ColLine_t* self, const Vec4* start, const Vec4* end);
// @abi 0x00414D40 void(ecx,s0,s1)
void ColLine_t_Set_00414D40(ColLine_t* self, const Vec4* start, const Vec4* end);
// @abi 0x004D62E0 eax(ecx,s0,s1,s2)
int32_t ColLine_t_IsSightBlocked_004D62E0(ColLine_t* self, uint32_t mask, int32_t testMeshes, int32_t testShapes);
// @abi 0x004DEB10 eax(ecx)
void* ColResult_t_Constructor_004DEB10(ColResult_t* self);
// @abi 0x004A1860 eax(ecx,s0)
void* CopyStruct28_004A1860(void* self, const void* other);
// @abi 0x004D88E0 eax(s0,s1,s2,s3)
int32_t Line_HitSphere_004D88E0(ColLine_t* line, ColSphere_t* sphere, ColResult_t* result, float* distance);
// @abi 0x004D7D00 eax(s0,s1)
int32_t Line_TestSphere_004D7D00(ColLine_t* line, ColSphere_t* sphere);
// @abi 0x004D8540 eax(s0,s1)
int32_t Sphere_TestSphere_004D8540(const ColSphere_t* a, const ColSphere_t* b);
// @abi 0x004D67E0 eax(s0,s1)
int32_t Sphere_IntersectsBox_004D67E0(const ColSphere_t* sphere, const ColBox_t* box);
// @abi 0x004DE2E0 eax(ecx,s0,s1)
int32_t ColSphere_t_FindEntityHits_004DE2E0(ColSphere_t* self, uint32_t skipClasses, int32_t boundsOnly);
// @abi 0x004D05E0 eax(ecx,s0,s1)
int32_t ColBox_t_FindEntityHits_004D05E0(ColBox_t* self, uint32_t skipMask, int32_t boundsOnly);
// The entities a line goes through (it clears the results, then calls ColLine_t_HitEntitiesAll).
// @abi 0x00531360 eax(ecx,s0,s1,s2,s3)
word_t SphereQuery_00531360(void* line, word_t skipMask, word_t a2, word_t a3, word_t a4);

// @abi 0x00531C80 void(ecx)
void CTrigger_UpdateAttachedVolume_00531C80(CTrigger* self);
// @abi 0x004033B6 void(ecx)
void CTrigger_CollectEntitiesInSphere_004033B6(CTrigger* self);
// @abi 0x005D2AD0 eax(ecx,s0)
int32_t CTrigger_WasEntityInside_005D2AD0(CTrigger* self, CEntity* entity);
// @abi 0x005321D0 void(ecx,s0)
void CTrigger_AddContactEntity_005321D0(CTrigger* self, ColResult_t* hit);
// @abi 0x00531740 void(ecx)
void CTrigger_SaveCheckpoint_00531740(CTrigger* self);

// @abi 0x005DF910 eax(s0)
CEScriptManager* FindManager_005DF910(CEntity* entity);
// @abi 0x005DF1B0 eax(ecx,s0)
CScriptVM* CEScriptManager_FindVM_005DF1B0(CEScriptManager* self, const char* scriptName);
// @abi 0x005DFCC0 eax(s0,s1)
int32_t TriggerEntityEvent_005DFCC0(CEntity* entity, int32_t eventId);
// @abi 0x005DF960 eax(s0,s1)
int32_t RestartEntityEvent_005DF960(CEntity* entity, int32_t eventId);
// @abi 0x005981B0 eax(ecx)
int32_t CPlayer_IsExecuting_005981B0(CPlayer* self);
// @abi 0x00515490 void(s0:b)
void SetCrawlEnabled_00515490(uint8_t enabled);
// @abi 0x004C5540 void(s0,s1)
void cDMAudio_PlayFrontEndSound_004C5540(int32_t sound, float volume);
// @abi 0x0056B730 eax(ecx,s0,s1)
wchar16* CText_GetText_0056B730(CText* self, const char* key, int32_t* outDuration);
// @abi 0x00589790 eax(s0)
int32_t ShowMessage_00589790(const wchar16* text);
}

enum { HOLSTER_BACK = 1, HOLSTER_BELT_RIGHT = 2, HOLSTER_BELT_LEFT = 3, HOLSTER_BELT_REAR = 4, HOLSTER_SPECIAL = 5 };
enum { SLIDE_AXIS_X = 0, SLIDE_AXIS_Y = 1, SLIDE_AXIS_Z = 2 };
enum { SLIDEDOOR_OPEN = 0, SLIDEDOOR_OPENING = 1, SLIDEDOOR_CLOSED = 2, SLIDEDOOR_CLOSING = 3 };
enum { TRIGGER_SPHERE = 1, TRIGGER_LINE = 2, TRIGGER_AXIS_BOX = 3, TRIGGER_CRAWL = 4 };
enum { SAVE_POINT_READY = 1, SAVE_POINT_USED = 2 };
enum { EVENT_ENTER = 4, EVENT_LEAVE = 5, EVENT_SAVE_POINT = 0xD, EVENT_FOCUS = 0x58 };
enum { HIT_ENTITY = 8 };                                // ColResult_t::hitKind
enum { ENTITY_DEACTIVATED = 2, ENTITY_REMOVED = 4 };    // CEntity::flags (?)
enum { CLASS_PLAYER = 0x20F };
enum { FILTER_PLAYER_ONLY = 0x200, FILTER_COLLECT_IN_SPHERE = 0x20000000 };  // CTrigger::filterMask

static const float kUnset = 3.4028234663852886e+38f;  // FLT_MAX

static inline Frame_t* RootFrame(const CEntity* entity)
{
    return *(Frame_t**)entity->clump;
}

static inline Vec4* PositionOf(const CEntity* entity)
{
    return (Vec4*)RootFrame(entity)->local.m[3];
}

static inline float GameTimeSeconds()
{
    return (float)((double)g_GameTimeMs_006ECE6C / 1000.0);
}

// ---------------------------------------------------------------- collectable types

static inline bool Is(String_t* key, const char* label)
{
    return String_t_Equals_005FDA80(key, label);
}

static inline void ReadString(void* string)
{
    CIniFileHandler_ReadString_0053B8F0(&g_IniFileHandler_006ECD10, string);
}

static inline void ReadFloat(float* value)
{
    CIniFileHandler_ReadFloat_0053B260(&g_IniFileHandler_006ECD10, value);
}

static inline void ReadVec3(Vec3* v)
{
    CIniFileHandler_ReadVec3_0053B490(&g_IniFileHandler_006ECD10, &v->x, &v->y, &v->z);
}

static inline void ReadQuat(Quat* q)
{
    CIniFileHandler_ReadFloat4_0053B640(&g_IniFileHandler_006ECD10, &q->x, &q->y, &q->z, &q->w);
}

static void ReadHolsterSlot(CCollectableTypeData* self)
{
    String_t name;
    String_t_String_t_005FDA60(&name);
    ReadString(&name);
    if (Is(&name, "BACK")) {
        self->holsterSlot = HOLSTER_BACK;
    } else if (Is(&name, "BELT_LEFT")) {
        self->holsterSlot = HOLSTER_BELT_LEFT;
    } else if (Is(&name, "BELT_RIGHT")) {
        self->holsterSlot = HOLSTER_BELT_RIGHT;
    } else if (Is(&name, "BELT_REAR")) {
        self->holsterSlot = HOLSTER_BELT_REAR;
    } else if (Is(&name, "SPECIAL")) {
        self->holsterSlot = HOLSTER_SPECIAL;
    } else {
        // The message is built but never shown.
        char message[80];
        sprintf(message, "Unrecognised holster slot name %s", name.text);
    }
    String_t_Dtor_005FDB40(&name);
}

// Reads a vector given in the modelling tool's axes (Z up) and stores it in the game's (Y up).
static void ReadZUpVec3(Vec3* out)
{
    Vec4 v = {0.0f, 0.0f, 0.0f, 0.0f};
    CIniFileHandler_ReadVec3_0053B490(&g_IniFileHandler_006ECD10, &v.x, &v.y, &v.z);
    out->x = v.x;
    out->y = v.z;
    out->z = -v.y;
}

// Handles one line of a collectable type's record; labels it does not know go to the useable type.
// @fn 0x004F3B50 al(ecx,s0)
extern "C" bool CCollectableTypeData_ParseField_004F3B50(CCollectableTypeData* self, String_t* key)
{
    if (Is(key, "COLLECTABLE_TYPE")) {
        String_t name;
        String_t_String_t_005FDA60(&name);
        ReadString(&name);
        self->collectableType = Collectable_TypeFromName_005250F0(&name);
        String_t_Dtor_005FDB40(&name);
        return true;
    }
    if (Is(key, "HOLSTER_SLOT")) {
        ReadHolsterSlot(self);
        return true;
    }
    if (Is(key, "TRAP_MODEL")) {
        ReadString(&self->trapModel);
        return true;
    }
    if (Is(key, "HOLSTER_MODEL")) {
        ReadString(&self->holsterModel);
        return true;
    }
    if (Is(key, "ATTACHABLE")) {
        CIniFileHandler_ReadInt_0053B6D0(&g_IniFileHandler_006ECD10, &self->attachable);
        return true;
    }
    if (Is(key, "USE_DELAY")) {
        ReadFloat(&self->useDelay);
        return true;
    }
    if (Is(key, "MODEL_USE_ANIM")) {
        ReadString(&self->modelUseAnim);
        return true;
    }
    if (Is(key, "HAND_ANIM")) {
        ReadString(&self->handAnim);
        return true;
    }
    if (Is(key, "MAX_ARM_PITCH")) {
        ReadFloat(&self->maxArmPitch);
        return true;
    }
    // Never true: the same label is handled above. The original tests it twice.
    if (Is(key, "ATTACHABLE")) {
        self->attachable = 1;
        return true;
    }
    if (Is(key, "SELECT_DELAY")) {
        ReadFloat(&self->selectDelay);
        return true;
    }
    if (Is(key, "MODEL_HOLSTER_ANIM")) {
        ReadString(&self->modelHolsterAnim);
        return true;
    }
    if (Is(key, "HOLSTER_TRANSLATION")) {
        ReadVec3(&self->holsterTranslation);
        // Crouching uses the same place until the record gives its own.
        if (self->crouchHolsterTranslation.x == kUnset)
            Vec4_t_Set_00414BF0(&self->crouchHolsterTranslation, &self->holsterTranslation);
        return true;
    }
    if (Is(key, "HOLSTER_ROTATION")) {
        ReadQuat(&self->holsterRotation);
        if (self->crouchHolsterRotation.x == kUnset)
            Vec4_t_Set_00414BF0(&self->crouchHolsterRotation, &self->holsterRotation);
        return true;
    }
    if (Is(key, "CROUCH_HOLSTER_TRANSLATION")) {
        ReadVec3(&self->crouchHolsterTranslation);
        return true;
    }
    if (Is(key, "CROUCH_HOLSTER_ROTATION")) {
        ReadQuat(&self->crouchHolsterRotation);
        return true;
    }
    if (Is(key, "GROUND_ROTATION_EULER")) {
        ReadVec3(&self->groundRotationEuler);
        return true;
    }
    if (Is(key, "GROUND_TRANSLATION")) {
        ReadVec3(&self->groundTranslation);
        return true;
    }
    if (Is(key, "STRAP1_TRANSLATION")) {
        ReadVec3(&self->strap1Translation);
        return true;
    }
    if (Is(key, "STRAP1_ROTATION")) {
        ReadQuat(&self->strap1Rotation);
        return true;
    }
    if (Is(key, "STRAP2_TRANSLATION")) {
        ReadVec3(&self->strap2Translation);
        return true;
    }
    if (Is(key, "STRAP2_ROTATION")) {
        ReadQuat(&self->strap2Rotation);
        return true;
    }
    if (Is(key, "TORCH_LIGHT")) {
        self->torchLight = 1;
        return true;
    }
    if (Is(key, "TORCH_LIGHT_POS")) {
        ReadZUpVec3(&self->torchLightPos);
        return true;
    }
    if (Is(key, "TORCH_LIGHT_ORIEN")) {
        ReadZUpVec3(&self->torchLightOrien);
        return true;
    }
    if (Is(key, "DISPLAY_SCALE")) {
        ReadFloat(&self->displayScale);
        return true;
    }
    if (Is(key, "MODEL_DISPLAY_ANIM")) {
        ReadString(&self->modelDisplayAnim);
        return true;
    }
    return CUseableTypeData_ParseField_004EF760(self, key);
}

// ---------------------------------------------------------------- sliding doors

// Has the door gone further than its slide distance from where this move began?
static bool HasSlidPast(const CSlideDoor* self, const Vec4* start)
{
    Vec4 moved = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Sub_0060D830(&moved, PositionOf(self), start);
    float distance = Vec3_Length_0060DA40(&moved);
    return self->slideDistance < distance;
}

// Puts the door exactly at the end of its slide and stops it.
static void StopAt(CSlideDoor* self, const Vec4* position)
{
    *PositionOf(self) = *position;
    CPointMassPhysics_SetVelocity_0058B470((CPointMassPhysics*)self->physics, &g_ZeroVector_0076CAC0);
}

// Moves the door with the entity it is attached to; both end positions shift by the same amount.
static void FollowAttachedEntity(CSlideDoor* self, Vec4* closedPosition, Vec4* openPosition)
{
    Vec4 target = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Add_0060D800(&target, PositionOf((CEntity*)self->attachedEntity), self->attachedOffset);
    Vec4 shift = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Sub_0060D830(&shift, &target, closedPosition);

    Vec4 position = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Add_0060D800(&position, PositionOf(self), &shift);
    *PositionOf(self) = position;
    Vec4 closed = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Add_0060D800(&closed, closedPosition, &shift);
    *closedPosition = closed;
    Vec4 open = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Add_0060D800(&open, openPosition, &shift);
    *openPosition = open;

    Frame_t_MarkDirty_005C0820(RootFrame(self));
    if (self->collisionObject)
        CColData_ResetToMatrix_004D30A0((CColData*)self->collisionObject, &RootFrame(self)->local);
    CEntity_UpdateSectorAndGrid_004E8280(self);
    if (!(self->flags & 0x400))
        CallThis<void>(VFUNC(self, 0x50), self, (int32_t)0);
    CEntity_UpdateBoundingCentre_004E3450(self);
}

// Slides the door between its closed and open positions and stops it at either end.
// @fn 0x00530AF0 void(ecx)
extern "C" void CSlideDoor_Update_00530AF0(CSlideDoor* self)
{
    Vec4* closedPosition = (Vec4*)self->closedPosition;
    Vec4* openPosition = (Vec4*)self->openPosition;

    CEntity_Update_004E8890(self);

    Vec4 worldVelocity = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec4 velocity = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec4 axis = {0.0f, 0.0f, 0.0f, 0.0f};
    switch (((CSlideDoorTypeData*)self->typeData)->slideAxis) {
    case SLIDE_AXIS_X:
        axis = g_AxisX_006B3218;
        break;
    case SLIDE_AXIS_Y: {
        Vec4 down = {0.0f, 0.0f, 0.0f, 0.0f};
        Vec3_Negate_0060D8C0(&down, &g_AxisY_006B3228);
        axis = down;
        break;
    }
    case SLIDE_AXIS_Z:
        axis = g_AxisZ_006B3238;
        break;
    }

    AT(uint8_t, self, 0x1BB) = 0;  // opening this frame
    AT(uint8_t, self, 0x1BC) = 0;  // closing this frame
    self->blocked = false;         // set below while the door moves, so the name is doubtful (?)

    // The open position lies the slide distance back along the axis.
    Vec4 worldAxis = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_RotateBy_00580390(&worldAxis, &axis, &RootFrame(self)->local);
    const float tiny = 9.999999747378752e-06f;
    if (__builtin_fabsf(worldAxis.x) > tiny || __builtin_fabsf(worldAxis.y) > tiny || __builtin_fabsf(worldAxis.z) > tiny) {
        float scale = (float)(1.0 / Vec3_Length_0060DA40(&worldAxis));
        Vec3_Scale_0060D860(&worldAxis, &worldAxis, scale);
    }
    Vec4 slide = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Scale_0060D860(&slide, &worldAxis, self->slideDistance);
    Vec4 open = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Sub_0060D830(&open, closedPosition, &slide);
    *openPosition = open;

    bool arrived = false;
    if (self->state == SLIDEDOOR_OPENING) {
        if (HasSlidPast(self, closedPosition)) {
            StopAt(self, openPosition);
            arrived = true;
        }
    } else if (self->state == SLIDEDOOR_CLOSING) {
        if (HasSlidPast(self, openPosition)) {
            StopAt(self, closedPosition);
            arrived = true;
        }
    }

    // 0x1E8: the door rests until this time after it arrives. Cleared in the level's first seconds.
    float& restUntil = AT(float, self, 0x1E8);
    if (GameTimeSeconds() < 2.0f)
        restUntil = 0.0f;
    velocity = g_ZeroVector_0076CAC0;

    if (restUntil < GameTimeSeconds()) {
        switch (self->state) {
        case SLIDEDOOR_OPEN:
            *PositionOf(self) = *openPosition;
            break;
        case SLIDEDOOR_OPENING:
            if (arrived) {
                CSlideDoor_SetState_00530850(self, SLIDEDOOR_OPEN);
                restUntil = (float)(GetGameTimeSeconds_00414DA0() + 1.0);
            } else {
                Vec4 scaled;
                velocity = *Vec4Scale_004952D0(&scaled, -self->speed, &axis);
                CEntity_SetDynamic_004E60D0(self);
                AT(uint8_t, self, 0x1BB) = 1;
                self->blocked = true;
                Vec4 rotated;
                worldVelocity = *Vec4_RotatedBy_00522EF0(&velocity, &rotated, &RootFrame(self)->local);
                CPointMassPhysics_SetVelocity_0058B470((CPointMassPhysics*)self->physics, &worldVelocity);
            }
            break;
        case SLIDEDOOR_CLOSED:
            *PositionOf(self) = *closedPosition;
            break;
        case SLIDEDOOR_CLOSING:
            if (arrived) {
                CSlideDoor_SetState_00530850(self, SLIDEDOOR_CLOSED);
                restUntil = (float)(GetGameTimeSeconds_00414DA0() + 1.0);
            } else {
                Vec4 scaled;
                velocity = *Vec4Scale_004952D0(&scaled, self->speed, &axis);
                CEntity_SetDynamic_004E60D0(self);
                AT(uint8_t, self, 0x1BC) = 1;
                self->blocked = true;
                Vec4 rotated;
                worldVelocity = *Vec4_RotatedBy_00522EF0(&velocity, &rotated, &RootFrame(self)->local);
                CPointMassPhysics_SetVelocity_0058B470((CPointMassPhysics*)self->physics, &worldVelocity);
            }
            break;
        }
    }

    if (self->attachedEntity)
        FollowAttachedEntity(self, closedPosition, openPosition);
}

// ---------------------------------------------------------------- triggers

static inline CEntity* CurrentEntity(const PtrList_t* list)
{
    return list->cursor ? (CEntity*)list->cursor->data : nullptr;
}

static inline CEntity* FirstEntity(PtrList_t* list)
{
    list->cursor = list->head;
    return CurrentEntity(list);
}

static inline CEntity* NextEntity(PtrList_t* list)
{
    if (list->cursor)
        list->cursor = list->cursor->next;
    return CurrentEntity(list);
}

static inline ColSphere_t* BoundSphereOf(const CEntity* entity)
{
    return ((CColData*)entity->collisionObject)->instance->boundSphere;
}

// Files an entity found in the volume as new (the script gets the enter event) or as staying.
static void AddEntityInside(CTrigger* self, CEntity* entity)
{
    if (!CTrigger_WasEntityInside_005D2AD0(self, entity) && !(entity->flags & (ENTITY_DEACTIVATED | ENTITY_REMOVED))) {
        PtrList_t_PushFront_00556F10(self->enteredEntities, entity);
        RestartEntityEvent_005DF960(self, EVENT_ENTER);
    } else {
        PtrList_t_PushFront_00556F10(self->stayingEntities, entity);
    }
}

// Files every entity of the last collision query, except the one the trigger is attached to.
static void AddQueryResults(CTrigger* self)
{
    for (uint32_t i = 0; i < g_QueryResultCount_0070526C; i++) {
        // A hit that is not on an entity leaves null, which AddEntityInside does not survive;
        // the original does not check.
        const ColResult_t* hit = g_QueryResults_00705268[i];
        CEntity* entity = hit->hitKind == HIT_ENTITY ? hit->entity : nullptr;
        if (self->parent != entity)
            AddEntityInside(self, entity);
    }
}

// Is the trigger's sphere in clear view? Casts a 9 by 7 fan of rays (the loops go one further
// each way) through the middle of the screen; two that hit the sphere are enough.
static bool IsSphereInView(const CTrigger* self, ColLine_t* ray, ColSphere_t* sphere)
{
    ColResult_t result;
    ColResult_t_Constructor_004DEB10(&result);
    float nearest = kUnset;
    int32_t hits = 0;

    const Vec4* camera = (const Vec4*)g_ViewFrustum_0077D6B0.matrix;  // right, up, forward, position
    Vec4 right = camera[0];
    Vec4 up = camera[1];
    float fovY = g_ViewFrustum_0077D6B0.fovY;
    Vec3ScaleAssign_00414C60(&right, (float)(g_ViewFrustum_0077D6B0.fovX * 100.0 / 250.0));
    Vec3ScaleAssign_00414C60(&up, (float)(fovY * 100.0 / 200.0));

    // Nothing may stand between the camera and the near side of the sphere.
    Vec4 toSphere;
    Vec3Sub_00415CA0(&toSphere, sphere, (const Vec4*)g_ViewFrustum_0077D6B0.matrix + 3);
    Vec4 nearSide = toSphere;
    Vec3Normalise_0041A840(&nearSide);
    float distance = Vec3_Length_0060DA40(&toSphere);
    Vec3ScaleAssign_00414C60(&nearSide, (float)((double)distance - ((ColSphere_t*)self->sphere)->radius));
    Vec3AddAssign_00414C40(&nearSide, (const Vec4*)g_ViewFrustum_0077D6B0.matrix + 3);
    ColLine_t sight;
    ColLine_t_ColLine_t_00415CF0(&sight, (const Vec4*)g_ViewFrustum_0077D6B0.matrix + 3, &nearSide);
    if (ColLine_t_IsSightBlocked_004D62E0(&sight, 0x400212, 1, 1))
        return false;

    Vec4 upStep, rightStep, centre, rightOffset;
    Vec4 a, b;
    VectorDivide_004AFA00(&upStep, Vec4Scale_004952D0(&a, 2.0f, &up), 7.0f);
    VectorDivide_004AFA00(&rightStep, Vec4Scale_004952D0(&a, 2.0f, &right), 9.0f);
    camera = (const Vec4*)g_ViewFrustum_0077D6B0.matrix;
    VectorAdd_004308D0(&centre, &camera[3], Vec4Scale_004952D0(&a, 100.0f, &camera[2]));

    VectorScale_00430900(&rightOffset, VectorScale_00430900(&b, Vec3Negate_0043E9D0(&a, &rightStep), 0.5f), 9.0f);
    for (int32_t column = 0; column < 10; column++) {
        Vec4 upOffset;
        VectorScale_00430900(&upOffset, VectorScale_00430900(&b, Vec3Negate_0043E9D0(&a, &upStep), 0.5f), 7.0f);
        for (int32_t row = 0; row < 8; row++) {
            Vec4 point;
            VectorAdd_004308D0(&point, VectorAdd_004308D0(&a, &centre, &upOffset), &rightOffset);
            ColLine_t_Set_00414D40(ray, (const Vec4*)g_ViewFrustum_0077D6B0.matrix + 3, &point);
            nearest = kUnset;
            if (Line_HitSphere_004D88E0(ray, sphere, &result, &nearest))
                hits++;
            if (hits > 1)
                return true;
            Vec3_Add_0060D800(&upOffset, &upOffset, &upStep);
        }
        Vec3_Add_0060D800(&rightOffset, &rightOffset, &rightStep);
    }
    return false;
}

// Tells the script when the player starts looking at a trigger that has an OnFocus handler.
static void UpdateFocus(CTrigger* self)
{
    ColLine_t ray;
    ColLine_t_ColLine_t_00414A60(&ray);

    uint8_t& wantsFocus = AT(uint8_t, self, 0x1EA);
    if (self->focusStart) {
        self->focusStart = false;
        wantsFocus = 0;
        CEScriptManager* manager = FindManager_005DF910(self);
        if (manager && CEScriptManager_FindVM_005DF1B0(manager, "OnFocus"))
            wantsFocus = 1;
    }
    // One such moment switches the test off for good: focusStart is already used up.
    if (g_CutsceneRunning_0078D584 || (g_Player_00789490 && CPlayer_IsExecuting_005981B0(g_Player_00789490)) ||
        g_Unknown_007894A4)
        wantsFocus = 0;

    ColSphere_t sphere;
    CopyStruct28_004A1860(&sphere, self->sphere);
    if (!wantsFocus || !g_ViewFrustum_0077D6B0.matrix)
        return;
    if (!(g_ViewFrustum_0077D6B0.fovX > 0.0f) || !(g_ViewFrustum_0077D6B0.fovY > 0.0f))
        return;

    bool hadFocus = self->hasFocus;
    bool inView = IsSphereInView(self, &ray, &sphere);
    self->hasFocus = inView;
    if (!hadFocus && inView)
        TriggerEntityEvent_005DFCC0(self, EVENT_FOCUS);
}

// Finds what is in the trigger's volume this frame.
static void CollectEntities(CTrigger* self)
{
    switch (self->volumeType) {
    case TRIGGER_SPHERE:
        UpdateFocus(self);
        if (!self->sphere)
            break;
        if (self->filterMask & FILTER_COLLECT_IN_SPHERE)
            CTrigger_CollectEntitiesInSphere_004033B6(self);
        if (self->filterMask == FILTER_PLAYER_ONLY) {
            CEntity* player = (CEntity*)g_Player_00789490;
            if (player && Sphere_TestSphere_004D8540((ColSphere_t*)self->sphere, BoundSphereOf(player)))
                AddEntityInside(self, player);
        } else if (ColSphere_t_FindEntityHits_004DE2E0((ColSphere_t*)self->sphere, ~self->filterMask, 1)) {
            AddQueryResults(self);
        }
        break;

    case TRIGGER_LINE:
        if (!self->box)
            break;
        if (self->filterMask & FILTER_COLLECT_IN_SPHERE)
            CTrigger_CollectEntitiesInSphere_004033B6(self);
        if (self->filterMask == FILTER_PLAYER_ONLY) {
            CEntity* player = (CEntity*)g_Player_00789490;
            if (player && Line_TestSphere_004D7D00((ColLine_t*)self->box, BoundSphereOf(player)))
                AddEntityInside(self, player);
        } else if ((int32_t)SphereQuery_00531360(self->box, ~self->filterMask, 1, 1, 1)) {
            AddQueryResults(self);
        }
        break;

    case TRIGGER_AXIS_BOX:
        if (!self->axisBox)
            break;
        if (self->filterMask & FILTER_COLLECT_IN_SPHERE)
            CTrigger_CollectEntitiesInSphere_004033B6(self);
        if (self->filterMask == FILTER_PLAYER_ONLY) {
            CEntity* player = (CEntity*)g_Player_00789490;
            if (player && Sphere_IntersectsBox_004D67E0(BoundSphereOf(player), (ColBox_t*)self->axisBox))
                AddEntityInside(self, player);
        } else if (ColBox_t_FindEntityHits_004D05E0((ColBox_t*)self->axisBox, ~self->filterMask, 1)) {
            for (uint32_t i = 0; i < g_QueryResultCount_0070526C; i++)
                CTrigger_AddContactEntity_005321D0(self, g_QueryResults_00705268[i]);
        }
        break;

    case TRIGGER_CRAWL: {
        CEntity* player = (CEntity*)g_Player_00789490;
        if (!player || !Sphere_TestSphere_004D8540((ColSphere_t*)self->sphere, BoundSphereOf(player)))
            break;
        AddEntityInside(self, player);
        // The player may crawl when turned along the passage, either way.
        Vec4 passage;
        Vec3Sub_00415CA0(&passage, self->boxMax, self->boxMin);
        passage.y = 0.0f;
        Vec3Normalise_0041A840(&passage);
        Vec4 facing = *(const Vec4*)RootFrame(player)->local.m[2];
        facing.y = 0.0f;
        Vec3Normalise_0041A840(&facing);
        float alignment = __builtin_fabsf(Vec3_Dot_0060D8E0(&passage, &facing));
        SetCrawlEnabled_00515490(alignment > 0.8f);
        break;
    }
    }
}

// Sends the leave event for the entities that were inside last frame and are not any more.
static void ReleaseEntities(CTrigger* self)
{
    for (CEntity* staying = FirstEntity(self->stayingEntities); staying; staying = NextEntity(self->stayingEntities)) {
        for (CEntity* previous = FirstEntity(self->previousEntities); previous; previous = NextEntity(self->previousEntities)) {
            if (staying == previous)
                LinkedList_t_Remove_004EBA80(self->previousEntities, self->previousEntities->cursor);
        }
    }

    for (CEntity* entity = FirstEntity(self->previousEntities); entity; entity = NextEntity(self->previousEntities)) {
        const CColData* colData = (const CColData*)entity->collisionObject;
        if (colData && colData->disabled) {
            // It cannot be found without collision, so it counts as still inside.
            PtrList_t_PushFront_00556F10(self->stayingEntities, entity);
        } else {
            RestartEntityEvent_005DF960(self, EVENT_LEAVE);
            if (self->volumeType == TRIGGER_CRAWL)
                SetCrawlEnabled_00515490(0);
        }
    }
}

// Save points: the marker turns until the player uses it, then fades out and the game is saved.
static void UpdateSavePoint(CTrigger* self)
{
    if (self->savePointState == 0)
        return;

    if (self->savePointState == SAVE_POINT_USED && (self->flags & 0x4000000)) {
        const double fadeSeconds = 0.10000000149011612;
        float elapsed = (float)((double)GetGameTimeSeconds_00414DA0() - self->savePointTime);
        if (fadeSeconds < elapsed) {
            TriggerEntityEvent_005DFCC0(self, EVENT_SAVE_POINT);
            CallThis<void>(VFUNC(self, 0x58), self, (int32_t)0);
            ShowMessage_00589790(CText_GetText_0056B730(&g_GlobalText_0075FC9C, "CHEKPNT", nullptr));
            CTrigger_SaveCheckpoint_00531740(self);
        } else {
            float faded = (float)(elapsed / fadeSeconds);
            self->fadeAlpha = (int32_t)((1.0 - faded) * 255.0);
        }
        return;
    }

    Vec4 axis = {0.0f, 1.0f, 0.0f, 0.0f};
    double delta = GetFrameDelta_004892F0();
    float degrees = (float)((delta + delta) * 180.0 / 3.1415927410125732);  // two radians a second
    Matrix_Rotate_0057F6A0(&RootFrame(self)->local, &axis, degrees);
}

// Works out which entities are in the trigger this frame, and tells its script who came and went.
// @fn 0x005323C0 void(ecx)
extern "C" void CTrigger_Update_005323C0(CTrigger* self)
{
    if ((self->flags & (ENTITY_DEACTIVATED | ENTITY_REMOVED)) || self->volumeType == 0)
        return;

    // Everything found last frame becomes "previous".
    PtrList_t_Clear_00605A80(self->previousEntities);
    for (CEntity* entity = FirstEntity(self->enteredEntities); entity; entity = CurrentEntity(self->enteredEntities)) {
        PtrList_t_MoveNodeTo_0052D590(self->enteredEntities, self->enteredEntities->cursor, self->previousEntities);
        if (entity->classFlags == CLASS_PLAYER && self->savePointState == SAVE_POINT_READY && entity->health > 0.0f &&
            (self->flags & 0x4000000)) {
            self->savePointState = SAVE_POINT_USED;
            self->savePointTime = GameTimeSeconds();
            cDMAudio_PlayFrontEndSound_004C5540(6, -1.0f);
        }
    }
    for (CEntity* entity = FirstEntity(self->stayingEntities); entity; entity = CurrentEntity(self->stayingEntities)) {
        PtrList_t_MoveNodeTo_0052D590(self->stayingEntities, self->stayingEntities->cursor, self->previousEntities);
    }

    if (self->parent) {
        bool deactivated = false;
        if (((CEntity*)self->parent)->flags & ENTITY_DEACTIVATED) {
            CEntity_OnRemoved_004E4A00(self);
            deactivated = true;
        }
        if (((CEntity*)self->parent)->flags & ENTITY_REMOVED) {
            self->flags |= ENTITY_REMOVED;
            self->parent = nullptr;
            return;
        }
        if (deactivated) {
            self->parent = nullptr;
            return;
        }
        CTrigger_UpdateAttachedVolume_00531C80(self);
    }

    CollectEntities(self);
    ReleaseEntities(self);
    UpdateSavePoint(self);
}
