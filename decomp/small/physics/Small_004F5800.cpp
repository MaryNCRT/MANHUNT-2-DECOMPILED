// Small straight-line functions of the physics code: getters, setters, wrappers.
// Written by tools/autooracle/lift.py from the machine code.
#include "mh2/types.h"
#include "mh2/crt.h"
#include "mh2/classes/CCharacterPhysics.h"
#include "mh2/classes/CDoorPhysics.h"
#include "mh2/classes/CHangingPhysTypeData.h"

extern "C" {
void CDoorPhysTypeData_Ctor_004F5790(void*, word_t);
void CRigidBodyPhysics_SaveMatrix_0058B770(void*);
void CPointMassPhysics_Ctor_0058BB60(void*, word_t);
void Sub_0058B930(void*);
void CRigidBodyPhysics_RestoreMatrix_0058B750(void*);
float CDoorPhysics_GetAngle_0058EEE0(void*);
extern uint8_t g_0063D9B8[];
extern uint8_t vt_CHangingPhysTypeData_0065E71C[];
extern uint8_t vt_CCharacterPhysics_00668904[];
}
// @abi 0x004F5790 eax(ecx,s0)
// @abi 0x0058B770 void(ecx)
// @abi 0x0058BB60 eax(ecx,s0)
// @abi 0x0058B930 void(ecx)
// @abi 0x0058B750 void(ecx)
// @abi 0x0058EEE0 st0(ecx)

// @fn 0x004F5800 eax(ecx,s0)
extern "C" void* CHangingPhysTypeData_Ctor_004F5800(CHangingPhysTypeData* self, word_t a1)
{
    CDoorPhysTypeData_Ctor_004F5790(self, a1);
    self->vtable = (void**)vt_CHangingPhysTypeData_0065E71C;
    return self;
}

// @fn 0x0058BA00 void(ecx)
extern "C" void CDoorPhysics_SaveMatrix_0058BA00(CDoorPhysics* self)
{
    CRigidBodyPhysics_SaveMatrix_0058B770(self);
    self->previousAngle = self->angle;
}

// @fn 0x0058E730 eax(ecx,s0)
extern "C" void* CCharacterPhysics_Ctor_0058E730(CCharacterPhysics* self, word_t a1)
{
    CPointMassPhysics_Ctor_0058BB60(self, a1);
    self->vtable = (void**)vt_CCharacterPhysics_00668904;
    self->hitIndex = (uint8_t)((uint8_t)0);
    self->hasGroundContact = 0;
    self->climbing = 0;
    AT(float, self, 0xA4) = 0.0f;
    AT(float, self, 0xA0) = 0.0f;
    AT(float, self, 0x9C) = 0.0f;
    AT(float, self, 0x98) = 0.0f;
    self->feetFrictionEnabled = 1;
    self->stepHeight = 0.0f;
    self->stepTime = AT(float, g_0063D9B8, 0);
    AT(float, self, 0xD0) = 0.0f;
    AT(float, self, 0xCC) = 0.0f;
    AT(float, self, 0xC8) = 0.0f;
    AT(float, self, 0xC4) = 0.0f;
    self->minSpeed = 0.0f;
    AT(word_t, self, 0x6C) = 0;
    AT(word_t, self, 0x70) = 0;
    AT(word_t, self, 0x74) = 0;
    AT(word_t, self, 0x78) = 0;
    AT(word_t, self, 0x7C) = 0;
    Sub_0058B930(self);
    return self;
}

// @fn 0x0058FC40 void(ecx)
extern "C" void CDoorPhysics_RestoreMatrix_0058FC40(CDoorPhysics* self)
{
    CRigidBodyPhysics_RestoreMatrix_0058B750(self);
    self->angle = CDoorPhysics_GetAngle_0058EEE0(self);
}
