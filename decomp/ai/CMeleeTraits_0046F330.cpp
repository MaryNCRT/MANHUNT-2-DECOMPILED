// The melee traits, one table entry per kind of fighter: how likely each attack, stance and defence is,
// the fighting distances and the delays. Each function here fills one entry with its fixed numbers.
#include "mh2/types.h"
#include "mh2/classes/CMeleeTraits.h"
#include "mh2/classes/String_t.h"

extern "C" {
extern CMeleeTraits g_MeleeTraits_006E7B80[33];

// @abi 0x0046E980 void(ecx,s0,s1,s2,s3,s4,s5,s6)
void CMeleeTraits_SetAttackWeights_0046E980(CMeleeTraits* self, int32_t lastAction, float weight0, float quick, float hard,
                                            float grapple, float block, float unused6);
// @abi 0x0046EB90 void(ecx,s0,s1,s2,s3)
void CMeleeTraits_SetStanceWeights_0046EB90(CMeleeTraits* self, float a1, float a2, float a3, float a4);
// @abi 0x0046EBC0 void(ecx,s0,s1,s2,s3,s4)
void CMeleeTraits_SetDefensiveWeights_0046EBC0(CMeleeTraits* self, float a1, float a2, float a3, float a4, float a5);
// @abi 0x0046EC00 void(ecx,s0,s1,s2,s3,s4,s5)
void CMeleeTraits_SetRangeParams_0046EC00(CMeleeTraits* self, float a1, float a2, float a3, float a4, float a5, float a6);
// @abi 0x0046EC40 void(ecx,s0,s1,s2)
void CMeleeTraits_SetDelayParams_0046EC40(CMeleeTraits* self, float a1, float a2, float a3);
// @abi 0x005FDD60 eax(ecx,s0)
String_t* CStrId_t_SetString_005FDD60(String_t* self, const char* text);
}

// How often each kind of action may be repeated, and the factor its weight gets after that.
static inline void SetRepeatLimits(CMeleeTraits* traits, uint8_t maxA, uint8_t maxB, uint8_t maxC, uint8_t maxD,
                                   float scaleA, float scaleB, float scaleC, float scaleD)
{
    traits->maxRepeatA = maxA;
    traits->maxRepeatB = maxB;
    traits->maxRepeatC = maxC;
    traits->maxRepeatD = maxD;
    traits->repeatScaleA = scaleA;
    traits->repeatScaleB = scaleB;
    traits->repeatScaleC = scaleC;
    traits->repeatScaleD = scaleD;
}

// Fills a table entry with the fighting style of the hardest opponent.
// @fn 0x0046F330 void(s0)
extern "C" void CMeleeTraits_InitHardest_0046F330(int32_t index)
{
    CMeleeTraits* traits = &g_MeleeTraits_006E7B80[index];
    traits->chance12C = 30.0f;
    traits->chance130 = 50.0f;
    CMeleeTraits_SetStanceWeights_0046EB90(traits, 0.0f, 0.0f, 20.0f, 40.0f);
    CMeleeTraits_SetAttackWeights_0046E980(traits, 0, 70.0f, 0.0f, 70.0f, 0.0f, 0.0f, 0.0f);
    CMeleeTraits_SetAttackWeights_0046E980(traits, 1, 70.0f, 70.0f, 0.0f, 0.0f, 0.0f, 0.0f);
    CMeleeTraits_SetAttackWeights_0046E980(traits, 2, 70.0f, 40.0f, 0.0f, 40.0f, 0.0f, 0.0f);
    CMeleeTraits_SetAttackWeights_0046E980(traits, 3, 0.0f, 0.0f, 100.0f, 0.0f, 0.0f, 0.0f);
    CMeleeTraits_SetAttackWeights_0046E980(traits, 4, 0.0f, 0.0f, 0.0f, 0.0f, 100.0f, 0.0f);
    CMeleeTraits_SetAttackWeights_0046E980(traits, 5, 0.0f, 0.0f, 50.0f, 50.0f, 0.0f, 0.0f);
    CMeleeTraits_SetAttackWeights_0046E980(traits, 6, 0.0f, 50.0f, 0.0f, 0.0f, 0.0f, 0.0f);
    CMeleeTraits_SetAttackWeights_0046E980(traits, 7, 0.0f, 0.0f, 0.0f, 0.0f, 100.0f, 0.0f);
    CMeleeTraits_SetAttackWeights_0046E980(traits, 8, 0.0f, 100.0f, 0.0f, 0.0f, 0.0f, 0.0f);
    CMeleeTraits_SetAttackWeights_0046E980(traits, 9, 0.0f, 50.0f, 0.0f, 50.0f, 0.0f, 0.0f);
    CMeleeTraits_SetAttackWeights_0046E980(traits, 10, 10.0f, 70.0f, 0.0f, 40.0f, 0.0f, 0.0f);
    CMeleeTraits_SetAttackWeights_0046E980(traits, 11, 0.0f, 100.0f, 0.0f, 0.0f, 0.0f, 0.0f);
    CMeleeTraits_SetDefensiveWeights_0046EBC0(traits, 0.0f, 10.0f, 50.0f, 50.0f, 100.0f);
    CMeleeTraits_SetRangeParams_0046EC00(traits, 1.0f, 0.0f, 0.0f, 0.0f, 7.0f, 2.0f);
    CMeleeTraits_SetDelayParams_0046EC40(traits, 0.0f, 0.0f, 1.5f);
    AT(float, traits, 0x104) = 0.0f;
    AT(float, traits, 0x108) = 50.0f;
    AT(float, traits, 0x10C) = 50.0f;
    CStrId_t_SetString_005FDD60((String_t*)&traits->name, "hardest");
}

// Fills a table entry with the fighting style of an offensive fighter.
// @fn 0x0046F630 void(s0)
extern "C" void CMeleeTraits_InitOffensive_0046F630(int32_t index)
{
    CMeleeTraits* traits = &g_MeleeTraits_006E7B80[index];
    traits->chance12C = 10.0f;
    traits->chance130 = 10.0f;
    CMeleeTraits_SetStanceWeights_0046EB90(traits, 70.0f, 10.0f, 30.0f, 5.0f);
    CMeleeTraits_SetAttackWeights_0046E980(traits, 0, 10.0f, 0.0f, 20.0f, 0.0f, 0.0f, 0.0f);
    CMeleeTraits_SetAttackWeights_0046E980(traits, 1, 10.0f, 40.0f, 5.0f, 0.0f, 0.0f, 0.0f);
    CMeleeTraits_SetAttackWeights_0046E980(traits, 2, 10.0f, 30.0f, 5.0f, 0.0f, 0.0f, 0.0f);
    CMeleeTraits_SetAttackWeights_0046E980(traits, 3, 10.0f, 0.0f, 30.0f, 0.0f, 0.0f, 0.0f);
    CMeleeTraits_SetAttackWeights_0046E980(traits, 4, 80.0f, 0.0f, 0.0f, 0.0f, 20.0f, 0.0f);
    CMeleeTraits_SetAttackWeights_0046E980(traits, 5, 40.0f, 20.0f, 0.0f, 0.0f, 0.0f, 0.0f);
    CMeleeTraits_SetAttackWeights_0046E980(traits, 6, 40.0f, 20.0f, 0.0f, 0.0f, 0.0f, 0.0f);
    CMeleeTraits_SetAttackWeights_0046E980(traits, 7, 20.0f, 0.0f, 0.0f, 0.0f, 8.0f, 0.0f);
    CMeleeTraits_SetAttackWeights_0046E980(traits, 8, 70.0f, 5.0f, 0.0f, 0.0f, 35.0f, 0.0f);
    CMeleeTraits_SetAttackWeights_0046E980(traits, 9, 60.0f, 5.0f, 0.0f, 0.0f, 35.0f, 0.0f);
    CMeleeTraits_SetAttackWeights_0046E980(traits, 10, 20.0f, 10.0f, 0.0f, 0.0f, 0.0f, 0.0f);
    CMeleeTraits_SetAttackWeights_0046E980(traits, 11, 10.0f, 20.0f, 0.0f, 0.0f, 5.0f, 0.0f);
    CMeleeTraits_SetDefensiveWeights_0046EBC0(traits, 20.0f, 20.0f, 10.0f, 0.0f, 5.0f);
    CMeleeTraits_SetRangeParams_0046EC00(traits, 1.0f, 4.5f, 0.7f, 2.5f, 9.0f, 2.0f);
    CMeleeTraits_SetDelayParams_0046EC40(traits, 0.0f, 0.0f, 1.5f);
    AT(float, traits, 0x104) = 0.0f;
    AT(float, traits, 0x108) = 50.0f;
    AT(float, traits, 0x10C) = 50.0f;
    CStrId_t_SetString_005FDD60((String_t*)&traits->name, "offensive");
}

// Fills a table entry with the fighting style of a defensive fighter.
// @fn 0x0046F990 void(s0)
extern "C" void CMeleeTraits_InitDefensive_0046F990(int32_t index)
{
    CMeleeTraits* traits = &g_MeleeTraits_006E7B80[index];
    traits->chance12C = 100.0f;
    traits->chance130 = 80.0f;
    CMeleeTraits_SetStanceWeights_0046EB90(traits, 70.0f, 40.0f, 0.0f, 50.0f);
    CMeleeTraits_SetAttackWeights_0046E980(traits, 0, 40.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f);
    CMeleeTraits_SetAttackWeights_0046E980(traits, 1, 40.0f, 10.0f, 0.0f, 0.0f, 0.0f, 0.0f);
    CMeleeTraits_SetAttackWeights_0046E980(traits, 2, 40.0f, 20.0f, 0.0f, 0.0f, 0.0f, 0.0f);
    CMeleeTraits_SetAttackWeights_0046E980(traits, 3, 60.0f, 0.0f, 20.0f, 0.0f, 0.0f, 0.0f);
    CMeleeTraits_SetAttackWeights_0046E980(traits, 4, 10.0f, 0.0f, 0.0f, 0.0f, 20.0f, 0.0f);
    CMeleeTraits_SetAttackWeights_0046E980(traits, 5, 40.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f);
    CMeleeTraits_SetAttackWeights_0046E980(traits, 6, 40.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f);
    CMeleeTraits_SetAttackWeights_0046E980(traits, 7, 20.0f, 0.0f, 0.0f, 0.0f, 40.0f, 0.0f);
    CMeleeTraits_SetAttackWeights_0046E980(traits, 8, 60.0f, 5.0f, 0.0f, 0.0f, 40.0f, 0.0f);
    CMeleeTraits_SetAttackWeights_0046E980(traits, 9, 60.0f, 5.0f, 0.0f, 0.0f, 40.0f, 0.0f);
    CMeleeTraits_SetAttackWeights_0046E980(traits, 10, 60.0f, 10.0f, 0.0f, 0.0f, 0.0f, 0.0f);
    CMeleeTraits_SetAttackWeights_0046E980(traits, 11, 10.0f, 20.0f, 0.0f, 0.0f, 5.0f, 0.0f);
    CMeleeTraits_SetDefensiveWeights_0046EBC0(traits, 50.0f, 20.0f, 0.0f, 10.0f, 0.0f);
    CMeleeTraits_SetRangeParams_0046EC00(traits, 1.0f, 4.5f, 2.0f, 4.0f, 9.0f, 2.0f);
    CMeleeTraits_SetDelayParams_0046EC40(traits, 0.0f, 0.0f, 1.5f);
    AT(float, traits, 0x104) = 0.0f;
    AT(float, traits, 0x108) = 10.0f;
    AT(float, traits, 0x10C) = 50.0f;
    CStrId_t_SetString_005FDD60((String_t*)&traits->name, "defensive");
}

// Fills a table entry with the fighting style of a trait that does nothing: all attack and defence weights are 0. The "... only" traits start from this one.
// @fn 0x0046FCD0 void(s0)
extern "C" void CMeleeTraits_InitNothing_0046FCD0(int32_t index)
{
    CMeleeTraits* traits = &g_MeleeTraits_006E7B80[index];
    traits->chance12C = 0.0f;
    traits->chance130 = 0.0f;
    CMeleeTraits_SetStanceWeights_0046EB90(traits, 0.0f, 0.0f, 0.0f, 10.0f);
    CMeleeTraits_SetAttackWeights_0046E980(traits, 0, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f);
    CMeleeTraits_SetAttackWeights_0046E980(traits, 1, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f);
    CMeleeTraits_SetAttackWeights_0046E980(traits, 2, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f);
    CMeleeTraits_SetAttackWeights_0046E980(traits, 3, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f);
    CMeleeTraits_SetAttackWeights_0046E980(traits, 4, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f);
    CMeleeTraits_SetAttackWeights_0046E980(traits, 5, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f);
    CMeleeTraits_SetAttackWeights_0046E980(traits, 6, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f);
    CMeleeTraits_SetAttackWeights_0046E980(traits, 7, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f);
    CMeleeTraits_SetAttackWeights_0046E980(traits, 8, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f);
    CMeleeTraits_SetAttackWeights_0046E980(traits, 9, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f);
    CMeleeTraits_SetAttackWeights_0046E980(traits, 10, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f);
    CMeleeTraits_SetAttackWeights_0046E980(traits, 11, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f);
    CMeleeTraits_SetDefensiveWeights_0046EBC0(traits, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f);
    CMeleeTraits_SetRangeParams_0046EC00(traits, 1.0f, 4.5f, 0.2f, 0.2f, 7.0f, 2.0f);
    CMeleeTraits_SetDelayParams_0046EC40(traits, 0.0f, 0.0f, 1.5f);
    AT(float, traits, 0x104) = 0.0f;
    AT(float, traits, 0x108) = 50.0f;
    AT(float, traits, 0x10C) = 50.0f;
    CStrId_t_SetString_005FDD60((String_t*)&traits->name, "nothing");
}

// Fills a table entry with the fighting style of the Hood hunters.
// @fn 0x0046FF50 void(s0)
extern "C" void CMeleeTraits_InitHood_0046FF50(int32_t index)
{
    CMeleeTraits* traits = &g_MeleeTraits_006E7B80[index];
    traits->chance12C = 100.0f;
    traits->chance130 = 65.0f;
    CMeleeTraits_SetStanceWeights_0046EB90(traits, 80.0f, 0.0f, 0.0f, 20.0f);
    CMeleeTraits_SetAttackWeights_0046E980(traits, 0, 60.0f, 30.0f, 10.0f, 0.0f, 0.0f, 0.0f);
    CMeleeTraits_SetAttackWeights_0046E980(traits, 1, 60.0f, 30.0f, 0.0f, 0.0f, 0.0f, 0.0f);
    CMeleeTraits_SetAttackWeights_0046E980(traits, 2, 60.0f, 30.0f, 0.0f, 0.0f, 0.0f, 0.0f);
    CMeleeTraits_SetAttackWeights_0046E980(traits, 3, 60.0f, 40.0f, 10.0f, 0.0f, 0.0f, 0.0f);
    CMeleeTraits_SetAttackWeights_0046E980(traits, 4, 90.0f, 0.0f, 0.0f, 0.0f, 10.0f, 0.0f);
    CMeleeTraits_SetAttackWeights_0046E980(traits, 5, 80.0f, 20.0f, 0.0f, 0.0f, 0.0f, 0.0f);
    CMeleeTraits_SetAttackWeights_0046E980(traits, 6, 80.0f, 20.0f, 0.0f, 0.0f, 0.0f, 0.0f);
    CMeleeTraits_SetAttackWeights_0046E980(traits, 7, 70.0f, 0.0f, 0.0f, 0.0f, 40.0f, 0.0f);
    CMeleeTraits_SetAttackWeights_0046E980(traits, 8, 70.0f, 5.0f, 0.0f, 0.0f, 35.0f, 0.0f);
    CMeleeTraits_SetAttackWeights_0046E980(traits, 9, 70.0f, 20.0f, 0.0f, 0.0f, 20.0f, 0.0f);
    CMeleeTraits_SetAttackWeights_0046E980(traits, 10, 80.0f, 20.0f, 0.0f, 0.0f, 0.0f, 0.0f);
    CMeleeTraits_SetAttackWeights_0046E980(traits, 11, 20.0f, 40.0f, 0.0f, 0.0f, 0.0f, 0.0f);
    CMeleeTraits_SetDefensiveWeights_0046EBC0(traits, 50.0f, 35.0f, 5.0f, 10.0f, 0.0f);
    CMeleeTraits_SetRangeParams_0046EC00(traits, 1.0f, 4.5f, 2.4f, 8.5f, 700.0f, 2.0f);  // 700 is in the original (the others have 7 to 10)
    CMeleeTraits_SetDelayParams_0046EC40(traits, 0.0f, 0.0f, 1.5f);
    AT(float, traits, 0x104) = 0.0f;
    AT(float, traits, 0x108) = 50.0f;
    AT(float, traits, 0x10C) = 50.0f;
    SetRepeatLimits(traits, 7, 4, 1, 4, 2.0f, 3.0f, 3.0f, 1.5f);
    CStrId_t_SetString_005FDD60((String_t*)&traits->name, "hood");
}

// Fills a table entry with the fighting style of the Skin hunters.
// @fn 0x004702F0 void(s0)
extern "C" void CMeleeTraits_InitSkin_004702F0(int32_t index)
{
    CMeleeTraits* traits = &g_MeleeTraits_006E7B80[index];
    traits->chance12C = 100.0f;
    traits->chance130 = 65.0f;
    CMeleeTraits_SetStanceWeights_0046EB90(traits, 80.0f, 0.0f, 5.0f, 15.0f);
    CMeleeTraits_SetAttackWeights_0046E980(traits, 0, 60.0f, 30.0f, 10.0f, 0.0f, 0.0f, 0.0f);
    CMeleeTraits_SetAttackWeights_0046E980(traits, 1, 60.0f, 30.0f, 0.0f, 0.0f, 0.0f, 0.0f);
    CMeleeTraits_SetAttackWeights_0046E980(traits, 2, 60.0f, 30.0f, 0.0f, 0.0f, 0.0f, 0.0f);
    CMeleeTraits_SetAttackWeights_0046E980(traits, 3, 10.0f, 75.0f, 15.0f, 0.0f, 0.0f, 0.0f);
    CMeleeTraits_SetAttackWeights_0046E980(traits, 4, 60.0f, 0.0f, 0.0f, 0.0f, 40.0f, 0.0f);
    CMeleeTraits_SetAttackWeights_0046E980(traits, 5, 50.0f, 10.0f, 20.0f, 20.0f, 0.0f, 0.0f);
    CMeleeTraits_SetAttackWeights_0046E980(traits, 6, 70.0f, 10.0f, 10.0f, 10.0f, 0.0f, 0.0f);
    CMeleeTraits_SetAttackWeights_0046E980(traits, 7, 50.0f, 0.0f, 0.0f, 0.0f, 50.0f, 0.0f);
    CMeleeTraits_SetAttackWeights_0046E980(traits, 8, 50.0f, 10.0f, 0.0f, 5.0f, 35.0f, 0.0f);
    CMeleeTraits_SetAttackWeights_0046E980(traits, 9, 50.0f, 20.0f, 10.0f, 0.0f, 20.0f, 0.0f);
    CMeleeTraits_SetAttackWeights_0046E980(traits, 10, 70.0f, 20.0f, 5.0f, 5.0f, 0.0f, 0.0f);
    CMeleeTraits_SetAttackWeights_0046E980(traits, 11, 20.0f, 40.0f, 0.0f, 0.0f, 0.0f, 0.0f);
    CMeleeTraits_SetDefensiveWeights_0046EBC0(traits, 50.0f, 40.0f, 0.0f, 10.0f, 0.0f);
    CMeleeTraits_SetRangeParams_0046EC00(traits, 1.0f, 4.5f, 2.2f, 4.5f, 10.0f, 3.5f);
    CMeleeTraits_SetDelayParams_0046EC40(traits, 0.0f, 0.0f, 1.5f);
    AT(float, traits, 0x104) = 0.0f;
    AT(float, traits, 0x108) = 50.0f;
    AT(float, traits, 0x10C) = 50.0f;
    SetRepeatLimits(traits, 3, 3, 1, 4, 2.0f, 5.0f, 3.0f, 1.5f);
    CStrId_t_SetString_005FDD60((String_t*)&traits->name, "skin");
}

// Fills a table entry with the fighting style of the Wardog hunters.
// @fn 0x004706A0 void(s0)
extern "C" void CMeleeTraits_InitWardog_004706A0(int32_t index)
{
    CMeleeTraits* traits = &g_MeleeTraits_006E7B80[index];
    traits->chance12C = 100.0f;
    traits->chance130 = 65.0f;
    CMeleeTraits_SetStanceWeights_0046EB90(traits, 10.0f, 10.0f, 10.0f, 70.0f);
    CMeleeTraits_SetAttackWeights_0046E980(traits, 0, 60.0f, 30.0f, 10.0f, 0.0f, 0.0f, 0.0f);
    CMeleeTraits_SetAttackWeights_0046E980(traits, 1, 60.0f, 30.0f, 0.0f, 0.0f, 0.0f, 0.0f);
    CMeleeTraits_SetAttackWeights_0046E980(traits, 2, 60.0f, 30.0f, 0.0f, 0.0f, 0.0f, 0.0f);
    CMeleeTraits_SetAttackWeights_0046E980(traits, 3, 80.0f, 0.0f, 20.0f, 0.0f, 0.0f, 0.0f);
    CMeleeTraits_SetAttackWeights_0046E980(traits, 4, 20.0f, 0.0f, 0.0f, 0.0f, 80.0f, 0.0f);
    CMeleeTraits_SetAttackWeights_0046E980(traits, 5, 60.0f, 20.0f, 10.0f, 10.0f, 0.0f, 0.0f);
    CMeleeTraits_SetAttackWeights_0046E980(traits, 6, 60.0f, 30.0f, 10.0f, 0.0f, 0.0f, 0.0f);
    CMeleeTraits_SetAttackWeights_0046E980(traits, 7, 50.0f, 0.0f, 0.0f, 0.0f, 50.0f, 0.0f);
    CMeleeTraits_SetAttackWeights_0046E980(traits, 8, 45.0f, 15.0f, 0.0f, 20.0f, 20.0f, 0.0f);
    CMeleeTraits_SetAttackWeights_0046E980(traits, 9, 45.0f, 15.0f, 10.0f, 10.0f, 20.0f, 0.0f);
    CMeleeTraits_SetAttackWeights_0046E980(traits, 10, 50.0f, 20.0f, 15.0f, 15.0f, 0.0f, 0.0f);
    CMeleeTraits_SetAttackWeights_0046E980(traits, 11, 50.0f, 10.0f, 0.0f, 0.0f, 0.0f, 40.0f);
    CMeleeTraits_SetDefensiveWeights_0046EBC0(traits, 10.0f, 25.0f, 30.0f, 20.0f, 15.0f);
    CMeleeTraits_SetRangeParams_0046EC00(traits, 1.0f, 4.5f, 1.5f, 3.5f, 7.0f, 4.0f);
    CMeleeTraits_SetDelayParams_0046EC40(traits, 0.0f, 0.0f, 1.5f);
    AT(float, traits, 0x104) = 0.0f;
    AT(float, traits, 0x108) = 50.0f;
    AT(float, traits, 0x10C) = 50.0f;
    SetRepeatLimits(traits, 3, 2, 1, 3, 2.0f, 3.0f, 2.0f, 1.5f);
    CStrId_t_SetString_005FDD60((String_t*)&traits->name, "wardog");
}

// Fills a table entry with the fighting style of the Innocent hunters.
// @fn 0x00470A60 void(s0)
extern "C" void CMeleeTraits_InitInnocent_00470A60(int32_t index)
{
    CMeleeTraits* traits = &g_MeleeTraits_006E7B80[index];
    traits->chance12C = 100.0f;
    traits->chance130 = 50.0f;
    CMeleeTraits_SetStanceWeights_0046EB90(traits, 40.0f, 10.0f, 30.0f, 20.0f);
    CMeleeTraits_SetAttackWeights_0046E980(traits, 0, 60.0f, 30.0f, 10.0f, 0.0f, 0.0f, 0.0f);
    CMeleeTraits_SetAttackWeights_0046E980(traits, 1, 60.0f, 30.0f, 5.0f, 5.0f, 0.0f, 0.0f);
    CMeleeTraits_SetAttackWeights_0046E980(traits, 2, 60.0f, 30.0f, 5.0f, 5.0f, 0.0f, 0.0f);
    CMeleeTraits_SetAttackWeights_0046E980(traits, 3, 65.0f, 15.0f, 15.0f, 5.0f, 0.0f, 0.0f);
    CMeleeTraits_SetAttackWeights_0046E980(traits, 4, 60.0f, 0.0f, 0.0f, 0.0f, 40.0f, 0.0f);
    CMeleeTraits_SetAttackWeights_0046E980(traits, 5, 40.0f, 40.0f, 10.0f, 10.0f, 0.0f, 0.0f);
    CMeleeTraits_SetAttackWeights_0046E980(traits, 6, 40.0f, 50.0f, 10.0f, 0.0f, 0.0f, 0.0f);
    CMeleeTraits_SetAttackWeights_0046E980(traits, 7, 40.0f, 0.0f, 0.0f, 0.0f, 60.0f, 0.0f);
    CMeleeTraits_SetAttackWeights_0046E980(traits, 8, 40.0f, 25.0f, 0.0f, 20.0f, 15.0f, 0.0f);
    CMeleeTraits_SetAttackWeights_0046E980(traits, 9, 40.0f, 25.0f, 0.0f, 20.0f, 15.0f, 0.0f);
    CMeleeTraits_SetAttackWeights_0046E980(traits, 10, 40.0f, 40.0f, 0.0f, 10.0f, 0.0f, 0.0f);
    CMeleeTraits_SetAttackWeights_0046E980(traits, 11, 20.0f, 30.0f, 0.0f, 0.0f, 10.0f, 50.0f);
    CMeleeTraits_SetDefensiveWeights_0046EBC0(traits, 10.0f, 25.0f, 30.0f, 20.0f, 15.0f);
    CMeleeTraits_SetRangeParams_0046EC00(traits, 1.0f, 4.5f, 1.5f, 2.5f, 9.0f, 2.0f);
    CMeleeTraits_SetDelayParams_0046EC40(traits, 0.0f, 0.0f, 1.5f);
    AT(float, traits, 0x104) = 0.0f;
    AT(float, traits, 0x108) = 50.0f;
    AT(float, traits, 0x10C) = 50.0f;
    SetRepeatLimits(traits, 3, 2, 1, 3, 2.0f, 3.0f, 3.0f, 1.5f);
    CStrId_t_SetString_005FDD60((String_t*)&traits->name, "innocent");
}

// Fills a table entry with the fighting style of the Smiley hunters.
// @fn 0x00470E40 void(s0)
extern "C" void CMeleeTraits_InitSmiley_00470E40(int32_t index)
{
    CMeleeTraits* traits = &g_MeleeTraits_006E7B80[index];
    traits->chance12C = 100.0f;
    traits->chance130 = 25.0f;
    CMeleeTraits_SetStanceWeights_0046EB90(traits, 0.0f, 10.0f, 90.0f, 0.0f);
    CMeleeTraits_SetAttackWeights_0046E980(traits, 0, 60.0f, 30.0f, 10.0f, 0.0f, 0.0f, 0.0f);
    CMeleeTraits_SetAttackWeights_0046E980(traits, 1, 60.0f, 30.0f, 0.0f, 0.0f, 0.0f, 0.0f);
    CMeleeTraits_SetAttackWeights_0046E980(traits, 2, 60.0f, 30.0f, 0.0f, 0.0f, 0.0f, 0.0f);
    CMeleeTraits_SetAttackWeights_0046E980(traits, 3, 10.0f, 10.0f, 80.0f, 0.0f, 0.0f, 0.0f);
    CMeleeTraits_SetAttackWeights_0046E980(traits, 4, 60.0f, 0.0f, 0.0f, 0.0f, 40.0f, 0.0f);
    CMeleeTraits_SetAttackWeights_0046E980(traits, 5, 40.0f, 40.0f, 10.0f, 10.0f, 0.0f, 0.0f);
    CMeleeTraits_SetAttackWeights_0046E980(traits, 6, 40.0f, 50.0f, 10.0f, 0.0f, 0.0f, 0.0f);
    CMeleeTraits_SetAttackWeights_0046E980(traits, 7, 40.0f, 0.0f, 0.0f, 0.0f, 60.0f, 0.0f);
    CMeleeTraits_SetAttackWeights_0046E980(traits, 8, 40.0f, 25.0f, 0.0f, 20.0f, 15.0f, 0.0f);
    CMeleeTraits_SetAttackWeights_0046E980(traits, 9, 40.0f, 25.0f, 0.0f, 20.0f, 15.0f, 0.0f);
    CMeleeTraits_SetAttackWeights_0046E980(traits, 10, 40.0f, 40.0f, 0.0f, 10.0f, 0.0f, 0.0f);
    CMeleeTraits_SetAttackWeights_0046E980(traits, 11, 20.0f, 30.0f, 0.0f, 0.0f, 10.0f, 50.0f);
    CMeleeTraits_SetDefensiveWeights_0046EBC0(traits, 50.0f, 0.0f, 50.0f, 0.0f, 0.0f);
    CMeleeTraits_SetRangeParams_0046EC00(traits, 1.0f, 4.5f, 2.5f, 3.1f, 9.0f, 2.0f);
    CMeleeTraits_SetDelayParams_0046EC40(traits, 0.0f, 0.0f, 1.5f);
    AT(float, traits, 0x104) = 0.0f;
    AT(float, traits, 0x108) = 50.0f;
    AT(float, traits, 0x10C) = 50.0f;
    SetRepeatLimits(traits, 3, 2, 1, 3, 2.0f, 3.0f, 3.0f, 1.5f);
    CStrId_t_SetString_005FDD60((String_t*)&traits->name, "smiley");
}

// Fills a table entry with the fighting style of Piggsy.
// @fn 0x004711F0 void(s0)
extern "C" void CMeleeTraits_InitPiggsy_004711F0(int32_t index)
{
    CMeleeTraits* traits = &g_MeleeTraits_006E7B80[index];
    traits->chance12C = 100.0f;
    traits->chance130 = 0.0f;
    CMeleeTraits_SetStanceWeights_0046EB90(traits, 0.0f, 0.0f, 30.0f, 20.0f);
    CMeleeTraits_SetAttackWeights_0046E980(traits, 0, 60.0f, 0.0f, 40.0f, 0.0f, 0.0f, 0.0f);
    CMeleeTraits_SetAttackWeights_0046E980(traits, 1, 60.0f, 0.0f, 40.0f, 0.0f, 0.0f, 0.0f);
    CMeleeTraits_SetAttackWeights_0046E980(traits, 2, 60.0f, 0.0f, 40.0f, 0.0f, 0.0f, 0.0f);
    CMeleeTraits_SetAttackWeights_0046E980(traits, 3, 20.0f, 0.0f, 80.0f, 0.0f, 0.0f, 0.0f);
    CMeleeTraits_SetAttackWeights_0046E980(traits, 4, 60.0f, 0.0f, 0.0f, 0.0f, 40.0f, 0.0f);
    CMeleeTraits_SetAttackWeights_0046E980(traits, 5, 50.0f, 0.0f, 50.0f, 0.0f, 0.0f, 0.0f);
    CMeleeTraits_SetAttackWeights_0046E980(traits, 6, 100.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f);
    CMeleeTraits_SetAttackWeights_0046E980(traits, 7, 40.0f, 0.0f, 0.0f, 0.0f, 60.0f, 0.0f);
    CMeleeTraits_SetAttackWeights_0046E980(traits, 8, 40.0f, 0.0f, 0.0f, 0.0f, 60.0f, 0.0f);
    CMeleeTraits_SetAttackWeights_0046E980(traits, 9, 40.0f, 0.0f, 0.0f, 0.0f, 60.0f, 0.0f);
    CMeleeTraits_SetAttackWeights_0046E980(traits, 10, 40.0f, 0.0f, 60.0f, 0.0f, 0.0f, 0.0f);
    CMeleeTraits_SetAttackWeights_0046E980(traits, 11, 20.0f, 30.0f, 0.0f, 0.0f, 10.0f, 50.0f);
    CMeleeTraits_SetDefensiveWeights_0046EBC0(traits, 30.0f, 30.0f, 30.0f, 30.0f, 30.0f);
    CMeleeTraits_SetRangeParams_0046EC00(traits, 1.0f, 4.5f, 2.5f, 1.7f, 9.0f, 2.0f);
    CMeleeTraits_SetDelayParams_0046EC40(traits, 0.0f, 0.0f, 1.5f);
    AT(float, traits, 0x104) = 0.0f;
    AT(float, traits, 0x108) = 50.0f;
    AT(float, traits, 0x10C) = 50.0f;
    SetRepeatLimits(traits, 3, 2, 1, 3, 2.0f, 3.0f, 3.0f, 1.5f);
    CStrId_t_SetString_005FDD60((String_t*)&traits->name, "piggsy");
}
