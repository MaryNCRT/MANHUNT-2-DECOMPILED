// Small straight-line functions of the animation code: getters, setters, wrappers.
// Written by tools/autooracle/lift.py from the machine code.
#include "mh2/types.h"
#include "mh2/crt.h"
#include "mh2/classes/CPedBodyAnim_t.h"

extern "C" {
void CPedBodyAnim_t_UpdateBlend_00489F50(void*, word_t, word_t);
extern uint8_t g_0064DDA0[];
extern uint8_t g_0064E348[];
extern uint8_t g_0064E490[];
extern uint8_t g_0064E5D8[];
extern uint8_t g_0064E720[];
extern uint8_t g_0064E868[];
extern uint8_t g_0064E9B0[];
extern uint8_t g_0064EAF8[];
extern uint8_t g_0064EC40[];
extern uint8_t g_0064ED88[];
extern uint8_t g_0064EED0[];
extern uint8_t g_0064F018[];
extern uint8_t g_0064F160[];
extern uint8_t g_0064F2A8[];
extern uint8_t g_0064F680[];
extern uint8_t g_0064F7C8[];
extern uint8_t g_0064F910[];
extern uint8_t g_0064FA58[];
extern uint8_t g_0064FBA0[];
extern uint8_t g_0064FCE8[];
extern uint8_t g_0064FE30[];
extern uint8_t g_0064FF78[];
extern uint8_t g_006500C0[];
extern uint8_t g_00650208[];
extern uint8_t g_00650350[];
extern uint8_t g_00650498[];
extern uint8_t g_006505E0[];
extern uint8_t g_00650728[];
extern uint8_t g_00650870[];
extern uint8_t g_006509B8[];
extern uint8_t g_00650B00[];
extern uint8_t g_00650C48[];
extern uint8_t g_00650D90[];
extern uint8_t g_00650ED8[];
extern uint8_t g_00651020[];
extern uint8_t g_00651168[];
extern uint8_t g_006512B0[];
extern uint8_t g_006513F8[];
extern uint8_t g_00651540[];
extern uint8_t g_00651688[];
extern uint8_t g_006517D0[];
extern uint8_t g_00651918[];
extern uint8_t g_00651A60[];
extern uint8_t g_00651BA8[];
extern uint8_t g_00651CF0[];
extern uint8_t g_00651E38[];
extern uint8_t g_006520C8[];
extern uint8_t g_00652210[];
extern uint8_t g_00652358[];
extern uint8_t g_006524A0[];
extern uint8_t g_006525E8[];
extern uint8_t g_00652730[];
extern uint8_t g_00652878[];
extern uint8_t g_006529C0[];
extern uint8_t g_00652B08[];
extern uint8_t g_00652C50[];
}
// @abi 0x00489F50 void(ecx,s0,s1)

// @fn 0x00489510 st0()
extern "C" float Sub_00489510()
{
    return AT(float, g_0064DDA0, 0);
}

// @fn 0x00489CE0 void(ecx,s0)
extern "C" void CPedBodyAnim_t_SetHoldTimer_00489CE0(CPedBodyAnim_t* self, float a1)
{
    self->m_holdTimer = a1;
}

// @fn 0x0048A9E0 void(ecx)
extern "C" void CPedBodyAnim_t_UpdateStateIdleloop1_0048A9E0(CPedBodyAnim_t* self)
{
    CPedBodyAnim_t_UpdateBlend_00489F50(self, 0, ((word_t)self->m_skipBlend));
}

// @fn 0x0048AE80 void(ecx)
extern "C" void CPedBodyAnim_t_UpdateStateWeaponSpecial_0048AE80(CPedBodyAnim_t* self)
{
    CPedBodyAnim_t_UpdateBlend_00489F50(self, 1, ((word_t)self->m_skipBlend));
}

// @fn 0x0048B200 void(ecx)
extern "C" void CPedBodyAnim_t_UpdateStatePush_0048B200(CPedBodyAnim_t* self)
{
    CPedBodyAnim_t_UpdateBlend_00489F50(self, 0, ((word_t)self->m_skipBlend));
    self->m_moveDirX = 0.0f;
    self->m_moveDirZ = 1.0f;
}

// @fn 0x0048B2C0 void(ecx)
extern "C" void CPedBodyAnim_t_GetNextStateFromStand1_0048B2C0(CPedBodyAnim_t* self)
{
    self->nextState = (int32_t)(AT(word_t, (g_0064E348 + (((word_t)self->currentState) * 4)), 0x0));
}

// @fn 0x0048B2E0 void(ecx)
extern "C" void CPedBodyAnim_t_GetNextStateFromStand2_0048B2E0(CPedBodyAnim_t* self)
{
    self->nextState = (int32_t)(AT(word_t, (g_0064E490 + (((word_t)self->currentState) * 4)), 0x0));
}

// @fn 0x0048B300 void(ecx)
extern "C" void CPedBodyAnim_t_GetNextStateFromTurn1_0048B300(CPedBodyAnim_t* self)
{
    self->nextState = (int32_t)(AT(word_t, (g_0064E5D8 + (((word_t)self->currentState) * 4)), 0x0));
}

// @fn 0x0048B320 void(ecx)
extern "C" void CPedBodyAnim_t_GetNextStateFromTurn2_0048B320(CPedBodyAnim_t* self)
{
    self->nextState = (int32_t)(AT(word_t, (g_0064E720 + (((word_t)self->currentState) * 4)), 0x0));
}

// @fn 0x0048B340 void(ecx)
extern "C" void CPedBodyAnim_t_GetNextStateFromTurnBig_0048B340(CPedBodyAnim_t* self)
{
    self->nextState = (int32_t)(AT(word_t, (g_0064E868 + (((word_t)self->currentState) * 4)), 0x0));
}

// @fn 0x0048B360 void(ecx)
extern "C" void CPedBodyAnim_t_GetNextStateFromMoveStart_0048B360(CPedBodyAnim_t* self)
{
    self->nextState = (int32_t)(AT(word_t, (g_0064E9B0 + (((word_t)self->currentState) * 4)), 0x0));
}

// @fn 0x0048B380 void(ecx)
extern "C" void CPedBodyAnim_t_GetNextStateFromMove1_0048B380(CPedBodyAnim_t* self)
{
    self->nextState = (int32_t)(AT(word_t, (g_0064EAF8 + (((word_t)self->currentState) * 4)), 0x0));
}

// @fn 0x0048B3A0 void(ecx)
extern "C" void CPedBodyAnim_t_GetNextStateFromMove2_0048B3A0(CPedBodyAnim_t* self)
{
    self->nextState = (int32_t)(AT(word_t, (g_0064EC40 + (((word_t)self->currentState) * 4)), 0x0));
}

// @fn 0x0048B3C0 void(ecx)
extern "C" void CPedBodyAnim_t_GetNextStateFromSkid_0048B3C0(CPedBodyAnim_t* self)
{
    self->nextState = (int32_t)(AT(word_t, (g_0064ED88 + (((word_t)self->currentState) * 4)), 0x0));
}

// @fn 0x0048B3E0 void(ecx)
extern "C" void CPedBodyAnim_t_GetNextStateFromIdle1_0048B3E0(CPedBodyAnim_t* self)
{
    self->nextState = (int32_t)(AT(word_t, (g_0064EED0 + (((word_t)self->currentState) * 4)), 0x0));
}

// @fn 0x0048B400 void(ecx)
extern "C" void CPedBodyAnim_t_GetNextStateFromIdle2_0048B400(CPedBodyAnim_t* self)
{
    self->nextState = (int32_t)(AT(word_t, (g_0064F018 + (((word_t)self->currentState) * 4)), 0x0));
}

// @fn 0x0048B420 void(ecx)
extern "C" void CPedBodyAnim_t_GetNextStateFromIdleloop1_0048B420(CPedBodyAnim_t* self)
{
    self->nextState = (int32_t)(AT(word_t, (g_0064F160 + (((word_t)self->currentState) * 4)), 0x0));
}

// @fn 0x0048B440 void(ecx)
extern "C" void CPedBodyAnim_t_GetNextStateFromIdleloop2_0048B440(CPedBodyAnim_t* self)
{
    self->nextState = (int32_t)(AT(word_t, (g_0064F2A8 + (((word_t)self->currentState) * 4)), 0x0));
}

// @fn 0x0048B500 void(ecx)
extern "C" void CPedBodyAnim_t_GetNextStateFromPeek_0048B500(CPedBodyAnim_t* self)
{
    self->nextState = (int32_t)(AT(word_t, (g_0064F680 + (((word_t)self->currentState) * 4)), 0x0));
}

// @fn 0x0048B520 void(ecx)
extern "C" void CPedBodyAnim_t_GetNextStateFromPickup_0048B520(CPedBodyAnim_t* self)
{
    self->nextState = (int32_t)(AT(word_t, (g_0064F7C8 + (((word_t)self->currentState) * 4)), 0x0));
}

// @fn 0x0048B540 void(ecx)
extern "C" void CPedBodyAnim_t_GetNextStateFromReact_0048B540(CPedBodyAnim_t* self)
{
    self->nextState = (int32_t)(AT(word_t, (g_0064F910 + (((word_t)self->currentState) * 4)), 0x0));
}

// @fn 0x0048B560 void(ecx)
extern "C" void CPedBodyAnim_t_GetNextStateFromKick_0048B560(CPedBodyAnim_t* self)
{
    self->nextState = (int32_t)(AT(word_t, (g_0064FA58 + (((word_t)self->currentState) * 4)), 0x0));
}

// @fn 0x0048B580 void(ecx)
extern "C" void CPedBodyAnim_t_GetNextStateFromJumpLaunch_0048B580(CPedBodyAnim_t* self)
{
    self->nextState = (int32_t)(AT(word_t, (g_0064FBA0 + (((word_t)self->currentState) * 4)), 0x0));
}

// @fn 0x0048B5A0 void(ecx)
extern "C" void CPedBodyAnim_t_GetNextStateFromJumpGlide_0048B5A0(CPedBodyAnim_t* self)
{
    self->nextState = (int32_t)(AT(word_t, (g_0064FCE8 + (((word_t)self->currentState) * 4)), 0x0));
}

// @fn 0x0048B5C0 void(ecx)
extern "C" void CPedBodyAnim_t_GetNextStateFromJumpLand_0048B5C0(CPedBodyAnim_t* self)
{
    self->nextState = (int32_t)(AT(word_t, (g_0064FE30 + (((word_t)self->currentState) * 4)), 0x0));
}

// @fn 0x0048B5E0 void(ecx)
extern "C" void CPedBodyAnim_t_GetNextStateFromClimableBaseMount_0048B5E0(CPedBodyAnim_t* self)
{
    self->nextState = (int32_t)(AT(word_t, (g_0064FF78 + (((word_t)self->currentState) * 4)), 0x0));
}

// @fn 0x0048B600 void(ecx)
extern "C" void CPedBodyAnim_t_GetNextStateFromClimableBaseDismount_0048B600(CPedBodyAnim_t* self)
{
    self->nextState = (int32_t)(AT(word_t, (g_006500C0 + (((word_t)self->currentState) * 4)), 0x0));
}

// @fn 0x0048B620 void(ecx)
extern "C" void CPedBodyAnim_t_GetNextStateFromClimableMove_0048B620(CPedBodyAnim_t* self)
{
    self->nextState = (int32_t)(AT(word_t, (g_00650208 + (((word_t)self->currentState) * 4)), 0x0));
}

// @fn 0x0048B640 void(ecx)
extern "C" void CPedBodyAnim_t_GetNextStateFromClimableTopMount_0048B640(CPedBodyAnim_t* self)
{
    self->nextState = (int32_t)(AT(word_t, (g_00650350 + (((word_t)self->currentState) * 4)), 0x0));
}

// @fn 0x0048B660 void(ecx)
extern "C" void CPedBodyAnim_t_GetNextStateFromClimableTopDismount_0048B660(CPedBodyAnim_t* self)
{
    self->nextState = (int32_t)(AT(word_t, (g_00650498 + (((word_t)self->currentState) * 4)), 0x0));
}

// @fn 0x0048B680 void(ecx)
extern "C" void CPedBodyAnim_t_GetNextStateFromCombatStanceTransition_0048B680(CPedBodyAnim_t* self)
{
    self->nextState = (int32_t)(AT(word_t, (g_006505E0 + (((word_t)self->currentState) * 4)), 0x0));
}

// @fn 0x0048B6A0 void(ecx)
extern "C" void CPedBodyAnim_t_GetNextStateFromCombatStance_0048B6A0(CPedBodyAnim_t* self)
{
    self->nextState = (int32_t)(AT(word_t, (g_00650728 + (((word_t)self->currentState) * 4)), 0x0));
}

// @fn 0x0048B6C0 void(ecx)
extern "C" void CPedBodyAnim_t_GetNextStateFromCombatStanceFire1_0048B6C0(CPedBodyAnim_t* self)
{
    self->nextState = (int32_t)(AT(word_t, (g_00650870 + (((word_t)self->currentState) * 4)), 0x0));
}

// @fn 0x0048B6E0 void(ecx)
extern "C" void CPedBodyAnim_t_GetNextStateFromCombatStanceFire2_0048B6E0(CPedBodyAnim_t* self)
{
    self->nextState = (int32_t)(AT(word_t, (g_006509B8 + (((word_t)self->currentState) * 4)), 0x0));
}

// @fn 0x0048B700 void(ecx)
extern "C" void CPedBodyAnim_t_GetNextStateFromCombatStanceFireCharge_0048B700(CPedBodyAnim_t* self)
{
    self->nextState = (int32_t)(AT(word_t, (g_00650B00 + (((word_t)self->currentState) * 4)), 0x0));
}

// @fn 0x0048B720 void(ecx)
extern "C" void CPedBodyAnim_t_GetNextStateFromCombatStanceTurn_0048B720(CPedBodyAnim_t* self)
{
    self->nextState = (int32_t)(AT(word_t, (g_00650C48 + (((word_t)self->currentState) * 4)), 0x0));
}

// @fn 0x0048B740 void(ecx)
extern "C" void CPedBodyAnim_t_GetNextStateFromWeaponSpecial_0048B740(CPedBodyAnim_t* self)
{
    self->nextState = (int32_t)(AT(word_t, (g_00650D90 + (((word_t)self->currentState) * 4)), 0x0));
}

// @fn 0x0048B760 void(ecx)
extern "C" void CPedBodyAnim_t_GetNextStateFromGrab_0048B760(CPedBodyAnim_t* self)
{
    self->nextState = (int32_t)(AT(word_t, (g_00650ED8 + (((word_t)self->currentState) * 4)), 0x0));
}

// @fn 0x0048B780 void(ecx)
extern "C" void CPedBodyAnim_t_GetNextStateFromGrappleAttack1_0048B780(CPedBodyAnim_t* self)
{
    self->nextState = (int32_t)(AT(word_t, (g_00651020 + (((word_t)self->currentState) * 4)), 0x0));
}

// @fn 0x0048B7A0 void(ecx)
extern "C" void CPedBodyAnim_t_GetNextStateFromGrappleAttack2_0048B7A0(CPedBodyAnim_t* self)
{
    self->nextState = (int32_t)(AT(word_t, (g_00651168 + (((word_t)self->currentState) * 4)), 0x0));
}

// @fn 0x0048B7C0 void(ecx)
extern "C" void CPedBodyAnim_t_GetNextStateFromGrappleAttack3_0048B7C0(CPedBodyAnim_t* self)
{
    self->nextState = (int32_t)(AT(word_t, (g_006512B0 + (((word_t)self->currentState) * 4)), 0x0));
}

// @fn 0x0048B7E0 void(ecx)
extern "C" void CPedBodyAnim_t_GetNextStateFromGrappleBreak_0048B7E0(CPedBodyAnim_t* self)
{
    self->nextState = (int32_t)(AT(word_t, (g_006513F8 + (((word_t)self->currentState) * 4)), 0x0));
}

// @fn 0x0048B800 void(ecx)
extern "C" void CPedBodyAnim_t_GetNextStateFromFallLaunch_0048B800(CPedBodyAnim_t* self)
{
    self->nextState = (int32_t)(AT(word_t, (g_00651540 + (((word_t)self->currentState) * 4)), 0x0));
}

// @fn 0x0048B820 void(ecx)
extern "C" void CPedBodyAnim_t_GetNextStateFromFallFlail_0048B820(CPedBodyAnim_t* self)
{
    self->nextState = (int32_t)(AT(word_t, (g_00651688 + (((word_t)self->currentState) * 4)), 0x0));
}

// @fn 0x0048B840 void(ecx)
extern "C" void CPedBodyAnim_t_GetNextStateFromFallFlailDeath_0048B840(CPedBodyAnim_t* self)
{
    self->nextState = (int32_t)(AT(word_t, (g_006517D0 + (((word_t)self->currentState) * 4)), 0x0));
}

// @fn 0x0048B860 void(ecx)
extern "C" void CPedBodyAnim_t_GetNextStateFromFallLand_0048B860(CPedBodyAnim_t* self)
{
    self->nextState = (int32_t)(AT(word_t, (g_00651918 + (((word_t)self->currentState) * 4)), 0x0));
}

// @fn 0x0048B880 void(ecx)
extern "C" void CPedBodyAnim_t_GetNextStateFromFallStun_0048B880(CPedBodyAnim_t* self)
{
    self->nextState = (int32_t)(AT(word_t, (g_00651A60 + (((word_t)self->currentState) * 4)), 0x0));
}

// @fn 0x0048B8A0 void(ecx)
extern "C" void CPedBodyAnim_t_GetNextStateFromFallDamage_0048B8A0(CPedBodyAnim_t* self)
{
    self->nextState = (int32_t)(AT(word_t, (g_00651BA8 + (((word_t)self->currentState) * 4)), 0x0));
}

// @fn 0x0048B8C0 void(ecx)
extern "C" void CPedBodyAnim_t_GetNextStateFromFallDie_0048B8C0(CPedBodyAnim_t* self)
{
    self->nextState = (int32_t)(AT(word_t, (g_00651CF0 + (((word_t)self->currentState) * 4)), 0x0));
}

// @fn 0x0048B8E0 void(ecx)
extern "C" void CPedBodyAnim_t_GetNextStateFromFallDieDamage_0048B8E0(CPedBodyAnim_t* self)
{
    self->nextState = (int32_t)(AT(word_t, (g_00651E38 + (((word_t)self->currentState) * 4)), 0x0));
}

// @fn 0x0048B940 void(ecx)
extern "C" void CPedBodyAnim_t_GetNextStateFromUse_0048B940(CPedBodyAnim_t* self)
{
    self->nextState = (int32_t)(AT(word_t, (g_006520C8 + (((word_t)self->currentState) * 4)), 0x0));
}

// @fn 0x0048B960 void(ecx)
extern "C" void CPedBodyAnim_t_GetNextStateFromWallTransition_0048B960(CPedBodyAnim_t* self)
{
    self->nextState = (int32_t)(AT(word_t, (g_00652210 + (((word_t)self->currentState) * 4)), 0x0));
}

// @fn 0x0048B980 void(ecx)
extern "C" void CPedBodyAnim_t_GetNextStateFromWallStand1_0048B980(CPedBodyAnim_t* self)
{
    self->nextState = (int32_t)(AT(word_t, (g_00652358 + (((word_t)self->currentState) * 4)), 0x0));
}

// @fn 0x0048B9A0 void(ecx)
extern "C" void CPedBodyAnim_t_GetNextStateFromWallStand2_0048B9A0(CPedBodyAnim_t* self)
{
    self->nextState = (int32_t)(AT(word_t, (g_006524A0 + (((word_t)self->currentState) * 4)), 0x0));
}

// @fn 0x0048B9C0 void(ecx)
extern "C" void CPedBodyAnim_t_GetNextStateFromWallMove1_0048B9C0(CPedBodyAnim_t* self)
{
    self->nextState = (int32_t)(AT(word_t, (g_006525E8 + (((word_t)self->currentState) * 4)), 0x0));
}

// @fn 0x0048B9E0 void(ecx)
extern "C" void CPedBodyAnim_t_GetNextStateFromWallMove2_0048B9E0(CPedBodyAnim_t* self)
{
    self->nextState = (int32_t)(AT(word_t, (g_00652730 + (((word_t)self->currentState) * 4)), 0x0));
}

// @fn 0x0048BA00 void(ecx)
extern "C" void CPedBodyAnim_t_GetNextStateFromWallPeek_0048BA00(CPedBodyAnim_t* self)
{
    self->nextState = (int32_t)(AT(word_t, (g_00652878 + (((word_t)self->currentState) * 4)), 0x0));
}

// @fn 0x0048BA20 void(ecx)
extern "C" void CPedBodyAnim_t_GetNextStateFromWallFire_0048BA20(CPedBodyAnim_t* self)
{
    self->nextState = (int32_t)(AT(word_t, (g_006529C0 + (((word_t)self->currentState) * 4)), 0x0));
}

// @fn 0x0048BA40 void(ecx)
extern "C" void CPedBodyAnim_t_GetNextStateFromDeadcarryPickup_0048BA40(CPedBodyAnim_t* self)
{
    self->nextState = (int32_t)(AT(word_t, (g_00652B08 + (((word_t)self->currentState) * 4)), 0x0));
}

// @fn 0x0048BA60 void(ecx)
extern "C" void CPedBodyAnim_t_GetNextStateFromDeadcarryStand_0048BA60(CPedBodyAnim_t* self)
{
    self->nextState = (int32_t)(AT(word_t, (g_00652C50 + (((word_t)self->currentState) * 4)), 0x0));
}
