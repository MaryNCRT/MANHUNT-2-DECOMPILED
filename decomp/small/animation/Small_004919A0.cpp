// Small straight-line functions of the animation code: getters, setters, wrappers.
// Written by tools/autooracle/lift.py from the machine code.
#include "mh2/types.h"
#include "mh2/crt.h"
#include "mh2/classes/CAnimBlendAssociation.h"
#include "mh2/classes/CAnimBlendClumpData_t.h"
#include "mh2/classes/CAnimBlendHierarchy_t.h"
#include "mh2/classes/CAnimBlendSequence_t.h"
#include "mh2/classes/CEntityAnim.h"
#include "mh2/classes/CHeadDriver.h"
#include "mh2/classes/CPedAimTwist_t.h"
#include "mh2/classes/CPedTorsoAnim_t.h"
#include "mh2/classes/FaceAnim_t.h"
#include "mh2/classes/Hierarchy_t.h"

extern "C" {
void CPedTorsoAnim_t_UpdateBlendIn_00490750(void*, word_t, word_t);
word_t CPedTorsoAnim_t_UpdateMeleeAttack_00491440(void*);
void CAnimBlendAssociation_SetCurrentTime_004AAA10(void*, float);
void String_t_String_t_005FDA60(void*);
void CAnimBlendClumpData_t_RemoveAssociation_004AB660(void*, word_t);
void CPedBodyAnim_t_UpdateBlend_00489F50(void*, word_t, word_t);
word_t StartClimbFence_00514570(void*);
void FaceAnimSlot_t_Release_005F83D0(void*);
extern uint8_t vt_CEntityAnim_00659670[];
extern uint8_t g_00694480[];
extern uint8_t g_00758764[];
extern uint8_t g_007587C4[];
extern uint8_t g_007587C5[];
extern uint8_t g_ZeroVector_0076CAC0[];
extern uint8_t g_0076CAC4[];
extern uint8_t g_0076CAC8[];
extern uint8_t g_0076CACC[];
}
// @abi 0x00490750 void(ecx,s0,s1)
// @abi 0x00491440 eax(ecx)
// @abi 0x004AAA10 void(ecx,s0)
// @abi 0x005FDA60 eax(ecx)
// @abi 0x004AB660 void(ecx,s0)
// @abi 0x00489F50 void(ecx,s0,s1)
// @abi 0x00514570 eax(s0)
// @abi 0x005F83D0 void(ecx)

// @fn 0x004919A0 eax(ecx)
extern "C" word_t CPedTorsoAnim_t_UpdateStateMeleeAttack3_004919A0(CPedTorsoAnim_t* self)
{
    CPedTorsoAnim_t_UpdateBlendIn_00490750(self, 1, 0);
    return CPedTorsoAnim_t_UpdateMeleeAttack_00491440(self);
}

// @fn 0x00494370 void(ecx,s0,s1)
extern "C" void CHeadDriver_SetTargetAngles_00494370(CHeadDriver* self, float a1, float a2)
{
    self->done = 0;
    self->targetYaw = a1;
    self->active = 1;
    self->targetPitch = a2;
}

// @fn 0x00494390 void(ecx)
extern "C" void CHeadDriver_ClearTarget_00494390(CHeadDriver* self)
{
    self->done = 1;
    self->targetYaw = 0.0f;
    self->targetPitch = 0.0f;
}

// @fn 0x004AAB50 void(ecx,s0)
extern "C" void CAnimBlendAssociation_SyncTime_004AAB50(CAnimBlendAssociation* self, uint8_t* a1)
{
    CAnimBlendAssociation_SetCurrentTime_004AAA10(self, (float)((float)(AT(float, a1, 0x20) / AT(float, AT(uint8_t*, a1, 0x10), 0x10)) * AT(float, ((uint8_t*)self->hierarchy), 0x10)));
}

// @fn 0x004AAB80 void(ecx,s0)
extern "C" void CAnimBlendAssociation_Start_004AAB80(CAnimBlendAssociation* self, float a1)
{
    self->flags = (uint16_t)((self->flags | 2));
    CAnimBlendAssociation_SetCurrentTime_004AAA10(self, a1);
}

// @fn 0x004AADD0 void(ecx,s0,s1)
extern "C" void CAnimBlendAssociation_SetFinishCallback_004AADD0(CAnimBlendAssociation* self, word_t a1, word_t a2)
{
    self->flags = (uint16_t)((self->flags & 0xF7FF));
    self->finishCallback = (void*)(a1);
    self->callbackArg = (void*)(a2);
}

// @fn 0x004AB520 eax(ecx)
extern "C" void* CAnimBlendClumpData_t_CAnimBlendClumpData_004AB520(CAnimBlendClumpData_t* self)
{
    AT(float, self, 0x10) = 0.0f;
    self->numFrames = (int16_t)((uint16_t)0);
    self->rootFrame = 0xFFFF;
    AT(word_t, self, 0x8) = 0;
    self->frames = nullptr;
    self->firstAssociation = nullptr;
    return self;
}

// @fn 0x004AB5C0 st0(ecx)
extern "C" float CAnimBlendHierarchy_t_GetTotalTime_004AB5C0(CAnimBlendHierarchy_t* self)
{
    return self->totalTime;
}

// @fn 0x004AC9D0 eax(ecx)
extern "C" void* CAnimBlendHierarchy_t_CAnimBlendHierarchy_004AC9D0(CAnimBlendHierarchy_t* self)
{
    String_t_String_t_005FDA60(self);
    self->totalTime = 0.0f;
    self->numSequences = (int16_t)((uint16_t)0);
    self->sequences = nullptr;
    self->keyFrameData = nullptr;
    AT(uint16_t, self, 0x18) = (uint16_t)0;
    self->refCount = (int8_t)((uint8_t)0);
    *(uint8_t*)&self->streamable = (uint8_t)0;
    self->compressedData = nullptr;
    self->compressedSize = 0;
    self->uncompressedSize = 0;
    AT(word_t, self, 0x28) = 0;
    self->eventHeader = nullptr;
    self->events = nullptr;
    return self;
}

// @fn 0x004ACC80 eax(ecx,s0)
extern "C" word_t CAnimBlendHierarchy_t_GetSequence_004ACC80(CAnimBlendHierarchy_t* self, word_t a1)
{
    return ((word_t)self->sequences) + ((a1 + (a1 * 2)) * 4);
}

// @fn 0x004AD940 void(s0,s1)
extern "C" void DecodeQuat16_004AD940(uint8_t* a1, uint8_t* a2)
{
    AT(float, a1, 0x0) = ((float)(int32_t)((int32_t)(int16_t)(AT(uint16_t, a2, 0x0))) * AT(float, g_00694480, 0));
    AT(float, a1, 0x4) = ((float)(int32_t)((int32_t)(int16_t)(AT(uint16_t, a2, 0x2))) * AT(float, g_00694480, 0));
    AT(float, a1, 0x8) = ((float)(int32_t)((int32_t)(int16_t)(AT(uint16_t, a2, 0x4))) * AT(float, g_00694480, 0));
    AT(float, a1, 0xC) = ((float)(int32_t)((int32_t)(int16_t)(AT(uint16_t, a2, 0x6))) * AT(float, g_00694480, 0));
}

// @fn 0x004ADD90 eax(ecx)
extern "C" void* CAnimBlendSequence_t_CAnimBlendSequence_004ADD90(CAnimBlendSequence_t* self)
{
    self->lastDeltaTime = 0.0f;
    self->info = 0;
    self->keyFrames = nullptr;
    return self;
}

// @fn 0x004ADEA0 void(ecx,s0:b)
extern "C" void Sub_004ADEA0(Hierarchy_t* self, uint8_t a1)
{
    AT(uint8_t, self, 0x4) = (uint8_t)((uint8_t)a1);
}

// @fn 0x004AF8B0 void(ecx,s0)
extern "C" void SetVectorAt98_004AF8B0(void* self, uint8_t* a1)
{
    AT(float, self, 0x98) = AT(float, a1, 0x0);
    AT(float, self, 0x9C) = AT(float, a1, 0x4);
    AT(float, self, 0xA0) = AT(float, a1, 0x8);
    AT(float, self, 0xA4) = AT(float, a1, 0xC);
}

// @fn 0x004AF8E0 void(ecx)
extern "C" void CEntityAnim_Destructor_004AF8E0(CEntityAnim* self)
{
    self->vtable = (void**)vt_CEntityAnim_00659670;
}

// @fn 0x004AF950 void(ecx,s0)
extern "C" void CEntityAnim_RemoveAssociation_004AF950(CEntityAnim* self, word_t a1)
{
    CAnimBlendClumpData_t_RemoveAssociation_004AB660(AT(uint8_t*, ((uint8_t*)self->clump), 0xC), a1);
}

// @fn 0x004AFA40 eax(ecx,s0)
extern "C" void* CEntityAnim_Constructor_004AFA40(CEntityAnim* self, uint8_t* a1)
{
    self->vtable = (void**)vt_CEntityAnim_00659670;
    AT(float, self, 0x10) = 0.0f;
    AT(float, self, 0xC) = 0.0f;
    AT(float, ((uint8_t*)self + 0x4), 0x4) = 0.0f;
    AT(float, ((uint8_t*)self + 0x4), 0x0) = 0.0f;
    AT(float, self, 0x20) = 0.0f;
    AT(float, self, 0x1C) = 0.0f;
    AT(float, self, 0x18) = 0.0f;
    AT(float, self, 0x14) = 0.0f;
    AT(float, self, 0x30) = 0.0f;
    AT(float, self, 0x2C) = 0.0f;
    AT(float, self, 0x28) = 0.0f;
    AT(float, self, 0x24) = 0.0f;
    *(uint8_t*)&self->moveRelativeToEntity = (uint8_t)0;
    self->relativeEntity = nullptr;
    AT(word_t, self, 0x3C) = 0;
    self->applyMovement = 1;
    self->clump = (void*)a1;
    AT(float, ((uint8_t*)self + 0x4), 0xC) = 0.0f;
    uint8_t* v1 = AT(uint8_t*, a1, 0xC);
    AT(float, ((uint8_t*)self + 0x4), 0x8) = 0.0f;
    AT(float, ((uint8_t*)self + 0x4), 0x4) = 0.0f;
    AT(uint8_t*, v1, 0x8) = ((uint8_t*)self + 0x4);
    AT(float, ((uint8_t*)self + 0x4), 0x0) = 0.0f;
    AT(float, self, 0x20) = 0.0f;
    AT(float, self, 0x1C) = 0.0f;
    AT(float, self, 0x18) = 0.0f;
    AT(float, self, 0x14) = 0.0f;
    AT(float, self, 0x30) = 0.0f;
    AT(float, self, 0x2C) = 0.0f;
    AT(float, self, 0x28) = 0.0f;
    AT(float, self, 0x24) = 0.0f;
    return self;
}

// @fn 0x00512E70 void(ecx,s0)
extern "C" void CPedAimTwist_t_SetTargetFromPed_00512E70(CPedAimTwist_t* self, uint8_t* a1)
{
    float v1 = AT(float, a1, 0x334);
    AT(float, self, 0x1C) = AT(float, a1, 0x33C);
    AT(float, self, 0x28) = v1;
}

// @fn 0x00513350 eax(ecx,s0)
extern "C" void* CPedAimTwist_t_Ctor_00513350(CPedAimTwist_t* self, uint8_t* a1)
{
    AT(float, self, 0x10) = 0.0f;
    AT(float, self, 0xC) = 0.0f;
    AT(float, self, 0x8) = 0.0f;
    AT(float, self, 0x4) = 0.0f;
    AT(uint8_t*, g_00758764, 0) = g_007587C4;
    AT(float, self, 0x18) = 0.0f;
    AT(float, self, 0x1C) = 0.0f;
    AT(uint8_t*, self, 0x14) = g_007587C5;
    AT(float, self, 0x20) = 0.0f;
    AT(float, self, 0x24) = 0.0f;
    AT(float, self, 0x28) = 0.0f;
    AT(float, self, 0x2C) = 0.0f;
    AT(float, self, 0x30) = 1.0f;
    AT(float, self, 0x4) = AT(float, g_ZeroVector_0076CAC0, 0);
    AT(float, self, 0x8) = AT(float, g_0076CAC4, 0);
    AT(float, self, 0xC) = AT(float, g_0076CAC8, 0);
    AT(float, self, 0x10) = AT(float, g_0076CACC, 0);
    AT(float, self, 0x34) = ((AT(float, a1, 0x30C) * 3.1415927410125732f) / 180.0f);
    return self;
}

// @fn 0x00514590 void(s0)
extern "C" void AdvanceClimbDismount_00514590(uint8_t* a1)
{
    CPedBodyAnim_t_UpdateBlend_00489F50(a1, 1, 1);
}

// @fn 0x005146A0 eax(s0)
extern "C" word_t AdvanceClimbMount_005146A0(uint8_t* a1)
{
    CPedBodyAnim_t_UpdateBlend_00489F50(a1, 1, 1);
    word_t v2 = StartClimbFence_00514570(a1);
    AT(word_t, a1, 0x190) = 1;
    return v2;
}

// @fn 0x005BB830 eax(ecx,s0)
extern "C" word_t Hierarchy_t_GetBoneKey_005BB830(Hierarchy_t* self, word_t a1)
{
    return (a1 << 5) + AT(word_t, ((uint8_t*)self->keys), 0x10);
}

// @fn 0x005C9F00 eax(ecx,s0)
extern "C" word_t SkinMatrices_t_GetBoneMatrix_005C9F00(void* self, word_t a1)
{
    return (a1 << 6) + AT(word_t, self, 0x4);
}

// @fn 0x005F8500 eax(ecx)
extern "C" word_t FaceAnim_t_GetPed_005F8500(FaceAnim_t* self)
{
    return (word_t)self->ped;
}

// @fn 0x005F87C0 eax(ecx,s0)
extern "C" void* FaceAnim_t_FaceAnim_t_005F87C0(FaceAnim_t* self, uint8_t* a1)
{
    self->ped = (void*)a1;
    self->playing = 0;
    FaceAnimSlot_t_Release_005F83D0(((uint8_t*)self + 0x8));
    self->position = 0;
    self->emotion = 0;
    self->expressions = nullptr;
    self->currentExpression = nullptr;
    self->previousExpression = nullptr;
    self->isNotPlayer = (int32_t)((AT(word_t, a1, 0x70) != 0x20F));
    return self;
}

// @fn 0x00635A70 void()
extern "C" void StaticDtorAnimDecodeScratch_00635A70() {}
