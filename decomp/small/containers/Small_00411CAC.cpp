// Small straight-line functions of the containers code: getters, setters, wrappers.
// Written by tools/autooracle/lift.py from the machine code.
#include "mh2/types.h"
#include "mh2/crt.h"
#include "mh2/classes/ListItem_t.h"
#include "mh2/classes/List_t.h"
#include "mh2/classes/SortedArray_t.h"
#include "mh2/classes/aGEN_Array.h"
#include "mh2/classes/cGEN_CharArray.h"

extern "C" {
void aGEN_Array_Ctor_0056AA20(void*);
word_t Mem_Alloc_00580ED0(word_t);
void Mem_Free_00580EF0(word_t);
void SortedArray_t_SortedArray_t_0041F150(void*);
void StaticDtorGraph_006357C0();
void String_t_String_t_005FDE50(void*, word_t);
void StaticDtorAudioDir_00635AD0();
void StaticDtorAudioPcDir_00635AE0();
word_t ListCreateHead_005841D0();
void StaticDtorAdxStreamList_00635B00();
void StaticDtorBufferedSoundList_00635B70();
void StaticDtorLeader1Name_00635D20();
void StaticDtorLeader2Name_00635D30();
void StaticDtorLeader3Name_00635D40();
void StaticDtorLeader4Name_00635D50();
void String_t_String_t_005FDDF0(void*, word_t);
void StaticDtorEntityLineBuffer_00635D60();
void String_t_String_t_005FDA60(void*);
void StaticDtorPathString_7596D4_00635FA0();
void StaticDtorPathGLOBALCHARPAK_00635FB0();
void StaticDtorPathLevelsGlobal_00635FC0();
void StaticDtorPathString_759794_00635FD0();
void StaticDtorPathGlobalCashPcMdl_00635FE0();
void StaticDtorPathGlobalCashPcTex_00635FF0();
void StaticDtorPathGlobalIni_00636000();
void StaticDtorPathGlobalCollisions_00636010();
void StaticDtorPathLevelsGlobalAnimations_00636020();
void StaticDtorPathGlobalTextures_00636030();
void StaticDtorPathGlobalModels_00636040();
void StaticDtorPathGlobalPak_00636050();
void StaticDtorPathLevels_00636060();
void StaticDtorPathScripts_00636070();
void StaticDtorPathScreenShots_00636080();
void StaticDtorPathMovies_00636090();
void StaticDtorPathAITYPEDATAIni_006360A0();
void StaticDtorPathCOMMUNICATIONSIni_006360B0();
void StaticDtorPathAiTestIni_006360C0();
void StaticDtorPathAnimTestIni_006360D0();
void StaticDtorPathEntityTypeDataIni_006360E0();
void StaticDtorPathPhysicsTypeDataIni_006360F0();
void StaticDtorPathTEXANIMGlg_00636100();
void StaticDtorPathNavTypeDataIni_00636110();
void StaticDtorPathCollisionsPcCol_00636120();
void StaticDtorPathEntityPcInst_00636130();
void StaticDtorPathMapaiPcGrf_00636140();
void StaticDtorPathSniperGrf_00636150();
void StaticDtorPathAISOUNDSIni_00636160();
void StaticDtorPathENTITYSTATESOUNDSIni_00636170();
void StaticDtorPathSHOTTYPEDATAIni_00636180();
void StaticDtorPathWEAPONTYPEDATAIni_00636190();
void StaticDtorPathMls_006361A0();
void StaticDtorPathLevelSetupIni_006361B0();
extern uint8_t g_0063BE60[];
extern uint8_t g_0065A9D4[];
extern uint8_t g_0065A9E0[];
extern uint8_t g_0065C354[];
extern uint8_t g_0065C35C[];
extern uint8_t g_0065C364[];
extern uint8_t vt_cGEN_CharArray_006672AC[];
extern uint8_t g_GraphNodeNames_006DE13C[];
extern uint8_t g_006EE8F8[];
extern uint8_t g_AudioFolder_006EE900[];
extern uint8_t g_006F9D8C[];
extern uint8_t g_006F9D90[];
extern uint8_t g_00704A40[];
extern uint8_t g_00704A44[];
extern uint8_t g_Leader3Name_0075759C[];
extern uint8_t g_Leader1Name_007575D4[];
extern uint8_t g_Leader2Name_007575FC[];
extern uint8_t g_PathBuffer_00758638[];
extern uint8_t g_Leader4Name_00758660[];
extern uint8_t g_EntitySoundFileName_0075953C[];
extern uint8_t g_EntityTypeFileName_0075957C[];
extern uint8_t g_GraphName_007595A4[];
extern uint8_t g_SoundVolumesFileName_007595C4[];
extern uint8_t g_007595CC[];
extern uint8_t g_LevelScriptExtension_007595D4[];
extern uint8_t g_LevelsPath_007595E4[];
extern uint8_t g_WeaponTypesFileName_007595FC[];
extern uint8_t g_GlobalDataFolder_0075961C[];
extern uint8_t g_CashModelPath_0075962C[];
extern uint8_t g_InstFileName_0075964C[];
extern uint8_t g_00759654[];
extern uint8_t g_00759664[];
extern uint8_t g_0075967C[];
extern uint8_t g_PhysicsTypeDataFileName_00759694[];
extern uint8_t g_MovieDirectory_0075969C[];
extern uint8_t g_007596A4[];
extern uint8_t g_007596AC[];
extern uint8_t g_LevelSettingsFile_007596BC[];
extern uint8_t g_CashName3_007596D4[];
extern uint8_t g_CashTexturePath_007596DC[];
extern uint8_t g_InterestingSoundsFileName_007596FC[];
extern uint8_t g_CommsFileName_0075970C[];
extern uint8_t g_LevelScriptFolder_0075971C[];
extern uint8_t g_CollisionFileName_00759724[];
extern uint8_t g_0075975C[];
extern uint8_t g_00759764[];
extern uint8_t g_TextureAnimFileName_00759784[];
extern uint8_t g_PathSlot_00759794[];
extern uint8_t g_GlobalFolder_007597AC[];
extern uint8_t g_CharPakFolder_007597B4[];
extern uint8_t g_String_0075980C[];
extern uint8_t g_0075981C[];
extern uint8_t g_ShotTypesFileName_00759824[];
}
// @abi 0x0056AA20 eax(ecx)
// @abi 0x00580ED0 eax(s0)
// @abi 0x00580EF0 void(s0)
// @abi 0x0041F150 eax(ecx)
// @abi 0x006357C0 void()
// @abi 0x005FDE50 eax(ecx,s0)
// @abi 0x00635AD0 eax()
// @abi 0x00635AE0 eax()
// @abi 0x005841D0 eax()
// @abi 0x00635B00 eax()
// @abi 0x00635B70 eax()
// @abi 0x00635D20 eax()
// @abi 0x00635D30 eax()
// @abi 0x00635D40 eax()
// @abi 0x00635D50 eax()
// @abi 0x005FDDF0 eax(ecx,s0)
// @abi 0x00635D60 eax()
// @abi 0x005FDA60 eax(ecx)
// @abi 0x00635FA0 eax()
// @abi 0x00635FB0 eax()
// @abi 0x00635FC0 eax()
// @abi 0x00635FD0 eax()
// @abi 0x00635FE0 eax()
// @abi 0x00635FF0 eax()
// @abi 0x00636000 eax()
// @abi 0x00636010 eax()
// @abi 0x00636020 eax()
// @abi 0x00636030 eax()
// @abi 0x00636040 eax()
// @abi 0x00636050 eax()
// @abi 0x00636060 eax()
// @abi 0x00636070 eax()
// @abi 0x00636080 eax()
// @abi 0x00636090 eax()
// @abi 0x006360A0 eax()
// @abi 0x006360B0 eax()
// @abi 0x006360C0 eax()
// @abi 0x006360D0 eax()
// @abi 0x006360E0 eax()
// @abi 0x006360F0 eax()
// @abi 0x00636100 eax()
// @abi 0x00636110 eax()
// @abi 0x00636120 eax()
// @abi 0x00636130 eax()
// @abi 0x00636140 eax()
// @abi 0x00636150 eax()
// @abi 0x00636160 eax()
// @abi 0x00636170 eax()
// @abi 0x00636180 eax()
// @abi 0x00636190 eax()
// @abi 0x006361A0 eax()
// @abi 0x006361B0 eax()

// @fn 0x00411CAC eax(ecx)
extern "C" void* Sub_00411CAC(void* self)
{
    AT(word_t, self, 0x4) = 0;
    AT(word_t, self, 0x8) = 0;
    AT(word_t, self, 0xC) = 0;
    AT(word_t, self, 0x14) = 0;
    AT(word_t, self, 0x18) = 0;
    AT(word_t, self, 0x1C) = 0;
    AT(word_t, self, 0x24) = 0;
    AT(word_t, self, 0x28) = 0;
    AT(word_t, self, 0x2C) = 0;
    AT(word_t, self, 0x34) = 0;
    AT(word_t, self, 0x38) = 0;
    AT(word_t, self, 0x3C) = 0;
    return self;
}

// @fn 0x00415550 ax(ecx)
extern "C" uint16_t SortedArray_t_GetCursor_00415550(SortedArray_t* self)
{
    return self->Cursor;
}

// @fn 0x00415560 ax(ecx)
extern "C" uint16_t SortedArray_t_GetCount_00415560(SortedArray_t* self)
{
    return self->Count;
}

// @fn 0x004156B0 void(ecx)
extern "C" void SortedArray_t_Reset_004156B0(SortedArray_t* self)
{
    self->Capacity = (uint16_t)((uint16_t)0);
    self->Entries = nullptr;
    self->Count = (uint16_t)((uint16_t)0);
    self->Descending = 0;
    self->Cursor = (uint16_t)((uint16_t)0);
}

// @fn 0x00415770 void(ecx,s0)
extern "C" void SortedArray_t_GetCurrent_00415770(SortedArray_t* self, uint8_t* a1)
{
    AT(word_t, a1, 0x0) = AT(word_t, (((uint8_t*)self->Entries) + (self->Cursor * 8)), 0x4);
}

// @fn 0x00553AF0 void(s0,s1)
extern "C" void sort_KeyFrame_t_swap_00553AF0(uint8_t* a1, uint8_t* a2)
{
    float v1 = AT(float, a1, 0x0);
    float v2 = AT(float, a1, 0x4);
    float v3 = AT(float, a1, 0x8);
    float v4 = AT(float, a1, 0xC);
    float v5 = AT(float, a1, 0x10);
    AT(float, a1, 0x0) = AT(float, a2, 0x0);
    AT(float, a1, 0x4) = AT(float, a2, 0x4);
    AT(float, a1, 0x8) = AT(float, a2, 0x8);
    AT(float, a1, 0xC) = AT(float, a2, 0xC);
    AT(float, a1, 0x10) = AT(float, a2, 0x10);
    AT(float, a2, 0x0) = v1;
    AT(float, a2, 0x4) = v2;
    AT(float, a2, 0x8) = v3;
    AT(float, a2, 0xC) = v4;
    AT(float, a2, 0x10) = v5;
}

// @fn 0x0056A9B0 void(ecx)
extern "C" void aGEN_Array_SetAllocated_0056A9B0(aGEN_Array* self)
{
    self->allocated = 1;
}

// @fn 0x0056A9C0 eax(ecx)
extern "C" word_t aGEN_Array_IsAllocated_0056A9C0(aGEN_Array* self)
{
    return (word_t)self->allocated;
}

// @fn 0x0056A9D0 void(ecx)
extern "C" void aGEN_Array_UpdateSize_0056A9D0(aGEN_Array* self)
{
    self->size = (int32_t)(((((word_t)self->high) - ((word_t)self->low)) + 1));
}

// @fn 0x0056AA60 eax(ecx)
extern "C" void* cGEN_CharArray_Ctor_0056AA60(cGEN_CharArray* self)
{
    aGEN_Array_Ctor_0056AA20(self);
    self->vtable = (void**)vt_cGEN_CharArray_006672AC;
    self->data = nullptr;
    return self;
}

// @fn 0x0056AAA0 void(ecx,s0)
extern "C" void cGEN_CharArray_AllocData_0056AAA0(cGEN_CharArray* self, word_t a1)
{
    self->data = (char*)(Mem_Alloc_00580ED0(a1));
}

// @fn 0x0056AAC0 void(ecx)
extern "C" void cGEN_CharArray_FreeData_0056AAC0(cGEN_CharArray* self)
{
    Mem_Free_00580EF0(((word_t)self->data));
    self->data = nullptr;
}

// @fn 0x0057A1D0 eax(ecx)
extern "C" void* ListItem_t_ListItem_t_0057A1D0(ListItem_t* self)
{
    self->prev = nullptr;
    self->next = nullptr;
    return self;
}

// @fn 0x0057A2A0 void(ecx)
extern "C" void List_t_Clear_0057A2A0(List_t* self)
{
    self->Count = 0;
    self->Head = nullptr;
    self->Tail = nullptr;
}

// @fn 0x00586850 eax(ecx,s0,s1,s2,s3,s4:b)
extern "C" void* InitParamNode_00586850(void* self, word_t a1, word_t a2, word_t a3, uint8_t* a4, uint8_t a5)
{
    AT(word_t, self, 0x0) = a1;
    AT(word_t, self, 0x8) = a3;
    AT(word_t, self, 0x4) = a2;
    AT(word_t, self, 0xC) = AT(word_t, a4, 0x0);
    AT(word_t, self, 0x10) = AT(word_t, a4, 0x4);
    AT(word_t, self, 0x14) = AT(word_t, a4, 0x8);
    AT(uint8_t, self, 0x18) = (uint8_t)((uint8_t)a5);
    AT(uint8_t, self, 0x19) = 0;
    return self;
}

// @fn 0x00587E80 void(s0,s1)
extern "C" void SwapVectorContents_00587E80(uint8_t* a1, uint8_t* a2)
{
    word_t v1 = AT(word_t, a1, 0x4);
    AT(word_t, a1, 0x4) = AT(word_t, a2, 0x4);
    AT(word_t, a2, 0x4) = v1;
    word_t v4 = AT(word_t, a1, 0x8);
    AT(word_t, a1, 0x8) = AT(word_t, a2, 0x8);
    AT(word_t, a2, 0x8) = v4;
    word_t v6 = AT(word_t, a1, 0xC);
    AT(word_t, a1, 0xC) = AT(word_t, a2, 0xC);
    AT(word_t, a2, 0xC) = v6;
}

// @fn 0x00632980 eax()
extern "C" word_t StaticInit_6DE13C_00632980()
{
    SortedArray_t_SortedArray_t_0041F150(g_GraphNodeNames_006DE13C);
    word_t v2 = (word_t)atexit(StaticDtorGraph_006357C0);
    return v2;
}

// @fn 0x00632E10 eax()
extern "C" word_t StaticInit_6EE8F8_00632E10()
{
    String_t_String_t_005FDE50(g_006EE8F8, (word_t)g_0065A9D4);
    word_t v2 = (word_t)atexit(StaticDtorAudioDir_00635AD0);
    return v2;
}

// @fn 0x00632E30 eax()
extern "C" word_t StaticInit_6EE900_00632E30()
{
    String_t_String_t_005FDE50(g_AudioFolder_006EE900, (word_t)g_0065A9E0);
    word_t v2 = (word_t)atexit(StaticDtorAudioPcDir_00635AE0);
    return v2;
}

// @fn 0x00632E80 eax()
extern "C" word_t StaticInit_6F9D88_00632E80()
{
    AT(word_t, g_006F9D8C, 0) = ListCreateHead_005841D0();
    AT(word_t, g_006F9D90, 0) = 0;
    word_t v2 = (word_t)atexit(StaticDtorAdxStreamList_00635B00);
    return v2;
}

// @fn 0x00633040 eax()
extern "C" word_t StaticInit_704A3C_00633040()
{
    AT(word_t, g_00704A40, 0) = ListCreateHead_005841D0();
    AT(word_t, g_00704A44, 0) = 0;
    word_t v2 = (word_t)atexit(StaticDtorBufferedSoundList_00635B70);
    return v2;
}

// @fn 0x00633310 eax()
extern "C" word_t StaticInit_7575D4_00633310()
{
    String_t_String_t_005FDE50(g_Leader1Name_007575D4, (word_t)g_0063BE60);
    word_t v2 = (word_t)atexit(StaticDtorLeader1Name_00635D20);
    return v2;
}

// @fn 0x00633330 eax()
extern "C" word_t StaticInit_7575FC_00633330()
{
    String_t_String_t_005FDE50(g_Leader2Name_007575FC, (word_t)g_0065C354);
    word_t v2 = (word_t)atexit(StaticDtorLeader2Name_00635D30);
    return v2;
}

// @fn 0x00633350 eax()
extern "C" word_t StaticInit_75759C_00633350()
{
    String_t_String_t_005FDE50(g_Leader3Name_0075759C, (word_t)g_0065C35C);
    word_t v2 = (word_t)atexit(StaticDtorLeader3Name_00635D40);
    return v2;
}

// @fn 0x00633370 eax()
extern "C" word_t StaticInit_758660_00633370()
{
    String_t_String_t_005FDE50(g_Leader4Name_00758660, (word_t)g_0065C364);
    word_t v2 = (word_t)atexit(StaticDtorLeader4Name_00635D50);
    return v2;
}

// @fn 0x00633390 eax()
extern "C" word_t StaticInit_758638_00633390()
{
    String_t_String_t_005FDDF0(g_PathBuffer_00758638, 100);
    word_t v2 = (word_t)atexit(StaticDtorEntityLineBuffer_00635D60);
    return v2;
}

// @fn 0x00633600 eax()
extern "C" word_t StaticInit_7596D4_00633600()
{
    String_t_String_t_005FDA60(g_CashName3_007596D4);
    word_t v2 = (word_t)atexit(StaticDtorPathString_7596D4_00635FA0);
    return v2;
}

// @fn 0x00633620 eax()
extern "C" word_t StaticInit_7597B4_00633620()
{
    String_t_String_t_005FDA60(g_CharPakFolder_007597B4);
    word_t v2 = (word_t)atexit(StaticDtorPathGLOBALCHARPAK_00635FB0);
    return v2;
}

// @fn 0x00633640 eax()
extern "C" word_t StaticInit_7597AC_00633640()
{
    String_t_String_t_005FDA60(g_GlobalFolder_007597AC);
    word_t v2 = (word_t)atexit(StaticDtorPathLevelsGlobal_00635FC0);
    return v2;
}

// @fn 0x00633660 eax()
extern "C" word_t StaticInit_759794_00633660()
{
    String_t_String_t_005FDA60(g_PathSlot_00759794);
    word_t v2 = (word_t)atexit(StaticDtorPathString_759794_00635FD0);
    return v2;
}

// @fn 0x00633680 eax()
extern "C" word_t StaticInit_75962C_00633680()
{
    String_t_String_t_005FDA60(g_CashModelPath_0075962C);
    word_t v2 = (word_t)atexit(StaticDtorPathGlobalCashPcMdl_00635FE0);
    return v2;
}

// @fn 0x006336A0 eax()
extern "C" word_t StaticInit_7596DC_006336A0()
{
    String_t_String_t_005FDA60(g_CashTexturePath_007596DC);
    word_t v2 = (word_t)atexit(StaticDtorPathGlobalCashPcTex_00635FF0);
    return v2;
}

// @fn 0x006336C0 eax()
extern "C" word_t StaticInit_75961C_006336C0()
{
    String_t_String_t_005FDA60(g_GlobalDataFolder_0075961C);
    word_t v2 = (word_t)atexit(StaticDtorPathGlobalIni_00636000);
    return v2;
}

// @fn 0x006336E0 eax()
extern "C" word_t StaticInit_759764_006336E0()
{
    String_t_String_t_005FDA60(g_00759764);
    word_t v2 = (word_t)atexit(StaticDtorPathGlobalCollisions_00636010);
    return v2;
}

// @fn 0x00633700 eax()
extern "C" word_t StaticInit_75967C_00633700()
{
    String_t_String_t_005FDA60(g_0075967C);
    word_t v2 = (word_t)atexit(StaticDtorPathLevelsGlobalAnimations_00636020);
    return v2;
}

// @fn 0x00633720 eax()
extern "C" word_t StaticInit_7596AC_00633720()
{
    String_t_String_t_005FDA60(g_007596AC);
    word_t v2 = (word_t)atexit(StaticDtorPathGlobalTextures_00636030);
    return v2;
}

// @fn 0x00633740 eax()
extern "C" word_t StaticInit_75981C_00633740()
{
    String_t_String_t_005FDA60(g_0075981C);
    word_t v2 = (word_t)atexit(StaticDtorPathGlobalModels_00636040);
    return v2;
}

// @fn 0x00633760 eax()
extern "C" word_t StaticInit_7595CC_00633760()
{
    String_t_String_t_005FDA60(g_007595CC);
    word_t v2 = (word_t)atexit(StaticDtorPathGlobalPak_00636050);
    return v2;
}

// @fn 0x00633780 eax()
extern "C" word_t StaticInit_7595E4_00633780()
{
    String_t_String_t_005FDA60(g_LevelsPath_007595E4);
    word_t v2 = (word_t)atexit(StaticDtorPathLevels_00636060);
    return v2;
}

// @fn 0x006337A0 eax()
extern "C" word_t StaticInit_75971C_006337A0()
{
    String_t_String_t_005FDA60(g_LevelScriptFolder_0075971C);
    word_t v2 = (word_t)atexit(StaticDtorPathScripts_00636070);
    return v2;
}

// @fn 0x006337C0 eax()
extern "C" word_t StaticInit_75980C_006337C0()
{
    String_t_String_t_005FDA60(g_String_0075980C);
    word_t v2 = (word_t)atexit(StaticDtorPathScreenShots_00636080);
    return v2;
}

// @fn 0x006337E0 eax()
extern "C" word_t StaticInit_75969C_006337E0()
{
    String_t_String_t_005FDA60(g_MovieDirectory_0075969C);
    word_t v2 = (word_t)atexit(StaticDtorPathMovies_00636090);
    return v2;
}

// @fn 0x00633800 eax()
extern "C" word_t StaticInit_7595C4_00633800()
{
    String_t_String_t_005FDA60(g_SoundVolumesFileName_007595C4);
    word_t v2 = (word_t)atexit(StaticDtorPathAITYPEDATAIni_006360A0);
    return v2;
}

// @fn 0x00633820 eax()
extern "C" word_t StaticInit_75970C_00633820()
{
    String_t_String_t_005FDA60(g_CommsFileName_0075970C);
    word_t v2 = (word_t)atexit(StaticDtorPathCOMMUNICATIONSIni_006360B0);
    return v2;
}

// @fn 0x00633840 eax()
extern "C" word_t StaticInit_759664_00633840()
{
    String_t_String_t_005FDA60(g_00759664);
    word_t v2 = (word_t)atexit(StaticDtorPathAiTestIni_006360C0);
    return v2;
}

// @fn 0x00633860 eax()
extern "C" word_t StaticInit_75975C_00633860()
{
    String_t_String_t_005FDA60(g_0075975C);
    word_t v2 = (word_t)atexit(StaticDtorPathAnimTestIni_006360D0);
    return v2;
}

// @fn 0x00633880 eax()
extern "C" word_t StaticInit_75957C_00633880()
{
    String_t_String_t_005FDA60(g_EntityTypeFileName_0075957C);
    word_t v2 = (word_t)atexit(StaticDtorPathEntityTypeDataIni_006360E0);
    return v2;
}

// @fn 0x006338A0 eax()
extern "C" word_t StaticInit_759694_006338A0()
{
    String_t_String_t_005FDA60(g_PhysicsTypeDataFileName_00759694);
    word_t v2 = (word_t)atexit(StaticDtorPathPhysicsTypeDataIni_006360F0);
    return v2;
}

// @fn 0x006338C0 eax()
extern "C" word_t StaticInit_759784_006338C0()
{
    String_t_String_t_005FDA60(g_TextureAnimFileName_00759784);
    word_t v2 = (word_t)atexit(StaticDtorPathTEXANIMGlg_00636100);
    return v2;
}

// @fn 0x006338E0 eax()
extern "C" word_t StaticInit_759654_006338E0()
{
    String_t_String_t_005FDA60(g_00759654);
    word_t v2 = (word_t)atexit(StaticDtorPathNavTypeDataIni_00636110);
    return v2;
}

// @fn 0x00633900 eax()
extern "C" word_t StaticInit_759724_00633900()
{
    String_t_String_t_005FDA60(g_CollisionFileName_00759724);
    word_t v2 = (word_t)atexit(StaticDtorPathCollisionsPcCol_00636120);
    return v2;
}

// @fn 0x00633920 eax()
extern "C" word_t StaticInit_75964C_00633920()
{
    String_t_String_t_005FDA60(g_InstFileName_0075964C);
    word_t v2 = (word_t)atexit(StaticDtorPathEntityPcInst_00636130);
    return v2;
}

// @fn 0x00633940 eax()
extern "C" word_t StaticInit_7595A4_00633940()
{
    String_t_String_t_005FDA60(g_GraphName_007595A4);
    word_t v2 = (word_t)atexit(StaticDtorPathMapaiPcGrf_00636140);
    return v2;
}

// @fn 0x00633960 eax()
extern "C" word_t StaticInit_7596A4_00633960()
{
    String_t_String_t_005FDA60(g_007596A4);
    word_t v2 = (word_t)atexit(StaticDtorPathSniperGrf_00636150);
    return v2;
}

// @fn 0x00633980 eax()
extern "C" word_t StaticInit_7596FC_00633980()
{
    String_t_String_t_005FDA60(g_InterestingSoundsFileName_007596FC);
    word_t v2 = (word_t)atexit(StaticDtorPathAISOUNDSIni_00636160);
    return v2;
}

// @fn 0x006339A0 eax()
extern "C" word_t StaticInit_75953C_006339A0()
{
    String_t_String_t_005FDA60(g_EntitySoundFileName_0075953C);
    word_t v2 = (word_t)atexit(StaticDtorPathENTITYSTATESOUNDSIni_00636170);
    return v2;
}

// @fn 0x006339C0 eax()
extern "C" word_t StaticInit_759824_006339C0()
{
    String_t_String_t_005FDA60(g_ShotTypesFileName_00759824);
    word_t v2 = (word_t)atexit(StaticDtorPathSHOTTYPEDATAIni_00636180);
    return v2;
}

// @fn 0x006339E0 eax()
extern "C" word_t StaticInit_7595FC_006339E0()
{
    String_t_String_t_005FDA60(g_WeaponTypesFileName_007595FC);
    word_t v2 = (word_t)atexit(StaticDtorPathWEAPONTYPEDATAIni_00636190);
    return v2;
}

// @fn 0x00633A00 eax()
extern "C" word_t StaticInit_7595D4_00633A00()
{
    String_t_String_t_005FDA60(g_LevelScriptExtension_007595D4);
    word_t v2 = (word_t)atexit(StaticDtorPathMls_006361A0);
    return v2;
}

// @fn 0x00633A20 eax()
extern "C" word_t StaticInit_7596BC_00633A20()
{
    String_t_String_t_005FDA60(g_LevelSettingsFile_007596BC);
    word_t v2 = (word_t)atexit(StaticDtorPathLevelSetupIni_006361B0);
    return v2;
}
