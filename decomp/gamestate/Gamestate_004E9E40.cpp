// Writing the state of one entity into a save buffer (the records SaveEntityStates_004EC6A0 collects).
#include "mh2/types.h"
#include "mh2/call.h"
#include "mh2/math.h"
#include "mh2/classes/CDoor.h"
#include "mh2/classes/CEntity.h"
#include "mh2/classes/CHunter.h"
#include "mh2/classes/CInventory.h"
#include "mh2/classes/CPed.h"
#include "mh2/classes/CPedBodyAnim_t.h"
#include "mh2/classes/CPlayer.h"
#include "mh2/classes/CSlideDoor.h"
#include "mh2/classes/CUseable.h"
#include "mh2/classes/CUseableTypeData.h"
#include "mh2/classes/Clump_t.h"
#include "mh2/classes/ColLine_t.h"
#include "mh2/classes/ColResult_t.h"
#include "mh2/classes/Frame_t.h"
#include "mh2/classes/String_t.h"

enum : uint32_t {  // CEntity::classFlags
    CLASS_HUNTER = 0x1F,
    CLASS_PLAYER = 0x20F,
    CLASS_COLLECTABLE = 0x1001,
    CLASS_USEABLE = 0x20001,
    CLASS_DOOR = 0x60001,
    CLASS_SLIDE_DOOR = 0x200001,
    CLASS_TRIGGER = 0x400001,  // save points are triggers
};
constexpr uint32_t kPedFlagStartsDead = 0x200000;  // (?) such a ped is saved even without health

extern "C" {
extern CEntity** g_EntityInstances_00757520;
extern CPlayer* g_PlayerEntity_0075752C;
extern CPlayer* g_Player_00789490;
extern const Vec4 g_AxisY_006B3228;

// @abi 0x00523D10 al(s0)
bool IsStored_00523D10(int32_t instanceIndex);
// @abi 0x00523D60 void(s0,s1,s2)
void CopyInstance_00523D60(uint8_t** cursor, uint32_t* sizes, int32_t instanceIndex);
// @abi 0x00572590 eax(ecx,s0)
word_t CInventory_ContainsItem_00572590(CInventory* self, CEntity* item);
// @abi 0x004E8A30 void(ecx)
void CEntity_RotateSavePoint_004E8A30(CEntity* self);
// @abi 0x004E8A10 eax(ecx)
void* GetPedHeldObject_004E8A10(CPed* ped);
// @abi 0x005FDA80 al(ecx,s0)
bool String_t_Equals_005FDA80(String_t* self, const char* other);
// @abi 0x005FDE50 eax(ecx,s0)
String_t* String_t_String_t_005FDE50(String_t* self, const char* text);
// @abi 0x005FDB40 void(ecx)
void String_t_Dtor_005FDB40(String_t* self);
// @abi 0x00430900 eax(s0,s1,s2)
Vec4* VectorScale_00430900(Vec4* out, const void* v, float scale);
// @abi 0x004308D0 eax(s0,s1,s2)
Vec4* VectorAdd_004308D0(Vec4* out, const void* a, const void* b);
// @abi 0x00415CA0 eax(s0,s1,s2)
Vec4* Vec3Sub_00415CA0(Vec4* out, const void* a, const void* b);
// @abi 0x00415CF0 eax(ecx,s0,s1)
ColLine_t* ColLine_t_ColLine_t_00415CF0(ColLine_t* self, const Vec4* start, const Vec4* end);
// @abi 0x004DEB10 eax(ecx)
void* ColResult_t_Constructor_004DEB10(ColResult_t* self);
// @abi 0x004D5BC0 eax(ecx,s0,s1)
int32_t ColLine_t_FindWorldHit_004D5BC0(ColLine_t* self, ColResult_t* result, float* distance);
// @abi 0x004ADEE0 eax(ecx,s0)
void* Matrix_t_operatorAssign_004ADEE0(void* self, const Matrix* source);
// @abi 0x0057F770 void(ecx,s0)
void Quat_SetFromMatrix_0057F770(Quat* self, const Matrix* matrix);
}

// The local matrix of the entity's root frame.
static inline Matrix* EntityMatrix(const CEntity* entity)
{
    return &((Clump_t*)entity->clump)->rootFrame->local;
}

// Copies the text with its terminator and returns the number of bytes, terminator included.
static int32_t WriteText(uint8_t** cursor, int32_t* written, const char* text)
{
    int32_t length = 0;
    for (; text[length] != '\0'; length++) {
        **cursor = (uint8_t)text[length];
        (*cursor)++;
        (*written)++;
    }
    **cursor = 0;
    (*cursor)++;
    (*written)++;
    return length + 1;
}

// Skips to the next multiple of four after `size` bytes; the skipped bytes keep what they held.
static void SkipPadding(uint8_t** cursor, int32_t* written, int32_t size)
{
    int32_t excess = size % 4;
    if (excess != 0) {
        *cursor += 4 - excess;
        *written += 4 - excess;
    }
}

// Where the gas can in the player's hands would lie: on the ground, a little in front of him.
static void GetCarriedGasCanMatrix(const CEntity* gasCan, Matrix* place)
{
    const Matrix* player = EntityMatrix(g_PlayerEntity_0075752C);
    Vec4 sideScaled, forwardScaled, upScaled, raised, sum, start;
    const Vec4* side = VectorScale_00430900(&sideScaled, player->m[0], 0.5f);
    const Vec4* forward = VectorScale_00430900(&forwardScaled, player->m[2], 0.5f);
    const Vec4* up = VectorScale_00430900(&upScaled, &g_AxisY_006B3228, 0.3f);
    const Vec4* point = VectorAdd_004308D0(&raised, player->m[3], up);
    point = VectorAdd_004308D0(&sum, point, forward);
    VectorAdd_004308D0(&start, point, side);

    Vec4 end;
    Vec3Sub_00415CA0(&end, &start, VectorScale_00430900(&sum, &g_AxisY_006B3228, 10.0f));
    ColLine_t down;
    ColLine_t_ColLine_t_00415CF0(&down, &start, &end);
    ColResult_t ground;
    ColResult_t_Constructor_004DEB10(&ground);
    float distance = 10.3f;
    // The original does not check that the ground was found.
    ColLine_t_FindWorldHit_004D5BC0(&down, &ground, &distance);

    Matrix_t_operatorAssign_004ADEE0(place, EntityMatrix(gasCan));
    place->m[3][0] = ground.point.x;
    place->m[3][1] = ground.point.y;
    place->m[3][2] = ground.point.z;
    place->m[3][3] = AT(float, &ground, 0xC);
}

// Writes the record of one entity at *cursor, moves the cursor past it and notes the record's size
// in (*sizes)[index]. Without `entity` it takes the entity from the instance table. An entity that
// is gone, dead, in the player's inventory or used up gets the record "NUL"; one that is not
// spawned yet gets its stored record. `written`, `start` and `saved` return what it worked on.
// The record: type name, entity name, position and rotation (with y and z swapped, z negated),
// the tag "AtTrB" with the animation of a corpse, and what the entity's own class adds.
// @fn 0x004E9E40 void(s0,s1,s2,s3,s4,s5,s6,s7)
extern "C" void SaveEntityState_004E9E40(int32_t index, int32_t* written, uint8_t** start, uint8_t** cursor,
                                         CEntity** saved, int32_t** sizes, int32_t* writeNull, CEntity* entity)
{
    *written = 0;
    *start = *cursor;
    *saved = entity ? entity : g_EntityInstances_00757520[index];

    if (!*saved && IsStored_00523D10(index)) {
        CopyInstance_00523D60(cursor, (uint32_t*)*sizes, index);
        return;
    }

    entity = *saved;
    if (!entity) {
        *writeNull = 1;
    } else if (entity->classFlags != CLASS_PLAYER && entity->health <= 0.0f &&
               !(entity->classFlags == CLASS_HUNTER && (((CPed*)entity)->pedFlags & kPedFlagStartsDead))) {
        *writeNull = 1;
    }

    if (entity) {
        if ((entity->classFlags & CLASS_COLLECTABLE) == CLASS_COLLECTABLE &&
            CInventory_ContainsItem_00572590((CInventory*)g_Player_00789490->inventory, entity)) {
            *writeNull = 1;
        }
        if ((entity->classFlags & CLASS_USEABLE) == CLASS_USEABLE &&
            ((CUseableTypeData*)entity->typeData)->destroyWhenUsed != 0 && ((CUseable*)entity)->state != 0) {
            *writeNull = 1;
        }
    }

    if (*writeNull != 0) {
        const char nullRecord[4] = {'N', 'U', 'L', '\0'};
        for (char c : nullRecord) {
            **cursor = (uint8_t)c;
            (*cursor)++;
        }
        *written += 4;
        (*sizes)[index] = *written;
        *writeNull = 0;
        return;
    }

    if ((entity->classFlags & CLASS_TRIGGER) == CLASS_TRIGGER) {
        CEntity_RotateSavePoint_004E8A30(entity);
    }

    SkipPadding(cursor, written, WriteText(cursor, written, ((CTypeData*)entity->typeData)->name));
    SkipPadding(cursor, written, WriteText(cursor, written, entity->name));

    // Doors and living hunters are saved where they started, everything else where it is.
    uint16_t animId = 0;
    Matrix carriedPlace = {};
    carriedPlace.m[3][3] = 1.0f;
    const Matrix* place;
    if (entity->classFlags == CLASS_HUNTER) {
        CHunter* hunter = (CHunter*)entity;
        if (hunter->health > 0.0f || !(hunter->pedFlags & kPedFlagStartsDead)) {
            place = hunter->spawnMatrix;
        } else {
            place = EntityMatrix(hunter);
            const CPedBodyAnim_t* bodyAnim = hunter->m_pBodyAnim;
            if (bodyAnim) {
                animId = (uint16_t)bodyAnim->animIds[bodyAnim->currentState];
            }
        }
    } else if (entity->classFlags == CLASS_DOOR) {
        place = ((CDoor*)entity)->initialMatrix;
    } else if (entity->classFlags == CLASS_SLIDE_DOOR) {
        place = ((CSlideDoor*)entity)->initialMatrix;
    } else if (g_PlayerEntity_0075752C && GetPedHeldObject_004E8A10(g_PlayerEntity_0075752C) &&
               String_t_Equals_005FDA80((String_t*)&entity->name, "Gas_Can")) {
        GetCarriedGasCanMatrix(entity, &carriedPlace);
        place = &carriedPlace;
    } else {
        place = EntityMatrix(entity);
    }

    Vec3* position = (Vec3*)*cursor;
    *cursor += sizeof(Vec3);
    position->x = place->m[3][0];
    position->y = -place->m[3][2];
    position->z = place->m[3][1];
    *written += (int32_t)sizeof(Vec3);

    Quat rotation;
    Quat_SetFromMatrix_0057F770(&rotation, place);
    *(Quat*)*cursor = rotation;
    *cursor += sizeof(Quat);
    *written += (int32_t)sizeof(Quat);

    String_t tag;
    String_t_String_t_005FDE50(&tag, "AtTrB");
    int32_t tagSize = WriteText(cursor, written, tag.text);
    AT(uint16_t, *cursor, 0) = animId;
    *cursor += 2;
    *written += 2;
    SkipPadding(cursor, written, tagSize + 2);

    *written += CallThis<int32_t>(VFUNC(*saved, 0x8), *saved, cursor);
    (*sizes)[index] = *written;
    String_t_Dtor_005FDB40(&tag);
}
