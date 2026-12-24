// Small straight-line functions of the physics code: getters, setters, wrappers.
// Written by tools/autooracle/lift.py from the machine code.
#include "mh2/types.h"
#include "mh2/crt.h"
#include "mh2/classes/CCharacterPhysTypeData.h"
#include "mh2/classes/CCharacterPhysics.h"
#include "mh2/classes/CDoorPhysTypeData.h"
#include "mh2/classes/CDoorPhysics.h"
#include "mh2/classes/CHangingPhysics.h"
#include "mh2/classes/CPhysicsTypeData.h"
#include "mh2/classes/CPointMassPhysics.h"
#include "mh2/classes/CRigidBodyPhysics.h"
#include "mh2/classes/CollisionSample_t.h"
#include "mh2/classes/SleepHistory_t.h"
#include "mh2/classes/neo_Cylinder.h"

extern "C" {
word_t MaterialType_t_GetName_005BC800(void*);
void String_t_String_t_005FDA60(void*);
void ClearQueryResults_004DD7B0();
word_t ColLine_t_HitEntitiesAll_004D5C20(void*, word_t, word_t, word_t, word_t);
float Vec3_Dot_0060D8E0(void*, void*);
void Matrix_t_operatorAssign_004ADEE0(void*, word_t);
void Matrix_Invert_0057F450(void*, word_t, uint8_t);
void CPointMassPhysics_ZeroVelocity_0058B560(void*);
void CPointMassPhysics_Sleep_0058B4F0(void*);
void SetPhysicsJumping_00517530(void*, word_t);
void CPointMassPhysics_ApplyGravity_0058BE30(void*);
void CRigidBodyPhysics_ApplyDrag_0058C780(void*);
void CDoorPhysics_Dtor_0058EE30(void*);
void CPointMassPhysics_ApplyImpulse_0058BC80(void*, word_t);
word_t CRigidBodyPhysics_ApplyWorldAngularImpulse_0058C850(void*, word_t, word_t, word_t);
void CDoorPhysics_Ctor_0058FAE0(void*, word_t);
void SleepHistory_t_ClearCollisions_00590790(void*);
void PositionHistory_t_Clear_005907D0(void*);
void PtrList_t_Clear_00605A80(void*);
extern uint8_t vt_CPhysicsTypeData_0065BC20[];
extern uint8_t vt_CCharacterPhysTypeData_0065E700[];
extern uint8_t vt_CDoorPhysTypeData_0065E70C[];
extern uint8_t g_0065E714[];
extern uint8_t vt_neo_Cylinder_006619BC[];
extern uint8_t vt_CHangingPhysics_006689CC[];
extern uint8_t g_006CDA70[];
extern uint8_t g_PhysicsTypeDataList_00757614[];
extern uint8_t g_MaterialTypes_0077E918[];
}
// @abi 0x005BC800 eax(ecx)
// @abi 0x005FDA60 eax(ecx)
// @abi 0x004DD7B0 void()
// @abi 0x004D5C20 eax(ecx,s0,s1,s2,s3)
// @abi 0x0060D8E0 st0(s0,s1)
// @abi 0x004ADEE0 eax(ecx,s0)
// @abi 0x0057F450 void(ecx,s0,s1:b)
// @abi 0x0058B560 void(ecx)
// @abi 0x0058B4F0 void(ecx)
// @abi 0x00517530 void(s0,s1)
// @abi 0x0058BE30 eax(ecx)
// @abi 0x0058C780 void(ecx)
// @abi 0x0058EE30 void(ecx)
// @abi 0x0058BC80 void(ecx,s0)
// @abi 0x0058C850 eax(ecx,s0,s1,s2)
// @abi 0x0058FAE0 eax(ecx,s0)
// @abi 0x00590790 void(ecx)
// @abi 0x005907D0 void(ecx)
// @abi 0x00605A80 void(ecx)

// @fn 0x004B53E0 eax(s0:w)
extern "C" word_t GetSurfaceSampleName_004B53E0(uint16_t a1)
{
    return MaterialType_t_GetName_005BC800((g_MaterialTypes_0077E918 + ((int32_t)(int16_t)((uint16_t)a1) * 2)));
}

// @fn 0x004E0820 eax(ecx,s0)
extern "C" void* CPhysicsTypeData_Constructor_004E0820(CPhysicsTypeData* self, word_t a1)
{
    self->vtable = (void**)vt_CPhysicsTypeData_0065BC20;
    self->physicsClass = a1;
    String_t_String_t_005FDA60(((uint8_t*)self + 0x8));
    AT(float, self, 0x1C) = 0.0f;
    AT(float, self, 0x18) = 0.0f;
    AT(float, self, 0x14) = 0.0f;
    AT(float, self, 0x10) = 0.0f;
    AT(float, self, 0x2C) = 0.0f;
    AT(float, self, 0x28) = 0.0f;
    AT(float, self, 0x24) = 0.0f;
    AT(float, self, 0x20) = 0.0f;
    self->turnedOn = 0;
    self->noGravity = 0;
    self->immovable = 0;
    return self;
}

// @fn 0x004F5730 eax(ecx,s0)
extern "C" void* CCharacterPhysTypeData_Ctor_004F5730(CCharacterPhysTypeData* self, word_t a1)
{
    self->vtable = (void**)vt_CPhysicsTypeData_0065BC20;
    self->physicsClass = a1;
    String_t_String_t_005FDA60(((uint8_t*)self + 0x8));
    AT(float, self, 0x1C) = 0.0f;
    AT(float, self, 0x18) = 0.0f;
    AT(float, self, 0x14) = 0.0f;
    AT(float, self, 0x10) = 0.0f;
    AT(float, self, 0x2C) = 0.0f;
    AT(float, self, 0x28) = 0.0f;
    AT(float, self, 0x24) = 0.0f;
    AT(float, self, 0x20) = 0.0f;
    self->jumpForce = 0.0f;
    self->turnedOn = 0;
    self->jumpForwardVelocity = 0.0f;
    self->noGravity = 0;
    self->jumpForwardFromRunVelocity = 0.0f;
    self->immovable = 0;
    self->jumpSideVelocity = 0.0f;
    self->vtable = (void**)vt_CCharacterPhysTypeData_0065E700;
    return self;
}

// @fn 0x004F5790 eax(ecx,s0)
extern "C" void* CDoorPhysTypeData_Ctor_004F5790(CDoorPhysTypeData* self, word_t a1)
{
    self->vtable = (void**)vt_CPhysicsTypeData_0065BC20;
    self->physicsClass = a1;
    String_t_String_t_005FDA60(((uint8_t*)self + 0x8));
    AT(float, self, 0x1C) = 0.0f;
    AT(float, self, 0x18) = 0.0f;
    AT(float, self, 0x14) = 0.0f;
    AT(float, self, 0x10) = 0.0f;
    AT(float, self, 0x2C) = 0.0f;
    AT(float, self, 0x28) = 0.0f;
    AT(float, self, 0x24) = 0.0f;
    AT(float, self, 0x20) = 0.0f;
    float v2 = AT(float, g_0065E714, 0);
    self->turnedOn = 0;
    self->maxOpenAngleIn = v2;
    self->noGravity = 0;
    self->maxOpenAngleOut = v2;
    self->immovable = 0;
    self->swingDoor = 0;
    self->hanger = 0;
    self->hingeBounce = 0.0f;
    self->vtable = (void**)vt_CDoorPhysTypeData_0065E70C;
    self->hingeSpringStrength = 0.0f;
    self->hingeSpringDamp = 0.0f;
    return self;
}

// @fn 0x00531360 eax(ecx,s0,s1,s2,s3)
extern "C" word_t SphereQuery_00531360(void* self, word_t a1, word_t a2, word_t a3, word_t a4)
{
    ClearQueryResults_004DD7B0();
    return ColLine_t_HitEntitiesAll_004D5C20(self, a1, a2, a3, a4);
}

// @fn 0x00584300 eax(ecx)
extern "C" void* Cylinder_Cylinder_00584300(neo_Cylinder* self)
{
    self->vtable = (void**)vt_neo_Cylinder_006619BC;
    AT(float, self, 0x4) = 0.0f;
    AT(float, self, 0x8) = 0.0f;
    AT(float, self, 0xC) = 0.0f;
    AT(float, self, 0x10) = 0.0f;
    self->radius = 0.0f;
    self->height = 0.0f;
    return self;
}

// @fn 0x00584320 void(ecx)
extern "C" void Sub_00584320(neo_Cylinder* self)
{
    self->vtable = (void**)vt_neo_Cylinder_006619BC;
}

// @fn 0x0058B3A0 void(ecx)
extern "C" void CPointMassPhysics_SaveVelocity_0058B3A0(CPointMassPhysics* self)
{
    AT(float, self, 0x5C) = AT(float, self, 0x2C);
    AT(float, self, 0x60) = AT(float, self, 0x30);
    AT(float, self, 0x64) = AT(float, self, 0x34);
    AT(float, self, 0x68) = AT(float, self, 0x38);
}

// @fn 0x0058B3C0 void(ecx)
extern "C" void CPointMassPhysics_RestoreVelocity_0058B3C0(CPointMassPhysics* self)
{
    AT(float, self, 0x2C) = AT(float, self, 0x5C);
    AT(float, self, 0x30) = AT(float, self, 0x60);
    AT(float, self, 0x34) = AT(float, self, 0x64);
    AT(float, self, 0x38) = AT(float, self, 0x68);
}

// @fn 0x0058B410 st0(ecx)
extern "C" float CPointMassPhysics_GetMotionEnergy_0058B410(CPointMassPhysics* self)
{
    float v1 = Vec3_Dot_0060D8E0(((uint8_t*)self + 0x2C), ((uint8_t*)self + 0x2C));
    return (float)(AT(float, g_006CDA70, 0) * v1);
}

// @fn 0x0058B440 st0(ecx)
extern "C" float CPointMassPhysics_GetKineticEnergy_0058B440(CPointMassPhysics* self)
{
    float v1 = Vec3_Dot_0060D8E0(((uint8_t*)self + 0x2C), ((uint8_t*)self + 0x2C));
    return (float)((AT(float, ((uint8_t*)self->typeData), 0x30) * v1) * 0.5f);
}

// @fn 0x0058B590 void(ecx)
extern "C" void CPointMassPhysics_ReadPosition_0058B590(CPointMassPhysics* self)
{
    uint8_t* v1 = ((uint8_t*)self->entityMatrix);
    AT(float, self, 0x14) = AT(float, v1, 0x30);
    AT(float, self, 0x18) = AT(float, (v1 + 0x30), 0x4);
    AT(float, self, 0x1C) = AT(float, (v1 + 0x30), 0x8);
    AT(float, self, 0x20) = AT(float, (v1 + 0x30), 0xC);
}

// @fn 0x0058B5B0 void(ecx)
extern "C" void CPointMassPhysics_WritePosition_0058B5B0(CPointMassPhysics* self)
{
    uint8_t* v2 = ((uint8_t*)self->entityMatrix);
    AT(float, v2, 0x30) = AT(float, self, 0x14);
    AT(float, (v2 + 0x30), 0x4) = AT(float, self, 0x18);
    AT(float, (v2 + 0x30), 0x8) = AT(float, self, 0x1C);
    AT(float, (v2 + 0x30), 0xC) = AT(float, self, 0x20);
}

// @fn 0x0058B750 void(ecx)
extern "C" void CRigidBodyPhysics_RestoreMatrix_0058B750(CRigidBodyPhysics* self)
{
    Matrix_t_operatorAssign_004ADEE0(((uint8_t*)self->entityMatrix), ((word_t)self->savedMatrix));
    Matrix_Invert_0057F450(((uint8_t*)self->inverseWorldMatrix), ((word_t)self->entityMatrix), (uint8_t)0);
}

// @fn 0x0058B770 void(ecx)
extern "C" void CRigidBodyPhysics_SaveMatrix_0058B770(CRigidBodyPhysics* self)
{
    Matrix_t_operatorAssign_004ADEE0(((uint8_t*)self->savedMatrix), ((word_t)self->entityMatrix));
}

// @fn 0x0058B780 void(ecx)
extern "C" void CRigidBodyPhysics_Stop_0058B780(CRigidBodyPhysics* self)
{
    CPointMassPhysics_ZeroVelocity_0058B560(self);
    AT(float, self, 0x88) = 0.0f;
    AT(float, self, 0x8C) = 0.0f;
    AT(float, self, 0x90) = 0.0f;
    AT(float, self, 0x94) = 0.0f;
    AT(float, self, 0x78) = 0.0f;
    AT(float, self, 0x7C) = AT(float, self, 0x8C);
    AT(float, self, 0x80) = AT(float, self, 0x90);
    AT(float, self, 0x84) = AT(float, self, 0x94);
}

// @fn 0x0058B910 void(ecx)
extern "C" void CCharacterPhysics_ClearHitHistory_0058B910(CCharacterPhysics* self)
{
    AT(word_t, self, 0x6C) = 0;
    AT(word_t, self, 0x70) = 0;
    AT(word_t, self, 0x74) = 0;
    AT(word_t, self, 0x78) = 0;
    AT(word_t, self, 0x7C) = 0;
    self->hasGroundContact = 0;
}

// @fn 0x0058B930 void(ecx)
extern "C" void Sub_0058B930(CCharacterPhysics* self)
{
    self->feetFriction = AT(float, ((uint8_t*)self->typeData), 0x58);
}

// @fn 0x0058B940 void(ecx)
extern "C" void CCharacterPhysics_Sleep_0058B940(CCharacterPhysics* self)
{
    CPointMassPhysics_Sleep_0058B4F0(self);
    SetPhysicsJumping_00517530(self, 0);
}

// @fn 0x0058B9C0 void(ecx)
extern "C" void Sub_0058B9C0(CCharacterPhysics* self)
{
    self->minSpeed = AT(float, self, 0xA0);
}

// @fn 0x0058B9D0 void(ecx,s0)
extern "C" void CDoorPhysics_SetRestMatrix_0058B9D0(CDoorPhysics* self, word_t a1)
{
    Matrix_t_operatorAssign_004ADEE0(((uint8_t*)self->restMatrix), a1);
    self->previousAngle = 0.0f;
    self->angle = 0.0f;
}

// @fn 0x0058C9F0 void(ecx)
extern "C" void CRigidBodyPhysics_ApplyForces_0058C9F0(CRigidBodyPhysics* self)
{
    CPointMassPhysics_ApplyGravity_0058BE30(self);
    CRigidBodyPhysics_ApplyDrag_0058C780(self);
}

// @fn 0x0058F2A0 void(ecx)
extern "C" void CHangingPhysics_Dtor_0058F2A0(CHangingPhysics* self)
{
    self->vtable = (void**)vt_CHangingPhysics_006689CC;
    CDoorPhysics_Dtor_0058EE30(self);
}

// @fn 0x0058F9F0 eax(ecx,s0,s1,s2)
extern "C" word_t CRigidBodyPhysics_ApplyWorldImpulse_0058F9F0(CRigidBodyPhysics* self, word_t a1, word_t a2, word_t a3)
{
    CPointMassPhysics_ApplyImpulse_0058BC80(self, a1);
    return CRigidBodyPhysics_ApplyWorldAngularImpulse_0058C850(self, a1, a2, a3);
}

// @fn 0x0058FCD0 eax(ecx,s0)
extern "C" void* CHangingPhysics_Ctor_0058FCD0(CHangingPhysics* self, word_t a1)
{
    CDoorPhysics_Ctor_0058FAE0(self, a1);
    self->vtable = (void**)vt_CHangingPhysics_006689CC;
    self->attachedEntity = nullptr;
    AT(float, self, 0xE8) = 0.0f;
    AT(float, self, 0xE4) = 0.0f;
    AT(float, self, 0xE0) = 0.0f;
    AT(float, self, 0xDC) = 0.0f;
    self->speedingUp = 1;
    self->lastSpeed = 0.0f;
    return self;
}

// @fn 0x0058FD40 eax(ecx,s0)
extern "C" void* CollisionSample_t_Set_0058FD40(CollisionSample_t* self, uint8_t* a1)
{
    AT(float, self, 0x0) = AT(float, a1, 0x0);
    AT(float, self, 0x4) = AT(float, a1, 0x4);
    AT(float, self, 0x8) = AT(float, a1, 0x8);
    AT(float, self, 0xC) = AT(float, a1, 0xC);
    self->speedSq = AT(float, a1, 0x10);
    self->angularSpeedSq = AT(float, a1, 0x14);
    self->time = AT(float, a1, 0x18);
    return self;
}

// @fn 0x00590810 eax(ecx)
extern "C" void* SleepHistory_t_Ctor_00590810(SleepHistory_t* self)
{
    SleepHistory_t_ClearCollisions_00590790(self);
    PositionHistory_t_Clear_005907D0(((uint8_t*)self + 0x644));
    return self;
}

// @fn 0x00635DA0 void()
extern "C" void StaticDtorPhysicsTypeDataList_00635DA0()
{
    PtrList_t_Clear_00605A80(g_PhysicsTypeDataList_00757614);
}
