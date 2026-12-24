// The weapon manager: creates the weapon and shot types from their ini files at level load, and
// creates weapons and explosions from those types.
#include "mh2/types.h"
#include "mh2/call.h"
#include "mh2/math.h"
#include "mh2/classes/CAmmoWeapon.h"
#include "mh2/classes/CAmmoWeaponTypeData.h"
#include "mh2/classes/CAreaShotTypeData.h"
#include "mh2/classes/CIniFileHandler.h"
#include "mh2/classes/CMeleeWeapon.h"
#include "mh2/classes/CMeleeWeaponTypeData.h"
#include "mh2/classes/CProjectileShotTypeData.h"
#include "mh2/classes/CShotTypeData.h"
#include "mh2/classes/CThrowingWeapon.h"
#include "mh2/classes/CThrowingWeaponTypeData.h"
#include "mh2/classes/CTripwireWeaponTypeData.h"
#include "mh2/classes/CWeapon.h"
#include "mh2/classes/CWeaponTypeData.h"
#include "mh2/classes/PtrList_t.h"
#include "mh2/classes/String_t.h"

extern "C" {
extern CIniFileHandler g_IniFileHandler_006ECD10;
extern String_t g_GlobalDataFolder_0075961C;
extern String_t g_WeaponTypesFileName_007595FC;
extern String_t g_ShotTypesFileName_00759824;
extern PtrList_t g_WeaponTypes_00797FA8;
extern PtrList_t g_ShotTypes_00797FB8;
extern uint8_t g_AiSoundManager_006E4B28[];

extern uint8_t vt_CWeaponTypeData_0065C3F0[];
extern uint8_t vt_CThrowingWeaponTypeData_0066D0EC[];

void* Mem_Alloc_00580ED0(uint32_t size);
// @abi 0x005B6F40 eax(s0)
const String_t* ReturnArgument_005B6F40(const String_t* a1);

void* String_t_String_t_005FDA60(String_t* self);
void* String_t_String_t_005FDDF0(String_t* self, word_t capacity);
void* String_t_String_t_005FDE20(String_t* self, const String_t* other);
void* String_t_AppendString_005FE050(String_t* self, const String_t* other);
bool String_t_Equals_005FDA80(String_t* self, const char* other);
String_t* CStrId_t_SetString_005FDD60(String_t* self, const char* text);
void String_t_Dtor_005FDB40(String_t* self);

bool CIniFileHandler_Open_0053BDE0(CIniFileHandler* self, const String_t* path, int32_t unused);
void CIniFileHandler_Close_0053AFA0(CIniFileHandler* self);
void CIniFileHandler_Rewind_0053AF20(CIniFileHandler* self);
// @abi 0x0053B0A0 al(ecx,s0)
bool CIniFileHandler_ReadSectionHeader_0053B0A0(CIniFileHandler* self, String_t* name);
// @abi 0x0053B190 al(ecx,s0)
bool CIniFileHandler_ReadKey_0053B190(CIniFileHandler* self, String_t* key);
void CIniFileHandler_ReadString_0053B8F0(CIniFileHandler* self, void* string);

// @abi 0x00556F10 eax(ecx,s0)
PtrListNode_t* PtrList_t_PushFront_00556F10(PtrList_t* self, void* data);

CMeleeWeaponTypeData* CMeleeWeaponTypeData_Ctor_004F55A0(CMeleeWeaponTypeData* self);
CAmmoWeaponTypeData* CAmmoWeaponTypeData_Constructor_004F0A50(CAmmoWeaponTypeData* self);
void* CTripwireWeaponTypeData_CTripwireWeaponTypeData_00604EB0(CTripwireWeaponTypeData* self);
void* CWeaponTypeData_Constructor_004ED300(CWeaponTypeData* self);
CShotTypeData* CShotTypeData_Constructor_004F1220(CShotTypeData* self);
void* CProjectileShotTypeData_CProjectileShotTypeData_00604F50(CProjectileShotTypeData* self);
void* CAreaShotTypeData_CAreaShotTypeData_00604EF0(CAreaShotTypeData* self);

// @abi 0x00605120 void(s0:b)
void CWeaponManager_t_LoadWeaponTypes_00605120(bool fileIsOpen);
CWeaponTypeData* CWeaponManager_t_FindWeaponType_00605060(const String_t* name);
CShotTypeData* CWeaponManager_t_FindShotType_006050C0(const String_t* name);

// @abi 0x00603A80 eax(ecx,s0,s1)
void* CWeapon_CWeapon_00603A80(CWeapon* self, CWeaponTypeData* type, void* collectable);
// @abi 0x00603EA0 eax(ecx,s0,s1)
void* CAmmoWeapon_CAmmoWeapon_00603EA0(CAmmoWeapon* self, CWeaponTypeData* type, void* collectable);
// @abi 0x00603C20 eax(ecx,s0,s1)
void* CMeleeWeapon_CMeleeWeapon_00603C20(CMeleeWeapon* self, CWeaponTypeData* type, void* collectable);
// @abi 0x00604E50 eax(ecx,s0,s1)
void* CThrowingWeapon_CThrowingWeapon_00604E50(CThrowingWeapon* self, CWeaponTypeData* type, void* collectable);
void CWeapon_SetPosition_00603530(CWeapon* self, const Vec4* position);
void CWeapon_SetDirection_00603560(CWeapon* self, const float* direction);
int32_t CWeapon_GetClass_00603490(CWeapon* self);

void Matrix_SetIdentity_0057E390(void* self);
void cDMAudio_AddExplosion_004C55B0(const float* position);
// @abi 0x00429F10 void(ecx,s0,s1)
void cAI_SoundManager_t_AddPositionSound_00429F10(void* self, int32_t sound, const Vec4* position);
// @abi 0x005E6190 eax(s0,s1,s2,s3,s4,s5,s6,s7,s8,s9,s10,s11,s12,s13:b,s14,s15)
int32_t CDecals_t_Add_005E6190(const Vec4* position, const Vec4* direction, void* entity, float minSize,
                               float maxSize, float minAngle, float maxAngle, int32_t red, int32_t green,
                               int32_t blue, int32_t alpha, float depth, int32_t type, bool a13, float a14,
                               float a15);
}

// CWeaponTypeData::weaponClass
enum : int32_t {
    kWeaponMelee = 0,
    kWeaponMeleeKick = 1,  // also creates a CMeleeWeapon
    kWeaponThrowing = 2,
    kWeaponAmmo = 3,
    kWeaponExploder = 4,
};

enum : int32_t {
    kAiSoundExplosion = 0x13,
    kDecalExplosion = 6,
};

// Gives every shot type its values: one RECORD per type, each key handed to the type itself.
// The caller may have the file open already.
// @fn 0x00605220 void(s0:b)
extern "C" void CWeaponManager_t_LoadShotTypes_00605220(bool fileIsOpen)
{
    String_t section;
    String_t key;
    String_t path;
    String_t_String_t_005FDDF0(&section, 0x100);
    String_t_String_t_005FDDF0(&key, 0x100);
    String_t_String_t_005FDE20(&path, ReturnArgument_005B6F40(&g_GlobalDataFolder_0075961C));
    String_t_AppendString_005FE050(&path, &g_ShotTypesFileName_00759824);
    if (!fileIsOpen) {
        CIniFileHandler_Open_0053BDE0(&g_IniFileHandler_006ECD10, &path, 0);
    }

    while (CIniFileHandler_ReadSectionHeader_0053B0A0(&g_IniFileHandler_006ECD10, &section)) {
        CShotTypeData* type = CWeaponManager_t_FindShotType_006050C0(&section);
        while (CIniFileHandler_ReadKey_0053B190(&g_IniFileHandler_006ECD10, &key)) {
            CallThis<void>(VFUNC(type, 0x04), type, &key);  // read this key's value
        }
    }

    CIniFileHandler_Close_0053AFA0(&g_IniFileHandler_006ECD10);
    String_t_Dtor_005FDB40(&path);
    String_t_Dtor_005FDB40(&key);
    String_t_Dtor_005FDB40(&section);
}

// Creates a weapon of the named type, in the class that type asks for. Null for an unknown class or
// when out of memory. Original bug: an unknown name is not checked and reads through null.
// @fn 0x00605320 eax(s0,s1)
extern "C" CWeapon* CWeaponManager_t_CreateWeapon_00605320(const String_t* typeName, void* collectable)
{
    CWeaponTypeData* type = CWeaponManager_t_FindWeaponType_00605060(typeName);
    switch (type->weaponClass) {
    case kWeaponMelee:
    case kWeaponMeleeKick: {
        void* memory = Mem_Alloc_00580ED0(0x74);
        return memory ? (CWeapon*)CMeleeWeapon_CMeleeWeapon_00603C20((CMeleeWeapon*)memory, type, collectable) : nullptr;
    }
    case kWeaponThrowing: {
        void* memory = Mem_Alloc_00580ED0(0x58);
        return memory ? (CWeapon*)CThrowingWeapon_CThrowingWeapon_00604E50((CThrowingWeapon*)memory, type, collectable)
                      : nullptr;
    }
    case kWeaponAmmo: {
        void* memory = Mem_Alloc_00580ED0(0xAC);
        return memory ? (CWeapon*)CAmmoWeapon_CAmmoWeapon_00603EA0((CAmmoWeapon*)memory, type, collectable) : nullptr;
    }
    case kWeaponExploder: {
        void* memory = Mem_Alloc_00580ED0(0x54);
        return memory ? (CWeapon*)CWeapon_CWeapon_00603A80((CWeapon*)memory, type, collectable) : nullptr;
    }
    default:
        return nullptr;
    }
}

// Fires a temporary weapon of the named type once at a point, then deletes it. An exploder also
// makes its sound, alerts the AI and leaves a scorch mark. Position (zero if null) and direction
// may be null. Returns 0 if the weapon could not be created, else 1.
// @fn 0x00605470 eax(s0,s1,s2)
extern "C" int32_t CWeaponManager_t_CreateExplosion_00605470(const String_t* typeName, const Vec4* position,
    const Vec4* direction)
{
    CWeapon* weapon = CWeaponManager_t_CreateWeapon_00605320(typeName, nullptr);
    if (!weapon) {
        return 0;
    }

    Matrix matrix = {};
    matrix.m[3][3] = 1.0f;
    Matrix_SetIdentity_0057E390(&matrix);
    weapon->matrix = &matrix;

    Vec4 point = {0.0f, 0.0f, 0.0f, 0.0f};
    if (position) {
        point = *position;
    }
    CWeapon_SetPosition_00603530(weapon, &point);
    if (direction) {
        Vec4 aim = *direction;
        CWeapon_SetDirection_00603560(weapon, &aim.x);
    }
    CallThis<int32_t>(VFUNC(weapon, 0x08), weapon, (int32_t)1);  // fire, forced

    if (CWeapon_GetClass_00603490(weapon) == kWeaponExploder && position) {
        cDMAudio_AddExplosion_004C55B0(&point.x);
        cAI_SoundManager_t_AddPositionSound_00429F10(g_AiSoundManager_006E4B28, kAiSoundExplosion, &point);
        CDecals_t_Add_005E6190(&point, nullptr, nullptr, 4.0f, 5.0f, 0.0f, 359.0f, -1, -1, -1, -1, -1.0f,
                               kDecalExplosion, true, 1.0f, 90.0f);
    }
    CallThis<void*>(VFUNC(weapon, 0x00), weapon, (int32_t)1);  // deleting destructor
    return 1;
}

// Creates an empty weapon type for a WC_ class name. An unknown name gives `previous` back.
static CWeaponTypeData* CreateWeaponType(String_t* className, CWeaponTypeData* previous)
{
    if (String_t_Equals_005FDA80(className, "WC_MELEE") || String_t_Equals_005FDA80(className, "WC_MELEE_KICK")) {
        void* memory = Mem_Alloc_00580ED0(0xEC);
        return memory ? (CWeaponTypeData*)CMeleeWeaponTypeData_Ctor_004F55A0((CMeleeWeaponTypeData*)memory) : nullptr;
    }
    if (String_t_Equals_005FDA80(className, "WC_THROWING")) {
        CWeaponTypeData* type = (CWeaponTypeData*)Mem_Alloc_00580ED0(0x28);
        if (type) {
            type->vtable = (void**)vt_CWeaponTypeData_0065C3F0;
            String_t_String_t_005FDA60(&type->name);
            String_t_String_t_005FDA60((String_t*)&type->shotType1);
            String_t_String_t_005FDA60((String_t*)&type->shotType2);
            String_t_String_t_005FDA60((String_t*)&type->modelSpecialWeaponAnim);
            type->vtable = (void**)vt_CThrowingWeaponTypeData_0066D0EC;
        }
        return type;
    }
    if (String_t_Equals_005FDA80(className, "WC_AMMO")) {
        void* memory = Mem_Alloc_00580ED0(0xCC);
        return memory ? (CWeaponTypeData*)CAmmoWeaponTypeData_Constructor_004F0A50((CAmmoWeaponTypeData*)memory)
                      : nullptr;
    }
    if (String_t_Equals_005FDA80(className, "WC_TRIPWIRE")) {
        void* memory = Mem_Alloc_00580ED0(0x28);
        return memory ? (CWeaponTypeData*)CTripwireWeaponTypeData_CTripwireWeaponTypeData_00604EB0(
                            (CTripwireWeaponTypeData*)memory)
                      : nullptr;
    }
    if (String_t_Equals_005FDA80(className, "WC_EXPLODER")) {
        void* memory = Mem_Alloc_00580ED0(0x28);
        return memory ? (CWeaponTypeData*)CWeaponTypeData_Constructor_004ED300((CWeaponTypeData*)memory) : nullptr;
    }
    return previous;
}

// Reads the weapon type file twice: first creates a named type for each RECORD, from the CLASS on
// its first line, then loads their values.
// Original bugs: a record without a known CLASS renames and lists the previous record's type again
// (for the first record the pointer is not set: it holds the key's text buffer), and running out
// of memory writes through null.
// @fn 0x00605610 void()
extern "C" void CWeaponManager_t_InitWeaponTypes_00605610()
{
    String_t section;
    String_t key;
    String_t path;
    String_t_String_t_005FDDF0(&section, 0x100);
    String_t_String_t_005FDDF0(&key, 0x100);
    String_t_String_t_005FDE20(&path, ReturnArgument_005B6F40(&g_GlobalDataFolder_0075961C));
    String_t_AppendString_005FE050(&path, &g_WeaponTypesFileName_007595FC);
    CIniFileHandler_Open_0053BDE0(&g_IniFileHandler_006ECD10, &path, 0);

    if (CIniFileHandler_ReadSectionHeader_0053B0A0(&g_IniFileHandler_006ECD10, &section)) {
        CWeaponTypeData* type = (CWeaponTypeData*)key.text;  // never set in the original source (?)
        do {
            CIniFileHandler_ReadKey_0053B190(&g_IniFileHandler_006ECD10, &key);
            if (String_t_Equals_005FDA80(&key, "CLASS")) {
                CIniFileHandler_ReadString_0053B8F0(&g_IniFileHandler_006ECD10, &key);
                type = CreateWeaponType(&key, type);
            }
            CStrId_t_SetString_005FDD60(&type->name, section.text);
            PtrList_t_PushFront_00556F10(&g_WeaponTypes_00797FA8, type);
        } while (CIniFileHandler_ReadSectionHeader_0053B0A0(&g_IniFileHandler_006ECD10, &section));
    }

    CIniFileHandler_Rewind_0053AF20(&g_IniFileHandler_006ECD10);
    CWeaponManager_t_LoadWeaponTypes_00605120(true);
    String_t_Dtor_005FDB40(&path);
    String_t_Dtor_005FDB40(&key);
    String_t_Dtor_005FDB40(&section);
}

// Creates an empty shot type for an SC_ class name. An unknown name gives `previous` back.
static CShotTypeData* CreateShotType(String_t* className, CShotTypeData* previous)
{
    if (String_t_Equals_005FDA80(className, "SC_BASIC") || String_t_Equals_005FDA80(className, "SC_INSTANT")
        || String_t_Equals_005FDA80(className, "SC_INSTANT_MACHINEGUN")
        || String_t_Equals_005FDA80(className, "SC_MELEE") || String_t_Equals_005FDA80(className, "SC_MELEE_KICK")
        || String_t_Equals_005FDA80(className, "SC_MELEE_OBSTRUCT")) {
        void* memory = Mem_Alloc_00580ED0(0xBC);
        return memory ? CShotTypeData_Constructor_004F1220((CShotTypeData*)memory) : nullptr;
    }
    if (String_t_Equals_005FDA80(className, "SC_PROJECTILE")
        || String_t_Equals_005FDA80(className, "SC_PROJECTILE_WEAPON")) {
        void* memory = Mem_Alloc_00580ED0(0xE4);
        return memory ? (CShotTypeData*)CProjectileShotTypeData_CProjectileShotTypeData_00604F50(
                            (CProjectileShotTypeData*)memory)
                      : nullptr;
    }
    if (String_t_Equals_005FDA80(className, "SC_AREA")) {
        void* memory = Mem_Alloc_00580ED0(0xC8);
        return memory ? (CShotTypeData*)CAreaShotTypeData_CAreaShotTypeData_00604EF0((CAreaShotTypeData*)memory)
                      : nullptr;
    }
    return previous;
}

// The same as CWeaponManager_t_InitWeaponTypes for the shot type file, original bugs included.
// (00605850 in the original, only reached by the jump at the end of Init.)
static void InitShotTypes()
{
    String_t section;
    String_t key;
    String_t path;
    String_t_String_t_005FDDF0(&section, 0x100);
    String_t_String_t_005FDDF0(&key, 0x100);
    String_t_String_t_005FDE20(&path, ReturnArgument_005B6F40(&g_GlobalDataFolder_0075961C));
    String_t_AppendString_005FE050(&path, &g_ShotTypesFileName_00759824);
    CIniFileHandler_Open_0053BDE0(&g_IniFileHandler_006ECD10, &path, 0);

    if (CIniFileHandler_ReadSectionHeader_0053B0A0(&g_IniFileHandler_006ECD10, &section)) {
        CShotTypeData* type = (CShotTypeData*)key.text;  // never set in the original source (?)
        do {
            CIniFileHandler_ReadKey_0053B190(&g_IniFileHandler_006ECD10, &key);
            if (String_t_Equals_005FDA80(&key, "CLASS")) {
                CIniFileHandler_ReadString_0053B8F0(&g_IniFileHandler_006ECD10, &key);
                type = CreateShotType(&key, type);
            }
            CStrId_t_SetString_005FDD60((String_t*)&type->name, section.text);
            PtrList_t_PushFront_00556F10(&g_ShotTypes_00797FB8, type);
        } while (CIniFileHandler_ReadSectionHeader_0053B0A0(&g_IniFileHandler_006ECD10, &section));
    }

    CIniFileHandler_Rewind_0053AF20(&g_IniFileHandler_006ECD10);
    CWeaponManager_t_LoadShotTypes_00605220(true);
    String_t_Dtor_005FDB40(&path);
    String_t_Dtor_005FDB40(&key);
    String_t_Dtor_005FDB40(&section);
}

// Creates and loads all weapon types, then all shot types, for a level.
// @fn 0x00605A70 void()
extern "C" void CWeaponManager_t_Init_00605A70()
{
    CWeaponManager_t_InitWeaponTypes_00605610();
    InitShotTypes();
}
