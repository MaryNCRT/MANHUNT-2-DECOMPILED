// The life cycle of AITaskParams_t (reset, allocate, copy, free), the sound manager of the AI
// (cAI_SoundManager_t: which sounds were made, how far they carry, who made them) and the
// loading of communication prefixes and modules (cAI_CommsManager_t).
#include "mh2/types.h"
#include "mh2/math.h"
#include "mh2/call.h"
#include "mh2/classes/AIEntity_t.h"
#include "mh2/classes/AITaskParams_t.h"
#include "mh2/classes/AITask_t.h"
#include "mh2/classes/CAutoPed.h"
#include "mh2/classes/CEntity.h"
#include "mh2/classes/CIniFileHandler.h"
#include "mh2/classes/ColLine_t.h"
#include "mh2/classes/cAI_CommsManager_t.h"
#include "mh2/classes/cAI_CommsModule.h"
#include "mh2/classes/cAI_CommsPrefix.h"
#include "mh2/classes/cAI_IdentifierManager_t.h"
#include "mh2/classes/cAI_Manager_t.h"
#include "mh2/classes/cAI_SoundManager_t.h"

enum {
    TASK_GOTO_POSITION = 0x05,  // AITaskParams_t::type
    TASK_ANIM = 0x0E,
    TASK_NONE = 0x18,

    PARAMS_KIND_DEFAULT = 0x15,  // AITaskParams_t::kind

    VOLUME_NONE = 9,  // the real volumes are 0..4, indices into volumeDistances
    NUM_VOLUMES = 5,
    SIGHT_NONE = 9,

    NUM_SOUND_TYPES = 32,
    SOUNDS_PER_BUFFER = 32,
    NUM_SOUND_BUFFERS = 2,
    SOUND_NONE = 0x21,

    CLASS_PLAYER = 0x20F,  // CEntity::classFlags, all bits set

    COMMS_LOOP_START = 2,  // AICommsInstruction_t::type
    COMMS_LOOP_END = 3,

    DELETE_ARRAY = 3,  // flags of a vector deleting destructor: free the memory, all elements
};

// What the AI does with one type of sound, from INTERESTING_SOUNDS.
struct InterestingSound {
    int32_t volume;       // VOLUME_NONE = not heard
    int32_t secondLevel;  // second level word of the settings line (?)
    int32_t flag;         // true or false in the settings line
};
MH2_SIZE(InterestingSound, 0xC);

// One sound that was made. There are two buffers of 32: one being read, one being filled.
struct SoundRecord {
    int32_t type;
    int32_t sourceId;
    Vec4 position;
    int32_t unk_18;
    int32_t isWeaponSound;
    int32_t unk_20;
    int32_t unk_24;
    int32_t unk_28;
    int32_t weaponTarget;
};
MH2_SIZE(SoundRecord, 0x30);

extern "C" {
extern cAI_IdentifierManager_t g_AiIdentifierManager_006E5968;
extern CAutoPed* g_AiPeds_006E5A70[];  // by AI id
extern cAI_Manager_t g_AiManager_006E5F78;

// @abi 0x00580ED0 eax(s0)
void* Mem_Alloc_00580ED0(uint32_t size);
// @abi 0x00580EF0 void(s0)
void Mem_Free_00580EF0(void* memory);

// @abi 0x0041D300 eax(ecx)
word_t AITask_t_GetTargetId_0041D300(AITask_t* self);
// @abi 0x0041D310 eax(ecx)
word_t AITask_t_GetSourceId_0041D310(AITask_t* self);

// @abi 0x004271A0 void(ecx,s0,s1)
void Sub_004271A0(AITaskParams_t* self, word_t a1, word_t a2);
// @abi 0x004271C0 void(ecx,s0,s1)
void Sub_004271C0(AITaskParams_t* self, word_t a1, word_t a2);
// @abi 0x004271E0 eax(ecx)
word_t Sub_004271E0(AITaskParams_t* self);
// @abi 0x004271F0 eax(ecx)
word_t Sub_004271F0(AITaskParams_t* self);
// @abi 0x00427230 eax(ecx)
Vec3* AITaskParams_t_GetOptionalVector_00427230(AITaskParams_t* self);
// @abi 0x004272B0 void(ecx,s0)
void AITaskParams_t_SetNode_004272B0(AITaskParams_t* self, void* node);
// @abi 0x00427330 eax(ecx)
void* AITaskParams_t_GetNode_00427330(AITaskParams_t* self);
// @abi 0x00427460 void(ecx,s0)
void AITaskParams_t_SetPosition_00427460(AITaskParams_t* self, const Vec4* position);
// @abi 0x00427510 eax(ecx)
Vec4* AITaskParams_t_GetPosition_00427510(AITaskParams_t* self);
// @abi 0x004275E0 void(ecx,s0)
void AITaskParams_t_SetReversePath_004275E0(AITaskParams_t* self, int32_t reverse);
// @abi 0x00427690 eax(ecx)
int32_t AITaskParams_t_GetReversePath_00427690(AITaskParams_t* self);
// @abi 0x00427720 void(ecx,s0)
void AITaskParams_t_SetMoveSpeedKind_00427720(AITaskParams_t* self, int32_t kind);
// @abi 0x004277C0 eax(ecx)
int32_t AITaskParams_t_GetMoveSpeedKind_004277C0(AITaskParams_t* self);
// @abi 0x00427DB0 void(ecx,s0)
void AITaskParams_t_SetRadius_00427DB0(AITaskParams_t* self, float radius);
// @abi 0x00427E50 st0(ecx)
float AITaskParams_t_GetRadius_00427E50(AITaskParams_t* self);
// @abi 0x00428070 void(ecx)
void Sub_00428070(AITaskParams_t* self);
// @abi 0x00428080 void(ecx)
void Sub_00428080(AITaskParams_t* self);
// @abi 0x004280A0 void(ecx)
void AITaskParams_t_ClearOptionalVector_004280A0(AITaskParams_t* self);
// @abi 0x004280C0 void(ecx)
void AITaskParams_t_ResetData_004280C0(AITaskParams_t* self);
// @abi 0x00428430 void(ecx,s0)
void Sub_00428430(AITaskParams_t* self, AITaskParams_t* source);
// @abi 0x0044F330 eax(ecx)
void* AITaskParams_t_GetPath_0044F330(AITaskParams_t* self);
// @abi 0x00489C14 void(ecx,s0)
void AITaskParams_t_SetPath_00489C14(AITaskParams_t* self, void* path);

// @abi 0x00414A60 eax(ecx)
ColLine_t* ColLine_t_ColLine_t_00414A60(ColLine_t* self);
// @abi 0x00420CD0 eax(ecx,s0)
int32_t AIEntity_t_GetSightLevel_00420CD0(AIEntity_t* self, int32_t targetId);
// @abi 0x0042C190 eax(ecx,s0)
AIEntity_t* cAI_IdentifierManager_t_GetAiEntity_0042C190(cAI_IdentifierManager_t* self, void* entity);
// @abi 0x0046D8B0 eax(ecx)
int32_t AIEntity_t_TryReactTimer1000_0046D8B0(AIEntity_t* self);
// @abi 0x007ACF10 eax(ecx,s0)
int32_t AIEntity_t_TryReactToSoundLevel_007ACF10(AIEntity_t* self, int32_t level);
// @abi 0x007AD020 eax(ecx)
int32_t AIEntity_t_TryReactTimer500_007AD020(AIEntity_t* self);
// @abi 0x004344F0 void(ecx)
void cAI_Manager_t_RefreshPlayerCoverProbe_004344F0(cAI_Manager_t* self);
// @abi 0x0054D9B0 void(s0,s1)
void Map_AddNoiseAt_0054D9B0(const Vec4* position, float radius);

// @abi 0x00428C40 void(ecx)
void cAI_SoundManager_t_LoadVolumeDistances_00428C40(cAI_SoundManager_t* self);
// @abi 0x00428D50 void(ecx)
void cAI_SoundManager_t_LoadBspVolumeFiltering_00428D50(cAI_SoundManager_t* self);
// @abi 0x00428F00 void(ecx)
void cAI_SoundManager_t_LoadInterestingSounds_00428F00(cAI_SoundManager_t* self);
// @abi 0x004290D0 void(ecx,s0:b,s1:b)
void cAI_SoundManager_t_ClearSound_004290D0(cAI_SoundManager_t* self, uint8_t buffer, uint8_t index);
// @abi 0x004291A0 void(ecx,s0,s1,s2,s3,s4)
void cAI_SoundManager_t_AddSoundRecord_004291A0(cAI_SoundManager_t* self, int32_t sound, void* source,
                                                const Vec4* position, int32_t weaponTarget, int32_t a5);
// @abi 0x00429540 void(ecx)
void cAI_SoundManager_t_ResetHeardSound_00429540(cAI_SoundManager_t* self);
// @abi 0x00429B40 void(ecx,s0,s1)
void cAI_SoundManager_t_RemoveSounds_00429B40(cAI_SoundManager_t* self, int32_t sound, int32_t sourceId);

// @abi 0x0053B6F0 void(ecx,s0)
void CIniFileHandler_ReadCString_0053B6F0(CIniFileHandler* self, char* text);
// @abi 0x007AFF40 eax(s0)
int32_t ParseCommsAction_007AFF40(const char* text);
// @abi 0x007B05B0 eax(s0)
int32_t ParseCommsType_007B05B0(const char* text);
// @abi 0x007B0810 eax(ecx)
int32_t cAI_CommsManager_t_ReadCommsMethod_007B0810(cAI_CommsManager_t* self);
// @abi 0x007B0970 eax(ecx)
int32_t cAI_CommsManager_t_ReadGroupSize_007B0970(cAI_CommsManager_t* self);
// @abi 0x004448E0 void(ecx,s0)
void aAI_CommsInstructions_AddSimple_004448E0(aAI_CommsInstructions* self, int32_t type);
// The next two are one-line setters the linker merged with those of other classes: they store
// the word at +58 and at +5C.
// @abi 0x0045EA60 void(ecx,s0)
void cAI_Goal_t_SetPath_0045EA60(cAI_CommsPrefix* self, word_t method);
// @abi 0x005DF340 void(ecx,s0)
void CEScriptManager_SetOnStartExploding_005DF340(cAI_CommsPrefix* self, word_t groupSize);
}

static InterestingSound* InterestingSounds(cAI_SoundManager_t* self)
{
    return &AT(InterestingSound, self, 0x28);
}

// ---- AITaskParams_t ----

// Sets the block of animation data that an animation task owns.
// @fn 0x00428040 void(ecx,s0)
extern "C" void AITaskParams_t_SetAnimData_00428040(AITaskParams_t* self, void* animData)
{
    if (self->type == TASK_ANIM) {
        AT(void*, self->data, 0x14) = animData;
    }
}

// @fn 0x00428060 eax(ecx)
extern "C" void* AITaskParams_t_GetAnimData_00428060(AITaskParams_t* self)
{
    if (self->type != TASK_ANIM) {
        return nullptr;
    }
    return AT(void*, self->data, 0x14);
}

// Copies the pair of words at +10 and +14.
// @fn 0x007AEEE0 void(ecx,s0)
extern "C" void Sub_007AEEE0(AITaskParams_t* self, AITaskParams_t* source)
{
    // The getters are shared with AITask_t, which has the same two words in the same place.
    word_t second = AITask_t_GetTargetId_0041D300((AITask_t*)source);
    word_t first = AITask_t_GetSourceId_0041D310((AITask_t*)source);
    Sub_004271A0(self, first, second);
}

// Copies the pair at +1C.
// @fn 0x0045BDA0 void(ecx,s0)
extern "C" void Sub_0045BDA0(AITaskParams_t* self, AITaskParams_t* source)
{
    word_t second = Sub_004271F0(source);
    word_t first = Sub_004271E0(source);
    Sub_004271C0(self, first, second);
}

// Copies the optional vector if the source has one.
// @fn 0x00428410 void(ecx,s0)
extern "C" void AITaskParams_t_CopyOptionalVector_00428410(AITaskParams_t* self, AITaskParams_t* source)
{
    const Vec3* vector = AITaskParams_t_GetOptionalVector_00427230(source);
    if (vector) {
        AT(Vec4, self, 0x28) = *(const Vec4*)vector;
        self->hasVector = 1;
    }
}

// Copies everything that does not depend on the type of the task.
// @fn 0x007AEF30 void(ecx,s0)
extern "C" void AITaskParams_t_CopyCommon_007AEF30(AITaskParams_t* self, AITaskParams_t* source)
{
    Sub_007AEEE0(self, source);
    Sub_0045BDA0(self, source);
    AITaskParams_t_CopyOptionalVector_00428410(self, source);
    Sub_00428430(self, source);
}

// @fn 0x007AEFA0 void(ecx,s0)
extern "C" void AITaskParams_t_CopyPathData_007AEFA0(AITaskParams_t* self, AITaskParams_t* source)
{
    AITaskParams_t_SetPath_00489C14(self, AITaskParams_t_GetPath_0044F330(source));
    AITaskParams_t_SetReversePath_004275E0(self, AITaskParams_t_GetReversePath_00427690(source));
    AITaskParams_t_SetMoveSpeedKind_00427720(self, AITaskParams_t_GetMoveSpeedKind_004277C0(source));
}

// Copies the destination, speed and radius of a "go to position" task. Returns 0 for other types.
// @fn 0x004284B0 eax(ecx,s0)
extern "C" int32_t AITaskParams_t_CopyMoveData_004284B0(AITaskParams_t* self, AITaskParams_t* source)
{
    if (source->type != TASK_GOTO_POSITION) {
        return 0;
    }
    AITaskParams_t_SetNode_004272B0(self, AITaskParams_t_GetNode_00427330(source));
    AITaskParams_t_SetPosition_00427460(self, AITaskParams_t_GetPosition_00427510(source));
    AITaskParams_t_SetMoveSpeedKind_00427720(self, AITaskParams_t_GetMoveSpeedKind_004277C0(source));
    AITaskParams_t_SetRadius_00427DB0(self, AITaskParams_t_GetRadius_00427E50(source));
    return 1;
}

// Takes the animation data over from the source, which no longer owns it afterwards.
// @fn 0x007AF030 void(ecx,s0)
extern "C" void AITaskParams_t_MoveAnimData_007AF030(AITaskParams_t* self, AITaskParams_t* source)
{
    AITaskParams_t_SetAnimData_00428040(self, AITaskParams_t_GetAnimData_00428060(source));
    AITaskParams_t_SetAnimData_00428040(source, nullptr);
}

// The node where the path of the task ends: its last one, or its first one when it is followed
// in reverse. Null for an empty path.
// @fn 0x00492530 eax(ecx)
extern "C" void* AITaskParams_t_GetPathEndNode_00492530(AITaskParams_t* self)
{
    int32_t reverse = AITaskParams_t_GetReversePath_00427690(self);
    void* path = AT(void*, self->data, 0x00);
    void** link = reverse ? AT(void**, path, 0x08) : AT(void**, path, 0x0C);
    return link ? *link : nullptr;
}

// Puts the defaults in, unless the record is in use.
// @fn 0x00428570 void(ecx)
extern "C" void AITaskParams_t_Reset_00428570(AITaskParams_t* self)
{
    if (self->initialised != 0) {
        return;
    }
    self->type = TASK_NONE;
    self->data = nullptr;
    Sub_00428070(self);
    Sub_00428080(self);
    AITaskParams_t_ClearOptionalVector_004280A0(self);
    self->action = 0x13;
    self->kind = PARAMS_KIND_DEFAULT;
    AT(Vec4, self, 0x40) = Vec4{0.0f, 0.0f, 0.0f, 0.0f};
    AT(Vec4, self, 0x50) = Vec4{0.0f, 0.0f, 0.0f, 0.0f};
    AT(int32_t, self, 0x60) = 0;
    self->crouch = 0;
    AT(int32_t, self, 0x68) = 0;
}

// Sets the type, allocates the data block that goes with it and fills in its defaults.
// @fn 0x004285D0 void(ecx,s0)
extern "C" void AITaskParams_t_AllocateData_004285D0(AITaskParams_t* self, int32_t type)
{
    uint32_t size = 0;
    switch (type) {
    case 0x06:
    case 0x07:
    case 0x09:
    case 0x10:
    case 0x11:
    case 0x17:
        size = 0x04;
        break;
    case 0x01:
    case 0x04:
    case 0x0A:
    case 0x0B:
        size = 0x08;
        break;
    case 0x03:
    case 0x08:
    case 0x0C:
        size = 0x0C;
        break;
    case 0x05:
    case 0x13:
        size = 0x10;
        break;
    case 0x0F:
        size = 0x14;
        break;
    case 0x0D:
    case 0x0E:
        size = 0x18;
        break;
    case 0x14:
        size = 0x1C;
        break;
    case 0x12:
        size = 0x28;
        break;
    case 0x15:
    case 0x16:
        size = 0x34;
        break;
    }
    if (size != 0) {
        self->data = Mem_Alloc_00580ED0(size);
    }
    self->type = type;
    AITaskParams_t_ResetData_004280C0(self);
}

// @fn 0x0045C990 void(ecx,s0)
extern "C" void AITaskParams_t_Init_0045C990(AITaskParams_t* self, int32_t type)
{
    AITaskParams_t_Reset_00428570(self);
    AITaskParams_t_AllocateData_004285D0(self, type);
    self->initialised = 1;
}

// Takes the destination node and the speed over from another movement task. A task that follows
// a path (kind 2) gives the node where that path ends.
// @fn 0x004286E0 void(ecx,s0)
extern "C" void AITaskParams_t_CopyNodeAndMoveSpeed_004286E0(AITaskParams_t* self, AITaskParams_t* source)
{
    switch (source->kind) {
    case 0x02:
        AITaskParams_t_SetNode_004272B0(self, AITaskParams_t_GetPathEndNode_00492530(source));
        break;
    case 0x03:
    case 0x11:
    case 0x12:
        AITaskParams_t_SetNode_004272B0(self, AITaskParams_t_GetNode_00427330(source));
        break;
    }

    switch (source->kind) {
    case 0x02:
    case 0x03:
    case 0x11:
    case 0x12:
        AITaskParams_t_SetMoveSpeedKind_00427720(self, AITaskParams_t_GetMoveSpeedKind_004277C0(source));
        break;
    }
}

// Frees the data block, with the animation data of an animation task, and sets the type to none.
// @fn 0x00428790 void(ecx)
extern "C" void AITaskParams_t_FreeData_00428790(AITaskParams_t* self)
{
    if (self->type == TASK_NONE) {
        return;
    }
    // Types 0 and 2 have no data block.
    if (self->type == 0x01 || (self->type >= 0x03 && self->type <= 0x17)) {
        if (self->type == TASK_ANIM) {
            void* animData = AT(void*, self->data, 0x14);
            if (animData) {
                Mem_Free_00580EF0(animData);
                AT(void*, self->data, 0x14) = nullptr;
            }
        }
        Mem_Free_00580EF0(self->data);
        self->data = nullptr;
    }
    self->type = TASK_NONE;
}

// @fn 0x00428850 void(ecx)
extern "C" void AITaskParams_t_Destroy_00428850(AITaskParams_t* self)
{
    AITaskParams_t_FreeData_00428790(self);
    self->initialised = 0;
}

// @fn 0x00428860 void(ecx)
extern "C" void AITaskParams_t_Shutdown_00428860(AITaskParams_t* self)
{
    if (self->initialised != 0) {
        AITaskParams_t_Destroy_00428850(self);
    }
}

// ---- cAI_SoundManager_t ----

// How far the loudest sound the player is making can be heard.
// @fn 0x00428C00 st0(ecx)
extern "C" float cAI_SoundManager_t_GetPlayerSoundRadius_00428C00(cAI_SoundManager_t* self)
{
    if (self->playerVolume == VOLUME_NONE) {
        return 0.0f;
    }
    return self->volumeDistances[self->playerVolume];
}

// @fn 0x00461330 void(ecx)
extern "C" void cAI_SoundManager_t_ResetInterestingSounds_00461330(cAI_SoundManager_t* self)
{
    InterestingSound* sounds = InterestingSounds(self);
    for (int32_t i = 0; i < NUM_SOUND_TYPES; i++) {
        sounds[i].volume = VOLUME_NONE;
        sounds[i].secondLevel = VOLUME_NONE;
        sounds[i].flag = 0;
    }
}

// Makes the sounds recorded so far the ones to read, and empties the other buffer for new ones.
// @fn 0x007AF650 void(ecx)
extern "C" void cAI_SoundManager_t_SwapSoundBuffers_007AF650(cAI_SoundManager_t* self)
{
    uint8_t buffer = self->writeBuffer;
    self->writeBuffer = self->readBuffer;
    self->readBuffer = buffer;

    uint8_t count = self->readCount;
    self->readCount = self->writeCount;
    self->writeCount = count;

    if (self->writeCount != 0) {
        for (uint8_t i = 0; i < self->writeCount; i++) {
            cAI_SoundManager_t_ClearSound_004290D0(self, self->writeBuffer, i);
        }
        self->writeCount = 0;
        AT(int32_t, self, 0xDF4) = 0;
    }
}

// The first volume that carries at least this far, or VOLUME_NONE.
// @fn 0x00429590 eax(ecx,s0)
extern "C" int32_t cAI_SoundManager_t_GetVolumeForDistance_00429590(cAI_SoundManager_t* self, float distance)
{
    if (distance < 0.0f) {
        return VOLUME_NONE;
    }
    for (int32_t volume = 0; volume < NUM_VOLUMES; volume++) {
        if (self->volumeDistances[volume] >= distance) {
            return volume;
        }
    }
    return VOLUME_NONE;
}

// How much further a sound of this volume carries than the distance, or -1 if it does not
// reach that far.
// @fn 0x004295D0 st0(ecx,s0,s1)
extern "C" float cAI_SoundManager_t_GetVolumeRemaining_004295D0(cAI_SoundManager_t* self, int32_t volume, float distance)
{
    if (volume == VOLUME_NONE || distance < 0.0f || self->volumeDistances[volume] < distance) {
        return -1.0f;
    }
    return self->volumeDistances[volume] - distance;
}

// Remembers the volume of a sound the player made, if it is the loudest so far.
// @fn 0x0046CFB0 void(ecx,s0,s1)
extern "C" void cAI_SoundManager_t_UpdatePlayerSoundVolume_0046CFB0(cAI_SoundManager_t* self, int32_t sound, CEntity* source)
{
    if ((source->classFlags & CLASS_PLAYER) != CLASS_PLAYER) {
        return;
    }
    int32_t volume = InterestingSounds(self)[sound].volume;
    if (volume == VOLUME_NONE) {
        return;
    }
    cAI_Manager_t_RefreshPlayerCoverProbe_004344F0(&g_AiManager_006E5F78);
    if (self->playerVolume == VOLUME_NONE || volume > self->playerVolume) {
        self->playerVolume = volume;
    }
}

// Raises the sound radius kept in an entity (not the player) that makes one of these sounds.
// Returns nothing: the one caller that seems to read eax (007AFB18) only saves and restores it.
// @fn 0x00429670 void(ecx,s0,s1)
extern "C" void cAI_SoundManager_t_UpdateSoundEffectRadius_00429670(cAI_SoundManager_t* self, int32_t sound, CEntity* source)
{
    if (!source) {
        return;
    }
    switch (sound) {
    case 0x14:
    case 0x16:
    case 0x17:
    case 0x18:
    case 0x19:
    case 0x1A:
    case 0x1B:
    case 0x1C:
    case 0x1F:
        break;
    default:
        return;
    }
    if ((source->classFlags & CLASS_PLAYER) == CLASS_PLAYER) {
        return;
    }
    int32_t volume = InterestingSounds(self)[sound].volume;
    if (volume == VOLUME_NONE) {
        return;
    }
    uint32_t radius = (uint32_t)(int64_t)self->volumeDistances[volume];
    if (radius > source->noiseRadius) {
        source->noiseRadius = radius;
    }
}

// Whether the AI entity has the source of a sound in sight at any level.
// @fn 0x007AF80C eax(s0,s1)
extern "C" int32_t CanSeeSoundSource_007AF80C(AIEntity_t* aiEntity, int32_t sourceId)
{
    if (!aiEntity || sourceId == 0) {
        return 0;
    }
    return AIEntity_t_GetSightLevel_00420CD0(aiEntity, sourceId) != SIGHT_NONE;
}

// Whether a sound may be recorded. For some types the AI entity of the source limits how often.
// @fn 0x007AF860 eax(ecx,s0,s1)
extern "C" int32_t cAI_SoundManager_t_CanEntityEmitSound_007AF860(cAI_SoundManager_t* self, int32_t sound, void* source)
{
    if (sound == SOUND_NONE || !source) {
        return 1;
    }
    AIEntity_t* aiEntity = cAI_IdentifierManager_t_GetAiEntity_0042C190(&g_AiIdentifierManager_006E5968, source);
    if (!aiEntity) {
        return 1;
    }
    if (sound == 0x15) {
        return AIEntity_t_TryReactTimer1000_0046D8B0(aiEntity);
    }
    if (sound >= 0x0A && sound <= 0x0F) {
        return AIEntity_t_TryReactToSoundLevel_007ACF10(aiEntity, InterestingSounds(self)[sound].volume);
    }
    if (sound == 0x07) {
        return AIEntity_t_TryReactTimer500_007AD020(aiEntity);
    }
    return 1;
}

// Records a sound a character makes about a target, by the AI id of that target.
// @fn 0x007AFB90 void(ecx,s0,s1,s2)
extern "C" void cAI_SoundManager_t_TriggerWeaponSound_007AFB90(cAI_SoundManager_t* self, int32_t sound, CAutoPed* ped,
                                                               int32_t targetId)
{
    if (ped->pedFlags & 0x10) {
        return;
    }
    if (cAI_SoundManager_t_CanEntityEmitSound_007AF860(self, sound, ped)) {
        cAI_SoundManager_t_AddSoundRecord_004291A0(self, sound, ped, nullptr, targetId, 1);
    }
    if (AT(uint32_t, ped->perception, 0x00) & 0x400000) {
        cAI_SoundManager_t_UpdatePlayerSoundVolume_0046CFB0(self, sound, (CEntity*)g_AiPeds_006E5A70[targetId]);
    }
}

// @fn 0x007AFC30 void(ecx,s0:b)
extern "C" void cAI_SoundManager_t_ClearSoundBuffer_007AFC30(cAI_SoundManager_t* self, uint8_t buffer)
{
    for (uint8_t i = 0; i < SOUNDS_PER_BUFFER; i++) {
        cAI_SoundManager_t_ClearSound_004290D0(self, buffer, i);
    }
}

// Constructor.
// @fn 0x00429E70 eax(ecx)
extern "C" cAI_SoundManager_t* cAI_SoundManager_t_Construct_00429E70(cAI_SoundManager_t* self)
{
    self->initialised = 0;
    InterestingSound* sounds = InterestingSounds(self);
    for (int32_t i = 0; i < NUM_SOUND_TYPES; i++) {
        sounds[i].flag = 0;
    }

    ColLine_t_ColLine_t_00414A60(&self->line);

    SoundRecord* records = &AT(SoundRecord, self, 0x1F0);
    for (int32_t i = 0; i < NUM_SOUND_BUFFERS * SOUNDS_PER_BUFFER; i++) {
        records[i].position = Vec4{0.0f, 0.0f, 0.0f, 0.0f};
        records[i].unk_18 = 0;
        records[i].isWeaponSound = 0;
        records[i].unk_20 = 0;
        records[i].unk_24 = 0;
        records[i].unk_28 = 0;
    }

    AT(int32_t, self, 0xDF8) = 0;
    self->heardSoundFromWeapon = 0;
    AT(int32_t, self, 0xE18) = 0;
    AT(int32_t, self, 0xE1C) = 0;
    self->initialised = 0;
    return self;
}

// Records a sound that comes from a place and not from an entity, and shows it on the map.
// @fn 0x00429F10 void(ecx,s0,s1)
extern "C" void cAI_SoundManager_t_AddPositionSound_00429F10(cAI_SoundManager_t* self, int32_t sound, const Vec4* position)
{
    cAI_SoundManager_t_RemoveSounds_00429B40(self, 7, 2);
    cAI_SoundManager_t_AddSoundRecord_004291A0(self, sound, nullptr, position, 0, 0);
    int32_t volume = InterestingSounds(self)[sound].volume;
    if (volume != VOLUME_NONE) {
        Map_AddNoiseAt_0054D9B0(position, self->volumeDistances[volume]);
    }
}

// @fn 0x0041DDE0 void(ecx)
extern "C" void cAI_SoundManager_t_ResetSoundBuffers_0041DDE0(cAI_SoundManager_t* self)
{
    for (uint8_t buffer = 0; buffer < NUM_SOUND_BUFFERS; buffer++) {
        cAI_SoundManager_t_ClearSoundBuffer_007AFC30(self, buffer);
    }
    self->readBuffer = 0;
    self->writeBuffer = 1;
    self->readCount = 0;
    self->writeCount = 0;
}

// @fn 0x007AFC80 void(ecx)
extern "C" void cAI_SoundManager_t_Initialise_007AFC80(cAI_SoundManager_t* self)
{
    cAI_SoundManager_t_LoadVolumeDistances_00428C40(self);
    cAI_SoundManager_t_LoadBspVolumeFiltering_00428D50(self);
    cAI_SoundManager_t_LoadInterestingSounds_00428F00(self);
    cAI_SoundManager_t_ResetSoundBuffers_0041DDE0(self);
    AT(int32_t, self, 0xDF4) = 0;
    AT(int32_t, self, 0xDF8) = 0;
    AT(int32_t, self, 0xDFC) = 2;
    cAI_SoundManager_t_ResetHeardSound_00429540(self);
    self->playerVolume = VOLUME_NONE;
    self->initialised = 1;
}

// ---- cAI_CommsManager_t ----

// Shuts down every element of an array made with new[] and deletes the array. The word before
// the first element is the number of elements; an empty array has no destructors to run.
template <class T> static void ShutdownAndDeleteArray(T*& items, uint16_t& count)
{
    if (count == 0 || !items) {
        return;
    }
    for (uint16_t i = 0; i < count; i++) {
        T* item = &items[i];
        CallThis<void>(VFUNC(item, 0x08), item);
    }
    if (items) {
        int32_t* block = (int32_t*)items - 1;
        if (*block != 0) {
            CallThis<void>(VFUNC(items, 0x00), items, (int32_t)DELETE_ARRAY);
        } else {
            Mem_Free_00580EF0(block);
        }
    }
    items = nullptr;
    count = 0;
}

// @fn 0x0042AC50 void(ecx)
extern "C" void cAI_CommsManager_t_FreePrefixes_0042AC50(cAI_CommsManager_t* self)
{
    ShutdownAndDeleteArray(self->prefixes, self->numPrefixes);
}

// @fn 0x0042ACD0 void(ecx)
extern "C" void cAI_CommsManager_t_FreeModules_0042ACD0(cAI_CommsManager_t* self)
{
    ShutdownAndDeleteArray(self->modules, self->numModules);
}

// Reads the name of an action from the settings file.
// @fn 0x007B0790 eax(ecx)
extern "C" int32_t cAI_CommsManager_t_ReadAction_007B0790(cAI_CommsManager_t* self)
{
    char text[260];
    CIniFileHandler_ReadCString_0053B6F0(self->file, text);
    return ParseCommsAction_007AFF40(text);
}

// Reads the name of a communication type from the settings file.
// @fn 0x004148E0 eax(ecx)
extern "C" int32_t cAI_CommsManager_t_ReadCommsType_004148E0(cAI_CommsManager_t* self)
{
    char text[260];
    CIniFileHandler_ReadCString_0053B6F0(self->file, text);
    return ParseCommsType_007B05B0(text);
}

// The four below fill in the prefix being loaded, the one after the last finished prefix.

// @fn 0x007B0B60 void(ecx)
extern "C" void cAI_CommsManager_t_LoadPrefixMethod_007B0B60(cAI_CommsManager_t* self)
{
    int32_t method = cAI_CommsManager_t_ReadCommsMethod_007B0810(self);
    cAI_Goal_t_SetPath_0045EA60(&self->prefixes[self->numPrefixes], (word_t)method);
}

// @fn 0x00436820 void(ecx)
extern "C" void cAI_CommsManager_t_LoadPrefixNumber_00436820(cAI_CommsManager_t* self)
{
    int32_t groupSize = cAI_CommsManager_t_ReadGroupSize_007B0970(self);
    CEScriptManager_SetOnStartExploding_005DF340(&self->prefixes[self->numPrefixes], (word_t)groupSize);
}

// @fn 0x00448650 void(ecx)
extern "C" void cAI_CommsManager_t_LoadPrefixLoopStart_00448650(cAI_CommsManager_t* self)
{
    aAI_CommsInstructions_AddSimple_004448E0(&self->prefixes[self->numPrefixes], COMMS_LOOP_START);
}

// @fn 0x007B0BA0 void(ecx)
extern "C" void cAI_CommsManager_t_LoadPrefixLoopEnd_007B0BA0(cAI_CommsManager_t* self)
{
    aAI_CommsInstructions_AddSimple_004448E0(&self->prefixes[self->numPrefixes], COMMS_LOOP_END);
}
