// Small straight-line functions of the render code: getters, setters, wrappers.
// Written by tools/autooracle/lift.py from the machine code.
#include "mh2/types.h"
#include "mh2/crt.h"

extern "C" {
void SetMaterialTextureColourCB_005E6720();
void Clump_t_ForAllAtomics_005BBC40(void*, word_t, word_t);
void CVideo_t_SetDefaultRenderStates_00606C10();
void Timer_t_Start_005FE3A0(void*);
void SetBlendFunc_00609480(word_t, word_t);
word_t SetRenderState_0060BFC0(word_t, word_t);
word_t Set2DMode_0060CC00(word_t);
void EntityList_t_Reserve_007D8B50(void*, word_t);
void StaticDtorRenderQueueA_00636F20();
void StaticDtorRenderQueueB_00636EA0();
void StaticDtorRenderQueueC_00636EE0();
void Sub_00636F60();
void StaticDtorDynamicLightList_00636FD0();
void StaticDtorStaticLightList_00637010();
void Sub_00637050();
void Sub_00637060();
void Sub_00637070();
word_t Timer_t_Timer_t_005FE3B0(void*);
void Sub_00637400();
void List_Destroy_004CFAF0(void*);
void FadedEntityRenderer_t_InitLevel_005879C0(void*);
void PtrList_t_Clear_00605A80(void*);
void NullStub_004E1150();
extern uint8_t g_0076D8A8[];
extern uint8_t g_FadedEntityRenderer_0076DCEC[];
extern uint8_t g_0077B66C[];
extern uint8_t g_RenderQueueA_007894C8[];
extern uint8_t g_RenderQueueC_007894E4[];
extern uint8_t g_RenderQueueB_007895BC[];
extern uint8_t g_0079BF50[];
extern uint8_t g_0079BF68[];
extern uint8_t g_0079D120[];
extern uint8_t g_0079D12C[];
extern uint8_t g_0079D134[];
extern uint8_t g_0079D13C[];
extern uint8_t g_RenderStateStackSize_0079D160[];
extern uint8_t g_0079D164[];
extern uint8_t g_0079D1E4[];
}
// @abi 0x005E6720 void(s0,s1)
// @abi 0x005BBC40 eax(ecx,s0,s1)
// @abi 0x00606C10 void()
// @abi 0x005FE3A0 void(ecx)
// @abi 0x00609480 eax(s0,s1)
// @abi 0x0060BFC0 eax(s0,s1)
// @abi 0x0060CC00 eax(s0)
// @abi 0x007D8B50 eax(ecx,s0)
// @abi 0x00636F20 void()
// @abi 0x00636EA0 void()
// @abi 0x00636EE0 void()
// @abi 0x00636F60 void()
// @abi 0x00636FD0 void()
// @abi 0x00637010 void()
// @abi 0x00637050 void()
// @abi 0x00637060 void()
// @abi 0x00637070 void()
// @abi 0x005FE3B0 eax(ecx)
// @abi 0x00637400 void()
// @abi 0x004CFAF0 void(ecx)
// @abi 0x005879C0 void(ecx)
// @abi 0x00605A80 void(ecx)
// @abi 0x004E1150 void()

// @fn 0x005E6760 void(s0,s1)
extern "C" void SetClumpTextureColour_005E6760(uint8_t* a1, word_t a2)
{
    Clump_t_ForAllAtomics_005BBC40(a1, (word_t)&SetMaterialTextureColourCB_005E6720, a2);
}

// @fn 0x00606EC0 void()
extern "C" void CVideo_t_Init_00606EC0()
{
    AT(uint8_t, g_0079BF50, 0) = 0;
    CVideo_t_SetDefaultRenderStates_00606C10();
    Timer_t_Start_005FE3A0(g_0079BF68);
}

// @fn 0x006094B0 void()
extern "C" void SetAlphaBlendDefault_006094B0()
{
    SetBlendFunc_00609480(5, 6);
}

// @fn 0x006094F0 eax()
extern "C" word_t PopBlendState_006094F0()
{
    word_t v1 = AT(word_t, g_0079D134, 0);
    word_t v2 = AT(word_t, g_0079D12C, 0);
    AT(word_t, g_0079D120, 0) = (AT(word_t, g_0079D120, 0) - 1);
    SetBlendFunc_00609480(v2, v1);
    word_t v5 = AT(word_t, g_0079D13C, 0);
    return SetRenderState_0060BFC0(12, v5);
}

// @fn 0x006095B0 eax()
extern "C" word_t PopRenderState_006095B0()
{
    word_t v1 = AT(word_t, g_RenderStateStackSize_0079D160, 0);
    AT(word_t, g_RenderStateStackSize_0079D160, 0) = (v1 - 1);
    word_t v2 = AT(word_t, (g_0079D1E4 + ((v1 - 1) * 4)), 0x0);
    word_t v3 = AT(word_t, (g_0079D164 + ((v1 - 1) * 4)), 0x0);
    return SetRenderState_0060BFC0(v3, v2);
}

// @fn 0x00609620 void()
extern "C" void Sub_00609620()
{
    SetBlendFunc_00609480(5, 2);
}

// @fn 0x00609630 void()
extern "C" void Sub_00609630()
{
    SetBlendFunc_00609480(7, 2);
}

// @fn 0x0060CEB0 eax()
extern "C" word_t End2DMode_0060CEB0()
{
    return Set2DMode_0060CC00(0);
}

// @fn 0x00634FE0 eax()
extern "C" word_t StaticInitRenderQueueA_00634FE0()
{
    EntityList_t_Reserve_007D8B50(g_RenderQueueA_007894C8, 0x280);
    word_t v2 = (word_t)atexit(StaticDtorRenderQueueA_00636F20);
    return v2;
}

// @fn 0x00635000 eax()
extern "C" word_t StaticInitRenderQueueB_00635000()
{
    EntityList_t_Reserve_007D8B50(g_RenderQueueB_007895BC, 16);
    word_t v2 = (word_t)atexit(StaticDtorRenderQueueB_00636EA0);
    return v2;
}

// @fn 0x00635020 eax()
extern "C" word_t StaticInitRenderQueueC_00635020()
{
    EntityList_t_Reserve_007D8B50(g_RenderQueueC_007894E4, 128);
    word_t v2 = (word_t)atexit(StaticDtorRenderQueueC_00636EE0);
    return v2;
}

// @fn 0x00635040 eax()
extern "C" word_t Sub_00635040()
{
    word_t v1 = (word_t)atexit(Sub_00636F60);
    return v1;
}

// @fn 0x006350C0 eax()
extern "C" word_t StaticInitDynamicLightList_006350C0()
{
    word_t v1 = (word_t)atexit(StaticDtorDynamicLightList_00636FD0);
    return v1;
}

// @fn 0x006350D0 eax()
extern "C" word_t StaticInitStaticLightList_006350D0()
{
    word_t v1 = (word_t)atexit(StaticDtorStaticLightList_00637010);
    return v1;
}

// @fn 0x00635100 eax()
extern "C" word_t Sub_00635100()
{
    word_t v1 = (word_t)atexit(Sub_00637050);
    return v1;
}

// @fn 0x00635110 eax()
extern "C" word_t Sub_00635110()
{
    word_t v1 = (word_t)atexit(Sub_00637060);
    return v1;
}

// @fn 0x00635120 eax()
extern "C" word_t Sub_00635120()
{
    word_t v1 = (word_t)atexit(Sub_00637070);
    return v1;
}

// @fn 0x006355C0 eax()
extern "C" word_t StaticInitVideoTimer_006355C0()
{
    return Timer_t_Timer_t_005FE3B0(g_0079BF68);
}

// @fn 0x00635660 eax()
extern "C" word_t Sub_00635660()
{
    word_t v1 = (word_t)atexit(Sub_00637400);
    return v1;
}

// @fn 0x006365D0 void()
extern "C" void Sub_006365D0() {}

// @fn 0x00636B00 void()
extern "C" void Sub_00636B00()
{
    List_Destroy_004CFAF0(g_0076D8A8);
}

// @fn 0x00636B10 void()
extern "C" void StaticDtorFadedEntityRenderer_00636B10()
{
    FadedEntityRenderer_t_InitLevel_005879C0(g_FadedEntityRenderer_0076DCEC);
}

// @fn 0x00636CE0 void()
extern "C" void Sub_00636CE0()
{
    PtrList_t_Clear_00605A80(g_0077B66C);
}

// @fn 0x00636CF0 void()
extern "C" void Sub_00636CF0() {}

// @fn 0x00636D00 void()
extern "C" void Sub_00636D00() {}

// @fn 0x00636D20 void()
extern "C" void Sub_00636D20()
{
    NullStub_004E1150();
}

// @fn 0x00636D30 void()
extern "C" void Sub_00636D30() {}

// @fn 0x00636D50 void()
extern "C" void StaticDtorFrustumPlanes_00636D50() {}

// @fn 0x00636D60 void()
extern "C" void Sub_00636D60() {}

// @fn 0x00636DB0 void()
extern "C" void Sub_00636DB0() {}

// @fn 0x00636DC0 void()
extern "C" void Sub_00636DC0() {}

// @fn 0x00636DD0 void()
extern "C" void Sub_00636DD0() {}

// @fn 0x00636DE0 void()
extern "C" void Sub_00636DE0() {}

// @fn 0x00636E20 void()
extern "C" void Sub_00636E20() {}

// @fn 0x006373F0 void()
extern "C" void Sub_006373F0() {}
