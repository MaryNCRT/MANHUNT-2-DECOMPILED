// CPed: more of the CallBody.../CallTorso... trampolines (see CPed_PlayTorsoIdleAnim_004F8C70.cpp). The ped's body and
// torso state tables point at these, and each runs the virtual CPed handler for its state.
#include "mh2/call.h"
#include "mh2/types.h"
#include "mh2/classes/CPed.h"

// @fn 0x004F9740 void(ecx)
extern "C" void CallBodyClimbMove_004F9740(CPed* self)
{
    CallThis<void>(VFUNC(self, 0xCC), self);
}

// @fn 0x004F9750 void(ecx)
extern "C" void CallBodyCrouchTurn180_004F9750(CPed* self)
{
    CallThis<void>(VFUNC(self, 0x158), self);
}

// @fn 0x004F9760 void(ecx)
extern "C" void CallBodyCombatStance_004F9760(CPed* self)
{
    CallThis<void>(VFUNC(self, 0xDC), self);
}

// @fn 0x004F9770 void(ecx)
extern "C" void CallTorsoDefault_004F9770(CPed* self)
{
    CallThis<void>(VFUNC(self, 0x168), self);
}

// @fn 0x004F9780 void(ecx)
extern "C" void CallBodyGrappleAttack_004F9780(CPed* self)
{
    CallThis<void>(VFUNC(self, 0xEC), self);
}

// @fn 0x004F9790 void(ecx)
extern "C" void CallTorsoMeleeAttack_004F9790(CPed* self)
{
    CallThis<void>(VFUNC(self, 0x178), self);
}

// @fn 0x004F97A0 void(ecx)
extern "C" void CallBodyFallLand_004F97A0(CPed* self)
{
    CallThis<void>(VFUNC(self, 0xFC), self);
}

// @fn 0x004F97B0 void(ecx)
extern "C" void CallTorsoPickup_004F97B0(CPed* self)
{
    CallThis<void>(VFUNC(self, 0x188), self);
}

// @fn 0x004F97C0 void(ecx)
extern "C" void CallBodyFallGetup_004F97C0(CPed* self)
{
    CallThis<void>(VFUNC(self, 0x10C), self);
}

// @fn 0x004F97D0 void(ecx)
extern "C" void CallBodyMove_004F97D0(CPed* self)
{
    CallThis<void>(VFUNC(self, 0x90), self);
}

// @fn 0x004F97E0 void(ecx)
extern "C" void CallTorsoReload_004F97E0(CPed* self)
{
    CallThis<void>(VFUNC(self, 0x198), self);
}

// @fn 0x004F97F0 void(ecx)
extern "C" void CallBodyWallMove_004F97F0(CPed* self)
{
    CallThis<void>(VFUNC(self, 0x11C), self);
}

// @fn 0x004F9800 void(ecx)
extern "C" void CallBodyDamage_004F9800(CPed* self)
{
    CallThis<void>(VFUNC(self, 0xA0), self);
}

// @fn 0x004F9810 void(ecx)
extern "C" void CallBodyPush_004F9810(CPed* self)
{
    CallThis<void>(VFUNC(self, 0x12C), self);
}

// @fn 0x004F9820 void(ecx)
extern "C" void CallBodyReact_004F9820(CPed* self)
{
    CallThis<void>(VFUNC(self, 0xB0), self);
}

// @fn 0x004F9830 void(ecx)
extern "C" void CallBodyDive_004F9830(CPed* self)
{
    CallThis<void>(VFUNC(self, 0x13C), self);
}

// @fn 0x004F9840 void(ecx)
extern "C" void CallBodyJumpLand_004F9840(CPed* self)
{
    CallThis<void>(VFUNC(self, 0xC0), self);
}

// @fn 0x004F9850 void(ecx)
extern "C" void CallBodyCrawl_004F9850(CPed* self)
{
    CallThis<void>(VFUNC(self, 0x14C), self);
}

// @fn 0x004F9860 void(ecx)
extern "C" void CallBodyClimbTopMount_004F9860(CPed* self)
{
    CallThis<void>(VFUNC(self, 0xD0), self);
}

// @fn 0x004F9870 void(ecx)
extern "C" void CallBodyCrouchSidestep_004F9870(CPed* self)
{
    CallThis<void>(VFUNC(self, 0x15C), self);
}

// @fn 0x004F9880 void(ecx)
extern "C" void CallBodyCombatStanceTurn_004F9880(CPed* self)
{
    CallThis<void>(VFUNC(self, 0xE0), self);
}

// @fn 0x004F9890 void(ecx)
extern "C" void CallTorsoAim_004F9890(CPed* self)
{
    CallThis<void>(VFUNC(self, 0x16C), self);
}

// @fn 0x004F98A0 void(ecx)
extern "C" void CallBodyGrappleBreak_004F98A0(CPed* self)
{
    CallThis<void>(VFUNC(self, 0xF0), self);
}

// @fn 0x004F98B0 void(ecx)
extern "C" void CallTorsoGrab_004F98B0(CPed* self)
{
    CallThis<void>(VFUNC(self, 0x17C), self);
}

// @fn 0x004F98C0 void(ecx)
extern "C" void CallBodyFallStun_004F98C0(CPed* self)
{
    CallThis<void>(VFUNC(self, 0x100), self);
}

// @fn 0x004F98D0 void(ecx)
extern "C" void CallBodyStand_004F98D0(CPed* self)
{
    CallThis<void>(VFUNC(self, 0x84), self);
}

// @fn 0x004F98E0 void(ecx)
extern "C" void CallTorsoDrop_004F98E0(CPed* self)
{
    CallThis<void>(VFUNC(self, 0x18C), self);
}

// @fn 0x004F98F0 void(ecx)
extern "C" void CallBodyUse_004F98F0(CPed* self)
{
    CallThis<void>(VFUNC(self, 0x110), self);
}

// @fn 0x004F9900 void(ecx)
extern "C" void CallBodySkid_004F9900(CPed* self)
{
    CallThis<void>(VFUNC(self, 0x94), self);
}

// @fn 0x004F9910 void(ecx)
extern "C" void CallTorsoDamage_004F9910(CPed* self)
{
    CallThis<void>(VFUNC(self, 0x19C), self);
}

// @fn 0x004F9920 void(ecx)
extern "C" void CallBodyWallPeek_004F9920(CPed* self)
{
    CallThis<void>(VFUNC(self, 0x120), self);
}

// @fn 0x004F9930 void(ecx)
extern "C" void CallBodyDie_004F9930(CPed* self)
{
    CallThis<void>(VFUNC(self, 0xA4), self);
}

// @fn 0x004F9940 void(ecx)
extern "C" void CallBodyDodgeLeft_004F9940(CPed* self)
{
    CallThis<void>(VFUNC(self, 0x130), self);
}

// @fn 0x004F9950 void(ecx)
extern "C" void CallBodyKick_004F9950(CPed* self)
{
    CallThis<void>(VFUNC(self, 0xB4), self);
}

// @fn 0x004F9960 void(ecx)
extern "C" void CallBodyDiveUp_004F9960(CPed* self)
{
    CallThis<void>(VFUNC(self, 0x140), self);
}

// @fn 0x004F9970 void(ecx)
extern "C" void CallBodyClimbBaseMount_004F9970(CPed* self)
{
    CallThis<void>(VFUNC(self, 0xC4), self);
}

// @fn 0x004F9980 void(ecx)
extern "C" void CallBodyCrouchIdle_004F9980(CPed* self)
{
    CallThis<void>(VFUNC(self, 0x150), self);
}

// @fn 0x004F9990 void(ecx)
extern "C" void CallBodyClimbTopDismount_004F9990(CPed* self)
{
    CallThis<void>(VFUNC(self, 0xD4), self);
}

// @fn 0x004F99A0 void(ecx)
extern "C" void CallBodyCrouchUp_004F99A0(CPed* self)
{
    CallThis<void>(VFUNC(self, 0x160), self);
}

// @fn 0x004F99B0 void(ecx)
extern "C" void CallBodyWeaponSpecial_004F99B0(CPed* self)
{
    CallThis<void>(VFUNC(self, 0xE4), self);
}
