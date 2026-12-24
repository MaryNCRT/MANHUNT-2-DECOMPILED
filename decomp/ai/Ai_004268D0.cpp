// The AI's side of the game's peds, the director's spoken hints to the player, the recording and
// hearing of sounds (cAI_SoundManager_t) and the words of the communications settings file
// (cAI_CommsManager_t).
#include "mh2/types.h"
#include "mh2/math.h"
#include "mh2/call.h"
#include "mh2/crt.h"
#include "mh2/classes/AIEntity_t.h"
#include "mh2/classes/AISpeechRequest_t.h"
#include "mh2/classes/CCollectable.h"
#include "mh2/classes/CEntity.h"
#include "mh2/classes/CGunPerception.h"
#include "mh2/classes/CIniFileHandler.h"
#include "mh2/classes/CInventory.h"
#include "mh2/classes/CItemPerception.h"
#include "mh2/classes/CPed.h"
#include "mh2/classes/CPlayer.h"
#include "mh2/classes/String_t.h"
#include "mh2/classes/cAI_CommsManager_t.h"
#include "mh2/classes/cAI_CommsModule.h"
#include "mh2/classes/cAI_CommsPrefix.h"
#include "mh2/classes/cAI_EntityGame.h"
#include "mh2/classes/cAI_EntityPlayer.h"
#include "mh2/classes/cAI_IdentifierManager_t.h"
#include "mh2/classes/cAI_Manager_t.h"
#include "mh2/classes/cAI_SoundManager_t.h"
#include "mh2/classes/cDMAudio.h"
#include "mh2/classes/cGEN_Timer_t.h"

enum {
    // aAI_EntityInterface::desiredWeaponKind
    DESIRE_MELEE = 0,
    DESIRE_FIREARM = 1,
    DESIRE_ITEM_32 = 2,
    DESIRE_THROWABLE = 3,
    DESIRE_NOTHING = 4,

    ITEM_TYPE_32 = 0x32,
    ITEM_MELEE = 2,  // CItemPerception::flags
    WEAPON_CLASS_THROWING = 2,
    NO_SLOT = -1,

    // What the counters of kills, executions and so on answer: which hint is due.
    HINT_NONE = 0,
    HINT_FIRST = 1,
    HINT_SECOND = 4,
    HINT_THIRD = 5,
    NUM_EVENT_HINTS = 5,

    // Lines of the director. Each group has three hints for each of the three hint sets.
    SPEECH_CROUCH_HINT = 0x00,
    SPEECH_EXECUTION_HINTS = 0x01,
    SPEECH_EVENT_HINTS = 0x13,  // five lines for set 0
    SPEECH_EVENT_HINTS_SET_1 = 0x18,
    SPEECH_EVENT_HINTS_SET_2 = 0x1B,
    SPEECH_KILL_HINTS = 0x1E,
    SPEECH_NONE = -1,

    SOUND_NONE = 0x21,
    SOUND_1E = 0x1E,  // heard at any distance, but as the faintest sound
    MATERIAL_20 = 0x20,

    SOUNDS_PER_BUFFER = 32,
    MAX_ENEMY_IDS = 32,
    PLAYER_ID = 2,

    // cAI_CommsPrefix::groupSize
    GROUP_ONE = 0,
    GROUP_MANY = 1,
    GROUP_GROUP = 2,
    GROUP_ALL = 3,

    MAX_STRING = 0x100,
    MAX_WORD = 260,
};

// What the AI does with one type of sound, from INTERESTING_SOUNDS.
struct InterestingSound {
    int32_t volume;       // 9 = not heard
    int32_t secondLevel;  // second level word of the settings line (?)
    int32_t flag;         // true or false in the settings line
};
MH2_SIZE(InterestingSound, 0xC);

// One sound that was made. There are two buffers of 32: one being read, one being filled.
struct SoundRecord {
    int32_t type;
    int32_t sourceId;       // AI id, 0 = only a position
    Vec4 position;
    int32_t isFriendly;     // for the leader last asked about: not made by an enemy
    int32_t isWeaponSound;
    int32_t tag;            // from the caller of TriggerSound; tells otherwise equal sounds apart
    int32_t isType13To1B;   // (?)
    int32_t isType13_18_1A; // (?)
    int32_t weaponTarget;   // weapon sounds only
};
MH2_SIZE(SoundRecord, 0x30);

// The two perceptions a ped has of an item, laid out as in CPedPerception_t.
struct ItemAndGunPerception {
    CItemPerception item;
    CGunPerception gun;
};

extern "C" {
extern cDMAudio g_DMAudio_00696ED8;
extern bool g_Unknown_00696EE8;  // no hints are spoken while it is set
extern cAI_Manager_t g_AiManager_006E5F78;
extern cAI_IdentifierManager_t g_AiIdentifierManager_006E5968;
extern CEntity* g_AiPeds_006E5A70[];  // by AI id
extern uint8_t g_AiLeaderMemoryManager_006E6D80[];
extern CIniFileHandler g_IniFileHandler_006ECD10;
extern String_t g_GlobalDataFolder_0075961C;
extern String_t g_SoundVolumesFileName_007595C4;
extern String_t g_InterestingSoundsFileName_007596FC;
extern uint8_t vt_CItemPerception_0063BDD0[];
extern uint8_t vt_CGunPerception_0063BDC8[];

// @abi 0x00401000 eax()
int32_t Random_00401000();

// @abi 0x004A6330 void(ecx)
void CGunPerception_Clear_004A6330(CGunPerception* self);
// @abi 0x004A6950 void(ecx)
void CItemPerception_Clear_004A6950(CItemPerception* self);
// @abi 0x007D0960 void(ecx,s0)
void CItemPerception_SetItem_007D0960(CItemPerception* self, CCollectable* item);
// @abi 0x004A69A0 eax(ecx)
word_t CItemPerception_IsType10_004A69A0(CItemPerception* self);
// @abi 0x00421A6F eax(ecx)
CCollectable* CCharacter_GetCurrentInventoryItem_00421A6F(CCharacter* self);
// @abi 0x005725C0 eax(ecx,s0)
int32_t CInventory_FindNextWeaponSlot_005725C0(CInventory* self, int32_t slot);
// @abi 0x00572780 eax(ecx,s0)
int32_t CInventory_FindSlotByWeaponClass_00572780(CInventory* self, int32_t weaponClass);
// @abi 0x00506BE0 eax(ecx,s0,s1)
int32_t CPed_SwitchToInventorySlot_00506BE0(CPed* self, int32_t slot, int32_t immediately);
// @abi 0x0050C630 eax(ecx,s0,s1)
int32_t CPed_AddCollectable_0050C630(CPed* self, int32_t type, int32_t createIfMissing);
// @abi 0x004F8A20 eax(ecx)
int32_t CPed_IsHoldingThrowable_004F8A20(CPed* self);
// @abi 0x0050C730 eax(ecx)
int32_t CPed_SelectFirearm_0050C730(CPed* self);

// @abi 0x005B31B0 eax()
int32_t GetExecutionHint_005B31B0();
// @abi 0x005B32E0 eax()
int32_t GetEventHint_005B32E0();
// @abi 0x005B3210 eax()
int32_t GetKillHint_005B3210();
// @abi 0x004CB2A0 eax()
cSpeechManager* cSpeechManager_GetInstance_004CB2A0();
// @abi 0x004CB670 eax(ecx)
word_t cSpeechManager_GetField3414_004CB670(cSpeechManager* self);
// @abi 0x004C5710 eax(ecx,s0,s1,s2,s3)
int32_t cDMAudio_PlayDirectorSpeech_004C5710(cDMAudio* self, const Vec4* position, int32_t context, int32_t a3,
                                             int32_t a4);
// @abi 0x00569A90 eax(ecx)
void* cGEN_Timer_t_Ctor_00569A90(cGEN_Timer_t* self);
// @abi 0x00569B60 void(ecx)
void cGEN_Timer_t_Dtor_00569B60(cGEN_Timer_t* self);
// @abi 0x00569AB0 eax(s0)
int32_t cGEN_Timer_t_HasPassed_00569AB0(uint32_t timeMs);
// @abi 0x00569B70 eax(s0)
word_t cGEN_Timer_t_GetTimeFromNow_00569B70(word_t seconds);
// @abi 0x0042F7D0 eax(ecx)
Vec3* cAI_Manager_t_GetNearestThreatPosition_0042F7D0(cAI_Manager_t* self);
// @abi 0x0042F6D0 eax(ecx)
word_t cAI_Manager_t_IsExecutionActive_0042F6D0(cAI_Manager_t* self);
// @abi 0x007AEB80 void(ecx)
void cAI_EntityPlayer_LoadTutorialSettings_007AEB80(cAI_EntityPlayer* self);
// @abi 0x007AEC10 void(ecx)
void cAI_EntityPlayer_UpdateLookHint_007AEC10(cAI_EntityPlayer* self);

// @abi 0x005B6F40 eax(s0)
const String_t* ReturnArgument_005B6F40(const String_t* a1);
// @abi 0x005FDE20 eax(ecx,s0)
void* String_t_String_t_005FDE20(String_t* self, const String_t* other);
// @abi 0x005FDDF0 eax(ecx,s0)
void* String_t_String_t_005FDDF0(String_t* self, word_t capacity);
// @abi 0x005FE050 eax(ecx,s0)
void* String_t_AppendString_005FE050(String_t* self, const String_t* other);
// @abi 0x005FDA80 al(ecx,s0)
bool String_t_Equals_005FDA80(String_t* self, const char* other);
// @abi 0x005FDB40 void(ecx)
void String_t_Dtor_005FDB40(String_t* self);
// @abi 0x0053BDE0 al(ecx,s0,s1)
bool CIniFileHandler_Open_0053BDE0(CIniFileHandler* self, const String_t* path, int32_t unused);
// @abi 0x0053AFA0 void(ecx)
void CIniFileHandler_Close_0053AFA0(CIniFileHandler* self);
// @abi 0x0053B0A0 al(ecx,s0)
bool CIniFileHandler_ReadSectionHeader_0053B0A0(CIniFileHandler* self, String_t* name);
// @abi 0x0053B190 al(ecx,s0)
bool CIniFileHandler_ReadKey_0053B190(CIniFileHandler* self, String_t* key);
// @abi 0x0053B260 eax(ecx,s0)
int32_t CIniFileHandler_ReadFloat_0053B260(CIniFileHandler* self, float* value);
// @abi 0x0053B6F0 void(ecx,s0)
void CIniFileHandler_ReadCString_0053B6F0(CIniFileHandler* self, char* text);
// @abi 0x0053B770 void(ecx,s0,s1,s2)
void CIniFileHandler_ReadCString3_0053B770(CIniFileHandler* self, char* first, char* second, char* third);
// @abi 0x004E2760 eax(s0,s1)
int32_t ParseLevelWord_004E2760(const char* text, int32_t* level);
// @abi 0x007AF080 eax(s0)
int32_t ParseSoundType_007AF080(String_t* name);

// @abi 0x00428C20 void(ecx)
void cAI_SoundManager_t_ResetVolumeDistances_00428C20(cAI_SoundManager_t* self);
// @abi 0x00461330 void(ecx)
void cAI_SoundManager_t_ResetInterestingSounds_00461330(cAI_SoundManager_t* self);
// @abi 0x004290D0 void(ecx,s0:b,s1:b)
void cAI_SoundManager_t_ClearSound_004290D0(cAI_SoundManager_t* self, uint8_t buffer, uint8_t index);
// @abi 0x004295D0 st0(ecx,s0,s1)
float cAI_SoundManager_t_GetVolumeRemaining_004295D0(cAI_SoundManager_t* self, int32_t volume, float distance);
// @abi 0x007AF860 eax(ecx,s0,s1)
int32_t cAI_SoundManager_t_CanEntityEmitSound_007AF860(cAI_SoundManager_t* self, int32_t sound, void* source);
// @abi 0x0046CFB0 void(ecx,s0,s1)
void cAI_SoundManager_t_UpdatePlayerSoundVolume_0046CFB0(cAI_SoundManager_t* self, int32_t sound, CEntity* source);
// @abi 0x00429670 void(ecx,s0,s1)
void cAI_SoundManager_t_UpdateSoundEffectRadius_00429670(cAI_SoundManager_t* self, int32_t sound, CEntity* source);
// @abi 0x0042D302 eax(s0,s1)
CEntity* GetSoundSourceEntity_0042D302(int32_t soundType, CEntity* source);
// @abi 0x00429580 eax(s0)
word_t CountAndReturnZero_00429580(word_t sound);
// @abi 0x00411442 eax(s0)
word_t CEntity_GetAiIdentifier_00411442(CEntity* entity);
// @abi 0x0042C190 eax(ecx,s0)
AIEntity_t* cAI_IdentifierManager_t_GetAiEntity_0042C190(cAI_IdentifierManager_t* self, void* entity);
// @abi 0x00433520 void(ecx,s0,s1)
void cAI_Manager_t_OnNewSound_00433520(cAI_Manager_t* self, int32_t sourceId, const Vec4* position);
// @abi 0x007B5560 al(ecx,s0,s1)
uint8_t cAI_LeaderMemoryManager_t_GetEnemyIds_007B5560(void* self, int32_t leaderId, int32_t* ids);
// Stores the AI frame in AIEntity_t::attackSoundFrame.
// @abi 0x00420660 void(ecx)
void Sub_00420660(AIEntity_t* self);

// @abi 0x004F6390 eax(ecx)
void* CCharacter_GetGroundTriangle_004F6390(CCharacter* self);
// @abi 0x005BC720 ax(s0,s1,s2)
uint16_t MaterialManager_t_GetTriangleMaterial_005BC720(StreamedLevelSector* levelSector, void* worldSector,
                                                        void* triangle);
// @abi 0x0057DE70 al(s0,s1,s2)
bool Vec4NearlyEqual_0057DE70(const Vec4* a, const Vec4* b, float tolerance);
// @abi 0x0060D830 void(s0,s1,s2)
void Vec3_Sub_0060D830(void* result, const void* a, const void* b);
// @abi 0x0060DA40 st0(s0)
float Vec3_Length_0060DA40(const Vec3* v);

// Returns cAI_CommsModule::method.
// @abi 0x00425D20 eax(ecx)
word_t Sub_00425D20(cAI_CommsModule* self);
// Returns cAI_CommsPrefix::groupSize.
// @abi 0x00425E50 eax(ecx)
word_t Sub_00425E50(cAI_CommsPrefix* self);
// The getter of the word at +58, here cAI_CommsPrefix::method; the linker merged it with cAI_Goal_t's.
// @abi 0x0045EA70 eax(ecx)
word_t cAI_Goal_t_GetPath_0045EA70(cAI_CommsPrefix* self);
// @abi 0x00425FA0 ax(ecx)
uint16_t AISpeechRequest_t_GetListenerCount_00425FA0(AISpeechRequest_t* self);
// @abi 0x00460A50 eax(ecx,s0)
int32_t cAI_CommsModule_HasPackSizeFlag_00460A50(cAI_CommsModule* self, uint32_t packSize);
}

static const Vec4* EntityPosition(const CEntity* entity)
{
    uint8_t* frame = AT(uint8_t*, entity->clump, 0);
    return &AT(const Vec4, frame, 0x70);
}

static InterestingSound* InterestingSounds(cAI_SoundManager_t* self)
{
    return &AT(InterestingSound, self, 0x28);
}

static SoundRecord* GetRecord(cAI_SoundManager_t* self, uint8_t buffer, uint32_t index)
{
    return &AT(SoundRecord, self, 0x1F0) + buffer * SOUNDS_PER_BUFFER + index;
}

// ---- cAI_EntityGame ----

// Takes the first melee weapon in the inventory. An item of type 0x10 (the fists (?)) counts as
// one only when there is nothing better. Does nothing when a real melee weapon is in hand.
static void SelectMeleeWeapon(cAI_EntityGame* self)
{
    CPed* ped = self->ped;
    ItemAndGunPerception perception;
    perception.item.vtable = (void**)vt_CItemPerception_0063BDD0;
    perception.gun.vtable = (void**)vt_CGunPerception_0063BDC8;
    CGunPerception_Clear_004A6330(&perception.gun);
    CItemPerception_Clear_004A6950(&perception.item);

    bool holdingType10 = false;
    CCollectable* current = CCharacter_GetCurrentInventoryItem_00421A6F(ped);
    if (current) {
        CItemPerception_SetItem_007D0960(&perception.item, current);
        if (perception.item.flags & ITEM_MELEE) {
            holdingType10 = CItemPerception_IsType10_004A69A0(&perception.item) != 0;
            if (!holdingType10) {
                return;
            }
        }
    }

    CInventory* inventory = (CInventory*)ped->inventory;
    if (!inventory) {
        return;
    }
    int32_t slot = NO_SLOT;
    int32_t type10Slot = NO_SLOT;
    while ((slot = CInventory_FindNextWeaponSlot_005725C0(inventory, slot)) != NO_SLOT) {
        CItemPerception_SetItem_007D0960(&perception.item, (CCollectable*)inventory->slots[slot]);
        if (!(perception.item.flags & ITEM_MELEE)) {
            continue;
        }
        if (!CItemPerception_IsType10_004A69A0(&perception.item)) {
            break;
        }
        type10Slot = slot;
    }

    if (slot == NO_SLOT) {
        if (holdingType10 || type10Slot == NO_SLOT) {
            return;
        }
        slot = type10Slot;
    }
    CPed_SwitchToInventorySlot_00506BE0(ped, slot, 0);
}

static void SelectThrowable(CPed* ped)
{
    if (CPed_IsHoldingThrowable_004F8A20(ped)) {
        return;
    }
    int32_t slot = CInventory_FindSlotByWeaponClass_00572780((CInventory*)ped->inventory, WEAPON_CLASS_THROWING);
    if (ped->currentSlot != slot && slot != NO_SLOT) {
        CPed_SwitchToInventorySlot_00506BE0(ped, slot, 0);
    }
}

static void SetTorchOn(cAI_EntityGame* self, int32_t on)
{
    CallThis<void>(VFUNC(self, 0x2C), self, on);
}

// Makes the ped take the kind of weapon the AI wants it to have.
// @fn 0x004268D0 void(ecx)
extern "C" void cAI_EntityGame_UpdateWeaponSelection_004268D0(cAI_EntityGame* self)
{
    switch (self->desiredWeaponKind) {
    case DESIRE_MELEE:
        SetTorchOn(self, 0);
        SelectMeleeWeapon(self);
        break;
    case DESIRE_FIREARM:
        CPed_SelectFirearm_0050C730(self->ped);
        break;
    case DESIRE_ITEM_32:
        CPed_AddCollectable_0050C630(self->ped, ITEM_TYPE_32, 0);
        break;
    case DESIRE_THROWABLE:
        SetTorchOn(self, 0);
        SelectThrowable(self->ped);
        break;
    case DESIRE_NOTHING:
        SetTorchOn(self, 0);
        if (self->ped->currentSlot != 0) {
            CPed_SwitchToInventorySlot_00506BE0(self->ped, 0, 0);
        }
        break;
    }
}

// ---- cAI_EntityPlayer ----

static void PlayHint(cAI_EntityPlayer* self, int32_t context)
{
    cDMAudio_PlayDirectorSpeech_004C5710(&g_DMAudio_00696ED8, EntityPosition(self->player), context, -1, -1);
}

static int32_t GetHintSet()
{
    return (int32_t)cSpeechManager_GetField3414_004CB670(cSpeechManager_GetInstance_004CB2A0());
}

// The line of a group of three for a hint, or SPEECH_NONE.
static int32_t PickLine(int32_t firstLine, int32_t hint)
{
    switch (hint) {
    case HINT_FIRST:
        return firstLine;
    case HINT_SECOND:
        return firstLine + 1;
    case HINT_THIRD:
        return firstLine + 2;
    default:
        return SPEECH_NONE;
    }
}

// The same for a group that has three lines for each of the hint sets 0, 1 and 2.
static int32_t PickLineOfSet(int32_t firstLine, int32_t hintSet, int32_t hint)
{
    if (hintSet < 0 || hintSet > 2) {
        return SPEECH_NONE;
    }
    return PickLine(firstLine + hintSet * 3, hint);
}

// Speaks the hint that the number of executions calls for, each only once.
// @fn 0x004CBA10 void(ecx)
extern "C" void cAI_EntityPlayer_UpdateMoveHint_004CBA10(cAI_EntityPlayer* self)
{
    int32_t hint = GetExecutionHint_005B31B0();
    if (hint == HINT_NONE || self->moveHintsDone[hint] != 0) {
        return;
    }
    self->moveHintsDone[hint] = 1;
    if (g_Unknown_00696EE8) {
        return;
    }
    int32_t line = PickLineOfSet(SPEECH_EXECUTION_HINTS, GetHintSet(), hint);
    if (line != SPEECH_NONE) {
        PlayHint(self, line);
    }
}

// Speaks the hint that the event counter calls for, once each, three seconds after it became
// due and only if there is a threat around.
// @fn 0x00426BB0 void(ecx)
extern "C" void cAI_EntityPlayer_UpdateActionHint_00426BB0(cAI_EntityPlayer* self)
{
    int32_t hint = GetEventHint_005B32E0();
    if (hint == HINT_NONE || self->actionHintsDone[hint] != 0) {
        return;
    }

    cGEN_Timer_t timer;
    cGEN_Timer_t_Ctor_00569A90(&timer);
    if (self->actionHintTimer == 0) {
        self->actionHintTimer = (int32_t)cGEN_Timer_t_GetTimeFromNow_00569B70(3);
        cGEN_Timer_t_Dtor_00569B60(&timer);
        return;
    }

    if (cGEN_Timer_t_HasPassed_00569AB0((uint32_t)self->actionHintTimer)) {
        self->actionHintTimer = 0;
        self->actionHintsDone[hint] = 1;
        if (!g_Unknown_00696EE8 && cAI_Manager_t_GetNearestThreatPosition_0042F7D0(&g_AiManager_006E5F78)) {
            int32_t line = SPEECH_NONE;
            switch (GetHintSet()) {
            case 0:
                if (hint >= 1 && hint <= NUM_EVENT_HINTS) {
                    line = SPEECH_EVENT_HINTS + hint - 1;
                }
                break;
            case 1:
                line = PickLine(SPEECH_EVENT_HINTS_SET_1, hint);
                break;
            case 2:
                line = PickLine(SPEECH_EVENT_HINTS_SET_2, hint);
                break;
            }
            if (line != SPEECH_NONE) {
                PlayHint(self, line);
            }
        }
    }
    cGEN_Timer_t_Dtor_00569B60(&timer);
}

// The states 3, 4 and 5 of CPed +488, which the header calls executionState.
static bool IsInCrouchState(const CPlayer* player)
{
    int32_t state = player->executionState;
    return state == 4 || state == 3 || state == 5;
}

// Speaks a hint when the player enters one of the states above, unless he left it less than ten
// seconds ago. After each hint it takes more entries before the next one, up to a limit.
// @fn 0x004662F0 void(ecx)
extern "C" void cAI_EntityPlayer_UpdateCrouchHint_004662F0(cAI_EntityPlayer* self)
{
    if (self->crouchHintLimit != 0 && self->crouchHintCount >= self->crouchHintLimit) {
        return;
    }
    int32_t isCrouching = IsInCrouchState(self->player) ? 1 : 0;
    if (isCrouching == self->isCrouching) {
        return;
    }
    self->isCrouching = isCrouching;

    if (!isCrouching) {
        cGEN_Timer_t timer;
        self->crouchHintState = 0;
        cGEN_Timer_t_Ctor_00569A90(&timer);
        self->crouchHintTimer = (int32_t)cGEN_Timer_t_GetTimeFromNow_00569B70(10);
        cGEN_Timer_t_Dtor_00569B60(&timer);
        return;
    }

    if (self->crouchHintState != 0) {
        return;
    }
    if (g_Unknown_00696EE8) {
        self->crouchHintState = 1;
        return;
    }
    if (self->crouchHintTimer != 0) {
        cGEN_Timer_t timer;
        cGEN_Timer_t_Ctor_00569A90(&timer);
        if (!cGEN_Timer_t_HasPassed_00569AB0((uint32_t)self->crouchHintTimer)) {
            self->crouchHintState = 1;
            cGEN_Timer_t_Dtor_00569B60(&timer);
            return;
        }
        cGEN_Timer_t_Dtor_00569B60(&timer);
    }

    if (self->tutorialSettingsLoaded == 0) {
        cAI_EntityPlayer_LoadTutorialSettings_007AEB80(self);
        self->tutorialSettingsLoaded = 1;
    }
    if (self->crouchHintInterval == 0) {
        return;
    }
    self->crouchCount++;
    if (self->crouchCount >= self->crouchHintThreshold) {
        PlayHint(self, SPEECH_CROUCH_HINT);
        self->crouchHintThreshold += self->crouchHintInterval;
        self->crouchHintCount++;
    }
}

// Speaks the hint that the number of kills calls for, each only once.
static void UpdateKillHint(cAI_EntityPlayer* self)
{
    int32_t hint = GetKillHint_005B3210();
    if (hint == HINT_NONE) {
        return;
    }
    int32_t* killHintsDone = &AT(int32_t, self, 0x70);
    if (killHintsDone[hint] != 0) {
        return;
    }
    killHintsDone[hint] = 1;
    if (g_Unknown_00696EE8) {
        return;
    }
    int32_t line = PickLineOfSet(SPEECH_KILL_HINTS, GetHintSet(), hint);
    if (line != SPEECH_NONE) {
        PlayHint(self, line);
    }
}

// Runs all the hints. Most wait while an execution or a cutscene is going on.
// @fn 0x004270A0 void(ecx)
extern "C" void cAI_EntityPlayer_UpdateHints_004270A0(cAI_EntityPlayer* self)
{
    if (!self->player) {
        return;
    }
    cAI_EntityPlayer_UpdateCrouchHint_004662F0(self);
    if (cAI_Manager_t_IsExecutionActive_0042F6D0(&g_AiManager_006E5F78) || g_AiManager_006E5F78.cutsceneActive != 0) {
        return;
    }
    if (IsInCrouchState(self->player)) {
        return;
    }
    cAI_EntityPlayer_UpdateMoveHint_004CBA10(self);
    cAI_EntityPlayer_UpdateLookHint_007AEC10(self);
    cAI_EntityPlayer_UpdateActionHint_00426BB0(self);
    UpdateKillHint(self);
}

// ---- cAI_SoundManager_t ----

// Opens a settings file from the global data folder.
static void OpenSettings(String_t* path, const String_t* fileName)
{
    String_t_String_t_005FDE20(path, ReturnArgument_005B6F40(&g_GlobalDataFolder_0075961C));
    String_t_AppendString_005FE050(path, fileName);
    CIniFileHandler_Open_0053BDE0(&g_IniFileHandler_006ECD10, path, 0);
}

// Skips to a section. Like the original it never returns if the file does not have it.
static void FindSection(String_t* section, const char* name)
{
    String_t_String_t_005FDDF0(section, MAX_STRING);
    do {
        CIniFileHandler_ReadSectionHeader_0053B0A0(&g_IniFileHandler_006ECD10, section);
    } while (!String_t_Equals_005FDA80(section, name));
}

// Reads how far each volume carries.
// @fn 0x00428C40 void(ecx)
extern "C" void cAI_SoundManager_t_LoadVolumeDistances_00428C40(cAI_SoundManager_t* self)
{
    cAI_SoundManager_t_ResetVolumeDistances_00428C20(self);

    String_t path;
    String_t section;
    String_t key;
    OpenSettings(&path, &g_SoundVolumesFileName_007595C4);
    FindSection(&section, "VOLUME_DISTANCES");
    String_t_String_t_005FDDF0(&key, MAX_STRING);
    while (CIniFileHandler_ReadKey_0053B190(&g_IniFileHandler_006ECD10, &key)) {
        int32_t volume = 0;
        ParseLevelWord_004E2760(key.text, &volume);
        float distance = 0.0f;
        CIniFileHandler_ReadFloat_0053B260(&g_IniFileHandler_006ECD10, &distance);
        self->volumeDistances[volume] = distance;
    }
    CIniFileHandler_Close_0053AFA0(&g_IniFileHandler_006ECD10);

    String_t_Dtor_005FDB40(&key);
    String_t_Dtor_005FDB40(&section);
    String_t_Dtor_005FDB40(&path);
}

// Reads the four numbers of the BSP filter, in the order of the file; the keys do not matter.
// @fn 0x00428D50 void(ecx)
extern "C" void cAI_SoundManager_t_LoadBspVolumeFiltering_00428D50(cAI_SoundManager_t* self)
{
    float defaultDistance = self->volumeDistances[2];
    self->bspVolumeFilter[0] = defaultDistance;
    self->bspVolumeFilter[1] = defaultDistance;
    self->bspVolumeFilter[2] = defaultDistance;
    self->bspVolumeFilter[3] = 5.0f;

    String_t path;
    String_t section;
    String_t key;
    OpenSettings(&path, &g_SoundVolumesFileName_007595C4);
    FindSection(&section, "BSP_VOLUME_FILTERING");
    String_t_String_t_005FDDF0(&key, MAX_STRING);
    for (int32_t i = 0; i < 4; i++) {
        CIniFileHandler_ReadKey_0053B190(&g_IniFileHandler_006ECD10, &key);
        float value = 0.0f;
        CIniFileHandler_ReadFloat_0053B260(&g_IniFileHandler_006ECD10, &value);
        self->bspVolumeFilter[i] = value;
    }
    CIniFileHandler_Close_0053AFA0(&g_IniFileHandler_006ECD10);

    String_t_Dtor_005FDB40(&key);
    String_t_Dtor_005FDB40(&section);
    String_t_Dtor_005FDB40(&path);
}

// Reads which types of sound the AI reacts to: two level words and true or false for each.
// @fn 0x00428F00 void(ecx)
extern "C" void cAI_SoundManager_t_LoadInterestingSounds_00428F00(cAI_SoundManager_t* self)
{
    cAI_SoundManager_t_ResetInterestingSounds_00461330(self);

    String_t path;
    String_t section;
    String_t key;
    OpenSettings(&path, &g_InterestingSoundsFileName_007596FC);
    FindSection(&section, "INTERESTING_SOUNDS");
    String_t_String_t_005FDDF0(&key, MAX_STRING);
    while (CIniFileHandler_ReadKey_0053B190(&g_IniFileHandler_006ECD10, &key)) {
        InterestingSound* sound = &InterestingSounds(self)[ParseSoundType_007AF080(&key)];

        char firstWord[MAX_WORD];
        char secondWord[MAX_WORD];
        char flagWord[MAX_WORD];
        CIniFileHandler_ReadCString3_0053B770(&g_IniFileHandler_006ECD10, firstWord, secondWord, flagWord);

        // An unknown second word leaves the level of the first one.
        int32_t level = 0;
        ParseLevelWord_004E2760(firstWord, &level);
        sound->volume = level;
        ParseLevelWord_004E2760(secondWord, &level);
        sound->secondLevel = level;
        // The original also compares with "false", with the same result as for any other word.
        sound->flag = strcmp(flagWord, "true") == 0 ? 1 : 0;
    }
    CIniFileHandler_Close_0053AFA0(&g_IniFileHandler_006ECD10);

    String_t_Dtor_005FDB40(&key);
    String_t_Dtor_005FDB40(&section);
    String_t_Dtor_005FDB40(&path);
}

// Adds a sound to the buffer being filled. With a source the position is that of the source.
// The original does not check that the buffer has room.
// @fn 0x004291A0 void(ecx,s0,s1,s2,s3,s4)
extern "C" void cAI_SoundManager_t_AddSoundRecord_004291A0(cAI_SoundManager_t* self, int32_t sound, CEntity* source,
                                                           const Vec4* position, int32_t weaponTarget, int32_t tag)
{
    int32_t sourceId = 0;
    if (source) {
        sourceId = (int32_t)CEntity_GetAiIdentifier_00411442(source);
        position = EntityPosition(source);
    }

    SoundRecord* record = GetRecord(self, self->writeBuffer, self->writeCount);
    record->type = sound;
    record->sourceId = sourceId;
    record->position = *position;
    record->isWeaponSound = sound >= 0x0A && sound <= 0x0F;
    if (record->isWeaponSound) {
        record->weaponTarget = weaponTarget;
    }

    bool isType13To1B = false;
    switch (sound) {
    case 0x13:
        isType13To1B = true;
        break;
    case 0x14:
    case 0x15:
    case 0x16:
    case 0x17:
    case 0x19:
    case 0x1B:
        cAI_Manager_t_OnNewSound_00433520(&g_AiManager_006E5F78, sourceId, position);
        isType13To1B = true;
        break;
    case 0x18:
    case 0x1A:
        // Counted as made by the player, whoever made them.
        cAI_Manager_t_OnNewSound_00433520(&g_AiManager_006E5F78, PLAYER_ID, position);
        isType13To1B = true;
        break;
    }

    record = GetRecord(self, self->writeBuffer, self->writeCount);
    record->isType13To1B = isType13To1B;
    record->isType13_18_1A = sound == 0x13 || sound == 0x18 || sound == 0x1A;
    record->tag = tag;
    self->writeCount++;
}

// Changes the sound of a movement to suit the ground: sneaking (1) is silent and sprinting (4)
// sounds like running (3), but on the noisy materials 5, 8 and 0x40 all but sprinting are one
// step louder. Sound 0x14 is dropped for objects of material 0x20.
// @fn 0x007AF6E0 eax(s0,s1)
extern "C" int32_t RemapSoundType_007AF6E0(int32_t sound, CCharacter* source)
{
    if (sound <= 0) {
        return sound;
    }
    if (sound > 4) {
        if (sound != 0x14) {
            return sound;
        }
        return AT(int16_t, source->typeData, 0x54) == MATERIAL_20 ? SOUND_NONE : 0x14;
    }

    void* groundMesh = source->groundMesh;
    void* triangle = CCharacter_GetGroundTriangle_004F6390(source);
    StreamedLevelSector* groundSector = source->groundSector;
    if (triangle) {
        int16_t material = (int16_t)MaterialManager_t_GetTriangleMaterial_005BC720(groundSector, groundMesh, triangle);
        if (material == 5 || material == 8 || material == 0x40) {
            switch (sound) {
            case 1:
                return 2;
            case 2:
                return 3;
            default:
                return 4;
            }
        }
    }
    if (sound == 1) {
        return SOUND_NONE;
    }
    return sound == 4 ? 3 : sound;
}

// Whether the source has already made this sound, with this tag and in this place, since the
// buffers were last swapped.
// @fn 0x00429490 eax(ecx,s0,s1,s2)
extern "C" int32_t cAI_SoundManager_t_IsSoundAlreadyAdded_00429490(cAI_SoundManager_t* self, int32_t sound,
                                                                    CEntity* source, int32_t tag)
{
    uint8_t count = self->writeCount;
    for (uint8_t i = 0; i < count; i++) {
        SoundRecord* record = GetRecord(self, self->writeBuffer, i);
        if (record->type == sound && record->tag == tag && g_AiPeds_006E5A70[record->sourceId] == source &&
            Vec4NearlyEqual_0057DE70(&record->position, EntityPosition(source), 0.00001f)) {
            return 1;
        }
    }
    return 0;
}

// Lets the AI hear a sound that an entity makes.
// @fn 0x007AF940 void(ecx,s0,s1,s2,s3)
extern "C" void cAI_SoundManager_t_TriggerSound_007AF940(cAI_SoundManager_t* self, int32_t sound, CEntity* source,
                                                         int32_t tag, int32_t updatePlayerVolume)
{
    if (cAI_SoundManager_t_IsSoundAlreadyAdded_00429490(self, sound, source, tag)) {
        return;
    }
    int32_t actualSound = RemapSoundType_007AF6E0(sound, (CCharacter*)source);
    if (actualSound == SOUND_NONE) {
        return;
    }
    CEntity* actualSource = GetSoundSourceEntity_0042D302(sound, source);
    if (!actualSource) {
        return;
    }

    if (cAI_SoundManager_t_CanEntityEmitSound_007AF860(self, actualSound, actualSource)) {
        cAI_SoundManager_t_AddSoundRecord_004291A0(self, actualSound, actualSource, nullptr, 0, tag);
    }
    if (updatePlayerVolume) {
        cAI_SoundManager_t_UpdatePlayerSoundVolume_0046CFB0(self, actualSound, source);
    }
    cAI_SoundManager_t_UpdateSoundEffectRadius_00429670(self, actualSound, source);

    if (actualSound >= 7 && actualSound <= 8) {
        AIEntity_t* aiEntity = cAI_IdentifierManager_t_GetAiEntity_0042C190(&g_AiIdentifierManager_006E5968, source);
        if (aiEntity) {
            Sub_00420660(aiEntity);
        }
    }
}

// Removes every sound of a type and source from the buffer being filled.
// @fn 0x00429B40 void(ecx,s0,s1)
extern "C" void cAI_SoundManager_t_RemoveSounds_00429B40(cAI_SoundManager_t* self, int32_t sound, int32_t sourceId)
{
    for (;;) {
        uint8_t index = 0;
        while (index < self->writeCount) {
            SoundRecord* record = GetRecord(self, self->writeBuffer, index);
            if (record->type == sound && record->sourceId == sourceId) {
                break;
            }
            index++;
        }
        if (index >= self->writeCount) {
            return;
        }

        // Close the gap and clear the record that is left over at the end.
        for (uint8_t next = index + 1; next < self->writeCount; next++) {
            *GetRecord(self, self->writeBuffer, index) = *GetRecord(self, self->writeBuffer, next);
            index++;
        }
        cAI_SoundManager_t_ClearSound_004290D0(self, self->writeBuffer, index);
        self->writeCount--;
    }
}

// Marks which of the sounds to be read were not made by enemies of the listener's leader. The
// marks are kept until another leader asks. Returns 0 if there is no leader or no enemy.
// @fn 0x00429C60 eax(ecx,s0)
extern "C" int32_t cAI_SoundManager_t_MarkNonEnemySounds_00429C60(cAI_SoundManager_t* self, AIEntity_t* listener)
{
    int32_t leaderId = listener->leaderId;
    if (leaderId == 0) {
        return 0;
    }
    int32_t& markedForLeader = AT(int32_t, self, 0xDF4);
    if (leaderId == markedForLeader) {
        return 1;
    }

    int32_t enemyIds[MAX_ENEMY_IDS];
    uint8_t numEnemies =
        cAI_LeaderMemoryManager_t_GetEnemyIds_007B5560(g_AiLeaderMemoryManager_006E6D80, leaderId, enemyIds);
    if (numEnemies == 0) {
        return 0;
    }
    for (uint8_t i = 0; i < self->readCount; i++) {
        SoundRecord* record = GetRecord(self, self->readBuffer, i);
        int32_t isFriendly = 1;
        if (record->isWeaponSound) {
            isFriendly = 0;
        } else if (record->sourceId == 0) {
            isFriendly = (int32_t)CountAndReturnZero_00429580((word_t)record->type);
        } else if (record->type != SOUND_1E) {
            for (uint8_t enemy = 0; enemy < numEnemies; enemy++) {
                if (enemyIds[enemy] == record->sourceId) {
                    isFriendly = 0;
                    break;
                }
            }
        }
        record->isFriendly = isFriendly;
    }
    markedForLeader = leaderId;
    return 1;
}

// Of the sounds that are friendly or made by this entity: how much further than the position the
// loudest one carries, or -1 if none reaches it.
// @fn 0x00429D50 st0(ecx,s0,s1)
extern "C" float cAI_SoundManager_t_GetLoudestSoundVolume_00429D50(cAI_SoundManager_t* self, int32_t sourceId,
                                                                   const Vec4* position)
{
    float loudest = -1.0f;
    for (uint16_t i = 0; i < self->readCount; i++) {
        SoundRecord* record = GetRecord(self, self->readBuffer, i);
        if (!record->isFriendly && record->sourceId != sourceId) {
            continue;
        }
        Vec4 offset = {0.0f, 0.0f, 0.0f, 0.0f};
        Vec3_Sub_0060D830(&offset, &record->position, position);
        float distance = Vec3_Length_0060DA40((const Vec3*)&offset);

        float remaining = 0.0f;
        if (record->type != SOUND_1E) {
            int32_t volume = InterestingSounds(self)[record->type].volume;
            remaining = cAI_SoundManager_t_GetVolumeRemaining_004295D0(self, volume, distance);
            if (remaining == -1.0f) {
                continue;
            }
        }
        // Not `loudest < remaining`: the original also takes a NaN.
        if (!(loudest >= remaining)) {
            loudest = remaining;
        }
    }
    return loudest;
}

// ---- cAI_CommsManager_t ----

// Picks at random one of the prefixes (the words that open a communication) that use the method
// of the module, that the module allows, and that suit the number of listeners. Null if none.
// The original does not check that the 16 places for the matches are enough.
// @fn 0x007AFD20 eax(ecx,s0,s1)
extern "C" cAI_CommsPrefix* cAI_CommsManager_t_FindMatchingComms_007AFD20(cAI_CommsManager_t* self,
                                                                           cAI_CommsModule* module,
                                                                           AISpeechRequest_t* request)
{
    uint16_t matches[16];
    uint8_t numMatches = 0;

    int32_t method = (int32_t)Sub_00425D20(module);
    uint16_t numListeners = AISpeechRequest_t_GetListenerCount_00425FA0(request);
    bool suitsOne = numListeners == 1;
    bool suitsMany = numListeners <= 3;
    bool suitsGroup = numListeners > 1;
    bool suitsAll = numListeners >= 4;

    for (uint16_t i = 0; i < self->numPrefixes; i++) {
        cAI_CommsPrefix* prefix = &self->prefixes[i];
        if ((int32_t)cAI_Goal_t_GetPath_0045EA70(prefix) != method) {
            continue;
        }
        int32_t groupSize = (int32_t)Sub_00425E50(prefix);
        if (!cAI_CommsModule_HasPackSizeFlag_00460A50(module, (uint32_t)groupSize)) {
            continue;
        }
        bool suits = true;
        switch (groupSize) {
        case GROUP_ONE:
            suits = suitsOne;
            break;
        case GROUP_MANY:
            suits = suitsMany;
            break;
        case GROUP_GROUP:
            suits = suitsGroup;
            break;
        case GROUP_ALL:
            suits = suitsAll;
            break;
        }
        if (suits) {
            matches[numMatches++] = i;
        }
    }

    if (numMatches == 0) {
        return nullptr;
    }
    return &self->prefixes[matches[(uint32_t)Random_00401000() % numMatches]];
}

// @fn 0x007B05B0 eax(s0)
extern "C" int32_t ParseCommsType_007B05B0(const char* text)
{
    if (strcmp(text, "Senses") == 0) {
        return 8;
    }
    if (strcmp(text, "JoinAttack") == 0) {
        return 9;
    }
    if (strcmp(text, "Incapacitated") == 0) {
        return 0xE;
    }
    if (strcmp(text, "Pain") == 0) {
        return 0xD;
    }
    if (strcmp(text, "Command") == 0) {
        return 7;
    }
    if (strcmp(text, "Acknowledge") == 0) {
        return 5;
    }
    if (strcmp(text, "Taunt") == 0) {
        return 4;
    }
    if (strcmp(text, "Grunt") == 0) {
        return 3;
    }
    if (strcmp(text, "Comment") == 0) {
        return 2;
    }
    if (strcmp(text, "Banter") == 0) {
        return 1;
    }
    return strcmp(text, "ScriptedAudio") == 0 ? 0xC : 0xF;
}

// Reads how a communication is made; 3 for an unknown word.
// @fn 0x007B0810 eax(ecx)
extern "C" int32_t cAI_CommsManager_t_ReadCommsMethod_007B0810(cAI_CommsManager_t* self)
{
    char word[MAX_WORD];
    CIniFileHandler_ReadCString_0053B6F0(self->file, word);
    if (strcmp(word, "Radio") == 0) {
        return 0;
    }
    if (strcmp(word, "Speech") == 0) {
        return 1;
    }
    return strcmp(word, "Gesture") == 0 ? 2 : 3;
}

// Reads how many a communication is meant for; 5 for an unknown word.
// @fn 0x007B0970 eax(ecx)
extern "C" int32_t cAI_CommsManager_t_ReadGroupSize_007B0970(cAI_CommsManager_t* self)
{
    char word[MAX_WORD];
    CIniFileHandler_ReadCString_0053B6F0(self->file, word);
    if (strcmp(word, "One") == 0) {
        return GROUP_ONE;
    }
    if (strcmp(word, "Many") == 0) {
        return GROUP_MANY;
    }
    if (strcmp(word, "Group") == 0) {
        return GROUP_GROUP;
    }
    if (strcmp(word, "All") == 0) {
        return GROUP_ALL;
    }
    return strcmp(word, "None") == 0 ? 4 : 5;
}
