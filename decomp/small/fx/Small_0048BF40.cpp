// Small straight-line functions of the fx code: getters, setters, wrappers.
// Written by tools/autooracle/lift.py from the machine code.
#include "mh2/types.h"
#include "mh2/crt.h"
#include "mh2/classes/BloodSplatConfig_t.h"
#include "mh2/classes/CollectableEffect_t.h"
#include "mh2/classes/FxEmitterBP_c.h"
#include "mh2/classes/FxEmitter_c.h"
#include "mh2/classes/FxInfoAnimTexture_c.h"
#include "mh2/classes/FxInfoAttractLine_c.h"
#include "mh2/classes/FxInfoAttractPt_c.h"
#include "mh2/classes/FxInfoColourRange_c.h"
#include "mh2/classes/FxInfoColour_c.h"
#include "mh2/classes/FxInfoDir_c.h"
#include "mh2/classes/FxInfoEmAngle_c.h"
#include "mh2/classes/FxInfoEmDir_c.h"
#include "mh2/classes/FxInfoEmLife_c.h"
#include "mh2/classes/FxInfoEmPos_c.h"
#include "mh2/classes/FxInfoEmRate_c.h"
#include "mh2/classes/FxInfoEmSize_c.h"
#include "mh2/classes/FxInfoEmSpeed_c.h"
#include "mh2/classes/FxInfoFlat_c.h"
#include "mh2/classes/FxInfoForce_c.h"
#include "mh2/classes/FxInfoFriction_c.h"
#include "mh2/classes/FxInfoGroundCollide_c.h"
#include "mh2/classes/FxInfoJitter_c.h"
#include "mh2/classes/FxInfoManager_t.h"
#include "mh2/classes/FxInfoNoise_c.h"
#include "mh2/classes/FxInfoRotateOffset_c.h"
#include "mh2/classes/FxInfoRotate_c.h"
#include "mh2/classes/FxInfoSize_c.h"
#include "mh2/classes/FxInfoSpriteRect_c.h"
#include "mh2/classes/FxInfoTexCoords_c.h"
#include "mh2/classes/FxInfoWind_c.h"
#include "mh2/classes/FxInfo_c.h"
#include "mh2/classes/FxInterpInfo_c.h"
#include "mh2/classes/FxManager_t.h"
#include "mh2/classes/FxMemoryPool_t.h"
#include "mh2/classes/FxParticle_t.h"
#include "mh2/classes/FxPrim_c.h"
#include "mh2/classes/FxRenderInfo_t.h"
#include "mh2/classes/FxSortEntry_t.h"
#include "mh2/classes/FxSphere_t.h"
#include "mh2/classes/FxSystemBP_t.h"
#include "mh2/classes/FxSystem_t.h"

extern "C" {
void FxManager_t_Update_0057BBA0(void*, word_t, float);
void FxPrimBP_c_FxPrimBP_c_0057C330(void*);
void NullStub_004E1150();
void FxInfo_c_FxInfo_c_005751B0(void*);
void FxInterpInfoFloat_c_FxInterpInfoFloat_c_005795B0(void*);
word_t FxMemoryPool_t_AllocDwords_00575BF0(void*, word_t);
void FxInterpInfo32_c_FxInterpInfo32_c_00579B50(void*);
void FxInterpInfoU255_c_FxInterpInfoU255_c_005799D0(void*);
void FxInterpInfo255_c_FxInterpInfo255_c_00579CD0(void*);
void List_t_AddItem_0057A1E0(void*, word_t);
void ListItem_t_ListItem_t_0057A1D0(void*);
word_t FxManager_t_FindFxSystemBP_0057A3E0(void*, word_t);
word_t FxManager_t_CreateFxSystemFromBP_0057A360(void*, word_t, word_t, word_t, word_t);
word_t FxManager_t_CreateFxSystemFromBPAtPos_0057A980(void*, word_t, word_t, word_t, word_t);
void FxSystem_t_CopyParentMatrix_0057D410(void*);
void FxSystem_t_Stop_0057C870(void*);
uint8_t FxFread_0057DB50(word_t, word_t, word_t);
extern uint8_t vt_FxEmitterBP_c_00667A90[];
extern uint8_t vt_FxInfo_c_00667AF4[];
extern uint8_t vt_FxInfoEmRate_c_00667B0C[];
extern uint8_t vt_FxInfoEmSize_c_00667B24[];
extern uint8_t vt_FxInfoEmSpeed_c_00667B3C[];
extern uint8_t vt_FxInfoEmDir_c_00667B54[];
extern uint8_t vt_FxInfoEmAngle_c_00667B6C[];
extern uint8_t vt_FxInfoEmLife_c_00667B84[];
extern uint8_t vt_FxInfoEmPos_c_00667B9C[];
extern uint8_t vt_FxInfoNoise_c_00667BB4[];
extern uint8_t vt_FxInfoForce_c_00667BCC[];
extern uint8_t vt_FxInfoFriction_c_00667BE4[];
extern uint8_t vt_FxInfoAttractPt_c_00667BFC[];
extern uint8_t vt_FxInfoAttractLine_c_00667C14[];
extern uint8_t vt_FxInfoGroundCollide_c_00667C2C[];
extern uint8_t vt_FxInfoWind_c_00667C44[];
extern uint8_t vt_FxInfoJitter_c_00667C5C[];
extern uint8_t vt_FxInfoColour_c_00667C74[];
extern uint8_t vt_FxInfoSize_c_00667C8C[];
extern uint8_t vt_FxInfoSpriteRect_c_00667CA4[];
extern uint8_t vt_FxInfoRotate_c_00667CBC[];
extern uint8_t vt_FxInfoRotateOffset_c_00667CD4[];
extern uint8_t vt_FxInfoTexCoords_c_00667CEC[];
extern uint8_t vt_FxInfoFlat_c_00667D04[];
extern uint8_t vt_FxInfoDir_c_00667D1C[];
extern uint8_t vt_FxInfoAnimTexture_c_00667D34[];
extern uint8_t vt_FxInfoColourRange_c_00667D4C[];
extern uint8_t vt_FxInterpInfo_c_00667D64[];
extern uint8_t g_00667DBC[];
extern uint8_t vt_FxPrimBP_c_006683D8[];
extern uint8_t vt_FxPrim_c_006683F0[];
extern uint8_t g_0069D9E8[];
extern uint8_t g_Unknown_0075884C[];
extern uint8_t g_0075884E[];
extern uint8_t g_0075884F[];
extern uint8_t g_00758858[];
extern uint8_t g_0075885C[];
extern uint8_t g_00758864[];
extern uint8_t g_FxManager_0076BF38[];
extern uint8_t g_0076C0C4[];
extern uint8_t g_0076C110[];
extern uint8_t g_0076C15C[];
extern uint8_t g_0076EB08[];
}
// @abi 0x0057BBA0 eax(ecx,s0,s1)
// @abi 0x0057C330 eax(ecx)
// @abi 0x004E1150 void()
// @abi 0x005751B0 eax(ecx)
// @abi 0x005795B0 eax(ecx)
// @abi 0x00575BF0 eax(ecx,s0)
// @abi 0x00579B50 eax(ecx)
// @abi 0x005799D0 eax(ecx)
// @abi 0x00579CD0 eax(ecx)
// @abi 0x0057A1E0 void(ecx,s0)
// @abi 0x0057A1D0 eax(ecx)
// @abi 0x0057A3E0 eax(ecx,s0)
// @abi 0x0057A360 eax(ecx,s0,s1,s2,s3)
// @abi 0x0057A980 eax(ecx,s0,s1,s2,s3)
// @abi 0x0057D410 void(ecx)
// @abi 0x0057C870 void(ecx)
// @abi 0x0057DB50 al(s0,s1,s2)

// @fn 0x0048BF40 eax(ecx)
extern "C" void* BloodSplatConfig_t_BloodSplatConfig_t_0048BF40(BloodSplatConfig_t* self)
{
    AT(float, self, 0xCD64) = 0.0f;
    AT(float, self, 0xCD60) = 0.0f;
    AT(float, self, 0xCD5C) = 0.0f;
    AT(float, self, 0xCD58) = 0.0f;
    AT(float, self, 0xCD74) = 0.0f;
    AT(float, self, 0xCD70) = 0.0f;
    AT(float, self, 0xCD6C) = 0.0f;
    AT(float, self, 0xCD68) = 0.0f;
    AT(float, self, 0xCD84) = 0.0f;
    AT(float, self, 0xCD80) = 0.0f;
    AT(float, self, 0xCD7C) = 0.0f;
    AT(float, self, 0xCD78) = 0.0f;
    AT(float, self, 0xCD94) = 0.0f;
    AT(float, self, 0xCD90) = 0.0f;
    AT(float, self, 0xCD8C) = 0.0f;
    AT(float, self, 0xCD88) = 0.0f;
    AT(float, self, 0xCDAC) = 0.0f;
    AT(float, self, 0xCDA8) = 0.0f;
    AT(float, self, 0xCDA4) = 0.0f;
    AT(float, self, 0xCDA0) = 0.0f;
    return self;
}

// @fn 0x004DF870 eax(ecx)
extern "C" void* CollectableEffect_t_Constructor_004DF870(CollectableEffect_t* self)
{
    AT(float, self, 0x8) = 0.0f;
    AT(float, self, 0x4) = 0.0f;
    AT(float, self, 0x14) = 0.0f;
    AT(float, self, 0x10) = 0.0f;
    AT(float, self, 0x1C) = 0.0f;
    AT(float, self, 0x18) = 0.0f;
    AT(float, self, 0x24) = 0.0f;
    AT(float, self, 0x20) = 0.0f;
    AT(float, self, 0x2C) = 1.0f;
    AT(float, self, 0x30) = 1.0f;
    AT(float, self, 0x34) = 1.0f;
    AT(float, self, 0x38) = 1.0f;
    AT(float, self, 0x3C) = 1.0f;
    AT(float, self, 0x40) = 1.0f;
    AT(float, self, 0x48) = 1.0f;
    AT(float, self, 0x4C) = 1.0f;
    self->ghosts = 0;
    *(uint8_t*)&self->jitterScaleUniform = (uint8_t)0;
    self->probability = 0.0f;
    *(uint8_t*)&self->hideOriginal = (uint8_t)0;
    *(uint8_t*)&self->light = (uint8_t)0;
    return self;
}

// @fn 0x00522EB0 void()
extern "C" void InitScreenFxGlobals_00522EB0()
{
    float v1 = AT(float, g_0076EB08, 0);
    AT(word_t, g_0075885C, 0) = 0;
    AT(word_t, g_00758858, 0) = 0;
    AT(uint8_t, g_0075884E, 0) = (uint8_t)0;
    AT(float, g_0069D9E8, 0) = (10.0f - v1);
    AT(uint8_t, g_Unknown_0075884C, 0) = (uint8_t)0;
    AT(uint8_t, g_0075884F, 0) = (uint8_t)0;
    AT(word_t, g_00758864, 0) = 0;
}

// @fn 0x00572B80 void(s0,s1)
extern "C" void Fx_t_Update_00572B80(word_t a1, float a2)
{
    FxManager_t_Update_0057BBA0(g_FxManager_0076BF38, a1, a2);
}

// @fn 0x00572BB0 eax(ecx)
extern "C" void* FxEmitterBP_c_FxEmitterBP_c_00572BB0(FxEmitterBP_c* self)
{
    FxPrimBP_c_FxPrimBP_c_0057C330(self);
    self->vtable = (void**)vt_FxEmitterBP_c_00667A90;
    self->skipInForAllParticles = 0;
    return self;
}

// @fn 0x00572BD0 void(ecx)
extern "C" void Sub_00572BD0(FxEmitterBP_c* self)
{
    self->vtable = (void**)vt_FxEmitterBP_c_00667A90;
    self->vtable = (void**)vt_FxPrimBP_c_006683D8;
    NullStub_004E1150();
    NullStub_004E1150();
}

// @fn 0x00572C70 eax(ecx,s0,s1)
extern "C" word_t FxEmitter_c_Init_00572C70(FxEmitter_c* self, word_t a1, word_t a2)
{
    self->emissionCounter = 0.0f;
    self->blueprint = (FxPrimBP_c*)(a1);
    self->system = (FxSystem_t*)(a2);
    return 1;
}

// @fn 0x00572C90 void(ecx)
extern "C" void FxEmitter_c_Reset_00572C90(FxEmitter_c* self)
{
    self->emissionCounter = 0.0f;
}

// @fn 0x00572E90 eax(ecx)
extern "C" void* FxRenderInfo_t_FxRenderInfo_t_00572E90(FxRenderInfo_t* self)
{
    AT(float, self, 0x68) = 0.0f;
    AT(float, self, 0x64) = 0.0f;
    AT(float, self, 0x60) = 0.0f;
    AT(float, self, 0x5C) = 0.0f;
    AT(float, self, 0x78) = 0.0f;
    AT(float, self, 0x74) = 0.0f;
    AT(float, self, 0x70) = 0.0f;
    AT(float, self, 0x6C) = 0.0f;
    AT(float, self, 0x88) = 0.0f;
    AT(float, self, 0x84) = 0.0f;
    AT(float, self, 0x80) = 0.0f;
    AT(float, self, 0x7C) = 0.0f;
    AT(float, self, 0x8C) = 0.0f;
    AT(float, self, 0x90) = 0.0f;
    AT(float, self, 0x94) = 0.0f;
    AT(float, self, 0x98) = 1.0f;
    AT(float, self, 0xA8) = 0.0f;
    AT(float, self, 0xA4) = 0.0f;
    AT(float, self, 0xA0) = 0.0f;
    AT(float, self, 0x9C) = 0.0f;
    return self;
}

// @fn 0x00575170 eax(ecx)
extern "C" word_t FxInfo_c_IsEmissionInfo_00575170(FxInfo_c* self)
{
    return (self->type & 0x1000) >> 12;
}

// @fn 0x00575180 eax(ecx)
extern "C" word_t FxInfo_c_IsMovementInfo_00575180(FxInfo_c* self)
{
    return (self->type & 0x2000) >> 13;
}

// @fn 0x005751C0 void(ecx)
extern "C" void Sub_005751C0(FxInfo_c* self)
{
    self->vtable = (void**)vt_FxInfo_c_00667AF4;
}

// @fn 0x005751D0 eax(ecx)
extern "C" void* FxInfoManager_t_FxInfoManager_t_005751D0(FxInfoManager_t* self)
{
    self->numInfos = 0;
    self->infos = nullptr;
    self->firstMovement = nullptr;
    self->firstRender = nullptr;
    self->firstAnimTexture = nullptr;
    return self;
}

// @fn 0x00575750 void(s0,s1,s2,s3,s4)
extern "C" void FxInfoGroundCollide_c_GetValue_00575750(word_t a1, word_t a2, word_t a3, word_t a4, word_t a5) {}

// @fn 0x00575DD0 eax(ecx)
extern "C" void* FxInfoEmRate_c_FxInfoEmRate_c_00575DD0(FxInfoEmRate_c* self)
{
    FxInfo_c_FxInfo_c_005751B0(self);
    self->vtable = (void**)vt_FxInfoEmRate_c_00667B0C;
    FxInterpInfoFloat_c_FxInterpInfoFloat_c_005795B0(((uint8_t*)self + 0x8));
    self->type = 0x1001;
    AT(uint8_t, self, 0x11) = 1;
    AT(word_t, self, 0x18) = FxMemoryPool_t_AllocDwords_00575BF0(g_0076C15C, 1);
    return self;
}

// @fn 0x00575E10 eax(ecx)
extern "C" void* FxInfoEmSize_c_FxInfoEmSize_c_00575E10(FxInfoEmSize_c* self)
{
    FxInfo_c_FxInfo_c_005751B0(self);
    self->vtable = (void**)vt_FxInfoEmSize_c_00667B24;
    FxInterpInfo32_c_FxInterpInfo32_c_00579B50(((uint8_t*)self + 0x8));
    self->type = 0x1004;
    AT(uint8_t, self, 0x11) = 7;
    AT(word_t, self, 0x18) = FxMemoryPool_t_AllocDwords_00575BF0(g_0076C110, 7);
    return self;
}

// @fn 0x00575E60 eax(ecx)
extern "C" void* FxInfoEmSpeed_c_FxInfoEmSpeed_c_00575E60(FxInfoEmSpeed_c* self)
{
    FxInfo_c_FxInfo_c_005751B0(self);
    self->vtable = (void**)vt_FxInfoEmSpeed_c_00667B3C;
    FxInterpInfo32_c_FxInterpInfo32_c_00579B50(((uint8_t*)self + 0x8));
    self->type = 0x1008;
    AT(uint8_t, self, 0x11) = 2;
    AT(word_t, self, 0x18) = FxMemoryPool_t_AllocDwords_00575BF0(g_0076C110, 2);
    return self;
}

// @fn 0x00575EA0 eax(ecx)
extern "C" void* FxInfoEmDir_c_FxInfoEmDir_c_00575EA0(FxInfoEmDir_c* self)
{
    FxInfo_c_FxInfo_c_005751B0(self);
    self->vtable = (void**)vt_FxInfoEmDir_c_00667B54;
    FxInterpInfo32_c_FxInterpInfo32_c_00579B50(((uint8_t*)self + 0x8));
    self->type = 0x1010;
    AT(uint8_t, self, 0x11) = 3;
    AT(word_t, self, 0x18) = FxMemoryPool_t_AllocDwords_00575BF0(g_0076C110, 3);
    return self;
}

// @fn 0x00575EE0 eax(ecx)
extern "C" void* FxInfoEmAngle_c_FxInfoEmAngle_c_00575EE0(FxInfoEmAngle_c* self)
{
    FxInfo_c_FxInfo_c_005751B0(self);
    self->vtable = (void**)vt_FxInfoEmAngle_c_00667B6C;
    FxInterpInfoFloat_c_FxInterpInfoFloat_c_005795B0(((uint8_t*)self + 0x8));
    self->type = 0x1020;
    AT(uint8_t, self, 0x11) = 2;
    AT(word_t, self, 0x18) = FxMemoryPool_t_AllocDwords_00575BF0(g_0076C15C, 2);
    return self;
}

// @fn 0x00575F20 eax(ecx)
extern "C" void* FxInfoEmLife_c_FxInfoEmLife_c_00575F20(FxInfoEmLife_c* self)
{
    FxInfo_c_FxInfo_c_005751B0(self);
    self->vtable = (void**)vt_FxInfoEmLife_c_00667B84;
    FxInterpInfoU255_c_FxInterpInfoU255_c_005799D0(((uint8_t*)self + 0x8));
    self->type = 0x1040;
    AT(uint8_t, self, 0x11) = 2;
    AT(word_t, self, 0x18) = FxMemoryPool_t_AllocDwords_00575BF0(g_0076C0C4, 2);
    return self;
}

// @fn 0x00575F60 eax(ecx)
extern "C" void* FxInfoEmPos_c_FxInfoEmPos_c_00575F60(FxInfoEmPos_c* self)
{
    FxInfo_c_FxInfo_c_005751B0(self);
    self->vtable = (void**)vt_FxInfoEmPos_c_00667B9C;
    FxInterpInfoFloat_c_FxInterpInfoFloat_c_005795B0(((uint8_t*)self + 0x8));
    self->type = 0x1080;
    AT(uint8_t, self, 0x11) = 3;
    AT(word_t, self, 0x18) = FxMemoryPool_t_AllocDwords_00575BF0(g_0076C15C, 3);
    return self;
}

// @fn 0x00575FA0 eax(ecx)
extern "C" void* FxInfoNoise_c_FxInfoNoise_c_00575FA0(FxInfoNoise_c* self)
{
    FxInfo_c_FxInfo_c_005751B0(self);
    self->vtable = (void**)vt_FxInfoNoise_c_00667BB4;
    FxInterpInfo32_c_FxInterpInfo32_c_00579B50(((uint8_t*)self + 0x8));
    self->type = 0x2001;
    AT(uint8_t, self, 0x11) = 1;
    AT(word_t, self, 0x18) = FxMemoryPool_t_AllocDwords_00575BF0(g_0076C110, 1);
    return self;
}

// @fn 0x005761B0 eax(ecx)
extern "C" void* FxInfoForce_c_FxInfoForce_c_005761B0(FxInfoForce_c* self)
{
    FxInfo_c_FxInfo_c_005751B0(self);
    self->vtable = (void**)vt_FxInfoForce_c_00667BCC;
    FxInterpInfo32_c_FxInterpInfo32_c_00579B50(((uint8_t*)self + 0x8));
    self->type = 0x2002;
    AT(uint8_t, self, 0x11) = 3;
    AT(word_t, self, 0x18) = FxMemoryPool_t_AllocDwords_00575BF0(g_0076C110, 3);
    return self;
}

// @fn 0x005761F0 eax(ecx)
extern "C" void* FxInfoFriction_c_FxInfoFriction_c_005761F0(FxInfoFriction_c* self)
{
    FxInfo_c_FxInfo_c_005751B0(self);
    self->vtable = (void**)vt_FxInfoFriction_c_00667BE4;
    FxInterpInfo32_c_FxInterpInfo32_c_00579B50(((uint8_t*)self + 0x8));
    self->type = 0x2004;
    AT(uint8_t, self, 0x11) = 1;
    AT(word_t, self, 0x18) = FxMemoryPool_t_AllocDwords_00575BF0(g_0076C110, 1);
    return self;
}

// @fn 0x00576230 eax(ecx)
extern "C" void* FxInfoAttractPt_c_FxInfoAttractPt_c_00576230(FxInfoAttractPt_c* self)
{
    FxInfo_c_FxInfo_c_005751B0(self);
    self->vtable = (void**)vt_FxInfoAttractPt_c_00667BFC;
    FxInterpInfo32_c_FxInterpInfo32_c_00579B50(((uint8_t*)self + 0x8));
    self->type = 0x2008;
    AT(uint8_t, self, 0x11) = 4;
    AT(word_t, self, 0x18) = FxMemoryPool_t_AllocDwords_00575BF0(g_0076C110, 4);
    return self;
}

// @fn 0x005763C0 eax(ecx)
extern "C" void* FxInfoAttractLine_c_FxInfoAttractLine_c_005763C0(FxInfoAttractLine_c* self)
{
    FxInfo_c_FxInfo_c_005751B0(self);
    self->vtable = (void**)vt_FxInfoAttractLine_c_00667C14;
    FxInterpInfo32_c_FxInterpInfo32_c_00579B50(((uint8_t*)self + 0x8));
    self->type = 0x2010;
    AT(uint8_t, self, 0x11) = 7;
    AT(word_t, self, 0x18) = FxMemoryPool_t_AllocDwords_00575BF0(g_0076C110, 7);
    return self;
}

// @fn 0x00576590 eax(ecx)
extern "C" void* FxInfoGroundCollide_c_FxInfoGroundCollide_c_00576590(FxInfoGroundCollide_c* self)
{
    FxInfo_c_FxInfo_c_005751B0(self);
    self->vtable = (void**)vt_FxInfoGroundCollide_c_00667C2C;
    FxInterpInfo32_c_FxInterpInfo32_c_00579B50(((uint8_t*)self + 0x8));
    self->type = 0x2020;
    AT(uint8_t, self, 0x11) = 3;
    AT(word_t, self, 0x18) = FxMemoryPool_t_AllocDwords_00575BF0(g_0076C110, 3);
    return self;
}

// @fn 0x005765D0 eax(ecx)
extern "C" void* FxInfoWind_c_FxInfoWind_c_005765D0(FxInfoWind_c* self)
{
    FxInfo_c_FxInfo_c_005751B0(self);
    self->vtable = (void**)vt_FxInfoWind_c_00667C44;
    FxInterpInfo32_c_FxInterpInfo32_c_00579B50(((uint8_t*)self + 0x8));
    self->type = 0x2040;
    AT(uint8_t, self, 0x11) = 1;
    AT(word_t, self, 0x18) = FxMemoryPool_t_AllocDwords_00575BF0(g_0076C110, 1);
    return self;
}

// @fn 0x00576610 eax(ecx)
extern "C" void* FxInfoJitter_c_FxInfoJitter_c_00576610(FxInfoJitter_c* self)
{
    FxInfo_c_FxInfo_c_005751B0(self);
    self->vtable = (void**)vt_FxInfoJitter_c_00667C5C;
    FxInterpInfo32_c_FxInterpInfo32_c_00579B50(((uint8_t*)self + 0x8));
    self->type = 0x2080;
    AT(uint8_t, self, 0x11) = 1;
    AT(word_t, self, 0x18) = FxMemoryPool_t_AllocDwords_00575BF0(g_0076C110, 1);
    return self;
}

// @fn 0x005767D0 eax(ecx)
extern "C" void* FxInfoColour_c_FxInfoColour_c_005767D0(FxInfoColour_c* self)
{
    FxInfo_c_FxInfo_c_005751B0(self);
    self->vtable = (void**)vt_FxInfoColour_c_00667C74;
    FxInterpInfoU255_c_FxInterpInfoU255_c_005799D0(((uint8_t*)self + 0x8));
    self->type = 0x4001;
    AT(uint8_t, self, 0x11) = 4;
    AT(word_t, self, 0x18) = FxMemoryPool_t_AllocDwords_00575BF0(g_0076C0C4, 4);
    return self;
}

// @fn 0x00576810 eax(ecx)
extern "C" void* FxInfoSize_c_FxInfoSize_c_00576810(FxInfoSize_c* self)
{
    FxInfo_c_FxInfo_c_005751B0(self);
    self->vtable = (void**)vt_FxInfoSize_c_00667C8C;
    FxInterpInfo32_c_FxInterpInfo32_c_00579B50(((uint8_t*)self + 0x8));
    self->type = 0x4002;
    AT(uint8_t, self, 0x11) = 2;
    AT(word_t, self, 0x18) = FxMemoryPool_t_AllocDwords_00575BF0(g_0076C110, 2);
    return self;
}

// @fn 0x00576850 eax(ecx)
extern "C" void* FxInfoSpriteRect_c_FxInfoSpriteRect_c_00576850(FxInfoSpriteRect_c* self)
{
    FxInfo_c_FxInfo_c_005751B0(self);
    self->vtable = (void**)vt_FxInfoSpriteRect_c_00667CA4;
    FxInterpInfo255_c_FxInterpInfo255_c_00579CD0(((uint8_t*)self + 0x8));
    self->type = 0x4004;
    AT(uint8_t, self, 0x11) = 4;
    AT(word_t, self, 0x18) = FxMemoryPool_t_AllocDwords_00575BF0(g_0076C110, 4);
    return self;
}

// @fn 0x00576890 eax(ecx)
extern "C" void* FxInfoRotate_c_FxInfoRotate_c_00576890(FxInfoRotate_c* self)
{
    FxInfo_c_FxInfo_c_005751B0(self);
    self->vtable = (void**)vt_FxInfoRotate_c_00667CBC;
    FxInterpInfoFloat_c_FxInterpInfoFloat_c_005795B0(((uint8_t*)self + 0x8));
    self->type = 0x4008;
    AT(uint8_t, self, 0x11) = 1;
    AT(word_t, self, 0x18) = FxMemoryPool_t_AllocDwords_00575BF0(g_0076C15C, 1);
    return self;
}

// @fn 0x005768D0 eax(ecx)
extern "C" void* FxInfoRotateOffset_c_FxInfoRotateOffset_c_005768D0(FxInfoRotateOffset_c* self)
{
    FxInfo_c_FxInfo_c_005751B0(self);
    self->vtable = (void**)vt_FxInfoRotateOffset_c_00667CD4;
    FxInterpInfoFloat_c_FxInterpInfoFloat_c_005795B0(((uint8_t*)self + 0x8));
    self->type = 0x4200;
    AT(uint8_t, self, 0x11) = 2;
    AT(word_t, self, 0x18) = FxMemoryPool_t_AllocDwords_00575BF0(g_0076C15C, 2);
    return self;
}

// @fn 0x00576910 eax(ecx)
extern "C" word_t FxInfo_c_IsConstant_00576910(FxInfo_c* self)
{
    return AT(uint8_t, self, 0x10) == 1;
}

// @fn 0x00576920 eax(ecx)
extern "C" void* FxInfoTexCoords_c_FxInfoTexCoords_c_00576920(FxInfoTexCoords_c* self)
{
    FxInfo_c_FxInfo_c_005751B0(self);
    self->vtable = (void**)vt_FxInfoTexCoords_c_00667CEC;
    FxInterpInfo32_c_FxInterpInfo32_c_00579B50(((uint8_t*)self + 0x8));
    self->type = 0x4010;
    AT(uint8_t, self, 0x11) = 8;
    AT(word_t, self, 0x18) = FxMemoryPool_t_AllocDwords_00575BF0(g_0076C110, 8);
    return self;
}

// @fn 0x00576960 eax(ecx)
extern "C" void* FxInfoFlat_c_FxInfoFlat_c_00576960(FxInfoFlat_c* self)
{
    FxInfo_c_FxInfo_c_005751B0(self);
    self->vtable = (void**)vt_FxInfoFlat_c_00667D04;
    FxInterpInfoFloat_c_FxInterpInfoFloat_c_005795B0(((uint8_t*)self + 0x8));
    self->type = 0x4020;
    AT(uint8_t, self, 0x11) = 9;
    AT(word_t, self, 0x18) = FxMemoryPool_t_AllocDwords_00575BF0(g_0076C15C, 9);
    return self;
}

// @fn 0x00576AB0 eax(ecx)
extern "C" void* FxInfoDir_c_FxInfoDir_c_00576AB0(FxInfoDir_c* self)
{
    FxInfo_c_FxInfo_c_005751B0(self);
    self->vtable = (void**)vt_FxInfoDir_c_00667D1C;
    FxInterpInfoFloat_c_FxInterpInfoFloat_c_005795B0(((uint8_t*)self + 0x8));
    self->type = 0x4040;
    AT(uint8_t, self, 0x11) = 3;
    AT(word_t, self, 0x18) = FxMemoryPool_t_AllocDwords_00575BF0(g_0076C15C, 3);
    return self;
}

// @fn 0x00576AF0 eax(ecx)
extern "C" void* FxInfoAnimTexture_c_FxInfoAnimTexture_c_00576AF0(FxInfoAnimTexture_c* self)
{
    FxInfo_c_FxInfo_c_005751B0(self);
    self->vtable = (void**)vt_FxInfoAnimTexture_c_00667D34;
    FxInterpInfo32_c_FxInterpInfo32_c_00579B50(((uint8_t*)self + 0x8));
    self->type = 0x4080;
    AT(uint8_t, self, 0x11) = 1;
    AT(word_t, self, 0x18) = FxMemoryPool_t_AllocDwords_00575BF0(g_0076C110, 1);
    return self;
}

// @fn 0x00576B30 eax(ecx)
extern "C" void* FxInfoColourRange_c_FxInfoColourRange_c_00576B30(FxInfoColourRange_c* self)
{
    FxInfo_c_FxInfo_c_005751B0(self);
    self->vtable = (void**)vt_FxInfoColourRange_c_00667D4C;
    FxInterpInfoU255_c_FxInterpInfoU255_c_005799D0(((uint8_t*)self + 0x8));
    self->type = 0x4100;
    AT(uint8_t, self, 0x11) = 7;
    AT(word_t, self, 0x18) = FxMemoryPool_t_AllocDwords_00575BF0(g_0076C0C4, 7);
    return self;
}

// @fn 0x00579450 void(ecx)
extern "C" void Sub_00579450(FxInterpInfo_c* self)
{
    self->vtable = (void**)vt_FxInterpInfo_c_00667D64;
}

// @fn 0x0057A2B0 eax(ecx)
extern "C" void* FxSortEntry_t_FxSortEntry_t_0057A2B0(FxSortEntry_t* self)
{
    self->cameraDistance = AT(float, g_00667DBC, 0);
    self->system = nullptr;
    return self;
}

// @fn 0x0057A2D0 eax(ecx)
extern "C" void* FxManager_t_GetFrustumInfo_0057A2D0(FxManager_t* self)
{
    return (uint8_t*)self + 0x34;
}

// @fn 0x0057A350 eax(s0,s1,s2,s3)
extern "C" word_t FxManager_t_ShouldCreate_0057A350(word_t a1, word_t a2, word_t a3, word_t a4)
{
    return 1;
}

// @fn 0x0057A4A0 void(ecx,s0)
extern "C" void FxManager_t_ReturnParticle_0057A4A0(FxManager_t* self, word_t a1)
{
    List_t_AddItem_0057A1E0(((uint8_t*)self + 0x1C), a1);
}

// @fn 0x0057A760 eax(ecx)
extern "C" void* FxMemoryPool_t_FxMemoryPool_t_0057A760(FxMemoryPool_t* self)
{
    self->fullBlocks = nullptr;
    self->partialBlocks = nullptr;
    self->numAllocated = 0;
    AT(uint8_t, self, 0x8) = (uint8_t)0;
    return self;
}

// @fn 0x0057A770 eax(ecx)
extern "C" void* FxParticle_t_FxParticle_t_0057A770(FxParticle_t* self)
{
    ListItem_t_ListItem_t_0057A1D0(self);
    AT(float, self, 0x14) = 0.0f;
    AT(float, self, 0x10) = 0.0f;
    AT(float, self, 0xC) = 0.0f;
    AT(float, self, 0x8) = 0.0f;
    AT(float, self, 0x24) = 0.0f;
    AT(float, self, 0x20) = 0.0f;
    AT(float, self, 0x1C) = 0.0f;
    AT(float, self, 0x18) = 0.0f;
    return self;
}

// @fn 0x0057A950 eax(ecx,s0,s1,s2,s3)
extern "C" word_t FxManager_t_CreateFxSystem_0057A950(FxManager_t* self, word_t a1, word_t a2, word_t a3, word_t a4)
{
    word_t v1 = FxManager_t_FindFxSystemBP_0057A3E0(self, a1);
    return FxManager_t_CreateFxSystemFromBP_0057A360(self, v1, a2, a3, a4);
}

// @fn 0x0057B360 eax(ecx,s0,s1,s2,s3)
extern "C" word_t FxManager_t_CreateFxSystemAtPos_0057B360(FxManager_t* self, word_t a1, word_t a2, word_t a3, word_t a4)
{
    word_t v1 = FxManager_t_FindFxSystemBP_0057A3E0(self, a1);
    return FxManager_t_CreateFxSystemFromBPAtPos_0057A980(self, v1, a2, a3, a4);
}

// @fn 0x0057C4C0 eax(ecx)
extern "C" void* FxPrim_c_FxPrim_c_0057C4C0(FxPrim_c* self)
{
    self->vtable = (void**)vt_FxPrim_c_006683F0;
    self->blueprint = nullptr;
    self->system = nullptr;
    self->enabled = 1;
    return self;
}

// @fn 0x0057C4E0 void(ecx)
extern "C" void Sub_0057C4E0(FxPrim_c* self)
{
    self->vtable = (void**)vt_FxPrim_c_006683F0;
    self->blueprint = nullptr;
    self->system = nullptr;
}

// @fn 0x0057C780 eax(ecx)
extern "C" void* FxSystemBP_t_FxSystemBP_t_0057C780(FxSystemBP_t* self)
{
    ListItem_t_ListItem_t_0057A1D0(self);
    self->boundingSphere = nullptr;
    self->prims = nullptr;
    return self;
}

// @fn 0x0057C980 void(ecx,s0)
extern "C" void FxSystem_t_SetOffsetPos_0057C980(FxSystem_t* self, uint8_t* a1)
{
    AT(float, self, 0x40) = AT(float, a1, 0x0);
    AT(float, self, 0x44) = AT(float, a1, 0x4);
    AT(float, self, 0x48) = AT(float, a1, 0x8);
}

// @fn 0x0057CA30 eax(ecx)
extern "C" word_t FxSystem_t_GetPlayStatus_0057CA30(FxSystem_t* self)
{
    return (int32_t)(int8_t)(self->playStatus);
}

// @fn 0x0057CB50 void(ecx,s0)
extern "C" void FxSystem_t_SetFlagBit1_0057CB50(FxSystem_t* self, word_t a1)
{
    self->flags = (uint32_t)((((word_t)self->flags) ^ (((a1 + a1) ^ ((word_t)self->flags)) & 2)));
}

// @fn 0x0057CB70 eax(ecx)
extern "C" word_t FxSystem_t_GetFlagBit1_0057CB70(FxSystem_t* self)
{
    return (word_t)((int32_t)((((word_t)self->flags) << 30)) >> 31);
}

// @fn 0x0057CE40 eax(ecx)
extern "C" void* FxSphere_t_FxSphere_t_0057CE40(FxSphere_t* self)
{
    AT(float, self, 0xC) = 0.0f;
    self->lastFailedPlane = 0;
    AT(float, self, 0x8) = 0.0f;
    AT(float, self, 0x4) = 0.0f;
    AT(float, self, 0x0) = 0.0f;
    return self;
}

// @fn 0x0057CF60 eax(ecx)
extern "C" void* FxSystem_t_FxSystem_t_0057CF60(FxSystem_t* self)
{
    ListItem_t_ListItem_t_0057A1D0(self);
    AT(float, self, 0x1C) = 0.0f;
    AT(float, self, 0x18) = 0.0f;
    AT(float, self, 0x14) = 0.0f;
    AT(float, self, 0x10) = 0.0f;
    AT(float, self, 0x2C) = 0.0f;
    AT(float, self, 0x28) = 0.0f;
    AT(float, self, 0x24) = 0.0f;
    AT(float, self, 0x20) = 0.0f;
    AT(float, self, 0x3C) = 0.0f;
    AT(float, self, 0x38) = 0.0f;
    AT(float, self, 0x34) = 0.0f;
    AT(float, self, 0x30) = 0.0f;
    AT(float, self, 0x40) = 0.0f;
    AT(float, self, 0x44) = 0.0f;
    AT(float, self, 0x48) = 0.0f;
    AT(float, self, 0x4C) = 1.0f;
    AT(float, self, 0x7C) = 0.0f;
    AT(float, self, 0x78) = 0.0f;
    AT(float, self, 0x74) = 0.0f;
    AT(float, self, 0x70) = 0.0f;
    self->blueprint = nullptr;
    self->boundingSphere = nullptr;
    return self;
}

// @fn 0x0057D780 void(ecx)
extern "C" void FxSystem_t_Kill_0057D780(FxSystem_t* self)
{
    FxSystem_t_CopyParentMatrix_0057D410(self);
    FxSystem_t_Stop_0057C870(self);
    self->killStatus = 2;
}

// @fn 0x0057DA60 eax(s0,s1,s2)
extern "C" word_t FxReadFile_0057DA60(word_t a1, word_t a2, word_t a3)
{
    return (uint8_t)(FxFread_0057DB50(a1, a2, a3));
}
