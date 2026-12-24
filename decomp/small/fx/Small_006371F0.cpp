// Small straight-line functions of the fx code: getters, setters, wrappers.
// Written by tools/autooracle/lift.py from the machine code.
#include "mh2/types.h"
#include "mh2/crt.h"

extern "C" {
void PtrList_t_Clear_00605A80(void*);
void String_t_Dtor_005FDB40(void*);
extern uint8_t g_CreatedEffects_00796010[];
extern uint8_t g_StartedEffects_00796020[];
extern uint8_t g_EffectTemplates_00796030[];
extern uint8_t g_Debris_00796040[];
extern uint8_t g_RainFxName_0079684C[];
}
// @abi 0x00605A80 void(ecx)
// @abi 0x005FDB40 void(ecx)

// @fn 0x006371F0 void()
extern "C" void StaticDtorDebrisList_006371F0()
{
    PtrList_t_Clear_00605A80(g_Debris_00796040);
}

// @fn 0x00637200 void()
extern "C" void StaticDtorEffectSecondList_00637200()
{
    PtrList_t_Clear_00605A80(g_StartedEffects_00796020);
}

// @fn 0x00637210 void()
extern "C" void StaticDtorEffectFirstList_00637210()
{
    PtrList_t_Clear_00605A80(g_CreatedEffects_00796010);
}

// @fn 0x00637220 void()
extern "C" void StaticDtorEffectTemplateList_00637220()
{
    PtrList_t_Clear_00605A80(g_EffectTemplates_00796030);
}

// @fn 0x00637230 void()
extern "C" void StaticDtorRainEffectName_00637230()
{
    String_t_Dtor_005FDB40(g_RainFxName_0079684C);
}
