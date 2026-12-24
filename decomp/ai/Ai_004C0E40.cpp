// Loading of the comms file (cAI_CommsManager_t: what hunters say to each other), freeing of AI
// identifiers, subpack and search names (cAI_IdentifierManager_t), the choice of who banters with
// whom (cAI_BanterManager_t) and a number of script commands of the AI manager.
#include "mh2/types.h"
#include "mh2/crt.h"
#include "mh2/call.h"
#include "mh2/math.h"
#include "mh2/classes/AIEntityEntry_t.h"
#include "mh2/classes/AIEntityManager_t.h"
#include "mh2/classes/AIEntity_t.h"
#include "mh2/classes/CAutoPed.h"
#include "mh2/classes/CEntity.h"
#include "mh2/classes/CIniFileHandler.h"
#include "mh2/classes/CPedPerception_t.h"
#include "mh2/classes/String_t.h"
#include "mh2/classes/cAI_BanterManager_t.h"
#include "mh2/classes/cAI_BanterPair_t.h"
#include "mh2/classes/cAI_CommsManager_t.h"
#include "mh2/classes/cAI_CommsModule.h"
#include "mh2/classes/cAI_CommsPrefix.h"
#include "mh2/classes/cAI_GoalDefinition_t.h"
#include "mh2/classes/cAI_IdentifierManager_t.h"
#include "mh2/classes/cAI_Manager_t.h"
#include "mh2/classes/cGEN_String.h"
#include "mh2/classes/cGEN_Timer_t.h"
#include "mh2/classes/tGEN_SmallUsageMemory_cGEN_String.h"

typedef tGEN_SmallUsageMemory_cGEN_String StringPool;

enum {
    AI_TYPE_DISORGANISED = 0,
    AI_TYPE_METHODICAL = 1,
    AI_TYPE_CREEPY = 2,
    AI_TYPE_UNKNOWN = 3,
    AI_TYPE_ANY = 4,

    MAX_IDENTIFIERS = 65,
    MAX_SUBPACKS = 32,
    MAX_SEARCHES = 9,        // also "not found"
    SEARCH_DEFAULT = 0,

    MAX_BANTER_PAIRS = 0x10,  // also "not found"
    MAX_AI_ENTITIES = 48,

    // How far away the other hunter may be.
    RANGE_SHORT = 0,
    RANGE_LONG = 1,

    // Speech purposes; the names are guesses (?).
    COMMS_IDLE_ALONE = 0x1D,
    COMMS_IDLE_HUNTER_NEAR = 0x1F,
    COMMS_IDLE_FACING_HUNTER = 0x27,
    COMMS_IDLE_BANTER = 0x37,

    PED_FLAG_10 = 0x10,      // CPed::pedFlags
    PED_FLAGS308_1 = 1,      // CPed::flags308
    BODY_FLAG_40 = 0x40,     // CPedPerception_t::bodyFlags

    ALERT_SOUND_DELAY = 10,  // seconds
    EVENT_PLAYER_SPOTTED = 0x42,  // (?)

    SCRIPT_OK = 1,
    SCRIPT_FAILED = -1,
};

const int TOKEN_SIZE = 260;
const int NAME_SIZE = 128;
const int KEY_CAPACITY = 0x100;

extern "C" {
extern CIniFileHandler g_IniFileHandler_006ECD10;
extern uint8_t g_GlobalDataFolder_0075961C[];  // String_t
extern uint8_t g_CommsFileName_0075970C[];     // String_t
extern cAI_IdentifierManager_t g_AiIdentifierManager_006E5968;
extern CAutoPed* g_AiPeds_006E5A70[];          // by AI identifier
extern AIEntity_t* g_AiEntities_006E5B74[];    // by AI identifier
extern AIEntityManager_t* g_AiEntityManager_006E5FF0;
extern uint8_t g_AiSoundManager_006E4B28[];
extern StringPool g_StringPool_0075F728;
extern float g_BanterShortRadiusSq_00686C70;   // 25
extern float g_BanterLongRadiusSq_00686C74;    // 64

// @abi 0x00580ED0 eax(s0)
word_t Mem_Alloc_00580ED0(word_t size);
// @abi 0x004149D0 void(s0,s1,s2,s3)
void VectorConstructorIterator_004149D0(void* array, uint32_t stride, int32_t count, void* constructor);
// @abi 0x005B6F40 eax(s0)
word_t ReturnArgument_005B6F40(word_t value);

// @abi 0x005FDDF0 eax(ecx,s0)
void* String_t_String_t_005FDDF0(String_t* self, word_t capacity);
// @abi 0x005FDE20 eax(ecx,s0)
void* String_t_String_t_005FDE20(String_t* self, uint8_t* other);
// @abi 0x005FDE50 eax(ecx,s0)
String_t* String_t_String_t_005FDE50(String_t* self, const char* text);
// @abi 0x005FE050 eax(ecx,s0)
void* String_t_AppendString_005FE050(String_t* self, uint8_t* other);
// @abi 0x005FDA80 al(ecx,s0)
bool String_t_Equals_005FDA80(String_t* self, const char* other);
// @abi 0x005FDB40 void(ecx)
void String_t_Dtor_005FDB40(String_t* self);

// @abi 0x0053BDE0 al(ecx,s0,s1)
bool CIniFileHandler_Open_0053BDE0(CIniFileHandler* self, const String_t* path, int32_t unused);
// @abi 0x0053AF20 void(ecx)
void CIniFileHandler_Rewind_0053AF20(CIniFileHandler* self);
// @abi 0x0053AFA0 void(ecx)
void CIniFileHandler_Close_0053AFA0(CIniFileHandler* self);
// @abi 0x0053B0A0 al(ecx,s0)
bool CIniFileHandler_ReadSectionHeader_0053B0A0(CIniFileHandler* self, String_t* name);
// @abi 0x0053B190 al(ecx,s0)
bool CIniFileHandler_ReadKey_0053B190(CIniFileHandler* self, String_t* key);
// @abi 0x0053B6F0 void(ecx,s0)
void CIniFileHandler_ReadCString_0053B6F0(CIniFileHandler* self, char* text);

// @abi 0x00425E80 eax(ecx)
void* cAI_CommsPrefix_cAI_CommsPrefix_00425E80(cAI_CommsPrefix* self);
// @abi 0x00425DB0 eax(ecx)
void* cAI_CommsModule_cAI_CommsModule_00425DB0(cAI_CommsModule* self);

// @abi 0x007B0B60 void(ecx)
void cAI_CommsManager_t_LoadPrefixMethod_007B0B60(cAI_CommsManager_t* self);
// @abi 0x00436820 void(ecx)
void cAI_CommsManager_t_LoadPrefixNumber_00436820(cAI_CommsManager_t* self);
// @abi 0x007B16C0 void(ecx)
void cAI_CommsManager_t_LoadPrefixAnim_007B16C0(cAI_CommsManager_t* self);
// @abi 0x00448650 void(ecx)
void cAI_CommsManager_t_LoadPrefixLoopStart_00448650(cAI_CommsManager_t* self);
// @abi 0x007B1730 void(ecx)
void cAI_CommsManager_t_LoadPrefixGetSpeech_007B1730(cAI_CommsManager_t* self);
// @abi 0x007B0BA0 void(ecx)
void cAI_CommsManager_t_LoadPrefixLoopEnd_007B0BA0(cAI_CommsManager_t* self);
// @abi 0x0044B760 void(ecx)
void cAI_CommsManager_t_LoadPrefixSpeech_0044B760(cAI_CommsManager_t* self);

// @abi 0x0045B2E0 void(ecx)
void cAI_CommsManager_t_LoadModuleAction_0045B2E0(cAI_CommsManager_t* self);
// @abi 0x004687B0 void(ecx)
void cAI_CommsManager_t_LoadModuleMethod_004687B0(cAI_CommsManager_t* self);
// @abi 0x007B0BD0 void(ecx)
void cAI_CommsManager_t_LoadModuleAiType_007B0BD0(cAI_CommsManager_t* self);
// @abi 0x007B0C20 void(ecx)
void cAI_CommsManager_t_LoadModuleCommsType_007B0C20(cAI_CommsManager_t* self);
// @abi 0x00448600 void(ecx)
void cAI_CommsManager_t_LoadModulePrefix_00448600(cAI_CommsManager_t* self);
// @abi 0x007B1770 void(ecx)
void cAI_CommsManager_t_LoadModuleSpeech_007B1770(cAI_CommsManager_t* self);
// @abi 0x007B17C0 void(ecx)
void cAI_CommsManager_t_LoadModuleGetSpeech_007B17C0(cAI_CommsManager_t* self);
// @abi 0x0046C190 void(ecx)
void cAI_CommsManager_t_LoadModuleJoinSpeech_0046C190(cAI_CommsManager_t* self);
// @abi 0x007B1800 void(ecx)
void cAI_CommsManager_t_LoadModuleAnim_007B1800(cAI_CommsManager_t* self);

// @abi 0x0042C330 void(s0,s1)
void GetIdentifierName_0042C330(int32_t id, char* name);
// @abi 0x00569750 void(ecx,s0)
void cGEN_String_CopyTo_00569750(cGEN_String* self, char* out);
// @abi 0x005699F0 void(ecx)
void cGEN_String_Shutdown_005699F0(cGEN_String* self);
// @abi 0x0042C280 void(ecx,s0)
void tGEN_SmallUsageMemory_cGEN_String_Free_0042C280(StringPool* self, cGEN_String* item);
// @abi 0x0042C222 eax(ecx,s0)
CEntity* cAI_IdentifierManager_t_GetEntity_0042C222(cAI_IdentifierManager_t* self, AIEntity_t* aiEntity);
// @abi 0x007B1A00 eax(ecx,s0)
int32_t cAI_IdentifierManager_t_FindSearchDetails_007B1A00(cAI_IdentifierManager_t* self, const char* name);

// @abi 0x00569A90 eax(ecx)
void* cGEN_Timer_t_Ctor_00569A90(cGEN_Timer_t* self);
// @abi 0x00569AB0 eax(s0)
int32_t cGEN_Timer_t_HasPassed_00569AB0(uint32_t timeMs);
// @abi 0x00569B60 void(ecx)
void cGEN_Timer_t_Dtor_00569B60(cGEN_Timer_t* self);
// @abi 0x00569B70 eax(s0)
word_t cGEN_Timer_t_GetTimeFromNow_00569B70(word_t seconds);

// @abi 0x0040FAA2 eax(s0)
int32_t IsPlayerIdentifier_0040FAA2(int32_t id);
// @abi 0x004366B0 eax(ecx)
int32_t AIEntity_t_IsPedFlag800Set_004366B0(AIEntity_t* self);
// @abi 0x0041D3F0 eax(ecx)
Vec3* AIEntity_t_GetPosition_0041D3F0(AIEntity_t* self);
// @abi 0x0042D880 eax(s0,s1,s2)
int32_t IsWithinRadiusSq_0042D880(const Vec3* a, const Vec3* b, float radiusSq);
// @abi 0x0042D7A0 eax(s0,s1)
int32_t IsLineBlocked_0042D7A0(AIEntity_t* entity, AIEntity_t* other);
// @abi 0x0042D760 eax(s0,s1)
int32_t IsFacingEntity_0042D760(AIEntity_t* entity, AIEntity_t* target);
// @abi 0x004242B3 eax(s0)
word_t GetWord1C8_004242B3(const void* object);

// @abi 0x0044B660 void(ecx,s0:b)
void cAI_BanterManager_t_ClearPair_0044B660(cAI_BanterManager_t* self, uint8_t index);
// @abi 0x007B2580 eax(ecx,s0,s1)
int32_t cAI_BanterManager_t_HavePairBantered_007B2580(cAI_BanterManager_t* self, int32_t speakerId, int32_t listenerId);
// @abi 0x004CB910 void(ecx,s0,s1,s2)
void cAI_BanterManager_t_AddPair_004CB910(cAI_BanterManager_t* self, int32_t speakerId, int32_t listenerId, int32_t longDelay);
// @abi 0x0042D690 al(ecx,s0,s1)
uint8_t cAI_BanterManager_t_FindPair_0042D690(cAI_BanterManager_t* self, int32_t firstId, int32_t secondId);
// @abi 0x0042DA30 void(ecx,s0:b,s1)
void cAI_BanterManager_t_ExtendPair_0042DA30(cAI_BanterManager_t* self, uint8_t index, int32_t longDelay);
// @abi 0x0042D970 eax(ecx,s0)
int32_t cAI_BanterManager_t_IsPositionFree_0042D970(cAI_BanterManager_t* self, const Vec3* position);

// @abi 0x0041F620 eax(ecx,s0,s1)
int32_t AIEntityManager_t_SetLookAtTarget_0041F620(AIEntityManager_t* self, const char* name, const char* targetName);
// @abi 0x00469DF0 eax(ecx,s0,s1)
int32_t AIEntityManager_t_GetNumInSubpack_00469DF0(AIEntityManager_t* self, const char* leaderName, const char* subpackName);
// @abi 0x007ABF70 eax(ecx,s0,s1,s2)
int32_t AIEntityManager_t_GetEntityInSubpack_007ABF70(AIEntityManager_t* self, const char* leaderName,
                                                      const char* subpackName, uint32_t memberIndex);
// @abi 0x00465980 eax(ecx,s0,s1,s2)
int32_t AIEntityManager_t_SetIdleHome_00465980(AIEntityManager_t* self, const char* name, void* node, const float* direction);
// @abi 0x007ABC90 eax(ecx,s0,s1,s2,s3)
int32_t AIEntityManager_t_SetSubpackDistances_007ABC90(AIEntityManager_t* self, const char* leaderName,
                                                       const char* subpackName, int32_t which, word_t distance);
// @abi 0x004CD5D0 eax(ecx,s0,s1,s2)
int32_t AIEntityManager_t_PlaySpeech_004CD5D0(AIEntityManager_t* self, const char* name, int32_t speechType, int32_t priority);
// @abi 0x007ACBC0 eax(ecx,s0,s1,s2)
int32_t AIEntityManager_t_AddGoalFromDefinition_007ACBC0(AIEntityManager_t* self, const char* entityName,
                                                         const char* subpackName, cAI_GoalDefinition_t* definition);

// @abi 0x004171E0 eax(s0)
GraphNode_t* Graph_FindNodeByName_004171E0(const char* name);
// @abi 0x007AF080 eax(s0)
int32_t ParseSoundType_007AF080(String_t* name);
// @abi 0x007AF940 void(ecx,s0,s1,s2,s3)
void cAI_SoundManager_t_TriggerSound_007AF940(void* self, int32_t sound, void* source, int32_t unique, int32_t showOnRadar);
// @abi 0x007AFF40 eax(s0)
int32_t ParseCommsAction_007AFF40(const char* text);
// @abi 0x007B05B0 eax(s0)
int32_t ParseCommsType_007B05B0(const char* text);
// @abi 0x005DFCC0 eax(s0,s1)
int32_t TriggerEntityEvent_005DFCC0(CEntity* entity, int32_t eventId);
// @abi 0x007B3E50 eax(ecx,s0)
cAI_GoalDefinition_t* cAI_Manager_t_FindGoal_007B3E50(cAI_Manager_t* self, const char* name);
}

static inline bool IsEmpty(const char* text) { return strlen(text) == 0; }

// strcpy and strcat, which the original has inlined everywhere here: no check of the length.
static void CopyString(char* to, const char* from)
{
    do {
        *to++ = *from;
    } while (*from++ != 0);
}

static void AppendString(char* to, const char* from) { CopyString(to + strlen(to), from); }

static inline AIEntityManager_t* EntityManager(cAI_Manager_t* self) { return (AIEntityManager_t*)self->entityManager; }

static inline cAI_BanterPair_t* Pairs(cAI_BanterManager_t* self) { return &AT(cAI_BanterPair_t, self, 0xA8); }

// Where the game entity of this AI entity is, or null if it has none.
static const Vec3* GetPedPosition(const AIEntity_t* entity)
{
    CAutoPed* ped = g_AiPeds_006E5A70[entity->id];
    if (ped == nullptr) {
        return nullptr;
    }
    uint8_t* frame = *(uint8_t**)ped->clump;
    return (const Vec3*)(frame + 0x70);
}

// Allocates what `new T[count]` does: the count in front, then the constructed elements.
static void* NewArray(uint16_t count, uint32_t stride, void* constructor)
{
    uint32_t* block = (uint32_t*)Mem_Alloc_00580ED0(count * stride + 4);
    if (block == nullptr) {
        return nullptr;
    }
    block[0] = count;
    VectorConstructorIterator_004149D0(block + 1, stride, count, constructor);
    return block + 1;
}

// ---- cAI_CommsManager_t ----

// Reads the kind of hunter a comms module is for.
// @fn 0x004C0E40 eax(ecx)
extern "C" int32_t cAI_CommsManager_t_ReadAiType_004C0E40(cAI_CommsManager_t* self)
{
    char token[TOKEN_SIZE];
    CIniFileHandler_ReadCString_0053B6F0(self->file, token);
    if (strcmp(token, "Disorganised") == 0) {
        return AI_TYPE_DISORGANISED;
    }
    if (strcmp(token, "Methodical") == 0) {
        return AI_TYPE_METHODICAL;
    }
    if (strcmp(token, "Creepy") == 0) {
        return AI_TYPE_CREEPY;
    }
    return strcmp(token, "Any") == 0 ? AI_TYPE_ANY : AI_TYPE_UNKNOWN;
}

// Reads one [prefix] section into the next free prefix.
// @fn 0x0042BBF0 void(ecx)
extern "C" void cAI_CommsManager_t_LoadPrefix_0042BBF0(cAI_CommsManager_t* self)
{
    cAI_CommsPrefix* prefix = &self->prefixes[self->numPrefixes];
    CallThis<void>(VFUNC(prefix, 4), prefix);

    String_t key;
    String_t_String_t_005FDDF0(&key, KEY_CAPACITY);
    while (CIniFileHandler_ReadKey_0053B190(self->file, &key)) {
        if (String_t_Equals_005FDA80(&key, "USE")) {
            cAI_CommsManager_t_LoadPrefixMethod_007B0B60(self);
        } else if (String_t_Equals_005FDA80(&key, "NUMBER")) {
            cAI_CommsManager_t_LoadPrefixNumber_00436820(self);
        } else if (String_t_Equals_005FDA80(&key, "ANIM")) {
            cAI_CommsManager_t_LoadPrefixAnim_007B16C0(self);
        } else if (String_t_Equals_005FDA80(&key, "LOOP")) {
            cAI_CommsManager_t_LoadPrefixLoopStart_00448650(self);
        } else if (String_t_Equals_005FDA80(&key, "GET_SPEECH")) {
            cAI_CommsManager_t_LoadPrefixGetSpeech_007B1730(self);
        } else if (String_t_Equals_005FDA80(&key, "ENDLOOP")) {
            cAI_CommsManager_t_LoadPrefixLoopEnd_007B0BA0(self);
        } else if (String_t_Equals_005FDA80(&key, "SPEECH")) {
            cAI_CommsManager_t_LoadPrefixSpeech_0044B760(self);
        }
    }
    self->numPrefixes++;
    String_t_Dtor_005FDB40(&key);
}

// Reads one [module] section into the next free module.
// @fn 0x0042BD30 void(ecx)
extern "C" void cAI_CommsManager_t_LoadModule_0042BD30(cAI_CommsManager_t* self)
{
    cAI_CommsModule* module = &self->modules[self->numModules];
    CallThis<void>(VFUNC(module, 4), module);

    String_t key;
    String_t_String_t_005FDDF0(&key, KEY_CAPACITY);
    while (CIniFileHandler_ReadKey_0053B190(self->file, &key)) {
        if (String_t_Equals_005FDA80(&key, "ACTION")) {
            cAI_CommsManager_t_LoadModuleAction_0045B2E0(self);
        } else if (String_t_Equals_005FDA80(&key, "USE")) {
            cAI_CommsManager_t_LoadModuleMethod_004687B0(self);
        } else if (String_t_Equals_005FDA80(&key, "AI_TYPE")) {
            cAI_CommsManager_t_LoadModuleAiType_007B0BD0(self);
        } else if (String_t_Equals_005FDA80(&key, "COMMS_TYPE")) {
            cAI_CommsManager_t_LoadModuleCommsType_007B0C20(self);
        } else if (String_t_Equals_005FDA80(&key, "PREFIX")) {
            cAI_CommsManager_t_LoadModulePrefix_00448600(self);
        } else if (String_t_Equals_005FDA80(&key, "SPEECH")) {
            cAI_CommsManager_t_LoadModuleSpeech_007B1770(self);
        } else if (String_t_Equals_005FDA80(&key, "GET_SPEECH")) {
            cAI_CommsManager_t_LoadModuleGetSpeech_007B17C0(self);
        } else if (String_t_Equals_005FDA80(&key, "JOIN_SPEECH")) {
            cAI_CommsManager_t_LoadModuleJoinSpeech_0046C190(self);
        } else if (String_t_Equals_005FDA80(&key, "ANIM")) {
            cAI_CommsManager_t_LoadModuleAnim_007B1800(self);
        }
    }
    self->numModules++;
    String_t_Dtor_005FDB40(&key);
}

// Loads the comms file: once through to count the sections, then again to read them.
// @fn 0x0042C060 void(ecx)
extern "C" void cAI_CommsManager_t_Initialise_0042C060(cAI_CommsManager_t* self)
{
    self->file = nullptr;
    self->prefixes = nullptr;
    self->numPrefixes = 0;
    self->modules = nullptr;
    self->numModules = 0;
    self->initialised = 1;
    self->file = &g_IniFileHandler_006ECD10;

    String_t path;
    String_t_String_t_005FDE20(&path, (uint8_t*)ReturnArgument_005B6F40((word_t)g_GlobalDataFolder_0075961C));
    String_t_AppendString_005FE050(&path, g_CommsFileName_0075970C);

    if (CIniFileHandler_Open_0053BDE0(self->file, &path, 0)) {
        uint16_t numPrefixes = 0;
        uint16_t numModules = 0;
        String_t section;
        String_t_String_t_005FDDF0(&section, KEY_CAPACITY);
        while (CIniFileHandler_ReadSectionHeader_0053B0A0(self->file, &section)) {
            if (String_t_Equals_005FDA80(&section, "prefix")) {
                numPrefixes++;
            } else if (String_t_Equals_005FDA80(&section, "module")) {
                numModules++;
            }
        }

        if (numPrefixes > 0) {
            self->prefixes = (cAI_CommsPrefix*)NewArray(numPrefixes, sizeof(cAI_CommsPrefix),
                                                        (void*)&cAI_CommsPrefix_cAI_CommsPrefix_00425E80);
        }
        if (numModules > 0) {
            self->modules = (cAI_CommsModule*)NewArray(numModules, sizeof(cAI_CommsModule),
                                                       (void*)&cAI_CommsModule_cAI_CommsModule_00425DB0);
        }

        CIniFileHandler_Rewind_0053AF20(self->file);
        while (CIniFileHandler_ReadSectionHeader_0053B0A0(self->file, &section)) {
            if (String_t_Equals_005FDA80(&section, "prefix")) {
                cAI_CommsManager_t_LoadPrefix_0042BBF0(self);
            } else if (String_t_Equals_005FDA80(&section, "module")) {
                cAI_CommsManager_t_LoadModule_0042BD30(self);
            }
        }
        CIniFileHandler_Close_0053AFA0(self->file);
        String_t_Dtor_005FDB40(&section);
    }
    String_t_Dtor_005FDB40(&path);
}

// ---- cAI_IdentifierManager_t ----
// The messages built here were for a debug print that is gone from the released game.

// Checks that everything was given back. Stays initialised if something was not.
// @fn 0x007B1BB0 void(ecx)
extern "C" void cAI_IdentifierManager_t_Shutdown_007B1BB0(cAI_IdentifierManager_t* self)
{
    if (self->initialised == 0) {
        return;
    }
    for (int32_t i = 0; i < MAX_IDENTIFIERS; i++) {
        if (self->identifierUsed[i] != 0) {
            char message[NAME_SIZE];
            GetIdentifierName_0042C330(i, message);
            AppendString(message, " Identifier is still allocated.");
            return;
        }
    }
    for (int32_t i = 0; i < MAX_SUBPACKS; i++) {
        if (self->subpackUsed[i] != 0) {
            char message[NAME_SIZE] = {0};
            if (self->subpackNames[i] != nullptr) {
                cGEN_String_CopyTo_00569750(self->subpackNames[i], message);
            }
            AppendString(message, " Subpack identifier is still allocated.");
            return;
        }
    }
    for (int32_t i = 0; i < MAX_SEARCHES; i++) {
        if (self->searchUsed[i] != 0) {
            char message[NAME_SIZE] = {0};
            if (self->searchNames[i] != nullptr) {
                cGEN_String_CopyTo_00569750(self->searchNames[i], message);
            }
            AppendString(message, " Search Details identifier is still allocated.");
            return;
        }
    }
    self->initialised = 0;
}

// Gives an identifier back and unlinks the game entity from it.
// @fn 0x007B1E70 void(ecx,s0)
extern "C" void cAI_IdentifierManager_t_FreeIdentifier_007B1E70(cAI_IdentifierManager_t* self, int32_t id)
{
    if (self->identifierUsed[id] == 0) {
        char message[NAME_SIZE];
        GetIdentifierName_0042C330(id, message);
        AppendString(message, " is being free'd, but it is not allocated.");
        return;
    }
    CEntity* entity = self->entities[id];
    self->identifierUsed[id] = 0;
    if (entity != nullptr) {
        entity->aiIdentifier = 0;
    }
    self->entities[id] = nullptr;
    self->aiEntities[id] = nullptr;
}

// Gives a subpack identifier and its name back. One that is not allocated is freed all the same.
// @fn 0x007B2110 void(ecx,s0)
extern "C" void cAI_IdentifierManager_t_FreeSubpack_007B2110(cAI_IdentifierManager_t* self, int32_t subpackId)
{
    if (self->subpackUsed[subpackId] == 0) {
        char message[NAME_SIZE] = {0};
        if (self->subpackNames[subpackId] != nullptr) {
            cGEN_String_CopyTo_00569750(self->subpackNames[subpackId], message);
        }
        AppendString(message, " is being free'd, but it is not allocated.");
    }
    cGEN_String* name = self->subpackNames[subpackId];
    self->subpackUsed[subpackId] = 0;
    cGEN_String_Shutdown_005699F0(name);
    tGEN_SmallUsageMemory_cGEN_String_Free_0042C280(&g_StringPool_0075F728, self->subpackNames[subpackId]);
    self->subpackNames[subpackId] = nullptr;
}

// The same for the identifier of a set of search details.
// @fn 0x007B2270 void(ecx,s0)
extern "C" void cAI_IdentifierManager_t_FreeSearchDetails_007B2270(cAI_IdentifierManager_t* self, int32_t searchId)
{
    if (self->searchUsed[searchId] == 0) {
        char message[NAME_SIZE] = {0};
        if (self->searchNames[searchId] != nullptr) {
            cGEN_String_CopyTo_00569750(self->searchNames[searchId], message);
        }
        AppendString(message, " is being free'd, but it is not allocated.");
    }
    cGEN_String* name = self->searchNames[searchId];
    self->searchUsed[searchId] = 0;
    cGEN_String_Shutdown_005699F0(name);
    tGEN_SmallUsageMemory_cGEN_String_Free_0042C280(&g_StringPool_0075F728, self->searchNames[searchId]);
    self->searchNames[searchId] = nullptr;
}

// ---- cAI_BanterManager_t ----

// Drops the pairs whose time is over and moves the others together.
// @fn 0x0042D570 void(ecx)
extern "C" void cAI_BanterManager_t_UpdatePairs_0042D570(cAI_BanterManager_t* self)
{
    if (self->numPairs == 0) {
        return;
    }
    cGEN_Timer_t timer;
    cGEN_Timer_t_Ctor_00569A90(&timer);
    cAI_BanterPair_t* pairs = Pairs(self);
    for (uint8_t i = 0; i < self->numPairs; i++) {
        if (pairs[i].expireTime == 0 || cGEN_Timer_t_HasPassed_00569AB0(pairs[i].expireTime)) {
            pairs[i].expired = 1;
        }
    }

    uint8_t numKept = 0;
    for (uint8_t i = 0; i < self->numPairs; i++) {
        if (pairs[i].expired == 0) {
            if (numKept != i) {
                pairs[numKept] = pairs[i];
            }
            numKept++;
        }
    }
    for (uint8_t i = numKept; i < self->numPairs; i++) {
        cAI_BanterManager_t_ClearPair_0044B660(self, i);
    }
    self->numPairs = numKept;
    cGEN_Timer_t_Dtor_00569B60(&timer);
}

// The first other hunter who is able to talk, near enough and in a clear line, or null.
// @fn 0x0042DAF0 eax(ecx,s0,s1)
extern "C" AIEntity_t* cAI_BanterManager_t_FindNearbyHunter_0042DAF0(cAI_BanterManager_t* self, AIEntity_t* entity,
                                                                     int32_t rangeType)
{
    (void)self;
    if (entity == nullptr) {
        return nullptr;
    }
    AIEntityManager_t* manager = g_AiEntityManager_006E5FF0;
    if (manager == nullptr) {
        return nullptr;
    }
    const Vec3* position = GetPedPosition(entity);
    if (position == nullptr) {
        return nullptr;
    }

    for (uint8_t i = 0; i < MAX_AI_ENTITIES; i++) {
        if (i >= manager->entryCount) {
            continue;
        }
        AIEntity_t* other = manager->entries[i]->entity;
        if (other == nullptr) {
            continue;
        }
        if (other->id != 0 && IsPlayerIdentifier_0040FAA2(other->id)) {
            continue;
        }
        if (other == entity || other->isIncapacitated != 0 || other->isDead != 0 ||
            AIEntity_t_IsPedFlag800Set_004366B0(other)) {
            continue;
        }
        CPed* ped = (CPed*)cAI_IdentifierManager_t_GetEntity_0042C222(&g_AiIdentifierManager_006E5968, other);
        if (ped == nullptr || (ped->pedFlags & PED_FLAG_10) || (ped->flags308 & PED_FLAGS308_1)) {
            continue;
        }
        const Vec3* otherPosition = AIEntity_t_GetPosition_0041D3F0(other);
        if (otherPosition == nullptr) {
            continue;
        }
        float radiusSq = 0.0f;
        if (rangeType == RANGE_SHORT) {
            radiusSq = g_BanterShortRadiusSq_00686C70;
        } else if (rangeType == RANGE_LONG) {
            radiusSq = g_BanterLongRadiusSq_00686C74;
        }
        if (IsWithinRadiusSq_0042D880(position, otherPosition, radiusSq) && !IsLineBlocked_0042D7A0(entity, other)) {
            return other;
        }
    }
    return nullptr;
}

// Lets the speaker banter with the listener if they have not done so lately and the speaker faces
// the listener. Both directions are remembered; the long wait is for the speaker. Returns 1 if they may.
// @fn 0x007B268C eax(ecx,s0,s1)
extern "C" int32_t cAI_BanterManager_t_TryStartBanter_007B268C(cAI_BanterManager_t* self, AIEntity_t* speaker,
                                                               AIEntity_t* listener)
{
    if (speaker == nullptr) {
        return 0;
    }
    int32_t speakerId = speaker->id;
    if (speakerId == 0 || listener == nullptr) {
        return 0;
    }
    int32_t listenerId = listener->id;
    if (listenerId == 0) {
        return 0;
    }
    if (cAI_BanterManager_t_HavePairBantered_007B2580(self, speakerId, listenerId)) {
        return 0;
    }
    if (!IsFacingEntity_0042D760(speaker, listener)) {
        return 0;
    }
    CAutoPed* speakerPed = g_AiPeds_006E5A70[speakerId];
    if (speakerPed == nullptr) {
        return 0;
    }
    CAutoPed* listenerPed = g_AiPeds_006E5A70[listenerId];
    if (listenerPed == nullptr) {
        return 0;
    }
    if ((((CPedPerception_t*)speakerPed->perception)->bodyFlags & BODY_FLAG_40) &&
        (((CPedPerception_t*)listenerPed->perception)->bodyFlags & BODY_FLAG_40)) {
        return 0;
    }

    cAI_BanterManager_t_AddPair_004CB910(self, speakerId, listenerId, 1);
    uint8_t reverse = cAI_BanterManager_t_FindPair_0042D690(self, listenerId, speakerId);
    if (reverse == MAX_BANTER_PAIRS) {
        cAI_BanterManager_t_AddPair_004CB910(self, listenerId, speakerId, 0);
    } else {
        cAI_BanterManager_t_ExtendPair_0042DA30(self, reverse, 0);
    }
    return 1;
}

// Chooses what an idle hunter says, depending on who is near. Returns 0 if he should say nothing.
// @fn 0x007B2840 eax(ecx,s0,s1)
extern "C" int32_t cAI_BanterManager_t_ChooseIdleComms_007B2840(cAI_BanterManager_t* self, int32_t id, int32_t* purpose)
{
    *purpose = COMMS_IDLE_ALONE;
    AIEntity_t* entity = g_AiEntities_006E5B74[id];
    if (entity == nullptr) {
        return 0;
    }
    const Vec3* position = GetPedPosition(entity);
    if (position == nullptr) {
        return 0;
    }
    if (!cAI_BanterManager_t_IsPositionFree_0042D970(self, position)) {
        return 0;
    }
    AIEntity_t* other = cAI_BanterManager_t_FindNearbyHunter_0042DAF0(self, entity, RANGE_SHORT);
    if (other != nullptr) {
        if (GetWord1C8_004242B3(other) != 0 && IsFacingEntity_0042D760(entity, other)) {
            *purpose = COMMS_IDLE_FACING_HUNTER;
        } else if (cAI_BanterManager_t_TryStartBanter_007B268C(self, entity, other)) {
            *purpose = COMMS_IDLE_BANTER;
        } else {
            *purpose = COMMS_IDLE_HUNTER_NEAR;
        }
    }
    return 1;
}

// ---- cAI_Manager_t: script commands ----

// Makes an entity look at another one, or at nothing in particular if there is no target.
// @fn 0x00494940 eax(ecx,s0,s1)
extern "C" int32_t cAI_Manager_t_ScriptEntityLookAtEntity_00494940(cAI_Manager_t* self, CEntity* entity, CEntity* target)
{
    char name[NAME_SIZE] = {0};
    CopyString(name, entity->name);
    char targetName[NAME_SIZE] = {0};
    if (target != nullptr) {
        CopyString(targetName, target->name);
    }
    return AIEntityManager_t_SetLookAtTarget_0041F620(EntityManager(self), name, targetName);
}

// Copies out the name of a member of a subpack; the index counts from 1.
// @fn 0x007B3590 eax(ecx,s0,s1,s2,s3)
extern "C" int32_t cAI_Manager_t_ScriptGetSubpackEntityName_007B3590(cAI_Manager_t* self, const char* leaderName,
                                                                     const char* subpackName, int32_t index, char* name)
{
    if (IsEmpty(leaderName) || IsEmpty(subpackName)) {
        return SCRIPT_FAILED;
    }
    int32_t count = AIEntityManager_t_GetNumInSubpack_00469DF0(EntityManager(self), leaderName, subpackName);
    // A negative index gets through.
    if (index == 0 || index > count) {
        return SCRIPT_FAILED;
    }
    int32_t id = AIEntityManager_t_GetEntityInSubpack_007ABF70(EntityManager(self), leaderName, subpackName,
                                                               (uint32_t)(index - 1));
    CAutoPed* ped = g_AiPeds_006E5A70[id];
    if (ped == nullptr) {
        return SCRIPT_FAILED;
    }
    CopyString(name, ped->name);
    return SCRIPT_OK;
}

// Sets the node where a hunter idles and the way he looks there. Without a node name there is no
// node; the direction may be null but not zero.
// @fn 0x0042EFB0 eax(ecx,s0,s1,s2)
extern "C" int32_t cAI_Manager_t_ScriptSetHunterHomeNode_0042EFB0(cAI_Manager_t* self, const char* name,
                                                                  const char* nodeName, const float* direction)
{
    if (IsEmpty(name)) {
        return SCRIPT_FAILED;
    }
    GraphNode_t* node = nullptr;
    if (!IsEmpty(nodeName)) {
        node = Graph_FindNodeByName_004171E0(nodeName);
        if (node == nullptr) {
            return SCRIPT_FAILED;
        }
    }
    if (direction != nullptr && direction[0] == 0.0f && direction[1] == 0.0f && direction[2] == 0.0f) {
        return SCRIPT_FAILED;
    }
    return AIEntityManager_t_SetIdleHome_00465980(EntityManager(self), name, node, direction);
}

// Lets the AI hear a sound, given by name, that comes from an entity.
// @fn 0x007B36EC eax(ecx,s0,s1,s2,s3)
extern "C" int32_t cAI_Manager_t_ScriptTriggerSound_007B36EC(cAI_Manager_t* self, const char* soundName, CEntity* entity,
                                                             int32_t unique, int32_t showOnRadar)
{
    (void)self;
    if (IsEmpty(soundName)) {
        return 0;
    }
    if (entity == nullptr) {
        return SCRIPT_FAILED;
    }
    String_t name;
    String_t_String_t_005FDE50(&name, soundName);
    int32_t sound = ParseSoundType_007AF080(&name);
    cAI_SoundManager_t_TriggerSound_007AF940(g_AiSoundManager_006E4B28, sound, entity, unique, showOnRadar);
    String_t_Dtor_005FDB40(&name);
    return SCRIPT_OK;
}

// Gives a subpack a set of search details by name; an unknown name means the default set.
// @fn 0x007B3890 eax(ecx,s0,s1,s2,s3)
extern "C" int32_t cAI_Manager_t_ScriptSetSubpackSearchParams_007B3890(cAI_Manager_t* self, const char* leaderName,
                                                                       const char* subpackName, int32_t which,
                                                                       const char* searchName)
{
    if (IsEmpty(leaderName) || IsEmpty(subpackName)) {
        return SCRIPT_FAILED;
    }
    int32_t searchId = cAI_IdentifierManager_t_FindSearchDetails_007B1A00(&g_AiIdentifierManager_006E5968, searchName);
    if (searchId == MAX_SEARCHES) {
        searchId = SEARCH_DEFAULT;
    }
    return AIEntityManager_t_SetSubpackDistances_007ABC90(EntityManager(self), leaderName, subpackName, which, searchId);
}

// Makes a hunter say something.
// @fn 0x007B39F0 eax(ecx,s0,s1,s2)
extern "C" int32_t cAI_Manager_t_ScriptPlayCommunication_007B39F0(cAI_Manager_t* self, const char* name,
                                                                  const char* actionName, const char* typeName)
{
    if (IsEmpty(name) || IsEmpty(actionName) || IsEmpty(typeName)) {
        return SCRIPT_FAILED;
    }
    int32_t action = ParseCommsAction_007AFF40(actionName);
    int32_t type = ParseCommsType_007B05B0(typeName);
    return AIEntityManager_t_PlaySpeech_004CD5D0(EntityManager(self), name, action, type);
}

// Triggers an event when the player gets spotted, but not again if he was lost for less than 10 seconds.
// @fn 0x007B3FF0 void(ecx)
extern "C" void cAI_Manager_t_UpdateAlertSound_007B3FF0(cAI_Manager_t* self)
{
    int32_t& wasPlayerSpotted = AT(int32_t, self, 0x42C);  // playerSpotted of the last update
    uint32_t& quietUntil = AT(uint32_t, self, 0x430);
    cGEN_Timer_t timer;

    if (self->playerSpotted == 0) {
        if (wasPlayerSpotted != 0) {
            cGEN_Timer_t_Ctor_00569A90(&timer);
            quietUntil = (uint32_t)cGEN_Timer_t_GetTimeFromNow_00569B70(ALERT_SOUND_DELAY);
            cGEN_Timer_t_Dtor_00569B60(&timer);
        }
        return;
    }
    if (wasPlayerSpotted != 0) {
        quietUntil = 0;
        return;
    }
    if (quietUntil != 0) {
        cGEN_Timer_t_Ctor_00569A90(&timer);
        if (!cGEN_Timer_t_HasPassed_00569AB0(quietUntil)) {
            cGEN_Timer_t_Dtor_00569B60(&timer);
            return;
        }
        quietUntil = 0;
        cGEN_Timer_t_Dtor_00569B60(&timer);
    }
    TriggerEntityEvent_005DFCC0(nullptr, EVENT_PLAYER_SPOTTED);
}

// The name of a type of goal, for messages.
// @fn 0x004305F0 void(s0,s1)
extern "C" void GetGoalTypeName_004305F0(uint32_t type, char* name)
{
    switch (type) {
    case 0: CopyString(name, "HuntEnemy"); break;
    case 1: CopyString(name, "Goto"); break;
    case 2: CopyString(name, "Search"); break;
    case 3: CopyString(name, "Follow"); break;
    case 4: CopyString(name, "Guard"); break;
    case 5: CopyString(name, "Patrol"); break;
    case 6: CopyString(name, "Camp"); break;
    case 7: CopyString(name, "Buddy"); break;
    case 8: CopyString(name, "CombatMelee"); break;
    case 9: CopyString(name, "CombatGun"); break;
    case 10: CopyString(name, "CombatGunInRadius"); break;
    case 11: CopyString(name, "MeleeAttackVector"); break;
    case 12: CopyString(name, "ShootVector"); break;
    case 13: CopyString(name, "Orbit"); break;
    case 14: CopyString(name, "Hide"); break;
    case 15: CopyString(name, "CoverSeek"); break;
    case 16: CopyString(name, "Stop"); break;
    case 17: CopyString(name, "Idle"); break;
    case 18: CopyString(name, "NONE"); break;
    default: CopyString(name, "UNKNOWN"); break;
    }
}

// Gives a goal, defined earlier under a name, to a subpack.
// @fn 0x007B4280 eax(ecx,s0,s1,s2)
extern "C" int32_t cAI_Manager_t_ScriptAddGoalForSubpack_007B4280(cAI_Manager_t* self, const char* leaderName,
                                                                  const char* subpackName, const char* goalName)
{
    if (IsEmpty(leaderName) || IsEmpty(subpackName) || IsEmpty(goalName)) {
        return SCRIPT_FAILED;
    }
    cAI_GoalDefinition_t* goal = cAI_Manager_t_FindGoal_007B3E50(self, goalName);
    if (goal == nullptr) {
        return SCRIPT_FAILED;
    }
    return AIEntityManager_t_AddGoalFromDefinition_007ACBC0(EntityManager(self), leaderName, subpackName, goal);
}
