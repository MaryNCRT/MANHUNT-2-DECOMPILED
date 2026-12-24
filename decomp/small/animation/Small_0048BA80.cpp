// Small straight-line functions of the animation code: getters, setters, wrappers.
// Written by tools/autooracle/lift.py from the machine code.
#include "mh2/types.h"
#include "mh2/crt.h"
#include "mh2/classes/CCompDriver.h"
#include "mh2/classes/CPedBodyAnim_t.h"
#include "mh2/classes/CPedTorsoAnim_t.h"

extern "C" {
uint8_t* CPedBodyAnim_t_GetExecuteAnimOffset_00402C00(word_t, word_t);
void CPedBodyAnim_t_SetBodyState_0048C950(void*, word_t, void*);
void CPedTorsoAnim_t_UpdateBlendIn_00490750(void*, word_t, word_t);
void CPedTorsoAnim_t_UpdateMeleeAttack_00491440(void*);
extern uint8_t g_00652D98[];
extern uint8_t g_00652EE0[];
extern uint8_t g_00653028[];
extern uint8_t g_00653170[];
extern uint8_t g_006532B8[];
extern uint8_t g_00653400[];
extern uint8_t g_00653548[];
extern uint8_t g_00653690[];
extern uint8_t g_006537D8[];
extern uint8_t g_00653920[];
extern uint8_t g_00653A68[];
extern uint8_t g_00653BB0[];
extern uint8_t g_00653CF8[];
extern uint8_t g_00653E40[];
extern uint8_t g_00653F88[];
extern uint8_t g_006540D0[];
extern uint8_t g_00654218[];
extern uint8_t g_00654360[];
extern uint8_t g_006544A8[];
extern uint8_t g_006545F0[];
extern uint8_t g_00654738[];
extern uint8_t g_00654880[];
extern uint8_t g_006580A0[];
extern uint8_t g_00658128[];
extern uint8_t g_006581B0[];
extern uint8_t g_00658238[];
extern uint8_t g_006582C0[];
extern uint8_t g_00658348[];
extern uint8_t g_006583D0[];
extern uint8_t g_00658458[];
extern uint8_t g_006584E0[];
extern uint8_t g_00658568[];
extern uint8_t g_006585F0[];
extern uint8_t g_00658678[];
extern uint8_t g_00658700[];
extern uint8_t g_00658788[];
extern uint8_t g_00658810[];
extern uint8_t g_00658898[];
extern uint8_t g_00658920[];
extern uint8_t g_006589A8[];
extern uint8_t g_00658A30[];
extern uint8_t g_00658AB8[];
extern uint8_t g_00658B40[];
extern uint8_t g_00658BC8[];
extern uint8_t g_00658C50[];
extern uint8_t g_00658CD8[];
extern uint8_t g_00658D60[];
extern uint8_t g_00658DE8[];
extern uint8_t g_00658E70[];
extern uint8_t g_00658EF8[];
extern uint8_t g_00658F80[];
extern uint8_t g_00659008[];
extern uint8_t g_00659090[];
extern uint8_t vt_CCompDriver_006592A0[];
extern uint8_t g_AxisX_006B3218[];
extern uint8_t g_AxisY_006B3228[];
extern uint8_t g_AxisZ_006B3238[];
}
// @abi 0x00402C00 eax(s0,s1)
// @abi 0x0048C950 void(ecx,s0,s1)
// @abi 0x00490750 void(ecx,s0,s1)
// @abi 0x00491440 eax(ecx)

// @fn 0x0048BA80 void(ecx)
extern "C" void CPedBodyAnim_t_GetNextStateFromDeadcarryTurn_0048BA80(CPedBodyAnim_t* self)
{
    self->nextState = (int32_t)(AT(word_t, (g_00652D98 + (((word_t)self->currentState) * 4)), 0x0));
}

// @fn 0x0048BAA0 void(ecx)
extern "C" void CPedBodyAnim_t_GetNextStateFromDeadcarryMove_0048BAA0(CPedBodyAnim_t* self)
{
    self->nextState = (int32_t)(AT(word_t, (g_00652EE0 + (((word_t)self->currentState) * 4)), 0x0));
}

// @fn 0x0048BAC0 void(ecx)
extern "C" void CPedBodyAnim_t_GetNextStateFromDeadcarryDrop_0048BAC0(CPedBodyAnim_t* self)
{
    self->nextState = (int32_t)(AT(word_t, (g_00653028 + (((word_t)self->currentState) * 4)), 0x0));
}

// @fn 0x0048BAE0 void(ecx)
extern "C" void CPedBodyAnim_t_GetNextStateFromPush_0048BAE0(CPedBodyAnim_t* self)
{
    self->nextState = (int32_t)(AT(word_t, (g_00653170 + (((word_t)self->currentState) * 4)), 0x0));
}

// @fn 0x0048BB00 void(ecx)
extern "C" void CPedBodyAnim_t_GetNextStateFromDodgeLeft_0048BB00(CPedBodyAnim_t* self)
{
    self->nextState = (int32_t)(AT(word_t, (g_006532B8 + (((word_t)self->currentState) * 4)), 0x0));
}

// @fn 0x0048BB20 void(ecx)
extern "C" void CPedBodyAnim_t_GetNextStateFromDodgeCenter_0048BB20(CPedBodyAnim_t* self)
{
    self->nextState = (int32_t)(AT(word_t, (g_00653400 + (((word_t)self->currentState) * 4)), 0x0));
}

// @fn 0x0048BB40 void(ecx)
extern "C" void CPedBodyAnim_t_GetNextStateFromDodgeRight_0048BB40(CPedBodyAnim_t* self)
{
    self->nextState = (int32_t)(AT(word_t, (g_00653548 + (((word_t)self->currentState) * 4)), 0x0));
}

// @fn 0x0048BB60 void(ecx)
extern "C" void CPedBodyAnim_t_GetNextStateFromDive_0048BB60(CPedBodyAnim_t* self)
{
    self->nextState = (int32_t)(AT(word_t, (g_00653690 + (((word_t)self->currentState) * 4)), 0x0));
}

// @fn 0x0048BB80 void(ecx)
extern "C" void CPedBodyAnim_t_GetNextStateFromDiveUp_0048BB80(CPedBodyAnim_t* self)
{
    self->nextState = (int32_t)(AT(word_t, (g_006537D8 + (((word_t)self->currentState) * 4)), 0x0));
}

// @fn 0x0048BBA0 void(ecx)
extern "C" void CPedBodyAnim_t_GetNextStateFromCrouchDown_0048BBA0(CPedBodyAnim_t* self)
{
    self->nextState = (int32_t)(AT(word_t, (g_00653920 + (((word_t)self->currentState) * 4)), 0x0));
}

// @fn 0x0048BBC0 void(ecx)
extern "C" void CPedBodyAnim_t_GetNextStateFromCrawl_0048BBC0(CPedBodyAnim_t* self)
{
    self->nextState = (int32_t)(AT(word_t, (g_00653A68 + (((word_t)self->currentState) * 4)), 0x0));
}

// @fn 0x0048BBE0 void(ecx)
extern "C" void CPedBodyAnim_t_GetNextStateFromCrouch_0048BBE0(CPedBodyAnim_t* self)
{
    self->nextState = (int32_t)(AT(word_t, (g_00653BB0 + (((word_t)self->currentState) * 4)), 0x0));
}

// @fn 0x0048BC00 void(ecx)
extern "C" void CPedBodyAnim_t_GetNextStateFromCrouchIdle_0048BC00(CPedBodyAnim_t* self)
{
    self->nextState = (int32_t)(AT(word_t, (g_00653CF8 + (((word_t)self->currentState) * 4)), 0x0));
}

// @fn 0x0048BC20 void(ecx)
extern "C" void CPedBodyAnim_t_GetNextStateFromCrouchTurn_0048BC20(CPedBodyAnim_t* self)
{
    self->nextState = (int32_t)(AT(word_t, (g_00653E40 + (((word_t)self->currentState) * 4)), 0x0));
}

// @fn 0x0048BC40 void(ecx)
extern "C" void CPedBodyAnim_t_GetNextStateFromCrouchTurn180_0048BC40(CPedBodyAnim_t* self)
{
    self->nextState = (int32_t)(AT(word_t, (g_00653F88 + (((word_t)self->currentState) * 4)), 0x0));
}

// @fn 0x0048BC60 void(ecx)
extern "C" void CPedBodyAnim_t_GetNextStateFromCrouchSidestep_0048BC60(CPedBodyAnim_t* self)
{
    self->nextState = (int32_t)(AT(word_t, (g_006540D0 + (((word_t)self->currentState) * 4)), 0x0));
}

// @fn 0x0048BC80 void(ecx)
extern "C" void CPedBodyAnim_t_GetNextStateFromCrouchUp_0048BC80(CPedBodyAnim_t* self)
{
    self->nextState = (int32_t)(AT(word_t, (g_00654218 + (((word_t)self->currentState) * 4)), 0x0));
}

// @fn 0x0048BCA0 void(ecx)
extern "C" void CPedBodyAnim_t_GetNextStateFromAccelerate_0048BCA0(CPedBodyAnim_t* self)
{
    self->nextState = (int32_t)(AT(word_t, (g_00654360 + (((word_t)self->currentState) * 4)), 0x0));
}

// @fn 0x0048BCC0 void(ecx)
extern "C" void CPedBodyAnim_t_GetNextStateFromJumpClimbover_0048BCC0(CPedBodyAnim_t* self)
{
    self->nextState = (int32_t)(AT(word_t, (g_006544A8 + (((word_t)self->currentState) * 4)), 0x0));
}

// @fn 0x0048BCE0 void(ecx)
extern "C" void CPedBodyAnim_t_GetNextStateFromJumpClimbon_0048BCE0(CPedBodyAnim_t* self)
{
    self->nextState = (int32_t)(AT(word_t, (g_006545F0 + (((word_t)self->currentState) * 4)), 0x0));
}

// @fn 0x0048BD00 void(ecx)
extern "C" void CPedBodyAnim_t_GetNextStateFromJumpClimboverfromcover_0048BD00(CPedBodyAnim_t* self)
{
    self->nextState = (int32_t)(AT(word_t, (g_00654738 + (((word_t)self->currentState) * 4)), 0x0));
}

// @fn 0x0048BD20 void(ecx)
extern "C" void CPedBodyAnim_t_GetNextStateFromTest_0048BD20(CPedBodyAnim_t* self)
{
    self->nextState = (int32_t)(AT(word_t, (g_00654880 + (((word_t)self->currentState) * 4)), 0x0));
}

// @fn 0x0048CAD0 void(ecx,s0,s1,s2,s3:b)
extern "C" void CPedBodyAnim_t_SetStateDamageExecute_0048CAD0(CPedBodyAnim_t* self, word_t a1, word_t a2, float a3, uint8_t a4)
{
    CPedBodyAnim_t_SetBodyState_0048C950(self, 13, (CPedBodyAnim_t_GetExecuteAnimOffset_00402C00(a1, a2) + 0x29C));
    AT(float, self, 0x1D0) = a3;
    self->m_executeVariant = a2;
    AT(word_t, self, 0x1D4) = (uint8_t)a4;
}

// @fn 0x00490920 void(ecx)
extern "C" void CPedTorsoAnim_t_UpdateStateAim_00490920(CPedTorsoAnim_t* self)
{
    CPedTorsoAnim_t_UpdateBlendIn_00490750(self, 0, ((word_t)self->skipBlend));
}

// @fn 0x00490E50 void(ecx)
extern "C" void CPedTorsoAnim_t_TransitionToDefault_00490E50(CPedTorsoAnim_t* self)
{
    self->transition = (int32_t)(AT(word_t, (g_006580A0 + (((word_t)self->m_state) * 4)), 0x0));
}

// @fn 0x00490E70 void(ecx)
extern "C" void CPedTorsoAnim_t_TransitionToAim1_00490E70(CPedTorsoAnim_t* self)
{
    self->transition = (int32_t)(AT(word_t, (g_00658128 + (((word_t)self->m_state) * 4)), 0x0));
}

// @fn 0x00490E90 void(ecx)
extern "C" void CPedTorsoAnim_t_TransitionToAim2_00490E90(CPedTorsoAnim_t* self)
{
    self->transition = (int32_t)(AT(word_t, (g_006581B0 + (((word_t)self->m_state) * 4)), 0x0));
}

// @fn 0x00490EB0 void(ecx)
extern "C" void CPedTorsoAnim_t_TransitionToFire_00490EB0(CPedTorsoAnim_t* self)
{
    self->transition = (int32_t)(AT(word_t, (g_00658238 + (((word_t)self->m_state) * 4)), 0x0));
}

// @fn 0x00490ED0 void(ecx)
extern "C" void CPedTorsoAnim_t_TransitionToFireCharge1_00490ED0(CPedTorsoAnim_t* self)
{
    self->transition = (int32_t)(AT(word_t, (g_006582C0 + (((word_t)self->m_state) * 4)), 0x0));
}

// @fn 0x00490EF0 void(ecx)
extern "C" void CPedTorsoAnim_t_TransitionToFireCharge2_00490EF0(CPedTorsoAnim_t* self)
{
    self->transition = (int32_t)(AT(word_t, (g_00658348 + (((word_t)self->m_state) * 4)), 0x0));
}

// @fn 0x00490F10 void(ecx)
extern "C" void CPedTorsoAnim_t_TransitionToMeleeAttack1_00490F10(CPedTorsoAnim_t* self)
{
    self->transition = (int32_t)(AT(word_t, (g_006583D0 + (((word_t)self->m_state) * 4)), 0x0));
}

// @fn 0x00490F30 void(ecx)
extern "C" void CPedTorsoAnim_t_TransitionToMeleeAttack2_00490F30(CPedTorsoAnim_t* self)
{
    self->transition = (int32_t)(AT(word_t, (g_00658458 + (((word_t)self->m_state) * 4)), 0x0));
}

// @fn 0x00490F50 void(ecx)
extern "C" void CPedTorsoAnim_t_TransitionToMeleeAttack3_00490F50(CPedTorsoAnim_t* self)
{
    self->transition = (int32_t)(AT(word_t, (g_006584E0 + (((word_t)self->m_state) * 4)), 0x0));
}

// @fn 0x00490F70 void(ecx)
extern "C" void CPedTorsoAnim_t_TransitionToMeleeHardHold_00490F70(CPedTorsoAnim_t* self)
{
    self->transition = (int32_t)(AT(word_t, (g_00658568 + (((word_t)self->m_state) * 4)), 0x0));
}

// @fn 0x00490F90 void(ecx)
extern "C" void CPedTorsoAnim_t_TransitionToHold1_00490F90(CPedTorsoAnim_t* self)
{
    self->transition = (int32_t)(AT(word_t, (g_006585F0 + (((word_t)self->m_state) * 4)), 0x0));
}

// @fn 0x00490FB0 void(ecx)
extern "C" void CPedTorsoAnim_t_TransitionToHold2_00490FB0(CPedTorsoAnim_t* self)
{
    self->transition = (int32_t)(AT(word_t, (g_00658678 + (((word_t)self->m_state) * 4)), 0x0));
}

// @fn 0x00490FD0 void(ecx)
extern "C" void CPedTorsoAnim_t_TransitionToGrab_00490FD0(CPedTorsoAnim_t* self)
{
    self->transition = (int32_t)(AT(word_t, (g_00658700 + (((word_t)self->m_state) * 4)), 0x0));
}

// @fn 0x00490FF0 void(ecx)
extern "C" void CPedTorsoAnim_t_TransitionToWallTap_00490FF0(CPedTorsoAnim_t* self)
{
    self->transition = (int32_t)(AT(word_t, (g_00658788 + (((word_t)self->m_state) * 4)), 0x0));
}

// @fn 0x00491010 void(ecx)
extern "C" void CPedTorsoAnim_t_TransitionToPickup_00491010(CPedTorsoAnim_t* self)
{
    self->transition = (int32_t)(AT(word_t, (g_00658810 + (((word_t)self->m_state) * 4)), 0x0));
}

// @fn 0x00491030 void(ecx)
extern "C" void CPedTorsoAnim_t_TransitionToDrop_00491030(CPedTorsoAnim_t* self)
{
    self->transition = (int32_t)(AT(word_t, (g_00658898 + (((word_t)self->m_state) * 4)), 0x0));
}

// @fn 0x00491050 void(ecx)
extern "C" void CPedTorsoAnim_t_TransitionToHolster_00491050(CPedTorsoAnim_t* self)
{
    self->transition = (int32_t)(AT(word_t, (g_00658920 + (((word_t)self->m_state) * 4)), 0x0));
}

// @fn 0x00491070 void(ecx)
extern "C" void CPedTorsoAnim_t_TransitionToSelect_00491070(CPedTorsoAnim_t* self)
{
    self->transition = (int32_t)(AT(word_t, (g_006589A8 + (((word_t)self->m_state) * 4)), 0x0));
}

// @fn 0x00491090 void(ecx)
extern "C" void CPedTorsoAnim_t_TransitionToReload1_00491090(CPedTorsoAnim_t* self)
{
    self->transition = (int32_t)(AT(word_t, (g_00658A30 + (((word_t)self->m_state) * 4)), 0x0));
}

// @fn 0x004910B0 void(ecx)
extern "C" void CPedTorsoAnim_t_TransitionToReload2_004910B0(CPedTorsoAnim_t* self)
{
    self->transition = (int32_t)(AT(word_t, (g_00658AB8 + (((word_t)self->m_state) * 4)), 0x0));
}

// @fn 0x004910D0 void(ecx)
extern "C" void CPedTorsoAnim_t_TransitionToDamage_004910D0(CPedTorsoAnim_t* self)
{
    self->transition = (int32_t)(AT(word_t, (g_00658B40 + (((word_t)self->m_state) * 4)), 0x0));
}

// @fn 0x004910F0 void(ecx)
extern "C" void CPedTorsoAnim_t_TransitionToBlock_004910F0(CPedTorsoAnim_t* self)
{
    self->transition = (int32_t)(AT(word_t, (g_00658BC8 + (((word_t)self->m_state) * 4)), 0x0));
}

// @fn 0x00491110 void(ecx)
extern "C" void CPedTorsoAnim_t_TransitionToBlockLeft_00491110(CPedTorsoAnim_t* self)
{
    self->transition = (int32_t)(AT(word_t, (g_00658C50 + (((word_t)self->m_state) * 4)), 0x0));
}

// @fn 0x00491130 void(ecx)
extern "C" void CPedTorsoAnim_t_TransitionToBlockRight_00491130(CPedTorsoAnim_t* self)
{
    self->transition = (int32_t)(AT(word_t, (g_00658CD8 + (((word_t)self->m_state) * 4)), 0x0));
}

// @fn 0x00491150 void(ecx)
extern "C" void CPedTorsoAnim_t_TransitionToBlockGrapple_00491150(CPedTorsoAnim_t* self)
{
    self->transition = (int32_t)(AT(word_t, (g_00658D60 + (((word_t)self->m_state) * 4)), 0x0));
}

// @fn 0x00491170 void(ecx)
extern "C" void CPedTorsoAnim_t_TransitionToReady_00491170(CPedTorsoAnim_t* self)
{
    self->transition = (int32_t)(AT(word_t, (g_00658DE8 + (((word_t)self->m_state) * 4)), 0x0));
}

// @fn 0x00491190 void(ecx)
extern "C" void CPedTorsoAnim_t_TransitionToUse_00491190(CPedTorsoAnim_t* self)
{
    self->transition = (int32_t)(AT(word_t, (g_00658E70 + (((word_t)self->m_state) * 4)), 0x0));
}

// @fn 0x004911B0 void(ecx)
extern "C" void CPedTorsoAnim_t_TransitionToIdle1_004911B0(CPedTorsoAnim_t* self)
{
    self->transition = (int32_t)(AT(word_t, (g_00658EF8 + (((word_t)self->m_state) * 4)), 0x0));
}

// @fn 0x004911D0 void(ecx)
extern "C" void CPedTorsoAnim_t_TransitionToIdle2_004911D0(CPedTorsoAnim_t* self)
{
    self->transition = (int32_t)(AT(word_t, (g_00658F80 + (((word_t)self->m_state) * 4)), 0x0));
}

// @fn 0x004911F0 void(ecx)
extern "C" void CPedTorsoAnim_t_TransitionToIdleLoop1_004911F0(CPedTorsoAnim_t* self)
{
    self->transition = (int32_t)(AT(word_t, (g_00659008 + (((word_t)self->m_state) * 4)), 0x0));
}

// @fn 0x00491210 void(ecx)
extern "C" void CPedTorsoAnim_t_TransitionToIdleLoop2_00491210(CPedTorsoAnim_t* self)
{
    self->transition = (int32_t)(AT(word_t, (g_00659090 + (((word_t)self->m_state) * 4)), 0x0));
}

// @fn 0x00491930 void(ecx)
extern "C" void CPedTorsoAnim_t_UpdateStateMeleeAttack1_00491930(CPedTorsoAnim_t* self)
{
    CPedTorsoAnim_t_UpdateMeleeAttack_00491440(self);
    CPedTorsoAnim_t_UpdateBlendIn_00490750(self, 1, 0);
}

// @fn 0x00494160 eax(ecx)
extern "C" void* CCompDriver_CCompDriver_00494160(CCompDriver* self)
{
    self->vtable = (void**)vt_CCompDriver_006592A0;
    self->useOverrideQuat = 0;
    return self;
}

// @fn 0x00494170 eax()
extern "C" void* CCompDriver_GetYawAxis_00494170()
{
    return g_AxisY_006B3228;
}

// @fn 0x00494180 eax()
extern "C" void* CCompDriver_GetPitchAxis_00494180()
{
    return g_AxisX_006B3218;
}

// @fn 0x00494190 eax()
extern "C" void* CCompDriver_GetRollAxis_00494190()
{
    return g_AxisZ_006B3238;
}
