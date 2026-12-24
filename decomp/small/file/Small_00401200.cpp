// Small straight-line functions of the file code: getters, setters, wrappers.
// Written by tools/autooracle/lift.py from the machine code.
#include "mh2/types.h"
#include "mh2/crt.h"
#include "mh2/classes/CIniFileHandler.h"
#include "mh2/classes/CInstanceDataWriter_t.h"
#include "mh2/classes/CompressedMemoryStream.h"
#include "mh2/classes/MemoryBufferedStream.h"
#include "mh2/classes/SimpleSectorReadable.h"

extern "C" {
word_t RawFile_Open_0053BCC0(word_t, word_t);
uint8_t* GetHeap_00580E30();
word_t Heap_t_Alloc_00580C30(void*, word_t);
void Heap_t_Free_00580D80(void*, word_t);
word_t inflateEnd_00611650(void*);
void CIniFileHandler_ReadQuotedString_0053BF40(void*, word_t);
void CIniFileHandler_SkipBlanks_0053B9B0(void*);
word_t CIniFileHandler_ReadFloat2_0053B4C0(void*, void*, void*);
void CIniFileHandler_ReadFloat_0053B260(void*, word_t);
void CIniFileHandler_ReadThreeStringVec2String_0053C590(void*, word_t, word_t, word_t, word_t, word_t, word_t, word_t);
void String_t_String_t_005FDE20(void*, word_t);
void String_t_AssignString_005FDD40(void*, word_t);
void String_t_AppendCString_005FE000(void*, word_t);
word_t HashStringUpper_005890A0(word_t);
uint8_t* CInstanceDataWriter_t_WriteString_005876D0(void*, word_t);
void String_t_String_t_005FDA60(void*);
void StaticDtorPathPicturesMiscDamageBmp_00636520();
void StaticDtorPathGlobalInitscriptsPCEXECUTIONDATATxt_00636530();
void StaticDtorPathGlobalInitscriptsEXECUTIONDECALDATATxt_00636540();
void StaticDtorPathGlobalInitscriptsMELEEDECALDATATxt_00636550();
void StaticDtorPathGAMEGXT_00636560();
void StaticDtorPathGAMEFREGXT_00636580();
void StaticDtorPathGAMEITAGXT_00636590();
void StaticDtorPathGAMESPAGXT_006365A0();
void StaticDtorPathGAMERUSGXT_006365B0();
void Sub_006365C0();
void String_t_Dtor_005FDB40(void*);
extern uint8_t g_0065992C[];
extern uint8_t vt_BufferedStream_00661CFC[];
extern uint8_t vt_CIniFileHandler_00661D5C[];
extern uint8_t g_00668580[];
extern uint8_t g_00668584[];
extern uint8_t g_00668588[];
extern uint8_t g_006A0390[];
extern uint8_t g_LevelFolders_006EB580[];
extern uint8_t g_LevelNumber_006ECBA0[];
extern uint8_t g_MeleeDecalFileName_0075954C[];
extern uint8_t g_ExecutionDecalFileName_0075956C[];
extern uint8_t g_EntityTypeFileName_0075957C[];
extern uint8_t g_SoundVolumesFileName_007595C4[];
extern uint8_t g_007595CC[];
extern uint8_t g_TextFileFrench_007595DC[];
extern uint8_t g_LevelsPath_007595E4[];
extern uint8_t g_GlobalDataFolder_0075961C[];
extern uint8_t g_CashModelPath_0075962C[];
extern uint8_t g_InstFileName_0075964C[];
extern uint8_t g_00759654[];
extern uint8_t g_00759664[];
extern uint8_t g_TextFileSpanish_00759674[];
extern uint8_t g_0075967C[];
extern uint8_t g_ExecutionDataFileName_00759684[];
extern uint8_t g_PhysicsTypeDataFileName_00759694[];
extern uint8_t g_MovieDirectory_0075969C[];
extern uint8_t g_007596AC[];
extern uint8_t g_CashName3_007596D4[];
extern uint8_t g_CashTexturePath_007596DC[];
extern uint8_t g_TextFileEnglish_00759704[];
extern uint8_t g_CommsFileName_0075970C[];
extern uint8_t g_LevelScriptFolder_0075971C[];
extern uint8_t g_CollisionFileName_00759724[];
extern uint8_t g_TextFileLanguage6_00759754[];
extern uint8_t g_0075975C[];
extern uint8_t g_00759764[];
extern uint8_t g_00759774[];
extern uint8_t g_TextureAnimFileName_00759784[];
extern uint8_t g_PathSlot_00759794[];
extern uint8_t g_GlobalFolder_007597AC[];
extern uint8_t g_CharPakFolder_007597B4[];
extern uint8_t g_TextFileItalian_007597DC[];
extern uint8_t g_String_0075980C[];
extern uint8_t g_0075981C[];
}
// @abi 0x0053BCC0 eax(s0,s1)
// @abi 0x00580E30 eax()
// @abi 0x00580C30 eax(ecx,s0)
// @abi 0x00580D80 void(ecx,s0)
// @abi 0x00611650 eax(s0)
// @abi 0x0053BF40 void(ecx,s0)
// @abi 0x0053B9B0 void(ecx)
// @abi 0x0053B4C0 eax(ecx,s0,s1)
// @abi 0x0053B260 eax(ecx,s0)
// @abi 0x0053C590 void(ecx,s0,s1,s2,s3,s4,s5,s6)
// @abi 0x005FDE20 eax(ecx,s0)
// @abi 0x005FDD40 eax(ecx,s0)
// @abi 0x005FE000 eax(ecx,s0)
// @abi 0x005890A0 eax(s0)
// @abi 0x005876D0 eax(ecx,s0)
// @abi 0x005FDA60 eax(ecx)
// @abi 0x00636520 eax()
// @abi 0x00636530 eax()
// @abi 0x00636540 eax()
// @abi 0x00636550 eax()
// @abi 0x00636560 eax()
// @abi 0x00636580 eax()
// @abi 0x00636590 eax()
// @abi 0x006365A0 eax()
// @abi 0x006365B0 eax()
// @abi 0x006365C0 void()
// @abi 0x005FDB40 void(ecx)

// @fn 0x00401200 eax(s0,s1)
extern "C" word_t Sub_00401200(word_t a1, word_t a2)
{
    return a2;
}

// @fn 0x004CFEB0 al(s0,s1)
extern "C" uint8_t SectorFile_Open_004CFEB0(word_t a1, uint8_t* a2)
{
    word_t v1 = RawFile_Open_0053BCC0(a1, 1);
    AT(word_t, a2, 0x0) = v1;
    return v1 != 0;
}

// @fn 0x004CFFF0 void(ecx,s0)
extern "C" void SimpleSectorReadable_SetReadResult_004CFFF0(SimpleSectorReadable* self, word_t a1)
{
    self->state = (int32_t)((((a1 != -1) + (a1 != -1)) + -1));
}

// @fn 0x004D0010 al(ecx,s0)
extern "C" uint8_t SimpleSectorReadable_Seek_004D0010(SimpleSectorReadable* self, word_t a1)
{
    self->position = (uint32_t)((a1 << 11));
    return 1;
}

// @fn 0x0053AC60 eax(ecx)
extern "C" word_t MemoryBufferedStream_GetSize_0053AC60(MemoryBufferedStream* self)
{
    return (word_t)self->size;
}

// @fn 0x0053ACB0 void(ecx,s0)
extern "C" void MemoryBufferedStream_Seek_0053ACB0(MemoryBufferedStream* self, word_t a1)
{
    self->position = a1;
}

// @fn 0x0053AEA0 eax(s0,s1,s2)
extern "C" word_t Zlib_Alloc_0053AEA0(word_t a1, word_t a2, word_t a3)
{
    uint8_t* v1 = GetHeap_00580E30();
    return Heap_t_Alloc_00580C30(v1, (a2 * a3));
}

// @fn 0x0053AEC0 void(s0,s1)
extern "C" void Zlib_Free_0053AEC0(word_t a1, word_t a2)
{
    Heap_t_Free_00580D80(GetHeap_00580E30(), a2);
}

// @fn 0x0053AEE0 eax(ecx)
extern "C" void* CIniFileHandler_CIniFileHandler_0053AEE0(CIniFileHandler* self)
{
    self->vtable = (void**)vt_CIniFileHandler_00661D5C;
    self->buffer = nullptr;
    self->allocation = nullptr;
    self->stream = nullptr;
    self->readPosition = 0;
    self->unk_124 = -1;
    return self;
}

// @fn 0x0053AF10 void(ecx)
extern "C" void Sub_0053AF10(CIniFileHandler* self)
{
    self->vtable = (void**)vt_CIniFileHandler_00661D5C;
}

// @fn 0x0053AF80 void(ecx)
extern "C" void CIniFileHandler_TerminateBuffer_0053AF80(CIniFileHandler* self)
{
    AT(uint8_t, (((uint8_t*)self->buffer) + ((word_t)self->fileSize)), 0x0) = 32;
    AT(uint8_t, (((uint8_t*)self->buffer) + ((word_t)self->fileSize)), 0x1) = 10;
}

// @fn 0x0053BA70 eax(ecx)
extern "C" word_t CompressedMemoryStream_GetSize_0053BA70(CompressedMemoryStream* self)
{
    return (word_t)self->size;
}

// @fn 0x0053BBA0 eax(ecx)
extern "C" word_t CompressedMemoryStream_Close_0053BBA0(CompressedMemoryStream* self)
{
    return inflateEnd_00611650(((uint8_t*)self + 0x101C));
}

// @fn 0x0053C390 void(ecx,s0,s1,s2,s3)
extern "C" void CIniFileHandler_ReadStringTwoVec2Float_0053C390(CIniFileHandler* self, word_t a1, uint8_t* a2, uint8_t* a3, word_t a4)
{
    CIniFileHandler_ReadQuotedString_0053BF40(self, a1);
    CIniFileHandler_SkipBlanks_0053B9B0(self);
    word_t v3 = CIniFileHandler_ReadFloat2_0053B4C0(self, a2, (a2 + 0x4));
    self->tokenPosition = (int32_t)((((word_t)self->tokenPosition) + v3));
    word_t v5 = CIniFileHandler_ReadFloat2_0053B4C0(self, a3, (a3 + 0x4));
    self->tokenPosition = (int32_t)((((word_t)self->tokenPosition) + v5));
    CIniFileHandler_ReadFloat_0053B260(self, a4);
}

// @fn 0x0053C630 void(ecx,s0,s1,s2,s3,s4,s5,s6,s7,s8)
extern "C" void CIniFileHandler_ReadFourStringVec2String_0053C630(CIniFileHandler* self, word_t a1, word_t a2, word_t a3, word_t a4, word_t a5, word_t a6, word_t a7, uint8_t* a8, word_t a9)
{
    CIniFileHandler_ReadThreeStringVec2String_0053C590(self, a1, a2, a3, a4, a5, a6, a7);
    word_t v2 = CIniFileHandler_ReadFloat2_0053B4C0(self, a8, (a8 + 0x4));
    self->tokenPosition = (int32_t)((((word_t)self->tokenPosition) + v2));
    CIniFileHandler_ReadQuotedString_0053BF40(self, a9);
    CIniFileHandler_SkipBlanks_0053B9B0(self);
}

// @fn 0x0053CE50 eax(s0)
extern "C" void* Paths_GetCashModel_0053CE50(uint8_t* a1)
{
    String_t_String_t_005FDE20(a1, (word_t)g_CashModelPath_0075962C);
    return a1;
}

// @fn 0x0053CE90 eax(s0)
extern "C" void* Paths_GetCashTexture_0053CE90(uint8_t* a1)
{
    String_t_String_t_005FDE20(a1, (word_t)g_CashTexturePath_007596DC);
    return a1;
}

// @fn 0x0053CED0 eax(s0)
extern "C" void* Paths_GetCashName3_0053CED0(uint8_t* a1)
{
    String_t_String_t_005FDE20(a1, (word_t)g_CashName3_007596D4);
    return a1;
}

// @fn 0x0053CF10 eax()
extern "C" void* Paths_GetLevelFolder_0053CF10()
{
    String_t_AssignString_005FDD40(g_PathSlot_00759794, (word_t)g_LevelsPath_007595E4);
    word_t v2 = AT(word_t, g_LevelNumber_006ECBA0, 0);
    String_t_AppendCString_005FE000(g_PathSlot_00759794, (word_t)(g_LevelFolders_006EB580 + ((v2 + (v2 * 4)) * 4)));
    String_t_AppendCString_005FE000(g_PathSlot_00759794, (word_t)g_0065992C);
    return g_PathSlot_00759794;
}

// @fn 0x005877A0 eax(ecx,s0,s1)
extern "C" void* CInstanceDataWriter_t_WriteIntParam_005877A0(CInstanceDataWriter_t* self, word_t a1, word_t a2)
{
    word_t v1 = HashStringUpper_005890A0(a1);
    AT(word_t, AT(uint8_t*, ((uint8_t*)self->cursor), 0x0), 0x0) = v1;
    uint8_t* v4 = ((uint8_t*)self->cursor);
    AT(word_t, v4, 0x0) = (AT(word_t, v4, 0x0) + 4);
    uint8_t* v6 = CInstanceDataWriter_t_WriteString_005876D0(self, (word_t)g_00668588);
    AT(word_t, AT(uint8_t*, ((uint8_t*)self->cursor), 0x0), 0x0) = a2;
    uint8_t* v9 = ((uint8_t*)self->cursor);
    AT(word_t, v9, 0x0) = (AT(word_t, v9, 0x0) + 4);
    return (v6 + 0x4) + 0x4;
}

// @fn 0x005877E0 eax(ecx,s0,s1)
extern "C" void* CInstanceDataWriter_t_WriteFloatParam_005877E0(CInstanceDataWriter_t* self, word_t a1, float a2)
{
    word_t v1 = HashStringUpper_005890A0(a1);
    AT(word_t, AT(uint8_t*, ((uint8_t*)self->cursor), 0x0), 0x0) = v1;
    uint8_t* v4 = ((uint8_t*)self->cursor);
    AT(word_t, v4, 0x0) = (AT(word_t, v4, 0x0) + 4);
    uint8_t* v6 = CInstanceDataWriter_t_WriteString_005876D0(self, (word_t)g_00668584);
    uint8_t* v7 = ((uint8_t*)self->cursor);
    uint8_t* v8 = AT(uint8_t*, v7, 0x0);
    AT(float, v8, 0x0) = a2;
    AT(uint8_t*, v7, 0x0) = (v8 + 0x4);
    return (v6 + 0x4) + 0x4;
}

// @fn 0x00587820 eax(ecx,s0,s1:b)
extern "C" void* CInstanceDataWriter_t_WriteBoolParam_00587820(CInstanceDataWriter_t* self, word_t a1, uint8_t a2)
{
    word_t v1 = HashStringUpper_005890A0(a1);
    AT(word_t, AT(uint8_t*, ((uint8_t*)self->cursor), 0x0), 0x0) = v1;
    uint8_t* v4 = ((uint8_t*)self->cursor);
    AT(word_t, v4, 0x0) = (AT(word_t, v4, 0x0) + 4);
    uint8_t* v6 = CInstanceDataWriter_t_WriteString_005876D0(self, (word_t)g_00668580);
    AT(word_t, AT(uint8_t*, ((uint8_t*)self->cursor), 0x0), 0x0) = (uint8_t)a2;
    uint8_t* v9 = ((uint8_t*)self->cursor);
    AT(word_t, v9, 0x0) = (AT(word_t, v9, 0x0) + 4);
    return (v6 + 0x4) + 0x4;
}

// @fn 0x00588CA0 eax(ecx,s0)
extern "C" void* CInstanceDataWriter_t_CInstanceDataWriter_t_00588CA0(CInstanceDataWriter_t* self, word_t a1)
{
    self->cursor = (void**)(a1);
    return self;
}

// @fn 0x00634100 eax()
extern "C" word_t StaticInitPathPicturesMiscDamageBmp_00634100()
{
    String_t_String_t_005FDA60(g_00759774);
    word_t v2 = (word_t)atexit(StaticDtorPathPicturesMiscDamageBmp_00636520);
    return v2;
}

// @fn 0x00634120 eax()
extern "C" word_t StaticInitPathGlobalInitscriptsPCEXECUTIONDATATxt_00634120()
{
    String_t_String_t_005FDA60(g_ExecutionDataFileName_00759684);
    word_t v2 = (word_t)atexit(StaticDtorPathGlobalInitscriptsPCEXECUTIONDATATxt_00636530);
    return v2;
}

// @fn 0x00634140 eax()
extern "C" word_t StaticInitPathGlobalInitscriptsEXECUTIONDECALDATATxt_00634140()
{
    String_t_String_t_005FDA60(g_ExecutionDecalFileName_0075956C);
    word_t v2 = (word_t)atexit(StaticDtorPathGlobalInitscriptsEXECUTIONDECALDATATxt_00636540);
    return v2;
}

// @fn 0x00634160 eax()
extern "C" word_t StaticInitPathGlobalInitscriptsMELEEDECALDATATxt_00634160()
{
    String_t_String_t_005FDA60(g_MeleeDecalFileName_0075954C);
    word_t v2 = (word_t)atexit(StaticDtorPathGlobalInitscriptsMELEEDECALDATATxt_00636550);
    return v2;
}

// @fn 0x00634180 eax()
extern "C" word_t StaticInitPathGAMEGXT_00634180()
{
    String_t_String_t_005FDA60(g_TextFileEnglish_00759704);
    word_t v2 = (word_t)atexit(StaticDtorPathGAMEGXT_00636560);
    return v2;
}

// @fn 0x006341C0 eax()
extern "C" word_t StaticInitPathGAMEFREGXT_006341C0()
{
    String_t_String_t_005FDA60(g_TextFileFrench_007595DC);
    word_t v2 = (word_t)atexit(StaticDtorPathGAMEFREGXT_00636580);
    return v2;
}

// @fn 0x006341E0 eax()
extern "C" word_t StaticInitPathGAMEITAGXT_006341E0()
{
    String_t_String_t_005FDA60(g_TextFileItalian_007597DC);
    word_t v2 = (word_t)atexit(StaticDtorPathGAMEITAGXT_00636590);
    return v2;
}

// @fn 0x00634200 eax()
extern "C" word_t StaticInitPathGAMESPAGXT_00634200()
{
    String_t_String_t_005FDA60(g_TextFileSpanish_00759674);
    word_t v2 = (word_t)atexit(StaticDtorPathGAMESPAGXT_006365A0);
    return v2;
}

// @fn 0x00634220 eax()
extern "C" word_t StaticInitPathGAMERUSGXT_00634220()
{
    String_t_String_t_005FDA60(g_TextFileLanguage6_00759754);
    word_t v2 = (word_t)atexit(StaticDtorPathGAMERUSGXT_006365B0);
    return v2;
}

// @fn 0x00634240 eax()
extern "C" word_t Sub_00634240()
{
    word_t v1 = (word_t)atexit(Sub_006365C0);
    return v1;
}

// @fn 0x00635F90 void()
extern "C" void StaticDtorBufferedStream_00635F90()
{
    AT(uint8_t*, g_006A0390, 0) = vt_BufferedStream_00661CFC;
}

// @fn 0x00635FA0 void()
extern "C" void StaticDtorPathString_7596D4_00635FA0()
{
    String_t_Dtor_005FDB40(g_CashName3_007596D4);
}

// @fn 0x00635FB0 void()
extern "C" void StaticDtorPathGLOBALCHARPAK_00635FB0()
{
    String_t_Dtor_005FDB40(g_CharPakFolder_007597B4);
}

// @fn 0x00635FC0 void()
extern "C" void StaticDtorPathLevelsGlobal_00635FC0()
{
    String_t_Dtor_005FDB40(g_GlobalFolder_007597AC);
}

// @fn 0x00635FD0 void()
extern "C" void StaticDtorPathString_759794_00635FD0()
{
    String_t_Dtor_005FDB40(g_PathSlot_00759794);
}

// @fn 0x00635FE0 void()
extern "C" void StaticDtorPathGlobalCashPcMdl_00635FE0()
{
    String_t_Dtor_005FDB40(g_CashModelPath_0075962C);
}

// @fn 0x00635FF0 void()
extern "C" void StaticDtorPathGlobalCashPcTex_00635FF0()
{
    String_t_Dtor_005FDB40(g_CashTexturePath_007596DC);
}

// @fn 0x00636000 void()
extern "C" void StaticDtorPathGlobalIni_00636000()
{
    String_t_Dtor_005FDB40(g_GlobalDataFolder_0075961C);
}

// @fn 0x00636010 void()
extern "C" void StaticDtorPathGlobalCollisions_00636010()
{
    String_t_Dtor_005FDB40(g_00759764);
}

// @fn 0x00636020 void()
extern "C" void StaticDtorPathLevelsGlobalAnimations_00636020()
{
    String_t_Dtor_005FDB40(g_0075967C);
}

// @fn 0x00636030 void()
extern "C" void StaticDtorPathGlobalTextures_00636030()
{
    String_t_Dtor_005FDB40(g_007596AC);
}

// @fn 0x00636040 void()
extern "C" void StaticDtorPathGlobalModels_00636040()
{
    String_t_Dtor_005FDB40(g_0075981C);
}

// @fn 0x00636050 void()
extern "C" void StaticDtorPathGlobalPak_00636050()
{
    String_t_Dtor_005FDB40(g_007595CC);
}

// @fn 0x00636060 void()
extern "C" void StaticDtorPathLevels_00636060()
{
    String_t_Dtor_005FDB40(g_LevelsPath_007595E4);
}

// @fn 0x00636070 void()
extern "C" void StaticDtorPathScripts_00636070()
{
    String_t_Dtor_005FDB40(g_LevelScriptFolder_0075971C);
}

// @fn 0x00636080 void()
extern "C" void StaticDtorPathScreenShots_00636080()
{
    String_t_Dtor_005FDB40(g_String_0075980C);
}

// @fn 0x00636090 void()
extern "C" void StaticDtorPathMovies_00636090()
{
    String_t_Dtor_005FDB40(g_MovieDirectory_0075969C);
}

// @fn 0x006360A0 void()
extern "C" void StaticDtorPathAITYPEDATAIni_006360A0()
{
    String_t_Dtor_005FDB40(g_SoundVolumesFileName_007595C4);
}

// @fn 0x006360B0 void()
extern "C" void StaticDtorPathCOMMUNICATIONSIni_006360B0()
{
    String_t_Dtor_005FDB40(g_CommsFileName_0075970C);
}

// @fn 0x006360C0 void()
extern "C" void StaticDtorPathAiTestIni_006360C0()
{
    String_t_Dtor_005FDB40(g_00759664);
}

// @fn 0x006360D0 void()
extern "C" void StaticDtorPathAnimTestIni_006360D0()
{
    String_t_Dtor_005FDB40(g_0075975C);
}

// @fn 0x006360E0 void()
extern "C" void StaticDtorPathEntityTypeDataIni_006360E0()
{
    String_t_Dtor_005FDB40(g_EntityTypeFileName_0075957C);
}

// @fn 0x006360F0 void()
extern "C" void StaticDtorPathPhysicsTypeDataIni_006360F0()
{
    String_t_Dtor_005FDB40(g_PhysicsTypeDataFileName_00759694);
}

// @fn 0x00636100 void()
extern "C" void StaticDtorPathTEXANIMGlg_00636100()
{
    String_t_Dtor_005FDB40(g_TextureAnimFileName_00759784);
}

// @fn 0x00636110 void()
extern "C" void StaticDtorPathNavTypeDataIni_00636110()
{
    String_t_Dtor_005FDB40(g_00759654);
}

// @fn 0x00636120 void()
extern "C" void StaticDtorPathCollisionsPcCol_00636120()
{
    String_t_Dtor_005FDB40(g_CollisionFileName_00759724);
}

// @fn 0x00636130 void()
extern "C" void StaticDtorPathEntityPcInst_00636130()
{
    String_t_Dtor_005FDB40(g_InstFileName_0075964C);
}
