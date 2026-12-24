// Entity factories (type data by its EC_ class name, entity by its class id), the sway of plants
// and hanging things in the wind, and the matrix that aims an entity's light.
#include "mh2/types.h"
#include "mh2/call.h"
#include "mh2/crt.h"
#include "mh2/math.h"
#include "mh2/classes/CCameraData.h"
#include "mh2/classes/CCollectable.h"
#include "mh2/classes/CCollectableResponderInterface.h"
#include "mh2/classes/CCollectableTypeData.h"
#include "mh2/classes/CConveyor.h"
#include "mh2/classes/CDoor.h"
#include "mh2/classes/CEntity.h"
#include "mh2/classes/CEntityLight.h"
#include "mh2/classes/CEntityLightTypeData.h"
#include "mh2/classes/CHunter.h"
#include "mh2/classes/CHunterTypeData.h"
#include "mh2/classes/CLeader.h"
#include "mh2/classes/CLeaderTypeData.h"
#include "mh2/classes/CLift.h"
#include "mh2/classes/CMover.h"
#include "mh2/classes/COddEntity.h"
#include "mh2/classes/CPed.h"
#include "mh2/classes/CPedHead.h"
#include "mh2/classes/CPedHeadTypeData.h"
#include "mh2/classes/CPedTypeData.h"
#include "mh2/classes/CPlayer.h"
#include "mh2/classes/CPlayerTypeData.h"
#include "mh2/classes/CShotEntity.h"
#include "mh2/classes/CShotEntityTypeData.h"
#include "mh2/classes/CSlideDoor.h"
#include "mh2/classes/CSlideDoorTypeData.h"
#include "mh2/classes/CSwitch.h"
#include "mh2/classes/CTrigger.h"
#include "mh2/classes/CTypeData.h"
#include "mh2/classes/CUseable.h"
#include "mh2/classes/CUseableTypeData.h"
#include "mh2/classes/CWeaponCollectable.h"
#include "mh2/classes/CWeaponCollectableTypeData.h"
#include "mh2/classes/Clump_t.h"
#include "mh2/classes/ColLine_t.h"
#include "mh2/classes/EnvironmentalExecution.h"
#include "mh2/classes/Frame_t.h"
#include "mh2/classes/LinkedListNode_t.h"
#include "mh2/classes/String_t.h"
#include "mh2/classes/neo_CEntitySound.h"
#include "mh2/classes/neo_CHelicopter.h"
#include "mh2/classes/neo_CShadowPlane.h"

// The class ids: one bit for the class itself on top of those of its base classes.
enum EntityClass : uint32_t {
    kClassBasic = 0x1,
    kClassPed = 0x7,
    kClassHunter = 0x1F,
    kClassLeader = 0x3F,
    kClassShadowPlane = 0x81,
    kClassHelicopter = 0x181,
    kClassPlayer = 0x20F,
    kClassEntityLight = 0x401,
    kClassCollectable = 0x1001,
    kClassWeapon = 0x3001,
    kClassResponder = 0x7001,
    kClassShot = 0x8001,
    kClassLift = 0x10001,
    kClassUseable = 0x20001,
    kClassDoor = 0x60001,
    kClassSwitch = 0xA0001,
    kClassCrops = 0x100001,
    kClassSlideDoor = 0x200001,
    kClassTrigger = 0x400001,
    kClassPedHead = 0x1000001,
    kClassConveyor = 0x2000001,
    kClassMover = 0x4000001,
    kClassCameraData = 0x20000001,
    kClassEntitySound = 0x40000001,
    kClassEnvironmentalExecution = 0x80000001,
};

enum TypeDataFlags : uint32_t {
    kSwayWithGusts = 0x400,
    kSwayAndShake = 0x800,
    kSwayBothWays = 0x1000,
    kSwaySideways = 0x2000,
    kSpinUpright = 0xC000,  // either bit
    kSpinForwardAlongX = 0x40000,  // spins about its forward axis, which points along x
    kSpinForwardUp = 0x80000,      // the same, with the forward axis pointing up
    kOddEntity = 0x400000,
};

extern "C" {
extern int32_t g_GameState_006D3834;
extern uint32_t g_GameTimeMs_006ECE6C;
extern float g_WindStrength_00796158;  // (?)
extern float g_WindNoise_00697EE8[16];
extern LinkedListNode_t* g_WorldEntityList_007575F0;
extern float g_DefaultLightHeading_007895A4;  // degrees (?)
extern float g_DefaultLightPitch_007895A8;    // degrees (?)
extern bool g_HasDefaultLight_007895AC;       // (?)

// @abi 0x005FDA80 al(ecx,s0)
bool String_t_Equals_005FDA80(String_t* self, const char* other);
// @abi 0x00580ED0 eax(s0)
void* Mem_Alloc_00580ED0(size_t size);
// @abi 0x00580EF0 void(s0)
void Mem_Free_00580EF0(void* memory);

// @abi 0x004ED3A0 eax(ecx,s0)
CTypeData* CTypeData_Constructor_004ED3A0(CTypeData* self, uint32_t classId);
// @abi 0x004F5BD0 eax(ecx)
CPlayerTypeData* CPlayerTypeData_Ctor_004F5BD0(CPlayerTypeData* self);
// @abi 0x004F5840 eax(ecx,s0)
CPedTypeData* CPedTypeData_Ctor_004F5840(CPedTypeData* self, word_t classId);
// @abi 0x004F5990 eax(ecx,s0)
void* CHunterTypeData_Ctor_004F5990(CHunterTypeData* self, word_t classId);
// @abi 0x004E05D0 eax(ecx,s0)
void* CLeaderTypeData_Constructor_004E05D0(CLeaderTypeData* self, word_t classId);
// @abi 0x004DFC00 eax(ecx)
void* CEntityLightTypeData_Constructor_004DFC00(CEntityLightTypeData* self);
// @abi 0x004E05F0 eax(ecx,s0)
CCollectableTypeData* CCollectableTypeData_Constructor_004E05F0(CCollectableTypeData* self, word_t classId);
// @abi 0x004F5DC0 eax(ecx,s0)
void* CWeaponCollectableTypeData_Ctor_004F5DC0(CWeaponCollectableTypeData* self, word_t classId);
// @abi 0x004DFD40 eax(ecx)
void* CShotEntityTypeData_Constructor_004DFD40(CShotEntityTypeData* self);
// @abi 0x004F54D0 eax(ecx,s0)
CUseableTypeData* CUseableTypeData_Constructor_004F54D0(CUseableTypeData* self, word_t classId);
// @abi 0x004DFC50 eax(ecx)
void* CSlideDoorTypeData_Constructor_004DFC50(CSlideDoorTypeData* self);
// @abi 0x004E04A0 eax(ecx,s0)
void* CPedHeadTypeData_Constructor_004E04A0(CPedHeadTypeData* self, int32_t classId);

// @abi 0x00501D10 eax(ecx,s0)
void* CPed_Ctor_00501D10(CPed* self, CTypeData* typeData);
// @abi 0x004ED1E0 eax(ecx,s0)
void* COddEntity_Constructor_004ED1E0(COddEntity* self, CTypeData* typeData);
// @abi 0x004E6750 eax(ecx,s0)
void* CEntity_Constructor_004E6750(CEntity* self, CTypeData* typeData);
// @abi 0x005368F0 eax(ecx,s0)
void* EnvironmentalExecution_EnvironmentalExecution_005368F0(EnvironmentalExecution* self, CTypeData* typeData);
// @abi 0x00522870 eax(ecx,s0)
void* CHunter_CHunter_00522870(CHunter* self, CTypeData* typeData);
// @abi 0x0053A950 eax(ecx,s0)
void* CShadowPlane_CShadowPlane_0053A950(neo_CShadowPlane* self, CTypeData* typeData);
// @abi 0x004E1110 eax(ecx,s0)
void* CLeader_Constructor_004E1110(CLeader* self, CTypeData* typeData);
// @abi 0x00539B00 eax(ecx,s0)
void* CHelicopter_CHelicopter_00539B00(neo_CHelicopter* self, CTypeData* typeData);
// @abi 0x0052E620 eax(ecx,s0)
void* CEntityLight_CEntityLight_0052E620(CEntityLight* self, CTypeData* typeData);
// @abi 0x005A8BB0 eax(ecx,s0)
void* CPlayer_Ctor_005A8BB0(CPlayer* self, CTypeData* typeData);
// @abi 0x005280E0 eax(ecx,s0)
void* CCollectable_CCollectable_005280E0(CCollectable* self, CTypeData* typeData);
// @abi 0x005B6CF0 eax(ecx,s0)
void* CCollectableResponderInterface_Ctor_005B6CF0(CCollectableResponderInterface* self, CTypeData* typeData);
// @abi 0x0052AC20 eax(ecx,s0)
void* CWeaponCollectable_CWeaponCollectable_0052AC20(CWeaponCollectable* self, CTypeData* typeData);
// @abi 0x004E0870 eax(ecx,s0)
void* CShotEntity_Constructor_004E0870(CShotEntity* self, CTypeData* typeData);
// @abi 0x0052BF10 eax(ecx,s0)
void* CDoor_CDoor_0052BF10(CDoor* self, CTypeData* typeData);
// @abi 0x00535980 eax(ecx,s0)
void* CUseable_CUseable_00535980(CUseable* self, CTypeData* typeData);
// @abi 0x0052ED70 eax(ecx,s0)
void* CLift_CLift_0052ED70(CLift* self, CTypeData* typeData);
// @abi 0x00531230 eax(ecx,s0)
void* CSwitch_CSwitch_00531230(CSwitch* self, CTypeData* typeData);
// @abi 0x00530920 eax(ecx,s0)
void* CSlideDoor_CSlideDoor_00530920(CSlideDoor* self, CTypeData* typeData);
// @abi 0x00532100 eax(ecx,s0)
void* CTrigger_CTrigger_00532100(CTrigger* self, CTypeData* typeData);
// @abi 0x0052B440 eax(ecx,s0)
void* CConveyor_CConveyor_0052B440(CConveyor* self, CTypeData* typeData);
// @abi 0x00522C40 eax(ecx,s0)
void* CPedHead_CPedHead_00522C40(CPedHead* self, CTypeData* typeData);
// @abi 0x0052FA30 eax(ecx,s0)
void* CMover_CMover_0052FA30(CMover* self, CTypeData* typeData);
// @abi 0x00536280 eax(ecx,s0)
void* CEntitySound_CEntitySound_00536280(neo_CEntitySound* self, CTypeData* typeData);
// @abi 0x005243F0 eax(ecx,s0)
void* CCameraData_CCameraData_005243F0(CCameraData* self, CTypeData* typeData);

// @abi 0x004E0450 void(s0)
void RegisterEntitySound_004E0450(CEntity* entity);
// @abi 0x005207E0 void(ecx)
void AutoSetupAI1F_005207E0(CHunter* hunter);
// @abi 0x00522B30 void(ecx)
void AutoSetupAI3F_00522B30(CHunter* hunter);

// @abi 0x0041A840 void(ecx)
void Vec3Normalise_0041A840(void* self);
// @abi 0x0060D800 void(s0,s1,s2)
void Vec3_Add_0060D800(void* out, const void* a, const void* b);
// @abi 0x0060D830 void(s0,s1,s2)
void Vec3_Sub_0060D830(void* out, const void* a, const void* b);
// @abi 0x0060D860 void(s0,s1,s2)
void Vec3_Scale_0060D860(void* out, const void* a, float scale);
// @abi 0x0060D910 void(s0,s1,s2)
void Vec3_Cross_0060D910(void* out, const void* a, const void* b);
// @abi 0x0060DA30 st0(s0)
float Vec3_LengthSquared_0060DA30(const void* v);
// @abi 0x0060DA40 st0(s0)
float Vec3_Length_0060DA40(const void* v);
// @abi 0x0057E390 void(ecx)
void Matrix_SetIdentity_0057E390(void* self);
// @abi 0x005C0820 void(ecx)
void Frame_t_MarkDirty_005C0820(Frame_t* self);
// @abi 0x00415CF0 eax(ecx,s0,s1)
ColLine_t* ColLine_t_ColLine_t_00415CF0(ColLine_t* self, const Vec4* start, const Vec4* end);
// @abi 0x004D62E0 eax(ecx,s0,s1,s2)
int32_t ColLine_t_IsSightBlocked_004D62E0(ColLine_t* self, uint32_t mask, int32_t testMeshes, int32_t testShapes);
}

// Creates the type data object for a class named in the level's type data file (EC_...).
// Returns null for an unknown name or when out of memory.
// @fn 0x004E0900 eax(s0)
extern "C" CTypeData* CreateTypeData_004E0900(String_t* className)
{
    if (String_t_Equals_005FDA80(className, "EC_BASIC")) {
        void* memory = Mem_Alloc_00580ED0(sizeof(CTypeData));
        return memory ? (CTypeData*)CTypeData_Constructor_004ED3A0((CTypeData*)memory, kClassBasic) : nullptr;
    }
    if (String_t_Equals_005FDA80(className, "EC_PLAYER")) {
        void* memory = Mem_Alloc_00580ED0(sizeof(CPlayerTypeData));
        return memory ? (CTypeData*)CPlayerTypeData_Ctor_004F5BD0((CPlayerTypeData*)memory) : nullptr;
    }
    if (String_t_Equals_005FDA80(className, "EC_PED")) {
        void* memory = Mem_Alloc_00580ED0(sizeof(CPedTypeData));
        return memory ? (CTypeData*)CPedTypeData_Ctor_004F5840((CPedTypeData*)memory, kClassPed) : nullptr;
    }
    if (String_t_Equals_005FDA80(className, "EC_HUNTER")) {
        void* memory = Mem_Alloc_00580ED0(sizeof(CHunterTypeData));
        return memory ? (CTypeData*)CHunterTypeData_Ctor_004F5990((CHunterTypeData*)memory, kClassHunter) : nullptr;
    }
    if (String_t_Equals_005FDA80(className, "EC_LEADER")) {
        void* memory = Mem_Alloc_00580ED0(sizeof(CLeaderTypeData));
        return memory ? (CTypeData*)CLeaderTypeData_Constructor_004E05D0((CLeaderTypeData*)memory, kClassLeader) : nullptr;
    }
    if (String_t_Equals_005FDA80(className, "EC_ENTITYLIGHT")) {
        void* memory = Mem_Alloc_00580ED0(sizeof(CEntityLightTypeData));
        return memory ? (CTypeData*)CEntityLightTypeData_Constructor_004DFC00((CEntityLightTypeData*)memory) : nullptr;
    }
    if (String_t_Equals_005FDA80(className, "EC_COLLECTABLE")) {
        void* memory = Mem_Alloc_00580ED0(sizeof(CCollectableTypeData));
        return memory ? (CTypeData*)CCollectableTypeData_Constructor_004E05F0((CCollectableTypeData*)memory, kClassCollectable) : nullptr;
    }
    if (String_t_Equals_005FDA80(className, "EC_WEAPON")) {
        void* memory = Mem_Alloc_00580ED0(sizeof(CWeaponCollectableTypeData));
        return memory ? (CTypeData*)CWeaponCollectableTypeData_Ctor_004F5DC0((CWeaponCollectableTypeData*)memory, kClassWeapon) : nullptr;
    }
    if (String_t_Equals_005FDA80(className, "EC_RESPONDER")) {
        void* memory = Mem_Alloc_00580ED0(sizeof(CWeaponCollectableTypeData));
        return memory ? (CTypeData*)CWeaponCollectableTypeData_Ctor_004F5DC0((CWeaponCollectableTypeData*)memory, kClassResponder) : nullptr;
    }
    if (String_t_Equals_005FDA80(className, "EC_SHOT")) {
        void* memory = Mem_Alloc_00580ED0(sizeof(CShotEntityTypeData));
        return memory ? (CTypeData*)CShotEntityTypeData_Constructor_004DFD40((CShotEntityTypeData*)memory) : nullptr;
    }
    if (String_t_Equals_005FDA80(className, "EC_LIFT")) {
        void* memory = Mem_Alloc_00580ED0(sizeof(CTypeData));
        return memory ? (CTypeData*)CTypeData_Constructor_004ED3A0((CTypeData*)memory, kClassLift) : nullptr;
    }
    if (String_t_Equals_005FDA80(className, "EC_DOOR")) {
        void* memory = Mem_Alloc_00580ED0(sizeof(CUseableTypeData));
        return memory ? (CTypeData*)CUseableTypeData_Constructor_004F54D0((CUseableTypeData*)memory, kClassDoor) : nullptr;
    }
    if (String_t_Equals_005FDA80(className, "EC_SLIDEDOOR")) {
        void* memory = Mem_Alloc_00580ED0(sizeof(CSlideDoorTypeData));
        return memory ? (CTypeData*)CSlideDoorTypeData_Constructor_004DFC50((CSlideDoorTypeData*)memory) : nullptr;
    }
    if (String_t_Equals_005FDA80(className, "EC_SWITCH")) {
        void* memory = Mem_Alloc_00580ED0(sizeof(CUseableTypeData));
        return memory ? (CTypeData*)CUseableTypeData_Constructor_004F54D0((CUseableTypeData*)memory, kClassSwitch) : nullptr;
    }
    if (String_t_Equals_005FDA80(className, "EC_TRIGGER")) {
        void* memory = Mem_Alloc_00580ED0(sizeof(CTypeData));
        return memory ? (CTypeData*)CTypeData_Constructor_004ED3A0((CTypeData*)memory, kClassTrigger) : nullptr;
    }
    if (String_t_Equals_005FDA80(className, "EC_CAMERADATA")) {
        void* memory = Mem_Alloc_00580ED0(sizeof(CTypeData));
        return memory ? (CTypeData*)CTypeData_Constructor_004ED3A0((CTypeData*)memory, kClassCameraData) : nullptr;
    }
    if (String_t_Equals_005FDA80(className, "EC_PEDHEAD")) {
        void* memory = Mem_Alloc_00580ED0(sizeof(CPedHeadTypeData));
        return memory ? (CTypeData*)CPedHeadTypeData_Constructor_004E04A0((CPedHeadTypeData*)memory, kClassPedHead) : nullptr;
    }
    if (String_t_Equals_005FDA80(className, "EC_USEABLE")) {
        void* memory = Mem_Alloc_00580ED0(sizeof(CUseableTypeData));
        return memory ? (CTypeData*)CUseableTypeData_Constructor_004F54D0((CUseableTypeData*)memory, kClassUseable) : nullptr;
    }
    if (String_t_Equals_005FDA80(className, "EC_CONVEYOR")) {
        void* memory = Mem_Alloc_00580ED0(sizeof(CTypeData));
        return memory ? (CTypeData*)CTypeData_Constructor_004ED3A0((CTypeData*)memory, kClassConveyor) : nullptr;
    }
    if (String_t_Equals_005FDA80(className, "EC_MOVER")) {
        void* memory = Mem_Alloc_00580ED0(sizeof(CTypeData));
        return memory ? (CTypeData*)CTypeData_Constructor_004ED3A0((CTypeData*)memory, kClassMover) : nullptr;
    }
    if (String_t_Equals_005FDA80(className, "EC_ENTITYSOUND")) {
        void* memory = Mem_Alloc_00580ED0(sizeof(CTypeData));
        return memory ? (CTypeData*)CTypeData_Constructor_004ED3A0((CTypeData*)memory, kClassEntitySound) : nullptr;
    }
    if (String_t_Equals_005FDA80(className, "EC_ENVIRONMENTAL_EXECUTION")) {
        void* memory = Mem_Alloc_00580ED0(sizeof(CTypeData));
        return memory ? (CTypeData*)CTypeData_Constructor_004ED3A0((CTypeData*)memory, kClassEnvironmentalExecution) : nullptr;
    }
    if (String_t_Equals_005FDA80(className, "EC_SHADOWPLANE")) {
        void* memory = Mem_Alloc_00580ED0(sizeof(CTypeData));
        return memory ? (CTypeData*)CTypeData_Constructor_004ED3A0((CTypeData*)memory, kClassShadowPlane) : nullptr;
    }
    if (String_t_Equals_005FDA80(className, "EC_HELICOPTER")) {
        void* memory = Mem_Alloc_00580ED0(sizeof(CTypeData));
        return memory ? (CTypeData*)CTypeData_Constructor_004ED3A0((CTypeData*)memory, kClassHelicopter) : nullptr;
    }
    if (String_t_Equals_005FDA80(className, "EC_CROPS")) {
        void* memory = Mem_Alloc_00580ED0(sizeof(CTypeData));
        return memory ? (CTypeData*)CTypeData_Constructor_004ED3A0((CTypeData*)memory, kClassCrops) : nullptr;
    }

    char message[80];  // built but never shown
    sprintf(message, "Unrecognised type data class : %s \n", className->text);
    return nullptr;
}

// Creates the entity that belongs to the type data's class. Null when out of memory or when the
// class is unknown. Some classes are also handed to RegisterEntitySound, even if they are null.
// @fn 0x004E12A0 eax(s0)
extern "C" CEntity* CreateEntity_004E12A0(CTypeData* typeData)
{
    void* memory;
    CEntity* entity;

    switch (typeData->classId) {
    case kClassBasic:
        if (typeData->flags & kOddEntity) {
            memory = Mem_Alloc_00580ED0(sizeof(COddEntity));
            return memory ? (CEntity*)COddEntity_Constructor_004ED1E0((COddEntity*)memory, typeData) : nullptr;
        }
        [[fallthrough]];
    case kClassCrops:
        memory = Mem_Alloc_00580ED0(sizeof(CEntity));
        return memory ? (CEntity*)CEntity_Constructor_004E6750((CEntity*)memory, typeData) : nullptr;
    case kClassPed:
        memory = Mem_Alloc_00580ED0(sizeof(CPed));
        entity = memory ? (CEntity*)CPed_Ctor_00501D10((CPed*)memory, typeData) : nullptr;
        break;
    case kClassHunter:
        memory = Mem_Alloc_00580ED0(sizeof(CHunter));
        entity = memory ? (CEntity*)CHunter_CHunter_00522870((CHunter*)memory, typeData) : nullptr;
        if (g_GameState_006D3834 == 1)
            AutoSetupAI1F_005207E0((CHunter*)entity);
        break;
    case kClassLeader:
        memory = Mem_Alloc_00580ED0(sizeof(CLeader));
        entity = memory ? (CEntity*)CLeader_Constructor_004E1110((CLeader*)memory, typeData) : nullptr;
        AutoSetupAI3F_00522B30((CHunter*)entity);
        break;
    case kClassShadowPlane:
        memory = Mem_Alloc_00580ED0(sizeof(neo_CShadowPlane));
        return memory ? (CEntity*)CShadowPlane_CShadowPlane_0053A950((neo_CShadowPlane*)memory, typeData) : nullptr;
    case kClassHelicopter:
        memory = Mem_Alloc_00580ED0(sizeof(neo_CHelicopter));
        entity = memory ? (CEntity*)CHelicopter_CHelicopter_00539B00((neo_CHelicopter*)memory, typeData) : nullptr;
        break;
    case kClassPlayer:
        memory = Mem_Alloc_00580ED0(sizeof(CPlayer));
        entity = memory ? (CEntity*)CPlayer_Ctor_005A8BB0((CPlayer*)memory, typeData) : nullptr;
        break;
    case kClassEntityLight:
        memory = Mem_Alloc_00580ED0(sizeof(CEntityLight));
        return memory ? (CEntity*)CEntityLight_CEntityLight_0052E620((CEntityLight*)memory, typeData) : nullptr;
    case kClassCollectable:
        memory = Mem_Alloc_00580ED0(sizeof(CCollectable));
        return memory ? (CEntity*)CCollectable_CCollectable_005280E0((CCollectable*)memory, typeData) : nullptr;
    case kClassWeapon:
        memory = Mem_Alloc_00580ED0(sizeof(CWeaponCollectable));
        entity = memory ? (CEntity*)CWeaponCollectable_CWeaponCollectable_0052AC20((CWeaponCollectable*)memory, typeData) : nullptr;
        break;
    case kClassResponder:
        memory = Mem_Alloc_00580ED0(sizeof(CCollectableResponderInterface));
        return memory ? (CEntity*)CCollectableResponderInterface_Ctor_005B6CF0((CCollectableResponderInterface*)memory, typeData) : nullptr;
    case kClassShot:
        memory = Mem_Alloc_00580ED0(sizeof(CShotEntity));
        return memory ? (CEntity*)CShotEntity_Constructor_004E0870((CShotEntity*)memory, typeData) : nullptr;
    case kClassLift:
        memory = Mem_Alloc_00580ED0(sizeof(CLift));
        return memory ? (CEntity*)CLift_CLift_0052ED70((CLift*)memory, typeData) : nullptr;
    case kClassUseable:
        memory = Mem_Alloc_00580ED0(sizeof(CUseable));
        return memory ? (CEntity*)CUseable_CUseable_00535980((CUseable*)memory, typeData) : nullptr;
    case kClassDoor:
        memory = Mem_Alloc_00580ED0(sizeof(CDoor));
        entity = memory ? (CEntity*)CDoor_CDoor_0052BF10((CDoor*)memory, typeData) : nullptr;
        break;
    case kClassSwitch:
        memory = Mem_Alloc_00580ED0(sizeof(CSwitch));
        return memory ? (CEntity*)CSwitch_CSwitch_00531230((CSwitch*)memory, typeData) : nullptr;
    case kClassSlideDoor:
        memory = Mem_Alloc_00580ED0(sizeof(CSlideDoor));
        entity = memory ? (CEntity*)CSlideDoor_CSlideDoor_00530920((CSlideDoor*)memory, typeData) : nullptr;
        break;
    case kClassTrigger:
        memory = Mem_Alloc_00580ED0(sizeof(CTrigger));
        return memory ? (CEntity*)CTrigger_CTrigger_00532100((CTrigger*)memory, typeData) : nullptr;
    case kClassPedHead:
        memory = Mem_Alloc_00580ED0(sizeof(CPedHead));
        return memory ? (CEntity*)CPedHead_CPedHead_00522C40((CPedHead*)memory, typeData) : nullptr;
    case kClassConveyor:
        memory = Mem_Alloc_00580ED0(sizeof(CConveyor));
        return memory ? (CEntity*)CConveyor_CConveyor_0052B440((CConveyor*)memory, typeData) : nullptr;
    case kClassMover:
        memory = Mem_Alloc_00580ED0(sizeof(CMover));
        return memory ? (CEntity*)CMover_CMover_0052FA30((CMover*)memory, typeData) : nullptr;
    case kClassCameraData:
        memory = Mem_Alloc_00580ED0(sizeof(CCameraData));
        return memory ? (CEntity*)CCameraData_CCameraData_005243F0((CCameraData*)memory, typeData) : nullptr;
    case kClassEntitySound:
        memory = Mem_Alloc_00580ED0(sizeof(neo_CEntitySound));
        entity = memory ? (CEntity*)CEntitySound_CEntitySound_00536280((neo_CEntitySound*)memory, typeData) : nullptr;
        break;
    case kClassEnvironmentalExecution:
        memory = Mem_Alloc_00580ED0(sizeof(EnvironmentalExecution));
        return memory ? (CEntity*)EnvironmentalExecution_EnvironmentalExecution_005368F0((EnvironmentalExecution*)memory, typeData) : nullptr;
    default: {
        char message[80];  // built but never shown
        sprintf(message, "Unrecognised entity type\n");
        return nullptr;
    }
    }

    RegisterEntitySound_004E0450(entity);
    return entity;
}

// An angle for a time or phase, rounded to a float as the original stores it.
static inline float ToAngle(uint32_t phase, float radiansPerUnit)
{
    return (float)((double)phase * radiansPerUnit);
}

// The wind noise at a 16-bit phase: 16 table entries, blended linearly, plus one.
static inline float WindNoise(uint32_t phase)
{
    uint32_t segment = (phase >> 12) & 0xF;
    float blend = (float)((double)(phase & 0xFFF) * (1.0f / 4096.0f));
    return (float)((1.0 - blend) * g_WindNoise_00697EE8[segment] + 1.0 +
                   (double)blend * g_WindNoise_00697EE8[(segment + 1) & 0xF]);
}

// The wind strength, but always enough to see something move.
static inline float VisibleWindStrength()
{
    return g_WindStrength_00796158 < 0.2f ? 0.2f : g_WindStrength_00796158;
}

static inline void SetRow(float* row, float x, float y, float z)
{
    row[0] = x;
    row[1] = y;
    row[2] = z;
}

static inline bool IsSpinningCollectable(int32_t collectableType)
{
    return (collectableType >= 0x68 && collectableType <= 0x6D) || collectableType == 0x80 ||
           collectableType == 0x84 || collectableType == 0x85;
}

// Moves the entity's root frame for this moment: plants and hanging things lean with the wind,
// others spin steadily. The type data's flags choose which. randomSeed keeps neighbours apart.
// @fn 0x004E3EE0 void(ecx)
extern "C" void CEntity_UpdateWindSway_004E3EE0(CEntity* self)
{
    CTypeData* typeData = (CTypeData*)self->typeData;
    uint32_t flags = typeData->flags;
    Frame_t* frame;

    if (flags & kSwayWithGusts) {
        frame = ((Clump_t*)self->clump)->rootFrame;
        float wind = g_WindStrength_00796158;
        float lean;
        if (wind < 0.5f) {
            float swing = (float)sin(ToAngle((self->randomSeed + g_GameTimeMs_006ECE6C) & 0xFFF, 0.0015332032f));
            lean = (float)((double)swing * (wind < 0.2f ? -0.005f : -0.008f));
        } else {
            float noise = WindNoise((self->randomSeed + g_GameTimeMs_006ECE6C * 8) & 0xFFFF);
            lean = (float)((double)noise * -0.015f * wind);
        }
        frame->local.m[1][0] = (float)((double)lean * 3.0);
    } else if (flags & kSwayAndShake) {
        float noise = WindNoise((g_GameTimeMs_006ECE6C * 32 + self->randomSeed) & 0xFFFF);
        float swing = (float)sin(ToAngle((self->randomSeed + g_GameTimeMs_006ECE6C) & 0xFFF, 0.0015332032f));
        frame = ((Clump_t*)self->clump)->rootFrame;
        swing = (float)((double)swing * -0.004f);
        double wind = g_WindStrength_00796158;
        float gust = (float)((double)noise * -0.008f * wind);
        float lean = (float)(swing + gust * (wind * 0.5));
        frame->local.m[1][0] = (float)((double)lean * 10.0);
    } else if (flags & kSwayBothWays) {
        frame = ((Clump_t*)self->clump)->rootFrame;
        uint32_t phase = self->randomSeed & 0xFFF;

        float wind = VisibleWindStrength();
        float swing = (float)sin(ToAngle((g_GameTimeMs_006ECE6C + phase) % 2000, 0.0031400002f));
        frame->local.m[1][0] = (float)(swing * ((double)wind * 0.15f));

        wind = VisibleWindStrength();
        swing = (float)sin(ToAngle((g_GameTimeMs_006ECE6C + phase) % 2640, 0.0023787878f));
        frame->local.m[1][2] = (float)(swing * ((double)wind * 0.15f));
    } else if (flags & kSwaySideways) {
        frame = ((Clump_t*)self->clump)->rootFrame;
        uint32_t phase = self->randomSeed & 0xFFF;
        Vec4 right = {frame->local.m[0][0], frame->local.m[0][1], frame->local.m[0][2], 0.0f};

        float wind = VisibleWindStrength();
        float swing = (float)sin(ToAngle((g_GameTimeMs_006ECE6C + phase) % 2000, 0.0031400002f));
        float tilt = (float)(swing * ((double)wind * 0.25));

        // Tilt the up vector within the entity's own plane and rebuild the forward vector from it.
        Vec4 up = {(float)((double)tilt * right.z + 0.0), 1.0f, (float)(0.0 - (double)right.x * tilt), 0.0f};
        Vec3Normalise_0041A840(&up);
        Vec4 cross = {0.0f, 0.0f, 0.0f, 0.0f};
        Vec3_Cross_0060D910(&cross, &right, &up);
        Vec4 forward = cross;
        Vec3Normalise_0041A840(&forward);

        SetRow(frame->local.m[1], up.x, up.y, up.z);
        SetRow(frame->local.m[2], forward.x, forward.y, forward.z);
    } else if (flags & kSpinUpright) {
        frame = ((Clump_t*)self->clump)->rootFrame;
        float angle = ToAngle(g_GameTimeMs_006ECE6C & 0x3FF, 0.0061328127f);
        float sine = (float)sin(angle);
        float cosine = (float)cos(angle);
        SetRow(frame->local.m[1], 0.0f, 1.0f, 0.0f);
        SetRow(frame->local.m[0], sine, 0.0f, cosine);
        SetRow(frame->local.m[2], -cosine, 0.0f, sine);
    } else if (flags & kSpinForwardAlongX) {
        frame = ((Clump_t*)self->clump)->rootFrame;
        float angle = ToAngle(g_GameTimeMs_006ECE6C & 0x3FF, 0.0061328127f);
        float sine = (float)sin(angle);
        float cosine = (float)cos(angle);
        SetRow(frame->local.m[1], 0.0f, sine, cosine);
        SetRow(frame->local.m[0], 0.0f, -cosine, sine);
        SetRow(frame->local.m[2], 1.0f, 0.0f, 0.0f);
    } else if (flags & kSpinForwardUp) {
        frame = ((Clump_t*)self->clump)->rootFrame;
        float angle = ToAngle(g_GameTimeMs_006ECE6C & 0x3FF, 0.0061328127f);
        float sine = (float)sin(angle);
        float cosine = (float)cos(angle);
        SetRow(frame->local.m[1], sine, 0.0f, cosine);
        SetRow(frame->local.m[0], -cosine, 0.0f, sine);
        SetRow(frame->local.m[2], 0.0f, 1.0f, 0.0f);
    } else {
        if (typeData->classId != kClassCollectable ||
            !IsSpinningCollectable(((CCollectableTypeData*)typeData)->collectableType))
            return;

        frame = ((Clump_t*)self->clump)->rootFrame;
        float angle = -ToAngle(g_GameTimeMs_006ECE6C & 0x7FF, 0.0030664064f);
        float sine = (float)sin(angle);
        float cosine = (float)cos(angle);
        frame->local.m[1][0] = 0.0f;
        frame->local.m[1][1] = 1.0f;  // the original leaves m[1][2] as it was
        SetRow(frame->local.m[0], sine, 0.0f, cosine);
        SetRow(frame->local.m[2], -cosine, 0.0f, sine);
        return;  // the original does not mark the frame dirty here
    }

    Frame_t_MarkDirty_005C0820(((Clump_t*)self->clump)->rootFrame);
}

static inline bool IsNearZero(const Vec4& v)
{
    const float epsilon = 1e-05f;
    return __builtin_fabsf(v.x) <= epsilon && __builtin_fabsf(v.y) <= epsilon && __builtin_fabsf(v.z) <= epsilon;
}

static inline void NormaliseUnlessZero(Vec4* v)
{
    if (!IsNearZero(*v))
        Vec3_Scale_0060D860(v, v, (float)(1.0 / Vec3_Length_0060DA40(v)));
}

// Aims the entity's light matrix along the line from the nearest light entity within 20 m and in
// sight, or along the level's default light if there is none. Frees the matrix if there is neither.
// @fn 0x004E4D90 void(ecx)
extern "C" void CEntity_UpdateLightMatrix_004E4D90(CEntity* self)
{
    Vec4 direction = {0.0f, 0.0f, 0.0f, 0.0f};
    float nearest = 3.4028234663852886e+38f;

    for (LinkedListNode_t* node = g_WorldEntityList_007575F0; node; node = node->next) {
        CEntityLight* light = (CEntityLight*)node->data;
        if ((light->classFlags & kClassEntityLight) != kClassEntityLight || light->isRealLight)
            continue;

        const Vec4* lightPosition = (const Vec4*)light->position;
        Vec4 fromLight = {0.0f, 0.0f, 0.0f, 0.0f};
        Vec3_Sub_0060D830(&fromLight, ((Clump_t*)self->clump)->rootFrame->local.m[3], lightPosition);
        float distanceSquared = __builtin_fabsf(Vec3_LengthSquared_0060DA30(&fromLight));
        if (!(distanceSquared <= 400.0f && distanceSquared < nearest))
            continue;

        // Look from a little above the entity's origin.
        Vec4 raise = {0.0f, 0.3f, 0.0f, 0.0f};
        Vec4 start = {0.0f, 0.0f, 0.0f, 0.0f};
        Vec3_Add_0060D800(&start, ((Clump_t*)self->clump)->rootFrame->local.m[3], &raise);
        ColLine_t line;
        ColLine_t_ColLine_t_00415CF0(&line, &start, lightPosition);
        if (ColLine_t_IsSightBlocked_004D62E0(&line, 0xFFFBFFFF, 1, 1))
            continue;

        direction = fromLight;
        nearest = distanceSquared;
    }

    if (IsNearZero(direction) && g_HasDefaultLight_007895AC) {
        const float pi = 3.1415927f;
        float heading = (float)((double)g_DefaultLightHeading_007895A4 * pi / 180.0);
        direction.x = (float)cos(heading);
        float pitch = (float)((double)g_DefaultLightPitch_007895A8 * pi / 180.0);
        direction.y = (float)sin(pitch);
        direction.z = (float)sin(heading);
        Vec3_Scale_0060D860(&direction, &direction, -1.0f);
    }

    if (IsNearZero(direction)) {
        if (self->lightMatrix) {
            Mem_Free_00580EF0(self->lightMatrix);
            self->lightMatrix = nullptr;
        }
        return;
    }

    NormaliseUnlessZero(&direction);

    // Any vector that is not parallel to the direction will do to build the other two axes.
    Vec4 helper = {-direction.y, direction.z, direction.x, 0.0f};
    Vec4 right = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Cross_0060D910(&right, &helper, &direction);
    NormaliseUnlessZero(&right);

    Vec4 up = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Cross_0060D910(&up, &direction, &right);
    NormaliseUnlessZero(&up);

    if (!self->lightMatrix) {
        Matrix* matrix = (Matrix*)Mem_Alloc_00580ED0(sizeof(Matrix));
        if (matrix) {
            memset(matrix, 0, sizeof(Matrix));
            matrix->m[3][3] = 1.0f;
        }
        Matrix_SetIdentity_0057E390(matrix);
        self->lightMatrix = matrix;
        Matrix_SetIdentity_0057E390(matrix);
    }

    *(Vec4*)self->lightMatrix->m[2] = direction;
    *(Vec4*)self->lightMatrix->m[1] = up;
    *(Vec4*)self->lightMatrix->m[0] = right;
}
