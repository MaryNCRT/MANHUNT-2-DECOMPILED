// Reading the lines of an entity type record: the labels every type understands, and those of
// the useable types (switches, levers, doors, generic useables).
#include "mh2/types.h"
#include "mh2/call.h"
#include "mh2/crt.h"
#include "mh2/math.h"
#include "mh2/classes/CEntitySoundData.h"
#include "mh2/classes/CIniFileHandler.h"
#include "mh2/classes/CPhysicsTypeData.h"
#include "mh2/classes/CTypeData.h"
#include "mh2/classes/CUseableTypeData.h"
#include "mh2/classes/DamageLevel_t.h"
#include "mh2/classes/FxManager_t.h"
#include "mh2/classes/FxSystemBP_t.h"
#include "mh2/classes/String_t.h"
#include "mh2/classes/TextureAnimLink_t.h"
#include "mh2/classes/TextureAnim_t.h"

extern "C" {
extern CIniFileHandler g_IniFileHandler_006ECD10;
extern FxManager_t g_FxManager_0076BF38;

// @abi 0x005FDA80 al(ecx,s0)
bool String_t_Equals_005FDA80(String_t* self, const char* other);
// @abi 0x005FDA60 eax(ecx)
void* String_t_String_t_005FDA60(String_t* self);
// @abi 0x005FDB40 void(ecx)
void String_t_Dtor_005FDB40(String_t* self);
// @abi 0x005FDBB0 eax(ecx,s0)
char* String_t_Find_005FDBB0(String_t* self, const char* what);

// @abi 0x0053B8F0 void(ecx,s0)
void CIniFileHandler_ReadString_0053B8F0(CIniFileHandler* self, void* string);
// @abi 0x0053B260 eax(ecx,s0)
int32_t CIniFileHandler_ReadFloat_0053B260(CIniFileHandler* self, float* value);
// @abi 0x0053B490 eax(ecx,s0,s1,s2)
int32_t CIniFileHandler_ReadVec3_0053B490(CIniFileHandler* self, float* x, float* y, float* z);
// @abi 0x0053B500 void(ecx,s0,s1,s2,s3)
void CIniFileHandler_ReadInt4_0053B500(CIniFileHandler* self, int32_t* a, int32_t* b, int32_t* c, int32_t* d);
// @abi 0x0053B6D0 void(ecx,s0)
void CIniFileHandler_ReadInt_0053B6D0(CIniFileHandler* self, int32_t* value);
// @abi 0x0053B710 void(ecx,s0,s1)
void CIniFileHandler_ReadCString2_0053B710(CIniFileHandler* self, char* first, char* second);

// @abi 0x004DFF70 eax(s0)
uint32_t ParseEntityClass_004DFF70(String_t* name);
// @abi 0x004ED930 void(ecx,s0)
void CTypeData_ReadMaterial_004ED930(CTypeData* self, CIniFileHandler* ini);
// @abi 0x00421D36 eax(s0)
CPhysicsTypeData* FindPhysicsTypeData_00421D36(const char* name);
// @abi 0x004E98A0 eax(s0)
CEntitySoundData* FindEntitySoundData_004E98A0(const char* name);
// @abi 0x004E9860 eax(s0)
TextureAnim_t* FindTextureAnim_004E9860(const char* name);
// @abi 0x00580ED0 eax(s0)
void* Mem_Alloc_00580ED0(uint32_t size);
// @abi 0x004ED370 eax(ecx,s0,s1,s2)
void* TextureAnimLink_t_Constructor_004ED370(TextureAnimLink_t* self, const char* name, TextureAnim_t* anim,
                                             TextureAnimLink_t* next);
// The manager object the original passes in ecx is never used.
// @abi 0x005BC760 ax(s0)
int16_t MaterialManager_t_FromName_005BC760(const char* name);
// @abi 0x0057A3E0 eax(ecx,s0)
FxSystemBP_t* FxManager_t_FindFxSystemBP_0057A3E0(FxManager_t* self, const char* name);
}

// The strings of the type data are stored as text pointer, length, capacity.
static inline void ReadString(char** string)
{
    CIniFileHandler_ReadString_0053B8F0(&g_IniFileHandler_006ECD10, string);
}

static inline void ReadFloat(float* value)
{
    CIniFileHandler_ReadFloat_0053B260(&g_IniFileHandler_006ECD10, value);
}

static inline void ReadVec3(Vec3* v)
{
    CIniFileHandler_ReadVec3_0053B490(&g_IniFileHandler_006ECD10, &v->x, &v->y, &v->z);
}

static inline DamageLevel_t* DamageLevelsOf(CTypeData* self)
{
    return (DamageLevel_t*)self->damageLevels;
}

struct NamedValue {
    const char* name;
    uint32_t value;
};

// The value listed for a name, or null.
template <size_t N>
static inline const NamedValue* FindNamed(const NamedValue (&table)[N], String_t* name)
{
    for (const NamedValue& entry : table) {
        if (String_t_Equals_005FDA80(name, entry.name)) {
            return &entry;
        }
    }
    return nullptr;
}

// Handles one line of a type record: `key` is its label, the values are still to be read from the
// settings file. Returns false for an unknown label. The error texts are made but never shown.
// @fn 0x004ED990 al(ecx,s0)
extern "C" bool CTypeData_ParseField_004ED990(CTypeData* self, String_t* key)
{
    // 80 bytes in the original, where a longer text ran on into the unused texture name buffers.
    char message[80 + 512 + 512];

    if (String_t_Equals_005FDA80(key, "CLASS")) {
        // The result is dropped; the class was presumably set when the record was created (?).
        String_t className;
        String_t_String_t_005FDA60(&className);
        ReadString(&className.text);
        ParseEntityClass_004DFF70(&className);
        String_t_Dtor_005FDB40(&className);
        return true;
    }
    if (String_t_Equals_005FDA80(key, "MODEL")) {
        ReadString(&self->model);
        const char* model = self->modelLen ? self->model : nullptr;
        self->hasModel = model != nullptr;
        return true;
    }
    if (String_t_Equals_005FDA80(key, "COLLISION_DATA")) {
        ReadString(&self->collisionData);
        const char* collisionData = self->collisionDataLen ? self->collisionData : nullptr;
        self->hasCollisionData = collisionData != nullptr;
        return true;
    }
    if (String_t_Equals_005FDA80(key, "ANIMATION_BLOCK")) {
        ReadString(&self->animationBlock);
        return true;
    }
    if (String_t_Equals_005FDA80(key, "SPAWN")) {
        ReadString(&self->spawn);
        return true;
    }
    if (String_t_Equals_005FDA80(key, "DAMAGE_SPAWN")) {
        ReadString(&self->damageSpawn);
        return true;
    }
    if (String_t_Equals_005FDA80(key, "SPAWN_POSITION")) {
        ReadVec3(&self->spawnPosition);
        return true;
    }
    if (String_t_Equals_005FDA80(key, "SPAWN_VELOCITY")) {
        ReadVec3(&self->spawnVelocity);
        return true;
    }
    if (String_t_Equals_005FDA80(key, "CAMERA_COLLIDABLE")) {
        self->cameraCollidable = true;
        return true;
    }
    if (String_t_Equals_005FDA80(key, "MATERIAL")) {
        CTypeData_ReadMaterial_004ED930(self, &g_IniFileHandler_006ECD10);
        return true;
    }
    if (String_t_Equals_005FDA80(key, "PHYSICS")) {
        String_t name;
        String_t_String_t_005FDA60(&name);
        ReadString(&name.text);
        self->physicsTypeData = FindPhysicsTypeData_00421D36(name.text);
        if (!self->physicsTypeData) {
            sprintf(message, "%s physics type not recognised", name.text);
        }
        String_t_Dtor_005FDB40(&name);
        return true;
    }
    if (String_t_Equals_005FDA80(key, "STATE_SOUNDS")) {
        String_t name;
        String_t_String_t_005FDA60(&name);
        ReadString(&name.text);
        self->stateSounds = FindEntitySoundData_004E98A0(name.text);
        String_t_Dtor_005FDB40(&name);
        return true;
    }
    if (String_t_Equals_005FDA80(key, "LOD_DISTANCE")) {
        float distance;
        ReadFloat(&distance);
        self->lodDistance = distance;
        return true;
    }
    if (String_t_Equals_005FDA80(key, "LOD_INFO")) {
        return true;
    }
    if (String_t_Equals_005FDA80(key, "LOD_DATA")) {
        // Two distances are kept squared. Nothing stops a fifth line from writing past the array.
        DamageLevel_t* level = &DamageLevelsOf(self)[self->numDamageLevels];
        int32_t* lastDistance = &AT(int32_t, level, 0xC);
        CIniFileHandler_ReadInt4_0053B500(&g_IniFileHandler_006ECD10, &level->state, &level->distance,
                                          (int32_t*)&level->healthPercent, lastDistance);
        if (*lastDistance == -1) {
            *lastDistance = 0;
        }
        level->distance *= level->distance;
        *lastDistance *= *lastDistance;
        self->numDamageLevels++;
        return true;
    }

    static const NamedValue kFlagLabels[] = {
        {"LOCKED", 0x1},
        {"CUSHIONS", 0x2},
        {"BLOCKS", 0x4},
        {"SEARCHABLE", 0x8},
        {"SMASHABLE", 0x10},
        {"SMASHABLE2", 0x200},
        {"SMASHABLE3", 0x10000000},
        {"SMASHABLE4", 0x20000000},
        {"TREEINWIND", 0x400},
        {"BUSHINWIND", 0x800},
        {"SWINGINWIND", 0x1000},
        {"SIGNINWIND", 0x2000},
        {"ROTATELIKEFAN", 0x4000},
        {"ROTATELIKEFANX", 0x40000},
        {"ROTATELIKEFANZ", 0x80000},
        {"ROTATELIKESEARCHLIGHT", 0x8000},
        {"ATTRACTSCROWS", 0x200000},
        {"MADEOFIRON", 0x10000},
        {"SPAWN_SAFE", 0x20000},
        {"NO_COL_ON_DAMAGE", 0x100000},
        {"KICKABLE", 0x80},
        {"GAS_CAN", 0x400000},
    };
    if (const NamedValue* flag = FindNamed(kFlagLabels, key)) {
        self->flags |= flag->value;
        return true;
    }
    if (String_t_Equals_005FDA80(key, "GAS_CAN_CREATION_TIME_OF_ENVEXEC_OBJ")) {
        ReadFloat(&self->gasCanCreationTimeOfEnvexecObj);
        return true;
    }
    if (String_t_Equals_005FDA80(key, "GAS_PUDDLE_INCREMENT")) {
        ReadFloat(&self->gasPuddleIncrement);
        return true;
    }

    static const NamedValue kRenderFlagLabels[] = {
        {"SHADOW", 0x40},
        {"HARDHEAD", 0x800000},
        {"TRANSPARENT", 0x20},
        {"FORCE_VISIBLE", 0x40000000},
        {"DONT_LIGHT", 0x100},
    };
    if (const NamedValue* flag = FindNamed(kRenderFlagLabels, key)) {
        self->flags |= flag->value;
        return true;
    }
    if (String_t_Equals_005FDA80(key, "TEXTURE_ANIM")) {
        char textureName[512];
        char animName[512];
        CIniFileHandler_ReadCString2_0053B710(&g_IniFileHandler_006ECD10, textureName, animName);
        TextureAnim_t* anim = FindTextureAnim_004E9860(animName);
        if (anim) {
            TextureAnimLink_t* link = (TextureAnimLink_t*)Mem_Alloc_00580ED0(sizeof(TextureAnimLink_t));
            if (link) {
                link = (TextureAnimLink_t*)TextureAnimLink_t_Constructor_004ED370(link, textureName, anim,
                                                                                  self->textureAnims);
            }
            self->textureAnims = link;
        }
        return true;
    }
    if (String_t_Equals_005FDA80(key, "MIRROR")) {
        self->flags |= 0x1000000;
        return true;
    }
    if (String_t_Equals_005FDA80(key, "DEPTHOFFSET")) {
        ReadFloat(&self->depthoffset);
        return true;
    }
    if (String_t_Equals_005FDA80(key, "ADDITIVEBLEND")) {
        self->flags |= 0x4000000;
        return true;
    }
    if (String_t_Equals_005FDA80(key, "NODEPTHWRITE")) {
        self->flags |= 0x8000000;
        return true;
    }
    if (String_t_Equals_005FDA80(key, "LIGHT_ANCHOR")) {
        ReadVec3(&self->lightAnchor);
        return true;
    }
    if (String_t_Equals_005FDA80(key, "IMPULSE_LIMIT")) {
        ReadFloat(&self->impulseLimit);
        return true;
    }
    if (String_t_Equals_005FDA80(key, "HIT_POINTS")) {
        int32_t hitPoints;
        CIniFileHandler_ReadInt_0053B6D0(&g_IniFileHandler_006ECD10, &hitPoints);
        self->hitPoints = hitPoints;
        return true;
    }
    if (String_t_Equals_005FDA80(key, "BND_SPH_BOOST")) {
        ReadFloat(&self->bndSphBoost);
        return true;
    }
    if (String_t_Equals_005FDA80(key, "ARMOUR_CLASS")) {
        static const NamedValue kArmourClasses[] = {
            {"ARM_NONE", 0},
            {"ARM_LIGHT", 1},
            {"ARM_MEDIUM", 2},
            {"ARM_HEAVY", 3},
            {"ARM_INVULNERABLE", 4},
        };
        String_t name;
        String_t_String_t_005FDA60(&name);
        ReadString(&name.text);
        if (const NamedValue* armour = FindNamed(kArmourClasses, &name)) {
            self->armourClass = (int32_t)armour->value;
        } else {
            sprintf(message, "Unrecognised armour class %s", name.text);
        }
        String_t_Dtor_005FDB40(&name);
        return true;
    }
    // Never reached: MATERIAL was handled above.
    if (String_t_Equals_005FDA80(key, "MATERIAL")) {
        String_t name;
        String_t_String_t_005FDA60(&name);
        ReadString(&name.text);
        self->material = MaterialManager_t_FromName_005BC760(name.text);
        if (self->material < 0) {
            sprintf(message, "Unrecognised material name %s", name.text);
        }
        String_t_Dtor_005FDB40(&name);
        return true;
    }
    if (String_t_Equals_005FDA80(key, "DAMAGE_FX")) {
        String_t name;
        String_t_String_t_005FDA60(&name);
        ReadString(&name.text);
        FxSystemBP_t* blueprint = FxManager_t_FindFxSystemBP_0057A3E0(&g_FxManager_0076BF38, name.text);
        // The header still has this field as a number; it holds the blueprint pointer.
        AT(FxSystemBP_t*, &self->damageFx, 0) = blueprint;
        if (!blueprint) {
            sprintf(message, "Damage FX %s does not exist!", name.text);
        }
        String_t_Dtor_005FDB40(&name);
        return true;
    }
    if (String_t_Equals_005FDA80(key, "ENV_EXECUTE_HEAD_SEVER_TIME")) {
        ReadFloat(&self->envExecuteHeadSeverTime);
        return true;
    }
    if (String_t_Equals_005FDA80(key, "ENV_EXECUTE_HEAD_EXPLODE_TIME")) {
        ReadFloat(&self->envExecuteHeadExplodeTime);
        return true;
    }
    if (String_t_Equals_005FDA80(key, "ENV_EXECUTE_FACE_EXPRESSION_TIME")) {
        ReadFloat(&self->envExecuteFaceExpressionTime);
        return true;
    }
    if (String_t_Equals_005FDA80(key, "ENV_EXECUTE_HEAD_EXPLODE_TYPE")) {
        ReadFloat(&self->envExecuteHeadExplodeType);
        return true;
    }
    if (String_t_Equals_005FDA80(key, "EXPLODE_ON_DEATH")) {
        self->explodeOnDeath = true;
        return true;
    }
    if (String_t_Equals_005FDA80(key, "EXPLODED_MODEL")) {
        ReadString(&self->explodedModel);
        return true;
    }
    if (String_t_Equals_005FDA80(key, "EXPLODE_PART_MODEL")) {
        ReadString(&self->explodePartModel);
        return true;
    }
    if (String_t_Equals_005FDA80(key, "EXPLODE_VELOCITY")) {
        ReadVec3(&self->explodeVelocity);
        return true;
    }
    if (String_t_Equals_005FDA80(key, "EXPLODE_PART_COUNT")) {
        CIniFileHandler_ReadInt_0053B6D0(&g_IniFileHandler_006ECD10, &self->explodePartCount);
        return true;
    }
    if (String_t_Equals_005FDA80(key, "ATTACH_ENTITY_NAME")) {
        ReadString(&self->attachEntityName);
        return true;
    }
    if (String_t_Equals_005FDA80(key, "ATTACH_ENTITY_TO_HELPER")) {
        ReadString(&self->attachEntityToHelper);
        return true;
    }
    if (String_t_Equals_005FDA80(key, "HEAD_EXECUTE")) {
        return true;
    }
    sprintf(message, "Unrecognised type data .ini label : %s \n", key->text);
    return false;
}

// Reads a USEABLE_CLASS value. GENERIC_USEABLE_n becomes 0x13 + n; SEARCHABLE is accepted but
// leaves the class as it was. The error text is made but never shown.
static inline void ReadUseableClass(CUseableTypeData* self)
{
    static const NamedValue kClassesBeforeSearchable[] = {
        {"SWITCH", 0},
        {"BUTTON", 1},
        {"CONSOLE_BUTTON", 2},
        {"LEVER", 3},
        {"LEVER_LOW", 4},
        {"POWER_LEVER", 5},
        {"WHEEL", 6},
        {"PADLOCK", 7},
        {"ROPE", 8},
        {"GENERATOR", 9},
        {"VANDOORS", 0xA},
        {"LOCK", 0xB},
    };
    static const NamedValue kClassesAfterSearchable[] = {
        {"DEFAULT_JAM_DOOR", 0xC},
        {"FLOORBOARD", 0xE},
        {"GATEWHEEL", 0xF},
        {"CARSEAT", 0x10},
        {"REMOTECONTROL", 0x11},
        {"TELEVISION", 0x12},
        {"RETINASCANNER", 0x13},
    };
    static const char kGenericPrefix[] = "GENERIC_USEABLE_";

    String_t name;
    String_t_String_t_005FDA60(&name);
    ReadString(&name.text);

    const NamedValue* known = FindNamed(kClassesBeforeSearchable, &name);
    if (!known && !String_t_Equals_005FDA80(&name, "SEARCHABLE")) {
        known = FindNamed(kClassesAfterSearchable, &name);
        if (!known) {
            int32_t number = 0;
            if (String_t_Find_005FDBB0(&name, kGenericPrefix)) {
                number = atoi(name.text + strlen(kGenericPrefix));
            }
            if (number != 0) {
                self->useableClass = number + 0x13;
            } else {
                char message[80];
                sprintf(message, "Unrecognised weapon useable class %s", name.text);
            }
        }
    }
    if (known) {
        self->useableClass = (int32_t)known->value;
    }
    String_t_Dtor_005FDB40(&name);
}

// Handles one line of a useable type's record; labels it does not know go to the base type.
// @fn 0x004EF760 al(ecx,s0)
extern "C" bool CUseableTypeData_ParseField_004EF760(CUseableTypeData* self, String_t* key)
{
    if (String_t_Equals_005FDA80(key, "USEABLE_CLASS")) {
        ReadUseableClass(self);
        return true;
    }
    if (String_t_Equals_005FDA80(key, "HOTSPOT_RADIUS")) {
        ReadFloat(&self->hotspotRadius);
        return true;
    }
    if (String_t_Equals_005FDA80(key, "FOCUS_RADIUS")) {
        ReadFloat(&self->focusRadius);
        return true;
    }
    if (String_t_Equals_005FDA80(key, "MUST_ALIGN")) {
        self->mustAlign = 1;
        return true;
    }
    if (String_t_Equals_005FDA80(key, "USE_DELAY")) {
        ReadFloat(&self->useDelay);
        return true;
    }
    if (String_t_Equals_005FDA80(key, "USEABLE_ANIM")) {
        ReadString(&self->useableAnim);
        return true;
    }
    if (String_t_Equals_005FDA80(key, "USEABLE_OFF_ANIM")) {
        ReadString(&self->useableOffAnim);
        return true;
    }
    if (String_t_Equals_005FDA80(key, "USE_ITEM")) {
        // Nothing stops a fourth item from writing past the array.
        ReadString(&self->useItems[self->numUseItems].text);
        self->numUseItems++;
        return true;
    }
    if (String_t_Equals_005FDA80(key, "HOTSPOT_HORIZ_DIST")) {
        ReadFloat(&self->hotspotHorizDist);
        return true;
    }
    if (String_t_Equals_005FDA80(key, "HOTSPOT_VERT_DIST")) {
        ReadFloat(&self->hotspotVertDist);
        return true;
    }
    if (String_t_Equals_005FDA80(key, "DESTROY_TIME")) {
        ReadFloat(&self->destroyTime);
        return true;
    }
    if (String_t_Equals_005FDA80(key, "COLLECTABLE_ANIM")) {
        ReadString(&self->collectableAnim);
        return true;
    }
    if (String_t_Equals_005FDA80(key, "INTERUPTABLE")) {
        self->interuptable = 1;
        return true;
    }
    if (String_t_Equals_005FDA80(key, "SWITCH_MODEL")) {
        self->switchModel = 1;
        return true;
    }
    if (String_t_Equals_005FDA80(key, "WIND_UP")) {
        self->windUp = 1;
        return true;
    }
    if (String_t_Equals_005FDA80(key, "2_STATE")) {
        self->twoState = 1;
        return true;
    }
    if (String_t_Equals_005FDA80(key, "MULTIPLE")) {
        self->multiple = 1;
        return true;
    }
    if (String_t_Equals_005FDA80(key, "TURN_OFF_COLLISIONS")) {
        self->turnOffCollisions = 1;
        return true;
    }
    if (String_t_Equals_005FDA80(key, "DESTROY_WHEN_USED")) {
        self->destroyWhenUsed = 1;
        return true;
    }
    if (String_t_Equals_005FDA80(key, "MIRROR_USEABLE")) {
        self->mirrorUseable = true;
        return true;
    }
    if (String_t_Equals_005FDA80(key, "MIRROR_USEABLE_OFFSET")) {
        ReadFloat(&self->mirrorUseableOffset);
        return true;
    }
    return CTypeData_ParseField_004ED990(self, key);
}
