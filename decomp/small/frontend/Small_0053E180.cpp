// Small straight-line functions of the frontend code: getters, setters, wrappers.
// Written by tools/autooracle/lift.py from the machine code.
#include "mh2/types.h"
#include "mh2/crt.h"
#include "mh2/classes/LayeredPage.h"
#include "mh2/classes/LoadingBar_t.h"
#include "mh2/classes/MenuManager_t.h"
#include "mh2/classes/MenuOption_t.h"
#include "mh2/classes/neo_DefaultSettingsPage.h"
#include "mh2/classes/neo_GoalFlexText.h"
#include "mh2/classes/neo_InfoPage.h"
#include "mh2/classes/neo_Item.h"
#include "mh2/classes/neo_KeyBinding.h"
#include "mh2/classes/neo_LevelNameFlexText.h"
#include "mh2/classes/neo_LoadGame.h"
#include "mh2/classes/neo_NewGameBrightnessPage.h"
#include "mh2/classes/neo_Picture.h"
#include "mh2/classes/neo_SingleListBox.h"
#include "mh2/classes/neo_Slider.h"
#include "mh2/classes/neo_StartLanguageSelectionPage.h"
#include "mh2/classes/neo_Switch.h"

extern "C" {
void LoadingScreen_Draw_0053E160(word_t, void*);
void LoadingBar_t_GetInstance_0042E162();
void NullStub_004E1150();
void Sub_0053E1C0();
void TapeCounter_Randomise_0053DE20();
uint8_t* HudManager_t_GetInstance_0041CD6C();
void HudManager_t_SetItemBlinking_00559E20(void*, word_t, word_t);
void Map_ClearMarkers_0054D1F0();
void SetFrontendMode_0053DEC0(word_t);
uint8_t CColourRamp_t_SetDefaultRamp_00605DD0(word_t, word_t);
uint8_t CColourRamp_t_SetRamp_00605C90(word_t, word_t, float);
void CColourRamp_t_Update_00606270();
void SetCurrentLevelName_004B0510(word_t);
void ResumeMenuAudio_005476D0();
void SetMenuState_005476B0(word_t);
void ReturnToFrontend_00541E60();
void QueueFrontendCallback2_0053E390(word_t);
void LayeredPage_ClearTransition_00551600(void*);
void Page_Activate_005648F0(void*, uint8_t, word_t);
void LayeredPage_StartTransitionAnim_00551AD0(void*);
void FlexText_Ctor_00558600(void*);
void Item_Ctor_0055C040(void*);
void String_t_String_t_005FDA60(void*);
uint8_t* MenuManager_t_GetInstance_00562DF0();
word_t MenuManager_t_GetOptionValue_00562510(void*, void*);
word_t MenuManager_t_GetOptionMax_00562560(void*, void*);
void CGrowableArray_t_SetSizeInternal_0040EC70(void*, word_t);
void String_t_Dtor_005FDB40(void*);
void Page_Ctor_00563A10(void*);
void LayeredPage_Ctor_00553100(void*);
void CStrId_t_SetString_005FDD60(void*, word_t);
void String_t_AssignString_005FDD40(void*, word_t);
word_t TextureManager_t_FindTexture_00569630(void*, word_t);
void cAI_Goal_t_SetField04_0045EB20(void*, word_t);
extern uint8_t g_EmptyString_0063B731[];
extern uint8_t g_0063C28C[];
extern uint8_t g_0063D884[];
extern uint8_t g_00659780[];
extern uint8_t vt_neo_Item_00663E14[];
extern uint8_t vt_neo_GoalFlexText_00664B14[];
extern uint8_t vt_neo_SaveAndRun_00664F54[];
extern uint8_t vt_neo_Picture_00664FC8[];
extern uint8_t vt_neo_KeyBinding_00665120[];
extern uint8_t vt_neo_Slider_00665178[];
extern uint8_t vt_neo_Switch_006651C0[];
extern uint8_t vt_neo_LoadGame_00665278[];
extern uint8_t vt_neo_SingleListBox_00665520[];
extern uint8_t vt_neo_LevelNameFlexText_00665558[];
extern uint8_t vt_neo_InfoPage_006655E4[];
extern uint8_t vt_neo_NewGameBrightnessPage_00665684[];
extern uint8_t vt_neo_StartLanguageSelectionPage_006656D4[];
extern uint8_t vt_neo_DefaultSettingsPage_00665724[];
extern uint8_t g_00665774[];
extern uint8_t g_00665784[];
extern uint8_t g_006A72C4[];
extern uint8_t g_006A72C8[];
extern uint8_t g_006A72CC[];
extern uint8_t g_TextEffects_006A72D0[];
extern uint8_t g_006A72D4[];
extern uint8_t g_006A72D8[];
extern uint8_t g_006A72DC[];
extern uint8_t g_006A72E0[];
extern uint8_t g_006A72E4[];
extern uint8_t g_TextStyles_006A72E8[];
extern uint8_t g_006A72EC[];
extern uint8_t g_006A72F0[];
extern uint8_t g_006A72F4[];
extern uint8_t g_006A72F8[];
extern uint8_t g_006A72FC[];
extern uint8_t g_006A7300[];
extern uint8_t g_006A7304[];
extern uint8_t g_006A7308[];
extern uint8_t g_ButtonInfoX_006A7BF4[];
extern uint8_t g_ButtonInfoY_006A7C74[];
extern uint8_t g_ButtonInfoScaleX_006A8174[];
extern uint8_t g_ButtonInfoScaleY_006A8178[];
extern uint8_t g_ButtonInfoGap_006A817C[];
extern uint8_t g_ButtonInfoColour_006A8180[];
extern uint8_t g_AppState_006EC990[];
extern uint8_t g_StartLevel_0075A95C[];
extern uint8_t g_Unknown_0075B0F0[];
extern uint8_t g_0075B0F8[];
extern uint8_t g_Unknown_0075B364[];
extern uint8_t g_Unknown_0075B368[];
extern uint8_t g_Unknown_0075B36C[];
extern uint8_t g_Unknown_0075B370[];
extern uint8_t g_Unknown_0075B374[];
extern uint8_t g_InLevel_0075B6F8[];
extern uint8_t g_CountdownShown_0075B724[];
extern uint8_t g_CountdownActive_0075B728[];
extern uint8_t g_CountdownMinutes_0075B72C[];
extern uint8_t g_CountdownSeconds_0075B730[];
extern uint8_t g_BodyCountShown_0075B734[];
extern uint8_t g_BodyCount_0075B738[];
extern uint8_t g_Unknown_0075B7E0[];
extern uint8_t g_LoadingSteps_0075B858[];
extern uint8_t g_LoadingStep_0075B85C[];
extern uint8_t g_TextureManager_0075BDB8[];
extern uint8_t g_0075C9D4[];
extern uint8_t g_SelectionOffsetLeft_0075F0D8[];
extern uint8_t g_SelectionOffsetTop_0075F0DC[];
extern uint8_t g_SelectionOffsetRight_0075F0E0[];
extern uint8_t g_SelectionOffsetBottom_0075F0E4[];
extern uint8_t g_SelectedDisplayMode_0075F0E8[];
extern uint8_t g_TextStyleTop_0075F0EC[];
extern uint8_t g_0075F6E0[];
extern uint8_t g_0075F6F0[];
}
// @abi 0x0053E160 eax(s0,s1)
// @abi 0x0042E162 eax()
// @abi 0x004E1150 void()
// @abi 0x0053E1C0 void()
// @abi 0x0053DE20 void()
// @abi 0x0041CD6C eax()
// @abi 0x00559E20 void(ecx,s0,s1)
// @abi 0x0054D1F0 void()
// @abi 0x0053DEC0 void(s0)
// @abi 0x00605DD0 al(s0,s1)
// @abi 0x00605C90 al(s0,s1,s2)
// @abi 0x00606270 void()
// @abi 0x004B0510 eax(s0)
// @abi 0x005476D0 void()
// @abi 0x005476B0 void(s0)
// @abi 0x00541E60 eax()
// @abi 0x0053E390 void(s0)
// @abi 0x00551600 void(ecx)
// @abi 0x005648F0 eax(ecx,s0:b,s1)
// @abi 0x00551AD0 void(ecx)
// @abi 0x00558600 eax(ecx)
// @abi 0x0055C040 eax(ecx)
// @abi 0x005FDA60 eax(ecx)
// @abi 0x00562DF0 eax()
// @abi 0x00562510 eax(ecx,s0)
// @abi 0x00562560 eax(ecx,s0)
// @abi 0x0040EC70 eax(ecx,s0)
// @abi 0x005FDB40 void(ecx)
// @abi 0x00563A10 eax(ecx)
// @abi 0x00553100 eax(ecx)
// @abi 0x005FDD60 eax(ecx,s0)
// @abi 0x005FDD40 eax(ecx,s0)
// @abi 0x00569630 eax(ecx,s0)
// @abi 0x0045EB20 void(ecx,s0)

// @fn 0x0053E180 void()
extern "C" void LoadingScreen_Advance_0053E180()
{
    uint8_t* v1 = AT(uint8_t*, g_LoadingStep_0075B85C, 0);
    AT(uint8_t*, g_LoadingStep_0075B85C, 0) = (v1 + 0x1);
    LoadingScreen_Draw_0053E160(AT(word_t, g_LoadingSteps_0075B858, 0), (v1 + 0x1));
}

// @fn 0x0053E1A0 void()
extern "C" void Sub_0053E1A0()
{
    LoadingBar_t_GetInstance_0042E162();
    NullStub_004E1150();
}

// @fn 0x0053E1E0 void()
extern "C" void ResetHudForLevel_0053E1E0()
{
    AT(word_t, g_0075C9D4, 0) = 0;
    Sub_0053E1C0();
    AT(word_t, g_CountdownMinutes_0075B72C, 0) = 0;
    AT(word_t, g_CountdownSeconds_0075B730, 0) = 0;
    AT(word_t, g_CountdownShown_0075B724, 0) = 0;
    AT(word_t, g_CountdownActive_0075B728, 0) = 0;
    AT(word_t, g_BodyCount_0075B738, 0) = 0;
    AT(word_t, g_BodyCountShown_0075B734, 0) = 0;
    TapeCounter_Randomise_0053DE20();
    HudManager_t_SetItemBlinking_00559E20(HudManager_t_GetInstance_0041CD6C(), 0, 0);
    Map_ClearMarkers_0054D1F0();
    AT(word_t, g_Unknown_0075B364, 0) = 0;
    AT(word_t, g_Unknown_0075B368, 0) = 0;
    AT(word_t, g_Unknown_0075B36C, 0) = 0;
    AT(word_t, g_Unknown_0075B370, 0) = 0;
    AT(word_t, g_Unknown_0075B374, 0) = 0;
}

// @fn 0x0053E250 void()
extern "C" void EnterFrontend_0053E250()
{
    SetFrontendMode_0053DEC0(1);
    CColourRamp_t_SetDefaultRamp_00605DD0((word_t)g_00659780, 1);
    CColourRamp_t_SetRamp_00605C90(0, 0, 0.0f);
    CColourRamp_t_Update_00606270();
    SetCurrentLevelName_004B0510(AT(word_t, g_StartLevel_0075A95C, 0));
    AT(word_t, g_Unknown_0075B7E0, 0) = (AT(word_t, g_Unknown_0075B7E0, 0) + 1);
    AT(word_t, g_AppState_006EC990, 0) = 2;
    AT(word_t, g_InLevel_0075B6F8, 0) = 1;
    AT(word_t, g_Unknown_0075B0F0, 0) = 0;
    AT(word_t, g_0075B0F8, 0) = 0;
}

// @fn 0x00548520 void()
extern "C" void QuitToFrontend_00548520()
{
    ResumeMenuAudio_005476D0();
    SetMenuState_005476B0(-1);
    QueueFrontendCallback2_0053E390((word_t)&ReturnToFrontend_00541E60);
}

// @fn 0x00551B90 void(ecx,s0,s1)
extern "C" void LayeredPage_OnEnter_00551B90(LayeredPage* self, word_t a1, word_t a2)
{
    LayeredPage_ClearTransition_00551600(self);
    self->active = 0;
    Page_Activate_005648F0(self, (uint8_t)a1, a2);
    LayeredPage_StartTransitionAnim_00551AD0(self);
}

// @fn 0x005593F0 eax(ecx)
extern "C" void* GoalFlexText_Ctor_005593F0(neo_GoalFlexText* self)
{
    FlexText_Ctor_00558600(self);
    self->vtable = (void**)vt_neo_GoalFlexText_00664B14;
    self->type = 13;
    return self;
}

// @fn 0x0055BD30 eax()
extern "C" word_t TextStyle_t_GetTextScale_0055BD30()
{
    word_t v1 = AT(word_t, g_TextStyleTop_0075F0EC, 0);
    return (word_t)(g_TextStyles_006A72E8 + ((v1 + (v1 * 8)) * 4));
}

// @fn 0x0055BD40 void(s0)
extern "C" void TextStyle_t_SetTextScale_0055BD40(uint8_t* a1)
{
    word_t v1 = AT(word_t, g_TextStyleTop_0075F0EC, 0);
    AT(float, (g_TextStyles_006A72E8 + ((v1 + (v1 * 8)) * 4)), 0x0) = AT(float, a1, 0x0);
    AT(float, (g_TextStyles_006A72E8 + ((v1 + (v1 * 8)) * 4)), 0x4) = AT(float, a1, 0x4);
}

// @fn 0x0055BD60 void(s0)
extern "C" void TextStyle_t_SetTextFont_0055BD60(word_t a1)
{
    word_t v1 = AT(word_t, g_TextStyleTop_0075F0EC, 0);
    AT(word_t, (g_006A72F0 + ((v1 + (v1 * 8)) * 4)), 0x0) = a1;
}

// @fn 0x0055BD80 eax()
extern "C" word_t TextStyle_t_GetTextFont_0055BD80()
{
    word_t v1 = AT(word_t, g_TextStyleTop_0075F0EC, 0);
    return AT(word_t, (g_006A72F0 + ((v1 + (v1 * 8)) * 4)), 0x0);
}

// @fn 0x0055BD90 void(s0)
extern "C" void TextStyle_t_SetTextColour_0055BD90(word_t a1)
{
    word_t v1 = AT(word_t, g_TextStyleTop_0075F0EC, 0);
    AT(word_t, (g_006A7300 + ((v1 + (v1 * 8)) * 4)), 0x0) = a1;
}

// @fn 0x0055BEE0 void(s0,s1,s2,s3)
extern "C" void TextStyle_t_SetSelectionOffset_0055BEE0(float a1, float a2, float a3, float a4)
{
    AT(float, g_SelectionOffsetLeft_0075F0D8, 0) = a1;
    AT(float, g_SelectionOffsetTop_0075F0DC, 0) = a2;
    AT(float, g_SelectionOffsetRight_0075F0E0, 0) = a3;
    AT(float, g_SelectionOffsetBottom_0075F0E4, 0) = a4;
}

// @fn 0x0055BF10 void(s0,s1,s2,s3)
extern "C" void TextStyle_t_GetSelectionOffset_0055BF10(uint8_t* a1, uint8_t* a2, uint8_t* a3, uint8_t* a4)
{
    AT(float, a1, 0x0) = AT(float, g_SelectionOffsetLeft_0075F0D8, 0);
    AT(float, a2, 0x0) = AT(float, g_SelectionOffsetTop_0075F0DC, 0);
    AT(float, a3, 0x0) = AT(float, g_SelectionOffsetRight_0075F0E0, 0);
    AT(float, a4, 0x0) = AT(float, g_SelectionOffsetBottom_0075F0E4, 0);
}

// @fn 0x0055BF50 eax()
extern "C" word_t TextStyle_t_GetHorizontalAlign_0055BF50()
{
    word_t v1 = AT(word_t, g_TextStyleTop_0075F0EC, 0);
    return AT(word_t, (g_006A72F4 + ((v1 + (v1 * 8)) * 4)), 0x0);
}

// @fn 0x0055BF60 void(s0)
extern "C" void TextStyle_t_SetHorizontalAlign_0055BF60(word_t a1)
{
    word_t v1 = AT(word_t, g_TextStyleTop_0075F0EC, 0);
    AT(word_t, (g_006A72F4 + ((v1 + (v1 * 8)) * 4)), 0x0) = a1;
}

// @fn 0x0055BF80 eax()
extern "C" word_t TextStyle_t_GetVerticalAlign_0055BF80()
{
    word_t v1 = AT(word_t, g_TextStyleTop_0075F0EC, 0);
    return AT(word_t, (g_006A72F8 + ((v1 + (v1 * 8)) * 4)), 0x0);
}

// @fn 0x0055BF90 void(s0)
extern "C" void TextStyle_t_SetVerticalAlign_0055BF90(word_t a1)
{
    word_t v1 = AT(word_t, g_TextStyleTop_0075F0EC, 0);
    AT(word_t, (g_006A72F8 + ((v1 + (v1 * 8)) * 4)), 0x0) = a1;
}

// @fn 0x0055BFB0 void(s0)
extern "C" void TextStyle_t_SetTextEffect_0055BFB0(word_t a1)
{
    word_t v1 = AT(word_t, g_TextStyleTop_0075F0EC, 0);
    AT(word_t, (g_006A72FC + ((v1 + (v1 * 8)) * 4)), 0x0) = a1;
}

// @fn 0x0055BFD0 eax()
extern "C" word_t TextStyle_t_GetTextEffect_0055BFD0()
{
    word_t v1 = AT(word_t, g_TextStyleTop_0075F0EC, 0);
    return AT(word_t, (g_006A72FC + ((v1 + (v1 * 8)) * 4)), 0x0);
}

// @fn 0x0055BFE0 void(s0)
extern "C" void TextStyle_t_SetIntraParagraphHeight_0055BFE0(float a1)
{
    word_t v1 = AT(word_t, g_TextStyleTop_0075F0EC, 0);
    AT(float, (g_006A7304 + ((v1 + (v1 * 8)) * 4)), 0x0) = a1;
}

// @fn 0x0055C000 st0()
extern "C" float TextStyle_t_GetIntraParagraphHeight_0055C000()
{
    word_t v1 = AT(word_t, g_TextStyleTop_0075F0EC, 0);
    return AT(float, (g_006A7304 + ((v1 + (v1 * 8)) * 4)), 0x0);
}

// @fn 0x0055C010 void(s0)
extern "C" void TextStyle_t_SetExtraParagraphHeight_0055C010(float a1)
{
    word_t v1 = AT(word_t, g_TextStyleTop_0075F0EC, 0);
    AT(float, (g_006A7308 + ((v1 + (v1 * 8)) * 4)), 0x0) = a1;
}

// @fn 0x0055C030 st0()
extern "C" float TextStyle_t_GetExtraParagraphHeight_0055C030()
{
    word_t v1 = AT(word_t, g_TextStyleTop_0075F0EC, 0);
    return AT(float, (g_006A7308 + ((v1 + (v1 * 8)) * 4)), 0x0);
}

// @fn 0x0055C6C0 al(ecx)
extern "C" uint8_t Item_IsSelectable_0055C6C0(neo_Item* self)
{
    return (uint8_t)self->selectable;
}

// @fn 0x0055CA00 eax(ecx)
extern "C" void* Picture_Ctor_0055CA00(neo_Picture* self)
{
    Item_Ctor_0055C040(self);
    self->vtable = (void**)vt_neo_Picture_00664FC8;
    self->driftX = 0.0f;
    self->driftY = 0.0f;
    self->driftY = 0.0f;
    *(uint8_t*)&self->fixedColour = (uint8_t)0;
    self->driftX = 0.0f;
    *(uint8_t*)&self->drifting = (uint8_t)0;
    self->driftScale = 0.0f;
    self->type = 3;
    self->driftAmount = 0.0f;
    return self;
}

// @fn 0x0055D250 eax(ecx)
extern "C" void* KeyBinding_Ctor_0055D250(neo_KeyBinding* self)
{
    Item_Ctor_0055C040(self);
    self->vtable = (void**)vt_neo_KeyBinding_00665120;
    String_t_String_t_005FDA60(((uint8_t*)self + 0x78));
    self->type = 19;
    return self;
}

// @fn 0x0055D3E0 void()
extern "C" void SingleListBox_ResetSelection_0055D3E0()
{
    AT(word_t, g_SelectedDisplayMode_0075F0E8, 0) = 0;
}

// @fn 0x0055DBC0 eax(ecx)
extern "C" void* Slider_Ctor_0055DBC0(neo_Slider* self)
{
    Item_Ctor_0055C040(self);
    self->maximum = 1.0f;
    self->vtable = (void**)vt_neo_Slider_00665178;
    self->value = AT(float, g_0063D884, 0);
    self->savedValue = 0.0f;
    self->step = AT(float, g_0063C28C, 0);
    self->barX = 0.0f;
    self->barY = 0.0f;
    self->type = 9;
    return self;
}

// @fn 0x0055DF90 void(ecx)
extern "C" void Slider_Refresh_0055DF90(neo_Slider* self)
{
    word_t v2 = MenuManager_t_GetOptionValue_00562510(MenuManager_t_GetInstance_00562DF0(), ((uint8_t*)self + 0x4));
    self->value = (float)(int32_t)v2;
    self->savedValue = (float)(int32_t)v2;
    uint8_t* v3 = MenuManager_t_GetInstance_00562DF0();
    self->maximum = (float)(int32_t)(MenuManager_t_GetOptionMax_00562560(v3, ((uint8_t*)self + 0x4)));
}

// @fn 0x0055E080 st0(ecx,s0)
extern "C" float Slider_GetWidth_0055E080(neo_Slider* self, word_t a1)
{
    return (float)(self->barX + 0.15000000596046448f);
}

// @fn 0x0055E2B0 eax(ecx)
extern "C" void* Switch_Ctor_0055E2B0(neo_Switch* self)
{
    Item_Ctor_0055C040(self);
    self->choiceCount = 0;
    self->choices = nullptr;
    self->selectedIndex = 0;
    self->savedIndex = 0;
    *(uint8_t*)&self->changed = (uint8_t)0;
    self->vtable = (void**)vt_neo_Switch_006651C0;
    self->type = 11;
    return self;
}

// @fn 0x0055EA80 eax(ecx)
extern "C" void* LoadGame_Ctor_0055EA80(neo_LoadGame* self)
{
    Item_Ctor_0055C040(self);
    self->vtable = (void**)vt_neo_SaveAndRun_00664F54;
    self->slot = 0;
    String_t_String_t_005FDA60(((uint8_t*)self + 0x7C));
    String_t_String_t_005FDA60(((uint8_t*)self + 0x84));
    self->type = 5;
    self->vtable = (void**)vt_neo_LoadGame_00665278;
    String_t_String_t_005FDA60(((uint8_t*)self + 0x8C));
    self->type = 6;
    return self;
}

// @fn 0x0055EC60 void()
extern "C" void TextStyle_t_Push_0055EC60()
{
    uint8_t* v1 = AT(uint8_t*, g_TextStyleTop_0075F0EC, 0);
    AT(uint8_t*, g_TextStyleTop_0075F0EC, 0) = (v1 + 0x1);
    AT(float, (g_TextStyles_006A72E8 + (((word_t)(v1 + 0x1) + ((word_t)(v1 + 0x1) * 8)) * 4)), 0x0) = AT(float, (g_006A72C4 + (((word_t)(v1 + 0x1) + ((word_t)(v1 + 0x1) * 8)) * 4)), 0x0);
    AT(float, (g_006A72EC + (((word_t)(v1 + 0x1) + ((word_t)(v1 + 0x1) * 8)) * 4)), 0x0) = AT(float, (g_006A72C8 + (((word_t)(v1 + 0x1) + ((word_t)(v1 + 0x1) * 8)) * 4)), 0x0);
    AT(word_t, (g_006A72F0 + (((word_t)(v1 + 0x1) + ((word_t)(v1 + 0x1) * 8)) * 4)), 0x0) = AT(word_t, (g_006A72CC + (((word_t)(v1 + 0x1) + ((word_t)(v1 + 0x1) * 8)) * 4)), 0x0);
    AT(word_t, (g_006A72F4 + (((word_t)(v1 + 0x1) + ((word_t)(v1 + 0x1) * 8)) * 4)), 0x0) = AT(word_t, (g_TextEffects_006A72D0 + (((word_t)(v1 + 0x1) + ((word_t)(v1 + 0x1) * 8)) * 4)), 0x0);
    AT(word_t, (g_006A72F8 + (((word_t)(v1 + 0x1) + ((word_t)(v1 + 0x1) * 8)) * 4)), 0x0) = AT(word_t, (g_006A72D4 + (((word_t)(v1 + 0x1) + ((word_t)(v1 + 0x1) * 8)) * 4)), 0x0);
    AT(word_t, (g_006A72FC + (((word_t)(v1 + 0x1) + ((word_t)(v1 + 0x1) * 8)) * 4)), 0x0) = AT(word_t, (g_006A72D8 + (((word_t)(v1 + 0x1) + ((word_t)(v1 + 0x1) * 8)) * 4)), 0x0);
    AT(word_t, (g_006A7300 + (((word_t)(v1 + 0x1) + ((word_t)(v1 + 0x1) * 8)) * 4)), 0x0) = AT(word_t, (g_006A72DC + (((word_t)(v1 + 0x1) + ((word_t)(v1 + 0x1) * 8)) * 4)), 0x0);
    AT(float, (g_006A7304 + (((word_t)(v1 + 0x1) + ((word_t)(v1 + 0x1) * 8)) * 4)), 0x0) = AT(float, (g_006A72E0 + (((word_t)(v1 + 0x1) + ((word_t)(v1 + 0x1) * 8)) * 4)), 0x0);
    AT(float, (g_006A7308 + (((word_t)(v1 + 0x1) + ((word_t)(v1 + 0x1) * 8)) * 4)), 0x0) = AT(float, (g_006A72E4 + (((word_t)(v1 + 0x1) + ((word_t)(v1 + 0x1) * 8)) * 4)), 0x0);
}

// @fn 0x00560EE0 eax(ecx)
extern "C" void* SingleListBox_Ctor_00560EE0(neo_SingleListBox* self)
{
    Item_Ctor_0055C040(self);
    self->vtable = (void**)vt_neo_SingleListBox_00665520;
    self->modes = nullptr;
    self->modeCount = 0;
    AT(word_t, self, 0x80) = 0;
    self->boxX = 0.0f;
    self->boxY = 0.0f;
    self->type = 20;
    return self;
}

// @fn 0x00561130 void(ecx)
extern "C" void SingleListBox_Dtor_00561130(neo_SingleListBox* self)
{
    self->vtable = (void**)vt_neo_SingleListBox_00665520;
    CGrowableArray_t_SetSizeInternal_0040EC70(((uint8_t*)self + 0x78), 0);
    self->vtable = (void**)vt_neo_Item_00663E14;
    String_t_Dtor_005FDB40(((uint8_t*)self + 0x44));
    String_t_Dtor_005FDB40(((uint8_t*)self + 0xC));
    String_t_Dtor_005FDB40(((uint8_t*)self + 0x4));
}

// @fn 0x00561190 eax(ecx)
extern "C" void* LevelNameFlexText_Ctor_00561190(neo_LevelNameFlexText* self)
{
    FlexText_Ctor_00558600(self);
    self->vtable = (void**)vt_neo_LevelNameFlexText_00665558;
    self->type = 14;
    return self;
}

// @fn 0x00561300 eax(ecx)
extern "C" void* LoadingBar_t_Ctor_00561300(LoadingBar_t* self)
{
    AT(uint8_t, self, 0x0) = 150;
    AT(uint8_t, self, 0x1) = 30;
    AT(uint8_t, self, 0x2) = 0;
    AT(uint8_t, self, 0x3) = (uint8_t)170;
    AT(uint8_t, self, 0x4) = 200;
    AT(uint8_t, self, 0x5) = 210;
    AT(uint8_t, self, 0x6) = (uint8_t)175;
    AT(uint8_t, self, 0x7) = (uint8_t)170;
    AT(uint8_t, self, 0x8) = 200;
    AT(uint8_t, self, 0x9) = 210;
    AT(uint8_t, self, 0xA) = (uint8_t)175;
    AT(uint8_t, self, 0xB) = (uint8_t)170;
    AT(uint8_t, self, 0xC) = 150;
    AT(uint8_t, self, 0xD) = 30;
    AT(uint8_t, self, 0xE) = 0;
    AT(uint8_t, self, 0xF) = (uint8_t)170;
    return self;
}

// @fn 0x00561360 void(ecx,s0:b,s1:b,s2:b)
extern "C" void LoadingBar_t_SetBackgroundColour_00561360(LoadingBar_t* self, uint8_t a1, uint8_t a2, uint8_t a3)
{
    AT(uint8_t, self, 0x0) = (uint8_t)((uint8_t)a1);
    AT(uint8_t, self, 0x1) = (uint8_t)((uint8_t)a2);
    AT(uint8_t, self, 0x2) = (uint8_t)((uint8_t)a3);
}

// @fn 0x00561380 void(ecx,s0:b,s1:b,s2:b)
extern "C" void LoadingBar_t_SetForegroundColour_00561380(LoadingBar_t* self, uint8_t a1, uint8_t a2, uint8_t a3)
{
    AT(uint8_t, self, 0x4) = (uint8_t)((uint8_t)a1);
    AT(uint8_t, self, 0x5) = (uint8_t)((uint8_t)a2);
    AT(uint8_t, self, 0x6) = (uint8_t)((uint8_t)a3);
}

// @fn 0x005613A0 void(ecx,s0:b,s1:b,s2:b)
extern "C" void LoadingBar_t_SetLoadingTextColour_005613A0(LoadingBar_t* self, uint8_t a1, uint8_t a2, uint8_t a3)
{
    AT(uint8_t, self, 0x8) = (uint8_t)((uint8_t)a1);
    AT(uint8_t, self, 0x9) = (uint8_t)((uint8_t)a2);
    AT(uint8_t, self, 0xA) = (uint8_t)((uint8_t)a3);
}

// @fn 0x005613C0 void(ecx,s0:b,s1:b,s2:b)
extern "C" void LoadingBar_t_SetLevelNameColour_005613C0(LoadingBar_t* self, uint8_t a1, uint8_t a2, uint8_t a3)
{
    AT(uint8_t, self, 0xC) = (uint8_t)((uint8_t)a1);
    AT(uint8_t, self, 0xD) = (uint8_t)((uint8_t)a2);
    AT(uint8_t, self, 0xE) = (uint8_t)((uint8_t)a3);
}

// @fn 0x00561940 eax(ecx)
extern "C" void* InfoPage_Ctor_00561940(neo_InfoPage* self)
{
    Page_Ctor_00563A10(self);
    self->vtable = (void**)vt_neo_InfoPage_006655E4;
    self->pageType = 1;
    return self;
}

// @fn 0x005619A0 eax(ecx)
extern "C" void* NewGameBrightnessPage_Ctor_005619A0(neo_NewGameBrightnessPage* self)
{
    Page_Ctor_00563A10(self);
    self->vtable = (void**)vt_neo_NewGameBrightnessPage_00665684;
    return self;
}

// @fn 0x005619F0 eax(ecx)
extern "C" void* StartLanguageSelectionPage_Ctor_005619F0(neo_StartLanguageSelectionPage* self)
{
    Page_Ctor_00563A10(self);
    self->vtable = (void**)vt_neo_StartLanguageSelectionPage_006656D4;
    return self;
}

// @fn 0x00561A40 eax(ecx,s0)
extern "C" void* DefaultSettingsPage_Ctor_00561A40(neo_DefaultSettingsPage* self, word_t a1)
{
    LayeredPage_Ctor_00553100(self);
    self->plain = a1;
    self->vtable = (void**)vt_neo_DefaultSettingsPage_00665724;
    return self;
}

// @fn 0x00561A90 eax(ecx)
extern "C" void* MenuOption_t_Ctor_00561A90(MenuOption_t* self)
{
    String_t_String_t_005FDA60(((uint8_t*)self + 0x10));
    self->kind = 2;
    CStrId_t_SetString_005FDD60(((uint8_t*)self + 0x10), (word_t)g_EmptyString_0063B731);
    return self;
}

// @fn 0x00561AC0 void(ecx,s0,s1,s2)
extern "C" void MenuOption_t_Set_00561AC0(MenuOption_t* self, word_t a1, word_t a2, word_t a3)
{
    self->kind = 1;
    self->value = (void*)(a2);
    String_t_AssignString_005FDD40(((uint8_t*)self + 0x10), a1);
    self->maximum = a3;
}

// @fn 0x00561AF0 void(ecx,s0)
extern "C" void MenuOption_t_SetValue_00561AF0(MenuOption_t* self, word_t a1)
{
    AT(word_t, ((uint8_t*)self->value), 0x0) = a1;
}

// @fn 0x00561BC0 eax()
extern "C" void* MenuManager_t_GetFirstPageName_00561BC0()
{
    return g_0075F6E0;
}

// @fn 0x00561BD0 eax()
extern "C" void* MenuManager_t_GetSavePageName_00561BD0()
{
    return g_0075F6F0;
}

// @fn 0x00561C00 void(ecx)
extern "C" void MenuManager_t_LoadStaticTextures_00561C00(MenuManager_t* self)
{
    word_t v1 = TextureManager_t_FindTexture_00569630(g_TextureManager_0075BDB8, (word_t)g_00665784);
    word_t v2 = TextureManager_t_FindTexture_00569630(g_TextureManager_0075BDB8, (word_t)g_00665774);
    cAI_Goal_t_SetField04_0045EB20(((uint8_t*)self->noiseLayer0), v1);
    cAI_Goal_t_SetField04_0045EB20(((uint8_t*)self->noiseLayer1), v1);
    cAI_Goal_t_SetField04_0045EB20(((uint8_t*)self->noiseLayer2), v2);
    cAI_Goal_t_SetField04_0045EB20(((uint8_t*)self->noiseLayer3), v1);
}

// @fn 0x00562230 void(ecx,s0)
extern "C" void MenuManager_t_SetPage_00562230(MenuManager_t* self, word_t a1)
{
    self->previousPage = (void*)(((word_t)self->currentPage));
    self->currentPage = (void*)(AT(word_t, ((uint8_t*)self + (a1 * 4)), 0x28));
}

// @fn 0x00562500 eax(ecx,s0)
extern "C" word_t MenuManager_t_GetPage_00562500(MenuManager_t* self, word_t a1)
{
    return AT(word_t, ((uint8_t*)self + (a1 * 4)), 0x28);
}

// @fn 0x005626A0 void(ecx,s0)
extern "C" void MenuManager_t_AddPage_005626A0(MenuManager_t* self, word_t a1)
{
    AT(word_t, ((uint8_t*)self + (((word_t)self->pageCount) * 4)), 0x28) = a1;
    self->pageCount = (int32_t)((((word_t)self->pageCount) + 1));
}

// @fn 0x005626C0 eax(s0)
extern "C" word_t MenuManager_t_FindTexture_005626C0(uint8_t* a1)
{
    word_t v1 = AT(word_t, a1, 0x0);
    return TextureManager_t_FindTexture_00569630(g_TextureManager_0075BDB8, v1);
}

// @fn 0x00563980 void(s0,s1)
extern "C" void SetButtonInfoPos_00563980(float a1, float a2)
{
    AT(float, g_ButtonInfoX_006A7BF4, 0) = a1;
    AT(float, g_ButtonInfoY_006A7C74, 0) = a2;
}

// @fn 0x005639A0 void(s0,s1)
extern "C" void SetButtonInfoScale_005639A0(float a1, float a2)
{
    AT(float, g_ButtonInfoScaleX_006A8174, 0) = a1;
    AT(float, g_ButtonInfoScaleY_006A8178, 0) = a2;
}

// @fn 0x005639C0 void(s0)
extern "C" void SetButtonInfoGap_005639C0(float a1)
{
    AT(float, g_ButtonInfoGap_006A817C, 0) = a1;
}

// @fn 0x005639D0 void(s0)
extern "C" void SetButtonInfoColour_005639D0(word_t a1)
{
    AT(word_t, g_ButtonInfoColour_006A8180, 0) = a1;
}
