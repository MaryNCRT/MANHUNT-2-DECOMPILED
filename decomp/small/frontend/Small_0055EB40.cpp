// Small straight-line functions of the frontend code: getters, setters, wrappers.
// Written by tools/autooracle/lift.py from the machine code.
#include "mh2/types.h"
#include "mh2/crt.h"
#include "mh2/classes/ExecutionTutorial_t.h"
#include "mh2/classes/neo_Episode.h"
#include "mh2/classes/neo_Item.h"
#include "mh2/classes/neo_Page.h"
#include "mh2/classes/neo_SaveGamesPage.h"
#include "mh2/classes/neo_SliderBrightness.h"

extern "C" {
void Slider_Ctor_0055DBC0(void*);
void String_t_String_t_005FDA60(void*);
word_t String_t_Find_005FDBB0(void*, word_t);
uint8_t String_t_Equals_005FDA80(void*, word_t);
void Page_Ctor_00563A10(void*);
void Item_Ctor_0055C040(void*);
void String_t_Dtor_005FDB40(void*);
word_t CTextOverlay_SetPositionAndSize_00589B80(void*, float, float, float, float, word_t);
void StaticDtorSlideOutPositive_00636790();
void StaticDtorSlideInNegative_006366D0();
void StaticDtorSlideInPositive_00636710();
void StaticDtorSlideOutNegative_00636750();
void String_t_String_t_005FDE50(void*, word_t);
void StaticDtorControllerTextureName_006367F0();
void StaticDtorControllerBTextureName_00636800();
void Sub_00636810();
void Sub_00636820();
void StaticDtorFirstPageName_00636870();
void StaticDtorSavePageName_00636880();
void StaticDtorBrightnessSliderName_006368A0();
void StaticDtorSlotInfoName_006368C0();
void Sub_006368D0();
void Sub_006368E0();
void StaticDtorEpisodeStarTextureName_006368F0();
extern uint8_t g_0063D884[];
extern uint8_t vt_neo_Item_00663E14[];
extern uint8_t g_00664954[];
extern uint8_t g_006649F4[];
extern uint8_t g_00664A04[];
extern uint8_t g_0066504C[];
extern uint8_t g_0066515C[];
extern uint8_t vt_neo_SliderBrightness_00665368[];
extern uint8_t g_006653F8[];
extern uint8_t g_0066576C[];
extern uint8_t g_006657FC[];
extern uint8_t vt_neo_SaveGamesPage_00665EBC[];
extern uint8_t vt_neo_Episode_00665F18[];
extern uint8_t g_0066607C[];
extern uint8_t g_ButtonInfoScaleX_006A8174[];
extern uint8_t g_ButtonInfoScaleY_006A8178[];
extern uint8_t g_ButtonInfoColour_006A8180[];
extern uint8_t g_TextOverlayA_006B3FB8[];
extern uint8_t g_006B43D8[];
extern uint8_t g_006B43DC[];
extern uint8_t g_006B43E0[];
extern uint8_t g_006B43E4[];
extern uint8_t g_006BA384[];
extern uint8_t g_006BA388[];
extern uint8_t g_006BA390[];
extern uint8_t g_006BA3A0[];
extern uint8_t g_ControllerBTextureName_0075EF44[];
extern uint8_t g_ControllerTextureName_0075EF4C[];
extern uint8_t g_0075F6E0[];
extern uint8_t g_BrightnessSliderName_0075F6E8[];
extern uint8_t g_0075F6F0[];
extern uint8_t g_LastCommandName_0075F6F8[];
extern uint8_t g_SlotInfoOffsetY_0075F704[];
extern uint8_t g_SlotInfoName_0075F708[];
extern uint8_t g_StarTextureName_0075F714[];
}
// @abi 0x0055DBC0 eax(ecx)
// @abi 0x005FDA60 eax(ecx)
// @abi 0x005FDBB0 eax(ecx,s0)
// @abi 0x005FDA80 al(ecx,s0)
// @abi 0x00563A10 eax(ecx)
// @abi 0x0055C040 eax(ecx)
// @abi 0x005FDB40 void(ecx)
// @abi 0x00589B80 eax(ecx,s0,s1,s2,s3,s4)
// @abi 0x00636790 void()
// @abi 0x006366D0 void()
// @abi 0x00636710 void()
// @abi 0x00636750 void()
// @abi 0x005FDE50 eax(ecx,s0)
// @abi 0x006367F0 eax()
// @abi 0x00636800 eax()
// @abi 0x00636810 void()
// @abi 0x00636820 void()
// @abi 0x00636870 eax()
// @abi 0x00636880 eax()
// @abi 0x006368A0 eax()
// @abi 0x006368C0 eax()
// @abi 0x006368D0 void()
// @abi 0x006368E0 void()
// @abi 0x006368F0 eax()

// @fn 0x0055EB40 eax(ecx)
extern "C" void* SliderBrightness_Ctor_0055EB40(neo_SliderBrightness* self)
{
    Slider_Ctor_0055DBC0(self);
    self->vtable = (void**)vt_neo_SliderBrightness_00665368;
    self->sampleBoxX = 0.0f;
    self->sampleBoxY = 0.0f;
    AT(float, self, 0x98) = 0.0f;
    self->sampleBoxSize = 0.0f;
    AT(float, self, 0xA0) = 0.0f;
    AT(float, self, 0xA4) = 0.0f;
    AT(float, self, 0xA8) = 0.0f;
    AT(float, self, 0xAC) = 0.0f;
    AT(float, self, 0xB0) = 0.0f;
    String_t_String_t_005FDA60(((uint8_t*)self + 0xB4));
    self->type = 10;
    return self;
}

// @fn 0x005639E0 void(s0,s1)
extern "C" void GetButtonInfoScale_005639E0(uint8_t* a1, uint8_t* a2)
{
    AT(float, a1, 0x0) = AT(float, g_ButtonInfoScaleX_006A8174, 0);
    AT(float, a2, 0x0) = AT(float, g_ButtonInfoScaleY_006A8178, 0);
}

// @fn 0x00563A00 void(s0)
extern "C" void GetButtonInfoColour_00563A00(uint8_t* a1)
{
    AT(word_t, a1, 0x0) = AT(word_t, g_ButtonInfoColour_006A8180, 0);
}

// @fn 0x00564200 al(ecx)
extern "C" uint8_t Page_IsIngame_00564200(neo_Page* self)
{
    return String_t_Find_005FDBB0(((uint8_t*)self + 0x23C), (word_t)g_0066576C) != 0;
}

// @fn 0x00564690 al(s0)
extern "C" uint8_t Page_IsPlayFromHub_00564690(uint8_t* a1)
{
    return (uint8_t)(String_t_Equals_005FDA80(a1, (word_t)g_0066504C)) != 0;
}

// @fn 0x00566390 eax(ecx)
extern "C" void* SaveGamesPage_Ctor_00566390(neo_SaveGamesPage* self)
{
    Page_Ctor_00563A10(self);
    self->vtable = (void**)vt_neo_SaveGamesPage_00665EBC;
    self->allowSkip = 0;
    return self;
}

// @fn 0x005663B0 void(s0)
extern "C" void SaveGamesPage_SetSlotInfoYOffset_005663B0(float a1)
{
    AT(float, g_SlotInfoOffsetY_0075F704, 0) = a1;
}

// @fn 0x00566680 eax(ecx)
extern "C" void* Episode_Ctor_00566680(neo_Episode* self)
{
    Item_Ctor_0055C040(self);
    self->vtable = (void**)vt_neo_Episode_00665F18;
    return self;
}

// @fn 0x005666A0 void(ecx)
extern "C" void Item_Dtor_005666A0(neo_Item* self)
{
    self->vtable = (void**)vt_neo_Item_00663E14;
    String_t_Dtor_005FDB40(((uint8_t*)self + 0x44));
    String_t_Dtor_005FDB40(((uint8_t*)self + 0xC));
    String_t_Dtor_005FDB40(((uint8_t*)self + 0x4));
}

// @fn 0x005666D0 void(ecx,s0)
extern "C" void Episode_SetStarCount_005666D0(neo_Episode* self, word_t a1)
{
    self->starCount = a1;
}

// @fn 0x00594680 eax(ecx)
extern "C" void* ExecutionTutorial_t_Ctor_00594680(ExecutionTutorial_t* self)
{
    self->textStateSaved = 0;
    return self;
}

// @fn 0x00594690 void(ecx)
extern "C" void ExecutionTutorial_t_SaveTextState_00594690(ExecutionTutorial_t* self)
{
    AT(float, self, 0x30) = AT(float, g_006BA384, 0);
    AT(float, self, 0x34) = AT(float, g_006BA388, 0);
    AT(word_t, self, 0x38) = AT(word_t, g_006BA390, 0);
    AT(uint8_t, self, 0x3C) = (uint8_t)(AT(uint8_t, g_006BA3A0, 0));
    AT(float, self, 0x40) = AT(float, g_006B43D8, 0);
    AT(float, self, 0x44) = AT(float, g_006B43DC, 0);
    AT(float, self, 0x48) = AT(float, g_006B43E0, 0);
    AT(float, self, 0x4C) = AT(float, g_006B43E4, 0);
}

// @fn 0x005946E0 eax(ecx)
extern "C" word_t ExecutionTutorial_t_RestoreTextState_005946E0(ExecutionTutorial_t* self)
{
    AT(float, g_006BA384, 0) = AT(float, self, 0x30);
    AT(float, g_006BA388, 0) = AT(float, self, 0x34);
    AT(word_t, g_006BA390, 0) = AT(word_t, self, 0x38);
    AT(uint8_t, g_006BA3A0, 0) = (uint8_t)(AT(uint8_t, self, 0x3C));
    float v5 = AT(float, self, 0x4C);
    float v6 = AT(float, self, 0x48);
    float v7 = AT(float, self, 0x44);
    float v8 = AT(float, self, 0x40);
    return CTextOverlay_SetPositionAndSize_00589B80(g_TextOverlayA_006B3FB8, v8, v7, v6, v5, 0);
}

// @fn 0x005FD720 eax(ecx)
extern "C" void* Sub_005FD720(void* self)
{
    AT(float, self, 0x4) = AT(float, g_0063D884, 0);
    AT(uint8_t, self, 0x0) = 0;
    return self;
}

// @fn 0x00634350 eax()
extern "C" word_t Sub_00634350()
{
    word_t v1 = (word_t)atexit(StaticDtorSlideOutPositive_00636790);
    return v1;
}

// @fn 0x00634360 eax()
extern "C" word_t Sub_00634360()
{
    word_t v1 = (word_t)atexit(StaticDtorSlideInNegative_006366D0);
    return v1;
}

// @fn 0x00634370 eax()
extern "C" word_t Sub_00634370()
{
    word_t v1 = (word_t)atexit(StaticDtorSlideInPositive_00636710);
    return v1;
}

// @fn 0x00634380 eax()
extern "C" word_t Sub_00634380()
{
    word_t v1 = (word_t)atexit(StaticDtorSlideOutNegative_00636750);
    return v1;
}

// @fn 0x00634390 eax()
extern "C" word_t StaticInitControllerTextureName_00634390()
{
    String_t_String_t_005FDE50(g_ControllerTextureName_0075EF4C, (word_t)g_006649F4);
    word_t v2 = (word_t)atexit(StaticDtorControllerTextureName_006367F0);
    return v2;
}

// @fn 0x006343B0 eax()
extern "C" word_t StaticInitControllerBTextureName_006343B0()
{
    String_t_String_t_005FDE50(g_ControllerBTextureName_0075EF44, (word_t)g_00664A04);
    word_t v2 = (word_t)atexit(StaticDtorControllerBTextureName_00636800);
    return v2;
}

// @fn 0x006343D0 eax()
extern "C" word_t Sub_006343D0()
{
    word_t v1 = (word_t)atexit(Sub_00636810);
    return v1;
}

// @fn 0x006343E0 eax()
extern "C" word_t Sub_006343E0()
{
    word_t v1 = (word_t)atexit(Sub_00636820);
    return v1;
}

// @fn 0x00634470 eax()
extern "C" word_t StaticInitFirstPageName_00634470()
{
    String_t_String_t_005FDE50(g_0075F6E0, (word_t)g_0066515C);
    word_t v2 = (word_t)atexit(StaticDtorFirstPageName_00636870);
    return v2;
}

// @fn 0x00634490 eax()
extern "C" word_t StaticInitSavePageName_00634490()
{
    String_t_String_t_005FDE50(g_0075F6F0, (word_t)g_00664954);
    word_t v2 = (word_t)atexit(StaticDtorSavePageName_00636880);
    return v2;
}

// @fn 0x006344B0 eax()
extern "C" word_t StaticInitBrightnessSliderName_006344B0()
{
    String_t_String_t_005FDE50(g_BrightnessSliderName_0075F6E8, (word_t)g_006657FC);
    word_t v2 = (word_t)atexit(StaticDtorBrightnessSliderName_006368A0);
    return v2;
}

// @fn 0x006344D0 eax()
extern "C" word_t StaticInitSlotInfoName_006344D0()
{
    String_t_String_t_005FDE50(g_SlotInfoName_0075F708, (word_t)g_006653F8);
    word_t v2 = (word_t)atexit(StaticDtorSlotInfoName_006368C0);
    return v2;
}

// @fn 0x006344F0 eax()
extern "C" word_t Sub_006344F0()
{
    word_t v1 = (word_t)atexit(Sub_006368D0);
    return v1;
}

// @fn 0x00634500 eax()
extern "C" word_t Sub_00634500()
{
    word_t v1 = (word_t)atexit(Sub_006368E0);
    return v1;
}

// @fn 0x00634510 eax()
extern "C" word_t StaticInitEpisodeStarTextureName_00634510()
{
    String_t_String_t_005FDE50(g_StarTextureName_0075F714, (word_t)g_0066607C);
    word_t v2 = (word_t)atexit(StaticDtorEpisodeStarTextureName_006368F0);
    return v2;
}

// @fn 0x006368B0 void()
extern "C" void Sub_006368B0()
{
    String_t_Dtor_005FDB40(g_LastCommandName_0075F6F8);
}
