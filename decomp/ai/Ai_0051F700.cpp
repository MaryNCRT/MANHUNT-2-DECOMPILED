// CAutoPed and CHunter: scripted animations, aiming, damage, joining a leader, construction.
// Environmental executions: loading, saving, map markers and finding one near a point.
// neo::PathSearch: the breadth-first search over the navigation graph that finds a dark node.
#include "mh2/call.h"
#include "mh2/crt.h"
#include "mh2/math.h"
#include "mh2/types.h"
#include "mh2/classes/CAnimBlendAssociation.h"
#include "mh2/classes/CAutoPed.h"
#include "mh2/classes/CCombat_t.h"
#include "mh2/classes/CColData.h"
#include "mh2/classes/CHunter.h"
#include "mh2/classes/CHunterTypeData.h"
#include "mh2/classes/CInstanceDataWriter_t.h"
#include "mh2/classes/CInstanceData_t.h"
#include "mh2/classes/CLeader.h"
#include "mh2/classes/CNavPoint.h"
#include "mh2/classes/CPed.h"
#include "mh2/classes/CPedActController.h"
#include "mh2/classes/CPedActGunCoverCombat.h"
#include "mh2/classes/CPedActMeleeCombat.h"
#include "mh2/classes/CPedBodyAnim_t.h"
#include "mh2/classes/CPedSpace.h"
#include "mh2/classes/CPedTorsoAnim_t.h"
#include "mh2/classes/CPlayer.h"
#include "mh2/classes/CSenses.h"
#include "mh2/classes/CVision_t.h"
#include "mh2/classes/EnvironmentalExecution.h"
#include "mh2/classes/Frame_t.h"
#include "mh2/classes/GameApp.h"
#include "mh2/classes/GraphConnection_t.h"
#include "mh2/classes/GraphNode_t.h"
#include "mh2/classes/PtrListNode_t.h"
#include "mh2/classes/PtrList_t.h"
#include "mh2/classes/String_t.h"
#include "mh2/classes/ViewFrustum_t.h"
#include "mh2/classes/neo_Cylinder.h"
#include "mh2/classes/neo_PathSearch_Config.h"
#include "mh2/classes/neo_PathSearch_ConfigDarkNodeSearch.h"

// MSVC 2005 std::vector and its checked iterator.
template <class T> struct StdVector {
    void* container;  // iterator debugging word, not used here
    T* first;
    T* last;
    T* end;  // end of the storage
};
template <class T> struct StdVectorIterator {
    StdVector<T>* container;
    T* position;
};

// A path: the nodes (GraphNode_t*) from the start of the search on.
typedef StdVector<word_t> Path;
typedef StdVectorIterator<word_t> NodeIterator;
typedef StdVector<Path> PathVector;
typedef StdVectorIterator<Path> PathIterator;

// neo::PathSearch, with its vectors spelled out.
struct PathSearch {
    PathVector queue;  // paths still to be looked at
    Path visited;
    Path current;
    Path neighbours;  // of the last node of the current path
};
MH2_SIZE(PathSearch, 0x40);

extern "C" {
extern uint8_t vt_CHunter_0065F5AC[];
extern uint8_t vt_neo_Cylinder_006619BC[];

extern const Vec4 g_AxisY_006B3228;
extern float g_MatrixBlendTime_00699180;
extern const int32_t g_HitExplosionSwitch_00667520;  // build switch (?), read-only and 0; ped hit code tests it too
extern CPlayer* g_Player_00789490;
extern GameApp* g_GameApp_0079E700;
extern PtrList_t g_Hunters_00758834;
extern PtrListNode_t* g_EnvironmentalExecutionsHead_00759308;

// The four leaders of a level and the names hunters know them by.
extern CLeader* g_Leader1_00757534;
extern CLeader* g_Leader2_00757538;
extern CLeader* g_Leader3_0075753C;
extern CLeader* g_Leader4_00757540;
extern String_t g_Leader1Name_007575D4;
extern String_t g_Leader2Name_007575FC;
extern String_t g_Leader3Name_0075759C;
extern String_t g_Leader4Name_00758660;

// ---- Peds ----
// @abi 0x0051D990 void(ecx,s0)
void CAutoPed_PrepareForScriptedAnim_0051D990(CAutoPed* self, float heading);
// @abi 0x0051D500 void(ecx)
void CAutoPed_ClearMoveRequest_0051D500(CAutoPed* self);
// @abi 0x0051D4B0 void(ecx)
void CAutoPed_StopNavigation_0051D4B0(CAutoPed* self);
// @abi 0x0051D410 eax(ecx)
word_t CAutoPed_GetActGunCoverCombat_0051D410(CAutoPed* self);
// @abi 0x0051D3F0 eax(ecx)
word_t CAutoPed_GetMeleeCombatAct_0051D3F0(CAutoPed* self);
// @abi 0x0051F690 void(s0,s1)
void CAutoPed_OnScriptedAnimEndHunter_0051F690(void* association, CAutoPed* ped);
// @abi 0x0051E860 eax(ecx,s0)
void* CAutoPed_CAutoPed_0051E860(CAutoPed* self, void* instance);
// @abi 0x004F95C0 void(ecx,s0,s1)
void CPed_SetPedFlag_004F95C0(CPed* self, uint32_t mask, int32_t on);
// @abi 0x00501AA0 al(ecx,s0)
bool CPed_DropMatrixToGround_00501AA0(CPed* self, Matrix* matrix);
// @abi 0x00506F50 void(ecx,s0,s1,s2,s3,s4)
void CPed_BlendToMatrix_00506F50(CPed* self, const Matrix* target, float duration, int32_t finishNow,
    int32_t skipFitTest, int32_t freeze);
// @abi 0x0041F300 eax(ecx,s0)
int32_t CPedTorsoAnim_t_RequestDefault_0041F300(CPedTorsoAnim_t* self, int32_t skipBlend);
// @abi 0x004930C0 void(ecx,s0)
void CPedTorsoAnim_t_AdvanceState_004930C0(CPedTorsoAnim_t* self, int32_t force);
// @abi 0x00493740 eax(ecx,s0)
int32_t CPedTorsoAnim_t_ForceStateChange_00493740(CPedTorsoAnim_t* self, int32_t skipBlend);
// @abi 0x0042CFC3 eax(ecx,s0,s1,s2)
int32_t CPedBodyAnim_t_PlayIdleAnim_0042CFC3(CPedBodyAnim_t* self, int32_t animIndex, float* length, int32_t force);
// @abi 0x00494860 void(ecx)
void CCombat_t_ClearTarget_00494860(CCombat_t* self);
// @abi 0x004AADD0 void(ecx,s0,s1)
void CAnimBlendAssociation_SetFinishCallback_004AADD0(CAnimBlendAssociation* self, word_t callback, word_t argument);
// @abi 0x004A5190 void(ecx,s0)
void CPedSpace_ClassifyNodes_004A5190(CPedSpace* self, const Vec4* target);
// @abi 0x004E73E0 eax(ecx,s0,s1,s2,s3)
int32_t CEntity_ApplyDamage_004E73E0(CEntity* self, float damage, int32_t damageClass, word_t attacker, word_t a4);
// @abi 0x007D8DD0 eax(ecx,s0:b)
int32_t CColData_OverlapsWorld_007D8DD0(CColData* self, bool testLines);
// @abi 0x007D0CF0 eax(ecx,s0)
void* CSenses_CSenses_007D0CF0(CSenses* self, void* ped);
// @abi 0x004D4700 eax(ecx,s0,s1,s2,s3)
void* ViewFrustum_t_Init_004D4700(ViewFrustum_t* self, word_t matrix, float a2, float a3, float a4);
// @abi 0x00522B40 void(ecx,s0)
void CLeader_AddFollower_00522B40(CLeader* self, CHunter* follower);

// ---- Lists, strings, settings, memory ----
// @abi 0x00476DB0 eax(ecx,s0)
int32_t CNavigation_IsNodeInPath_00476DB0(PtrList_t* list, void* data);
// @abi 0x00556F10 eax(ecx,s0)
PtrListNode_t* PtrList_t_PushFront_00556F10(PtrList_t* self, void* data);
// @abi 0x005FDA80 al(ecx,s0)
bool String_t_Equals_005FDA80(String_t* self, const char* other);
// @abi 0x00580ED0 eax(s0)
void* Mem_Alloc_00580ED0(word_t size);
// @abi 0x00580EF0 void(s0)
void Mem_Free_00580EF0(void* memory);
// @abi 0x00588CA0 eax(ecx,s0)
void* CInstanceDataWriter_t_CInstanceDataWriter_t_00588CA0(CInstanceDataWriter_t* self, word_t cursor);
// @abi 0x005877A0 eax(ecx,s0,s1)
int32_t CInstanceDataWriter_t_WriteIntParam_005877A0(CInstanceDataWriter_t* self, const char* name, int32_t value);
// @abi 0x00587760 eax(ecx,s0,s1)
int32_t CInstanceDataWriter_t_WriteStringParam_00587760(CInstanceDataWriter_t* self, const char* name,
    const char* value);
// @abi 0x005877E0 eax(ecx,s0,s1)
int32_t CInstanceDataWriter_t_WriteFloatParam_005877E0(CInstanceDataWriter_t* self, const char* name, float value);
// @abi 0x004E1150 void()
void NullStub_004E1150();
// @abi 0x00586DE0 al(ecx,s0,s1)
bool CInstanceData_t_GetInt_00586DE0(CInstanceData_t* self, const char* name, int32_t* value);
// @abi 0x00586F20 al(ecx,s0,s1)
bool CInstanceData_t_GetString_00586F20(CInstanceData_t* self, const char* name, String_t* value);
// @abi 0x00586E80 al(ecx,s0,s1)
bool CInstanceData_t_GetFloat_00586E80(CInstanceData_t* self, const char* name, float* value);

// ---- Geometry ----
// @abi 0x0060D800 void(s0,s1,s2)
void Vec3_Add_0060D800(void* out, const void* a, const void* b);
// @abi 0x0060D830 void(s0,s1,s2)
void Vec3_Sub_0060D830(void* out, const void* a, const void* b);
// @abi 0x0060D910 void(s0,s1,s2)
void Vec3_Cross_0060D910(void* out, const void* a, const void* b);
// @abi 0x0060D860 void(s0,s1,s2)
void Vec3_Scale_0060D860(void* out, const void* a, float scale);
// @abi 0x0060D8E0 st0(s0,s1)
float Vec3_Dot_0060D8E0(const void* a, const void* b);
// @abi 0x0060DA30 st0(s0)
float Vec3_LengthSquared_0060DA30(const void* v);
// @abi 0x0060DA40 st0(s0)
float Vec3_Length_0060DA40(const void* v);
// @abi 0x0041A840 void(ecx)
void Vec3Normalise_0041A840(void* self);
// @abi 0x0041A300 eax(ecx)
int32_t Vec3IsZero_0041A300(const void* self);
// @abi 0x00415CA0 eax(s0,s1,s2)
void* Vec3Sub_00415CA0(void* out, const void* a, const void* b);
// @abi 0x0057E390 void(ecx)
void Matrix_SetIdentity_0057E390(void* self);
// @abi 0x004ADEE0 eax(ecx,s0)
void* Matrix_t_operatorAssign_004ADEE0(void* self, const void* other);
// @abi 0x00586790 eax(s0)
int32_t IsPointInLoadedSector_00586790(const void* point);
// @abi 0x00584330 al(ecx,s0)
bool Cylinder_ContainsPoint_00584330(neo_Cylinder* self, const void* point);
// @abi 0x00584320 void(ecx)
void Sub_00584320(neo_Cylinder* self);
// @abi 0x00536610 void(ecx)
void EnvironmentalExecution_IncreaseMarkerAlpha_00536610(EnvironmentalExecution* self);

// ---- Navigation graph ----
// @abi 0x0041A3D0 eax(ecx)
int32_t GraphNode_t_IsDark_0041A3D0(GraphNode_t* self);
// @abi 0x0041A380 eax(ecx,s0)
GraphConnection_t* GraphNode_t_GetConnection_0041A380(GraphNode_t* self, word_t index);
// @abi 0x00415300 void(ecx)
void GraphConnection_t_Block_00415300(GraphConnection_t* self);
// @abi 0x00415320 void(ecx)
void GraphConnection_t_Unblock_00415320(GraphConnection_t* self);
// @abi 0x00588300 void(ecx)
void PathSearch_PopPath_00588300(PathSearch* self);

// ---- std::vector ----
// @abi 0x00618954 void()
void _invalid_parameter_noinfo_00618954();
// @abi 0x006185D6 eax(s0,s1,s2,s3)
int32_t _memmove_s_006185D6(void* dest, uint32_t destSize, const void* source, uint32_t count);
// @abi 0x007AA9C0 eax(ecx,s0)
NodeIterator* vector_begin_007AA9C0(Path* self, NodeIterator* result);
// @abi 0x007AA080 eax(ecx,s0)
NodeIterator* vector_end_007AA080(Path* self, NodeIterator* result);
// @abi 0x007B9F00 eax(ecx,s0,s1)
NodeIterator* VectorIteratorSubtract_007B9F00(const NodeIterator* self, NodeIterator* result, int32_t count);
// @abi 0x00436010 eax(ecx)
word_t* VectorIteratorDereference_00436010(const NodeIterator* self);
// @abi 0x005C2470 eax(ecx,s0,s1,s2,s3,s4)
NodeIterator* VectorEraseRange_005C2470(Path* self, NodeIterator* result, void* firstContainer, word_t* first,
    void* lastContainer, word_t* last);
// @abi 0x007D0540 eax(ecx,s0,s1,s2,s3)
NodeIterator* VectorInsert4_007D0540(Path* self, NodeIterator* result, Path* container, word_t* position,
    const word_t* value);
// @abi 0x004ACA20 void(ecx,s0)
void VectorPushBack4_004ACA20(Path* self, const word_t* value);
// @abi 0x0044AA40 void(ecx)
void vector_clear_0044AA40(Path* self);
// @abi 0x0041B510 eax(ecx,s0)
Path* vector_CopyCtor_0041B510(Path* self, const Path* other);
// @abi 0x00587B10 eax(ecx)
int32_t vector_Size16_00587B10(const PathVector* self);
// @abi 0x00587AF0 eax(ecx)
int32_t vector_Capacity16_00587AF0(const PathVector* self);
// @abi 0x005887C0 void(ecx,s0)
void vector_PushBackPath_005887C0(PathVector* self, const Path* value);
// @abi 0x00588200 eax(ecx,s0,s1,s2,s3,s4)
PathIterator* vector_ErasePathRange_00588200(PathVector* self, PathIterator* result, PathVector* firstContainer,
    Path* first, PathVector* lastContainer, Path* last);
// @abi 0x00588350 void(ecx,s0)
void vector_ReservePaths_00588350(PathVector* self, uint32_t count);

void CHunter_JoinLeader_00521DD0(CHunter* self);
}

enum {
    CLASS_HUNTER = 0x1F,
    CLASS_PLAYER = 0x20F,

    PED_FLAG_LEAN_ALONG_AXIS = 0x10000,    // moves the aim point along the ped's x axis (?)
    PED_FLAG_LEAN_AGAINST_AXIS = 0x20000,  // the other way (?)

    CONNECTION_OPEN = 1,  // GraphConnection_t::Flags

    NAV_POINT_PED = 0,
};

static const float kEyeHeight = 1.83f;

static Frame_t* FrameOf(const CEntity* entity)
{
    return *(Frame_t**)entity->clump;
}

static float* PositionOf(const CEntity* entity)
{
    return FrameOf(entity)->local.m[3];
}

// ---- Scripted animations ----

static void ResetTorsoAnim(CAutoPed* self)
{
    CPedTorsoAnim_t_RequestDefault_0041F300(self->m_pTorsoAnim, 0);
    CPedTorsoAnim_t_AdvanceState_004930C0(self->m_pTorsoAnim, 0);
    CPedTorsoAnim_t_ForceStateChange_00493740(self->m_pTorsoAnim, 0);
}

// The animation that is playing: the current one, else the first one of a blend, else the last one.
static void* PlayingAnim(const CPedBodyAnim_t* bodyAnim)
{
    if (bodyAnim->m_pCurAnim) {
        return bodyAnim->m_pCurAnim;
    }
    for (int i = 0; i < 4; i++) {
        if (bodyAnim->m_pBlendAnims[i]) {
            return bodyAnim->m_pBlendAnims[i];
        }
    }
    return bodyAnim->m_pPrevAnim;
}

// Stops everything the hunter is doing and plays a body animation for a script. A callback
// notices the end of it.
// @fn 0x0051F700 void(ecx,s0,s1,s2)
extern "C" void CAutoPed_PlayScriptedAnimHunter_0051F700(CAutoPed* self, word_t arg, float heading, int32_t animIndex)
{
    CallThis<void>(VFUNC(self, 0x1B8), self, arg, (int32_t)1);
    CallThis<void>(VFUNC(self, 0x50), self, (int32_t)1);
    CAutoPed_PrepareForScriptedAnim_0051D990(self, heading);
    self->autoPedFlags |= 0x38;
    CPed_SetPedFlag_004F95C0(self, 0x400, 1);
    CAutoPed_ClearMoveRequest_0051D500(self);
    CAutoPed_StopNavigation_0051D4B0(self);
    ResetTorsoAnim(self);
    CCombat_t_ClearTarget_00494860((CCombat_t*)self->m_pAim);
    for (int i = 0; i < 54; i++) {
        self->prevInputs[i] = 0;
        self->inputs[i] = 0;
    }

    float length;  // not used
    if (CPedBodyAnim_t_PlayIdleAnim_0042CFC3(self->m_pBodyAnim, animIndex, &length, 1)) {
        ResetTorsoAnim(self);
    }
    CAnimBlendAssociation_SetFinishCallback_004AADD0((CAnimBlendAssociation*)PlayingAnim(self->m_pBodyAnim),
        (word_t)CAutoPed_OnScriptedAnimEndHunter_0051F690, (word_t)self);
    self->autoPedFlags |= 0x1000;
}

// ---- Hunters ----

// Notices the hunter crossing into or out of the loaded sectors. If he is stuck in the world when
// he does, he is put on his navigation position.
// @fn 0x00521750 void(ecx)
extern "C" void CHunter_UpdateDoorwayFlag_00521750(CHunter* self)
{
    Vec4 point = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Add_0060D800(&point, PositionOf(self), &g_AxisY_006B3228);
    bool inside = IsPointInLoadedSector_00586790(&point) != 0;

    void* navPosition = AT(void*, self->navigation, 0x34);
    bool navInside = navPosition && IsPointInLoadedSector_00586790(navPosition);
    bool entered = !self->inDoorway && inside;
    bool left = !inside && navInside;

    bool stuck = false;
    if (entered || left) {
        stuck = CColData_OverlapsWorld_007D8DD0((CColData*)self->collisionObject, false) != 0;
    }
    if (navPosition && stuck) {
        CallThis<void>(VFUNC(self, 0x3C), self, navPosition, (int32_t)1);
    }
    self->inDoorway = inside;
}

// Works out which navigation nodes around the hunter have a view of what he aims at.
// @fn 0x005218B0 void(s0)
extern "C" void AimAtTarget_005218B0(CHunter* hunter)
{
    AT(float, hunter->pedSpace, 0x84) = 0.0f;  // time of the last classification, in seconds

    Vec4 aimPoint;
    if (((CNavPoint*)hunter->targetNavPoint)->type == NAV_POINT_PED) {
        CAutoPed* target = hunter->target;
        aimPoint = *(const Vec4*)PositionOf(target);
        aimPoint.y += kEyeHeight;
        if (target->pedFlags & PED_FLAG_LEAN_ALONG_AXIS) {
            Vec4 moved = {0.0f, 0.0f, 0.0f, 0.0f};
            Vec3_Add_0060D800(&moved, &aimPoint, &FrameOf(target)->local);
            aimPoint = moved;
        } else if (target->pedFlags & PED_FLAG_LEAN_AGAINST_AXIS) {
            Vec4 moved = {0.0f, 0.0f, 0.0f, 0.0f};
            Vec3_Sub_0060D830(&moved, &aimPoint, &FrameOf(target)->local);
            aimPoint = moved;
        }
    } else {
        // The position kept by the current combat act.
        word_t currentAct = (word_t)hunter->actController->subAct;
        const Vec4* position;
        if (currentAct == CAutoPed_GetActGunCoverCombat_0051D410(hunter)) {
            position = (const Vec4*)&((CPedActGunCoverCombat*)CAutoPed_GetActGunCoverCombat_0051D410(hunter))->m_coverPos;
        } else {
            position = (const Vec4*)&((CPedActMeleeCombat*)CAutoPed_GetMeleeCombatAct_0051D3F0(hunter))->m_homePos;
        }
        aimPoint = *position;
        aimPoint.y = (float)((double)aimPoint.y - 1.0 + kEyeHeight);
    }
    CPedSpace_ClassifyNodes_004A5190(hunter->pedSpace, &aimPoint);
}

// Takes damage; returns 1 if it counted. With the build switch on, a hit would also start the
// countdown of the helium cheat's explosion, a shorter one if the attacker is the player. The
// switch is a constant 0 in this build, so that part never runs.
// @fn 0x00521B70 eax(ecx,s0,s1,s2,s3)
extern "C" int32_t CHunter_TakeDamage_00521B70(CHunter* self, float damage, int32_t damageClass, CEntity* attacker,
    word_t /*a4*/)
{
    if (!CEntity_ApplyDamage_004E73E0(self, damage, damageClass, (word_t)attacker, 0)) {
        return 0;
    }
    if (g_HitExplosionSwitch_00667520) {
        self->heliumTimer = 0.2f;
        if (attacker) {
            Vec4 direction = {0.0f, 0.0f, 0.0f, 0.0f};
            Vec3_Sub_0060D830(&direction, PositionOf(attacker), PositionOf(self));
            self->heliumDirection[0] = direction.x;
            self->heliumDirection[1] = direction.y;
            self->heliumDirection[2] = direction.z;
            self->heliumDirection[3] = direction.w;
            self->heliumDirection[1] = 0.0f;
            Vec3Normalise_0041A840(self->heliumDirection);
            if (attacker->classFlags == CLASS_PLAYER) {
                self->heliumTimer = 0.001f;
            }
        }
    }
    return 1;
}

// Moves the hunter to where his environmental execution starts, facing the way it wants.
// @fn 0x00521C50 void(ecx,s0:b)
extern "C" void CHunter_AlignToEnvExecution_00521C50(CHunter* self, bool finishNow)
{
    const EnvironmentalExecution* execution = self->envExecution;
    Matrix matrix = {};
    for (int i = 0; i < 4; i++) {
        matrix.m[3][i] = execution->hunterStartWorld[i];
        matrix.m[2][i] = execution->hunterLookWorld[i];
    }
    matrix.m[1][0] = g_AxisY_006B3228.x;
    matrix.m[1][1] = g_AxisY_006B3228.y;
    matrix.m[1][2] = g_AxisY_006B3228.z;
    matrix.m[1][3] = g_AxisY_006B3228.w;
    Vec3_Cross_0060D910(matrix.m[0], matrix.m[1], matrix.m[2]);

    CPed_DropMatrixToGround_00501AA0(self, &matrix);
    Matrix_t_operatorAssign_004ADEE0(&FrameOf(self)->local, &matrix);
    CPed_BlendToMatrix_00506F50(self, &matrix, g_MatrixBlendTime_00699180, finishNow, 0, 1);
    AT(int32_t, self->collisionObject, 0x2C) = 0;  // collision back on
}

static void AddToHunterList(CHunter* self)
{
    if (self->classFlags == CLASS_HUNTER && !CNavigation_IsNodeInPath_00476DB0(&g_Hunters_00758834, self)) {
        self->hunterListNode = PtrList_t_PushFront_00556F10(&g_Hunters_00758834, self);
    }
}

// Enters the hunter in the list of hunters and makes him follow the leader his type names, once
// there are leaders.
// @fn 0x00521DD0 void(ecx)
extern "C" void CHunter_JoinLeader_00521DD0(CHunter* self)
{
    if (self->classFlags != CLASS_HUNTER) {
        return;
    }
    AddToHunterList(self);
    if (!g_Leader1_00757534 && !g_Leader2_00757538 && !g_Leader3_0075753C && !g_Leader4_00757540) {
        return;
    }
    if (self->leader) {
        return;
    }

    String_t* leaderName = (String_t*)&((CHunterTypeData*)self->typeData)->leader;
    if (String_t_Equals_005FDA80(leaderName, g_Leader1Name_007575D4.text)) {
        self->leader = g_Leader1_00757534;
    } else if (String_t_Equals_005FDA80(leaderName, g_Leader2Name_007575FC.text)) {
        self->leader = g_Leader2_00757538;
    } else if (String_t_Equals_005FDA80(leaderName, g_Leader3Name_0075759C.text)) {
        self->leader = g_Leader3_0075753C;
    } else if (String_t_Equals_005FDA80(leaderName, g_Leader4Name_00758660.text)) {
        self->leader = g_Leader4_00757540;
    }
    if (self->leader) {
        CLeader_AddFollower_00522B40(self->leader, self);
    }
}

// Constructor.
// @fn 0x00522870 eax(ecx,s0)
extern "C" CHunter* CHunter_CHunter_00522870(CHunter* self, void* instance)
{
    CAutoPed_CAutoPed_0051E860(self, instance);
    self->headBurnTime = -1.0f;
    self->vtable = (void**)vt_CHunter_0065F5AC;
    self->heliumTimer = 0.0f;
    self->headBurnPending = false;
    self->headBurnt = false;
    self->inDoorway = false;
    self->leader = nullptr;
    self->leaderListNode = nullptr;
    self->dropAmmo = -1;
    self->useDefaultAI = false;
    for (int i = 0; i < 4; i++) {
        self->heliumDirection[i] = 0.0f;
    }
    self->envExecution = nullptr;
    AT(uint8_t, self, 0x1044) = 0;
    AT(int32_t, self, 0x1048) = 0;

    CSenses* senses = (CSenses*)Mem_Alloc_00580ED0(sizeof(CSenses));
    if (senses) {
        senses = (CSenses*)CSenses_CSenses_007D0CF0(senses, self);
    }
    self->senses = senses;
    if (senses->vision) {
        ViewFrustum_t* frustum = (ViewFrustum_t*)Mem_Alloc_00580ED0(sizeof(ViewFrustum_t));
        if (frustum) {
            word_t viewMatrix = (word_t)((CVision_t*)self->senses->vision)->viewMatrix;
            frustum = (ViewFrustum_t*)ViewFrustum_t_Init_004D4700(frustum, viewMatrix, 90.0f, 60.0f, 30.0f);
        }
        ((CVision_t*)self->senses->vision)->frustum = frustum;
    }

    AddToHunterList(self);
    CHunter_JoinLeader_00521DD0(self);

    Matrix* matrix = (Matrix*)Mem_Alloc_00580ED0(sizeof(Matrix));
    if (matrix) {
        *matrix = Matrix{};
        matrix->m[3][3] = 1.0f;
    }
    Matrix_SetIdentity_0057E390(matrix);
    self->spawnMatrix = matrix;
    Matrix_SetIdentity_0057E390(matrix);
    return self;
}

// ---- Environmental executions ----

// Writes the settings and returns the number of bytes written (?).
// @fn 0x005363D0 eax(ecx,s0)
extern "C" int32_t EnvironmentalExecution_SaveSettings_005363D0(EnvironmentalExecution* self, word_t cursor)
{
    const neo_Cylinder* area = (const neo_Cylinder*)self->area;
    CInstanceDataWriter_t writer;
    CInstanceDataWriter_t_CInstanceDataWriter_t_00588CA0(&writer, cursor);
    int32_t size = CInstanceDataWriter_t_WriteIntParam_005877A0(&writer, "Execution Type", self->executionType);
    size += CInstanceDataWriter_t_WriteStringParam_00587760(&writer, "Execution Object", self->executionObject);
    size += CInstanceDataWriter_t_WriteFloatParam_005877E0(&writer, "Detection Radius in Metres", area->radius);
    size += CInstanceDataWriter_t_WriteFloatParam_005877E0(&writer, "Detection Height in Metres", area->height);
    size += CInstanceDataWriter_t_WriteFloatParam_005877E0(&writer, "HunterStart X", self->hunterStart[0]);
    size += CInstanceDataWriter_t_WriteFloatParam_005877E0(&writer, "HunterStart Y", self->hunterStart[1]);
    size += CInstanceDataWriter_t_WriteFloatParam_005877E0(&writer, "HunterStart Z", self->hunterStart[2]);
    size += CInstanceDataWriter_t_WriteFloatParam_005877E0(&writer, "HunterLook X", self->hunterLookX);
    size += CInstanceDataWriter_t_WriteFloatParam_005877E0(&writer, "HunterLook Z", self->hunterLookZ);
    size += CInstanceDataWriter_t_WriteFloatParam_005877E0(&writer, "PlayerStart X", self->playerStart[0]);
    size += CInstanceDataWriter_t_WriteFloatParam_005877E0(&writer, "PlayerStart Y", self->playerStart[1]);
    size += CInstanceDataWriter_t_WriteFloatParam_005877E0(&writer, "PlayerStart Z", self->playerStart[2]);
    size += CInstanceDataWriter_t_WriteFloatParam_005877E0(&writer, "PlayerLook X", self->playerLookX);
    size += CInstanceDataWriter_t_WriteFloatParam_005877E0(&writer, "PlayerLook Z", self->playerLookZ);
    size += CInstanceDataWriter_t_WriteStringParam_00587760(&writer, "Object Animation", self->objectAnimation);
    NullStub_004E1150();  // the writer's destructor
    return size;
}

// Makes a level unit vector of a look direction, unless it is zero.
static void SetLookDirection(float* direction, float x, float z)
{
    direction[0] = x;
    direction[1] = 0.0f;
    direction[2] = z;
    if (!Vec3IsZero_0041A300(direction)) {
        float scale = (float)(1.0 / Vec3_Length_0060DA40(direction));
        Vec3_Scale_0060D860(direction, direction, scale);
    }
}

// Reads the settings of the entity instance.
// @fn 0x00536630 void(ecx,s0)
extern "C" void EnvironmentalExecution_LoadSettings_00536630(EnvironmentalExecution* self, CInstanceData_t* settings)
{
    CInstanceData_t_GetInt_00586DE0(settings, "Execution Type", &self->executionType);
    CInstanceData_t_GetString_00586F20(settings, "Execution Object", (String_t*)&self->executionObject);

    // The original does not initialise these: a missing height reads stack garbage, a missing
    // radius reads the settings pointer (they share a stack slot).
    const uint32_t settingsWord = (uint32_t)(word_t)settings;
    float radius;
    memcpy(&radius, &settingsWord, sizeof(radius));
    float height;
    CInstanceData_t_GetFloat_00586E80(settings, "Detection Radius in Metres", &radius);
    CInstanceData_t_GetFloat_00586E80(settings, "Detection Height in Metres", &height);
    neo_Cylinder* area = (neo_Cylinder*)self->area;
    area->radius = radius;
    area->height = height;

    CInstanceData_t_GetFloat_00586E80(settings, "HunterStart X", &self->hunterStart[0]);
    CInstanceData_t_GetFloat_00586E80(settings, "HunterStart Y", &self->hunterStart[1]);
    CInstanceData_t_GetFloat_00586E80(settings, "HunterStart Z", &self->hunterStart[2]);
    CInstanceData_t_GetFloat_00586E80(settings, "HunterLook X", &self->hunterLookX);
    CInstanceData_t_GetFloat_00586E80(settings, "HunterLook Z", &self->hunterLookZ);
    SetLookDirection(self->hunterLookWorld, self->hunterLookX, self->hunterLookZ);

    CInstanceData_t_GetFloat_00586E80(settings, "PlayerStart X", &self->playerStart[0]);
    CInstanceData_t_GetFloat_00586E80(settings, "PlayerStart Y", &self->playerStart[1]);
    CInstanceData_t_GetFloat_00586E80(settings, "PlayerStart Z", &self->playerStart[2]);
    CInstanceData_t_GetFloat_00586E80(settings, "PlayerLook X", &self->playerLookX);
    CInstanceData_t_GetFloat_00586E80(settings, "PlayerLook Z", &self->playerLookZ);
    SetLookDirection(&AT(float, self, 0x234), self->playerLookX, self->playerLookZ);

    CInstanceData_t_GetString_00586F20(settings, "Object Animation", (String_t*)&self->objectAnimation);
}

// Whether the map shows this execution: it is enabled, on the player's level and within 27 units
// of him along x and z. Fades the marker in while it is, and resets it when it is out of range.
// @fn 0x00536810 al(ecx,s0)
extern "C" bool EnvironmentalExecution_IsMarkerVisible_00536810(EnvironmentalExecution* self, int32_t heightRelation)
{
    if (heightRelation != 0 || !self->enabled) {
        return false;
    }
    Vec4 playerPosition = *(const Vec4*)PositionOf(g_Player_00789490);
    Vec4 offset = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Sub_0060D830(&offset, &playerPosition, PositionOf(self));
    if (fabs(offset.x) < 27.0 && fabs(offset.z) < 27.0) {
        if (self->markerAlpha < 0xB4) {
            EnvironmentalExecution_IncreaseMarkerAlpha_00536610(self);
        }
        return true;
    }
    self->markerAlpha = 2;
    return false;
}

// The enabled execution nearest to a position, not further away than the radius. Can skip those a
// hunter has claimed.
// @fn 0x00536F40 eax(s0,s1:b,s2)
extern "C" EnvironmentalExecution* FindInRadius_00536F40(const void* position, bool skipUsed, float radius)
{
    EnvironmentalExecution* nearest = nullptr;
    float nearestSquared = radius * radius;
    for (PtrListNode_t* node = g_EnvironmentalExecutionsHead_00759308; node; node = node->next) {
        EnvironmentalExecution* execution = (EnvironmentalExecution*)node->data;
        if (!execution->enabled || (skipUsed && execution->inUse)) {
            continue;
        }
        Vec4 offset = {0.0f, 0.0f, 0.0f, 0.0f};
        Vec3_Sub_0060D830(&offset, position, PositionOf(execution));
        float distanceSquared = Vec3_LengthSquared_0060DA30(&offset);
        if (distanceSquared < nearestSquared) {
            nearestSquared = distanceSquared;
            nearest = execution;
        }
    }
    return nearest;
}

// The first enabled execution whose detection area, made larger by the two extras, contains the
// position. Can skip those a hunter has claimed.
// @fn 0x00537000 eax(s0,s1:b,s2,s3)
extern "C" EnvironmentalExecution* FindInCylinder_00537000(const void* position, bool skipUsed, float extraRadius,
    float extraHeight)
{
    for (PtrListNode_t* node = g_EnvironmentalExecutionsHead_00759308; node; node = node->next) {
        EnvironmentalExecution* execution = (EnvironmentalExecution*)node->data;
        if (!execution->enabled || (skipUsed && execution->inUse)) {
            continue;
        }
        neo_Cylinder* area = (neo_Cylinder*)execution->area;
        if (extraRadius == 0.0f && extraHeight == 0.0f) {
            if (Cylinder_ContainsPoint_00584330(area, position)) {
                return execution;
            }
            continue;
        }
        neo_Cylinder larger;
        larger.vtable = (void**)vt_neo_Cylinder_006619BC;
        for (int i = 0; i < 4; i++) {
            larger.centre[i] = area->centre[i];
        }
        larger.radius = area->radius + extraRadius;
        larger.height = area->height + extraHeight;
        bool contains = Cylinder_ContainsPoint_00584330(&larger, position);
        Sub_00584320(&larger);  // destructor
        if (contains) {
            return execution;
        }
    }
    return nullptr;
}

// ---- Path search ----

// begin() and end() of the checked library, and its test before an iterator is dereferenced or
// moved on.
template <class T> static T* CheckedBegin(const StdVector<T>& vector)
{
    T* first = vector.first;
    if (first > vector.last) {
        _invalid_parameter_noinfo_00618954();
    }
    return first;
}

template <class T> static T* CheckedEnd(const StdVector<T>& vector)
{
    T* last = vector.last;
    if (vector.first > last) {
        _invalid_parameter_noinfo_00618954();
    }
    return last;
}

static void CheckElement(const Path& path, const word_t* position)
{
    if (position >= path.last) {
        _invalid_parameter_noinfo_00618954();
    }
}

// For an iterator that has just been moved.
static void CheckInRange(const Path& path, const word_t* position)
{
    if (position > path.last || position < path.first) {
        _invalid_parameter_noinfo_00618954();
    }
}

static int32_t NodeCount(const Path& path)
{
    return path.first ? (int32_t)(path.last - path.first) : 0;
}

static GraphNode_t* LastNode(const Path& path)
{
    word_t* position = CheckedEnd(path) - 1;
    CheckInRange(path, position);
    CheckElement(path, position);
    return (GraphNode_t*)*position;
}

static void EraseAllNodes(Path* path)
{
    word_t* last = CheckedEnd(*path);
    word_t* first = CheckedBegin(*path);
    NodeIterator result;
    VectorEraseRange_005C2470(path, &result, path, first, path, last);
}

static void EraseAllPaths(PathVector* paths)
{
    Path* last = CheckedEnd(*paths);
    Path* first = CheckedBegin(*paths);
    PathIterator result;
    vector_ErasePathRange_00588200(paths, &result, paths, first, paths, last);
}

// Judges a path of the search for a dark node: 1 if it leads to one, 0 to go on from its end, -1
// to drop it. A dark node does not count if it is the configured node, or if it lies, seen from the
// first node, further than the configured angle away from the configured direction.
// @fn 0x00587B30 eax(s0,s1)
extern "C" int32_t ConfigDarkNodeSearch_EvaluatePath_00587B30(Path* path, neo_PathSearch_ConfigDarkNodeSearch* config)
{
    if (NodeCount(*path) == 0) {
        return 0;
    }
    GraphNode_t* node = LastNode(*path);
    if (!node) {
        return -1;
    }
    if (config) {
        if (node == AT(GraphNode_t*, config, 0x20)) {
            return 0;
        }
        float angle = AT(float, config, 0x1C);
        if ((uint32_t)NodeCount(*path) > 1 && angle < 3.1415927f) {
            NodeIterator begin, end, last;
            const void* firstNode = (const void*)*VectorIteratorDereference_00436010(
                vector_begin_007AA9C0(path, &begin));
            const void* lastNode = (const void*)*VectorIteratorDereference_00436010(
                VectorIteratorSubtract_007B9F00(vector_end_007AA080(path, &end), &last, 1));
            Vec4 direction;
            Vec3Sub_00415CA0(&direction, lastNode, firstNode);
            Vec3Normalise_0041A840(&direction);
            float cosine = Vec3_Dot_0060D8E0(&direction, &config->direction);
            if ((float)cos(angle) > cosine) {
                return 0;
            }
        }
    }
    return GraphNode_t_IsDark_0041A3D0(node) != 0;
}

// Takes the nodes already visited out of the list of neighbours.
// @fn 0x00587C80 void(ecx)
extern "C" void PathSearch_RemoveVisitedNeighbours_00587C80(PathSearch* self)
{
    Path& neighbours = self->neighbours;
    for (word_t* visited = CheckedBegin(self->visited); visited != CheckedEnd(self->visited); visited++) {
        CheckElement(self->visited, visited);

        word_t* end = CheckedEnd(neighbours);
        word_t* found = CheckedBegin(neighbours);
        while (found != end && *found != *visited) {
            found++;
        }
        if (found != CheckedEnd(neighbours)) {
            int32_t following = (int32_t)(neighbours.last - (found + 1));
            if (following > 0) {
                uint32_t size = following * sizeof(word_t);
                _memmove_s_006185D6(found, size, found + 1, size);
            }
            neighbours.last--;
        }
        CheckElement(self->visited, visited);
    }
}

// Whether the current path is longer than allowed. It adds up the squares of the segment lengths
// and compares that with the square of the limit, so it lets longer paths through than it says.
// @fn 0x00587D80 al(ecx,s0)
extern "C" bool PathSearch_IsPathTooLong_00587D80(PathSearch* self, float maxLength)
{
    const Path& path = self->current;
    float total = 0.0f;
    word_t* node = CheckedBegin(path) + 1;
    CheckInRange(path, node);
    while (node != CheckedEnd(path)) {
        CheckInRange(path, node - 1);
        CheckElement(path, node - 1);
        const void* previous = (const void*)node[-1];
        CheckElement(path, node);
        Vec4 segment = {0.0f, 0.0f, 0.0f, 0.0f};
        Vec3_Sub_0060D830(&segment, (const void*)*node, previous);
        total = Vec3_LengthSquared_0060DA30(&segment) + total;
        CheckElement(path, node);
        node++;
    }
    return total > (double)maxLength * maxLength;
}

// Lists the nodes the open connections of a node lead to.
// @fn 0x00587EB0 void(ecx,s0)
extern "C" void PathSearch_CollectNeighbours_00587EB0(PathSearch* self, GraphNode_t* node)
{
    EraseAllNodes(&self->neighbours);
    if (!node) {
        return;
    }
    int32_t count = node->NumConnections;
    for (int32_t i = 0; i < count; i++) {
        if (GraphNode_t_GetConnection_0041A380(node, i)->Flags & CONNECTION_OPEN) {
            word_t neighbour = (word_t)GraphNode_t_GetConnection_0041A380(node, i)->Node;
            word_t* end = CheckedEnd(self->neighbours);
            NodeIterator inserted;
            VectorInsert4_007D0540(&self->neighbours, &inserted, &self->neighbours, end, &neighbour);
        }
    }
}

// Queues, for each neighbour, the current path with that neighbour added, and marks the neighbour
// as visited. Stops when the queue is full.
// @fn 0x00588850 void(ecx)
extern "C" void PathSearch_QueueExtendedPaths_00588850(PathSearch* self)
{
    const Path& neighbours = self->neighbours;
    Path extended;
    for (word_t* neighbour = CheckedBegin(neighbours); neighbour != CheckedEnd(neighbours); neighbour++) {
        uint32_t size = vector_Size16_00587B10(&self->queue);
        if (size >= (uint32_t)vector_Capacity16_00587AF0(&self->queue)) {
            return;
        }
        vector_CopyCtor_0041B510(&extended, &self->current);
        CheckElement(neighbours, neighbour);
        VectorPushBack4_004ACA20(&extended, neighbour);
        vector_PushBackPath_005887C0(&self->queue, &extended);
        CheckElement(neighbours, neighbour);
        VectorPushBack4_004ACA20(&self->visited, neighbour);
        if (extended.first) {
            Mem_Free_00580EF0(extended.first);
        }
        extended.first = nullptr;
        extended.last = nullptr;
        extended.end = nullptr;
        CheckElement(neighbours, neighbour);
    }
}

// Searches breadth first from the current path. The callback judges each path: above 0 it is the
// one, 0 goes on from its end, below 0 drops it. True leaves the path found in `current`; false
// leaves that empty.
// @fn 0x00588940 al(ecx,s0,s1)
extern "C" bool PathSearch_SearchLoop_00588940(PathSearch* self, void* evaluate, neo_PathSearch_Config* config)
{
    if (NodeCount(self->current) == 0) {
        return false;
    }
    float maxLength = 10.0f;
    int32_t maxNodes = 8;
    if (config) {
        maxLength = (float)config->maxPathLength;
        maxNodes = config->maxPathNodes;
    }

    for (;;) {
        if (!PathSearch_IsPathTooLong_00587D80(self, maxLength)) {
            int32_t verdict = CallC<int32_t>(evaluate, &self->current, config);
            if (verdict > 0) {
                return true;
            }
            if (verdict == 0 && NodeCount(self->current) < maxNodes) {
                PathSearch_CollectNeighbours_00587EB0(self, LastNode(self->current));
                PathSearch_RemoveVisitedNeighbours_00587C80(self);
                PathSearch_QueueExtendedPaths_00588850(self);
            }
        }
        if (vector_Size16_00587B10(&self->queue) == 0) {
            break;
        }
        // A full queue ends the search too.
        uint32_t size = vector_Size16_00587B10(&self->queue);
        if (size >= (uint32_t)vector_Capacity16_00587AF0(&self->queue)) {
            break;
        }
        PathSearch_PopPath_00588300(self);
    }
    vector_clear_0044AA40(&self->current);
    return false;
}

// Searches from a node, with room for 256 queued paths.
// @fn 0x00588A60 al(ecx,s0,s1,s2)
extern "C" bool PathSearch_Search_00588A60(PathSearch* self, word_t startNode, void* evaluate,
    neo_PathSearch_Config* config)
{
    CallThis<void>(VFUNC(g_GameApp_0079E700->platform, 0x8), g_GameApp_0079E700->platform);
    EraseAllNodes(&self->current);
    VectorPushBack4_004ACA20(&self->current, &startNode);
    EraseAllNodes(&self->visited);
    VectorPushBack4_004ACA20(&self->visited, &startNode);
    EraseAllPaths(&self->queue);
    vector_ReservePaths_00588350(&self->queue, 256);

    bool found = PathSearch_SearchLoop_00588940(self, evaluate, config);

    EraseAllPaths(&self->queue);
    EraseAllNodes(&self->visited);
    CallThis<void>(VFUNC(g_GameApp_0079E700->platform, 0x8), g_GameApp_0079E700->platform);
    return found;
}

// Searches for a dark node, with the open connections of the configured node blocked meanwhile.
// @fn 0x00588BB0 al(ecx,s0,s1)
extern "C" bool PathSearch_SearchFromNode_00588BB0(PathSearch* self, word_t startNode,
    neo_PathSearch_ConfigDarkNodeSearch* config)
{
    Path blocked = {};
    GraphNode_t* node = AT(GraphNode_t*, config, 0x20);
    if (node) {
        int32_t count = node->NumConnections;
        for (int32_t i = 0; i < count; i++) {
            GraphConnection_t* connection = GraphNode_t_GetConnection_0041A380(node, i);
            if (connection->Flags & CONNECTION_OPEN) {
                GraphConnection_t_Block_00415300(connection);
                word_t value = (word_t)connection;
                VectorPushBack4_004ACA20(&blocked, &value);
            }
        }
    }

    bool found = PathSearch_Search_00588A60(self, startNode, (void*)ConfigDarkNodeSearch_EvaluatePath_00587B30, config);

    for (uint32_t i = 0; i < (uint32_t)NodeCount(blocked); i++) {
        GraphConnection_t_Unblock_00415320((GraphConnection_t*)blocked.first[i]);
    }
    if (blocked.first) {
        Mem_Free_00580EF0(blocked.first);
    }
    return found;
}
