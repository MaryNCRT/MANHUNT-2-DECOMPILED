// The comms file reader (cAI_CommsManager_t: what hunters say and do when they talk to each
// other), the table of AI identifiers, subpack and search names (cAI_IdentifierManager_t),
// and the memory of recent banter between hunters (cAI_BanterManager_t).
#include "mh2/types.h"
#include "mh2/crt.h"
#include "mh2/math.h"
#include "mh2/classes/AIEntity_t.h"
#include "mh2/classes/CDoor.h"
#include "mh2/classes/CEntity.h"
#include "mh2/classes/CIniFileHandler.h"
#include "mh2/classes/aAI_CommsInstructions.h"
#include "mh2/classes/cAI_BanterManager_t.h"
#include "mh2/classes/cAI_CommsManager_t.h"
#include "mh2/classes/cAI_CommsModule.h"
#include "mh2/classes/cAI_CommsPrefix.h"
#include "mh2/classes/cAI_IdentifierManager_t.h"
#include "mh2/classes/cGEN_String.h"
#include "mh2/classes/cGEN_Timer_t.h"

enum {
    ANIM_NEGATIVE_SEARCH = 0x10,
    ANIM_NONE = 0x22,

    WAIT_TO_FINISH = 0,
    WAIT_NONE = 1,
    WAIT_CONTINUOUS = 2,
    WAIT_UNKNOWN = 3,

    SAY_SERVANT_NAME = 0,
    SAY_AREA_NAME = 1,
    SAY_UNKNOWN = 2,

    SPEECH_NONE = 0x45,

    ID_NONE = 0,
    ID_FIRST_PLAYER = 2,     // players get 2 and 3
    ID_END_PLAYER = 4,
    ID_FIRST_ENTITY = 6,     // everyone else 6 to 0x35
    ID_END_ENTITY = 0x36,

    MAX_SUBPACKS = 0x20,     // also "could not allocate"
    SUBPACK_NOT_FOUND = 0x21,

    SEARCH_DEFAULT = 0,
    MAX_SEARCHES = 9,        // also "not found"
    SEARCH_NONE = 10,

    MAX_BANTER_POSITIONS = 8,
    MAX_BANTER_PAIRS = 0x10,
    BANTER_POSITION_TIME = 5,

    CLASS_HUNTER = 0x1F,     // CEntity::classFlags
    CLASS_DOOR = 0x60001,
};

const int TOKEN_SIZE = 260;
const int NAME_SIZE = 128;

// A place where someone bantered a moment ago.
struct BanterPosition {
    Vec4 position;
    uint32_t expires;        // 0 = free
};

// Two hunters who bantered.
struct BanterPair {
    int32_t firstId;
    int32_t secondId;
    uint32_t expires;
    int32_t expired;
};

extern "C" {
extern cAI_IdentifierManager_t g_AiIdentifierManager_006E5968;

// @abi 0x00580EF0 void(s0)
void Mem_Free_00580EF0(void* memory);

// @abi 0x0053B6F0 void(ecx,s0)
void CIniFileHandler_ReadCString_0053B6F0(CIniFileHandler* self, char* text);
// @abi 0x0053B710 void(ecx,s0,s1)
void CIniFileHandler_ReadCString2_0053B710(CIniFileHandler* self, char* first, char* second);

// @abi 0x007B0790 eax(ecx)
int32_t cAI_CommsManager_t_ReadAction_007B0790(cAI_CommsManager_t* self);
// @abi 0x007B0810 eax(ecx)
int32_t cAI_CommsManager_t_ReadCommsMethod_007B0810(cAI_CommsManager_t* self);
// @abi 0x004C0E40 eax(ecx)
int32_t cAI_CommsManager_t_ReadAiType_004C0E40(cAI_CommsManager_t* self);
// @abi 0x004148E0 eax(ecx)
int32_t cAI_CommsManager_t_ReadCommsType_004148E0(cAI_CommsManager_t* self);
// @abi 0x007B0970 eax(ecx)
int32_t cAI_CommsManager_t_ReadGroupSize_007B0970(cAI_CommsManager_t* self);
// @abi 0x0042AC50 void(ecx)
void cAI_CommsManager_t_FreePrefixes_0042AC50(cAI_CommsManager_t* self);
// @abi 0x0042ACD0 void(ecx)
void cAI_CommsManager_t_FreeModules_0042ACD0(cAI_CommsManager_t* self);
// @abi 0x007B0C60 eax(s0)
int32_t ParseSpeechPurpose_007B0C60(const char* text);

// The linker folded these four setters with same-shaped ones of other classes
// (cAI_Goal_t::SetPath and SetDistance, two of CEScriptManager); here they set module fields.
// Module +58.
// @abi 0x0045EA60 void(ecx,s0)
void cAI_Goal_t_SetPath_0045EA60(cAI_CommsModule* self, word_t action);
// Module +5C.
// @abi 0x005DF340 void(ecx,s0)
void CEScriptManager_SetOnStartExploding_005DF340(cAI_CommsModule* self, word_t aiType);
// Module +60.
// @abi 0x005DF350 void(ecx,s0)
void CEScriptManager_SetOnStartIgniting_005DF350(cAI_CommsModule* self, word_t method);
// Module +64.
// @abi 0x0045EAA0 void(ecx,s0)
void cAI_Goal_t_SetDistance_0045EAA0(cAI_CommsModule* self, word_t commsType);

// @abi 0x00425E10 void(ecx,s0)
void cAI_CommsModule_AddPackSizeFlag_00425E10(cAI_CommsModule* self, uint32_t packSize);
// @abi 0x00425DD0 void(ecx)
void cAI_CommsModule_Dtor_00425DD0(cAI_CommsModule* self);
// @abi 0x00425EA0 void(ecx)
void cAI_CommsPrefix_Dtor_00425EA0(cAI_CommsPrefix* self);

// @abi 0x0041CE20 eax(ecx,s0,s1)
word_t aAI_CommsInstructions_AddAnim_0041CE20(aAI_CommsInstructions* self, word_t purpose, word_t waitMode);
// @abi 0x007AB220 void(ecx,s0)
void aAI_CommsInstructions_AddSayName_007AB220(aAI_CommsInstructions* self, int32_t nameKind);
// @abi 0x007AB270 void(ecx,s0)
void aAI_CommsInstructions_AddPhrase_007AB270(aAI_CommsInstructions* self, int32_t phrase);
// @abi 0x0045B340 void(ecx,s0,s1)
void aAI_CommsInstructions_AddPhraseWithName_0045B340(aAI_CommsInstructions* self, int32_t phrase, int32_t nameKind);

// @abi 0x00569770 eax(ecx,s0)
int32_t cGEN_String_Equals_00569770(cGEN_String* self, const char* text);
// @abi 0x00569750 void(ecx,s0)
void cGEN_String_CopyTo_00569750(cGEN_String* self, char* out);
// @abi 0x00569B90 void(s0,s1)
void CopyLowercase_00569B90(const char* text, char* out);
// @abi 0x0045B400 eax(s0)
cGEN_String* tGEN_SmallUsageMemory_cGEN_String_AllocateString_0045B400(const char* text);

// @abi 0x00569A90 eax(ecx)
void* cGEN_Timer_t_Ctor_00569A90(cGEN_Timer_t* self);
// @abi 0x00569B60 void(ecx)
void cGEN_Timer_t_Dtor_00569B60(cGEN_Timer_t* self);
// @abi 0x00569B70 eax(s0)
word_t cGEN_Timer_t_GetTimeFromNow_00569B70(word_t seconds);

// @abi 0x0042D430 void(ecx,s0:b)
void cAI_BanterManager_t_ClearPosition_0042D430(cAI_BanterManager_t* self, uint8_t index);
}

// ---- cAI_CommsManager_t: reading the prefixes and modules ----

// The file being read.
static inline CIniFileHandler* CommsFile(cAI_CommsManager_t* self)
{
    return AT(CIniFileHandler*, self, 0x4);
}

// The prefix being read: the one after those already complete.
static inline cAI_CommsPrefix* CurrentPrefix(cAI_CommsManager_t* self)
{
    return &self->prefixes[self->numPrefixes];
}

// The module being read.
static inline cAI_CommsModule* CurrentModule(cAI_CommsManager_t* self)
{
    return &self->modules[self->numModules];
}

// ACTION
// @fn 0x0045B2E0 void(ecx)
extern "C" void cAI_CommsManager_t_LoadModuleAction_0045B2E0(cAI_CommsManager_t* self)
{
    int32_t action = cAI_CommsManager_t_ReadAction_007B0790(self);
    cAI_Goal_t_SetPath_0045EA60(CurrentModule(self), action);
}

// The communication method: gesture, speech or radio.
// @fn 0x004687B0 void(ecx)
extern "C" void cAI_CommsManager_t_LoadModuleMethod_004687B0(cAI_CommsManager_t* self)
{
    int32_t method = cAI_CommsManager_t_ReadCommsMethod_007B0810(self);
    CEScriptManager_SetOnStartIgniting_005DF350(CurrentModule(self), method);
}

// AI_TYPE
// @fn 0x007B0BD0 void(ecx)
extern "C" void cAI_CommsManager_t_LoadModuleAiType_007B0BD0(cAI_CommsManager_t* self)
{
    int32_t aiType = cAI_CommsManager_t_ReadAiType_004C0E40(self);
    CEScriptManager_SetOnStartExploding_005DF340(CurrentModule(self), aiType);
}

// COMMS_TYPE
// @fn 0x007B0C20 void(ecx)
extern "C" void cAI_CommsManager_t_LoadModuleCommsType_007B0C20(cAI_CommsManager_t* self)
{
    int32_t commsType = cAI_CommsManager_t_ReadCommsType_004148E0(self);
    cAI_Goal_t_SetDistance_0045EAA0(CurrentModule(self), commsType);
}

// PREFIX: adds a group size whose prefixes may go before this module.
// @fn 0x00448600 void(ecx)
extern "C" void cAI_CommsManager_t_LoadModulePrefix_00448600(cAI_CommsManager_t* self)
{
    int32_t groupSize = cAI_CommsManager_t_ReadGroupSize_007B0970(self);
    cAI_CommsModule_AddPackSizeFlag_00425E10(CurrentModule(self), groupSize);
}

// @fn 0x0042B1B0 eax(s0)
extern "C" int32_t ParseAnimPurpose_0042B1B0(const char* text)
{
    return strcmp(text, "Negative_Search") == 0 ? ANIM_NEGATIVE_SEARCH : ANIM_NONE;
}

// @fn 0x0042EEE0 eax(s0)
extern "C" int32_t ParseAnimWaitMode_0042EEE0(const char* text)
{
    if (strcmp(text, "ToFinish") == 0)
        return WAIT_TO_FINISH;
    if (strcmp(text, "NoWait") == 0)
        return WAIT_NONE;
    return strcmp(text, "Continuous") == 0 ? WAIT_CONTINUOUS : WAIT_UNKNOWN;
}

// @fn 0x007B1470 eax(s0)
extern "C" int32_t ParseGetSpeechPurpose_007B1470(const char* text)
{
    if (strcmp(text, "Say_ServantName") == 0)
        return SAY_SERVANT_NAME;
    return strcmp(text, "Say_AreaName") == 0 ? SAY_AREA_NAME : SAY_UNKNOWN;
}

// @fn 0x007B14D0 void(ecx)
extern "C" void cAI_CommsManager_t_Shutdown_007B14D0(cAI_CommsManager_t* self)
{
    if (self->initialised != 0) {
        cAI_CommsManager_t_FreePrefixes_0042AC50(self);
        cAI_CommsManager_t_FreeModules_0042ACD0(self);
        self->initialised = 0;
    }
}

// The compiler's deleting destructor: flag 2 = an array with its count in the word before it,
// flag 1 = also free the memory.
// @fn 0x0042B7A0 eax(ecx,s0:b)
extern "C" void* cAI_CommsPrefix_VectorDeletingDestructor_0042B7A0(cAI_CommsPrefix* self, uint8_t flags)
{
    if (flags & 2) {
        int32_t* block = (int32_t*)self - 1;
        for (int32_t i = *block - 1; i >= 0; i--)
            cAI_CommsPrefix_Dtor_00425EA0(&self[i]);
        if (flags & 1)
            Mem_Free_00580EF0(block);
        return block;
    }
    cAI_CommsPrefix_Dtor_00425EA0(self);
    if (flags & 1)
        Mem_Free_00580EF0(self);
    return self;
}

// The same for modules.
// @fn 0x0042B810 eax(ecx,s0:b)
extern "C" void* cAI_CommsModule_VectorDeletingDestructor_0042B810(cAI_CommsModule* self, uint8_t flags)
{
    if (flags & 2) {
        int32_t* block = (int32_t*)self - 1;
        for (int32_t i = *block - 1; i >= 0; i--)
            cAI_CommsModule_Dtor_00425DD0(&self[i]);
        if (flags & 1)
            Mem_Free_00580EF0(block);
        return block;
    }
    cAI_CommsModule_Dtor_00425DD0(self);
    if (flags & 1)
        Mem_Free_00580EF0(self);
    return self;
}

// Reads the two words of an ANIM line.
// @fn 0x007B1530 void(ecx,s0,s1)
extern "C" void cAI_CommsManager_t_ReadAnim_007B1530(cAI_CommsManager_t* self, int32_t* purpose, int32_t* waitMode)
{
    char purposeText[TOKEN_SIZE];
    char waitText[TOKEN_SIZE];
    CIniFileHandler_ReadCString2_0053B710(CommsFile(self), purposeText, waitText);
    *purpose = ParseAnimPurpose_0042B1B0(purposeText);
    *waitMode = ParseAnimWaitMode_0042EEE0(waitText);
}

// @fn 0x0043F5C0 eax(ecx)
extern "C" int32_t cAI_CommsManager_t_ReadGetSpeech_0043F5C0(cAI_CommsManager_t* self)
{
    char text[TOKEN_SIZE];
    CIniFileHandler_ReadCString_0053B6F0(CommsFile(self), text);
    return ParseGetSpeechPurpose_007B1470(text);
}

// Reads a speech purpose; those the comms system does not use become SPEECH_NONE.
// @fn 0x0042B950 eax(ecx)
extern "C" int32_t cAI_CommsManager_t_ReadSpeech_0042B950(cAI_CommsManager_t* self)
{
    char text[TOKEN_SIZE];
    CIniFileHandler_ReadCString_0053B6F0(CommsFile(self), text);
    int32_t speech = ParseSpeechPurpose_007B0C60(text);
    switch (speech) {
    case 0x03:  // Start_Investigate
    case 0x05:  // Start_Search
    case 0x07:
    case 0x08:  // Negative_Chase_Result
    case 0x20: case 0x21: case 0x22: case 0x23: case 0x24: case 0x25:
    case 0x34: case 0x35: case 0x36: case 0x37: case 0x38: case 0x39:
    case 0x3B:  // Negative_Chase_Result_Argue
        return SPEECH_NONE;
    default:
        return (uint32_t)speech > 0x44 ? (int32_t)SPEECH_NONE : speech;
    }
}

// Reads the two words of a JOIN_SPEECH line: a phrase and the name to say with it.
// @fn 0x007B1600 void(ecx,s0,s1)
extern "C" void cAI_CommsManager_t_ReadJoinSpeech_007B1600(cAI_CommsManager_t* self, int32_t* speech, int32_t* nameKind)
{
    char speechText[TOKEN_SIZE];
    char nameText[TOKEN_SIZE];
    CIniFileHandler_ReadCString2_0053B710(CommsFile(self), speechText, nameText);
    *speech = ParseSpeechPurpose_007B0C60(speechText);
    *nameKind = ParseGetSpeechPurpose_007B1470(nameText);
}

// ANIM
// @fn 0x007B16C0 void(ecx)
extern "C" void cAI_CommsManager_t_LoadPrefixAnim_007B16C0(cAI_CommsManager_t* self)
{
    int32_t purpose = ANIM_NONE;
    int32_t waitMode = WAIT_UNKNOWN;
    cAI_CommsManager_t_ReadAnim_007B1530(self, &purpose, &waitMode);
    aAI_CommsInstructions_AddAnim_0041CE20(CurrentPrefix(self), purpose, waitMode);
}

// GET_SPEECH
// @fn 0x007B1730 void(ecx)
extern "C" void cAI_CommsManager_t_LoadPrefixGetSpeech_007B1730(cAI_CommsManager_t* self)
{
    int32_t nameKind = cAI_CommsManager_t_ReadGetSpeech_0043F5C0(self);
    aAI_CommsInstructions_AddSayName_007AB220(CurrentPrefix(self), nameKind);
}

// SPEECH
// @fn 0x0044B760 void(ecx)
extern "C" void cAI_CommsManager_t_LoadPrefixSpeech_0044B760(cAI_CommsManager_t* self)
{
    int32_t speech = cAI_CommsManager_t_ReadSpeech_0042B950(self);
    aAI_CommsInstructions_AddPhrase_007AB270(CurrentPrefix(self), speech);
}

// SPEECH
// @fn 0x007B1770 void(ecx)
extern "C" void cAI_CommsManager_t_LoadModuleSpeech_007B1770(cAI_CommsManager_t* self)
{
    int32_t speech = cAI_CommsManager_t_ReadSpeech_0042B950(self);
    aAI_CommsInstructions_AddPhrase_007AB270(CurrentModule(self), speech);
}

// GET_SPEECH
// @fn 0x007B17C0 void(ecx)
extern "C" void cAI_CommsManager_t_LoadModuleGetSpeech_007B17C0(cAI_CommsManager_t* self)
{
    int32_t nameKind = cAI_CommsManager_t_ReadGetSpeech_0043F5C0(self);
    aAI_CommsInstructions_AddSayName_007AB220(CurrentModule(self), nameKind);
}

// JOIN_SPEECH
// @fn 0x0046C190 void(ecx)
extern "C" void cAI_CommsManager_t_LoadModuleJoinSpeech_0046C190(cAI_CommsManager_t* self)
{
    int32_t speech = SPEECH_NONE;
    int32_t nameKind = SAY_UNKNOWN;
    cAI_CommsManager_t_ReadJoinSpeech_007B1600(self, &speech, &nameKind);
    aAI_CommsInstructions_AddPhraseWithName_0045B340(CurrentModule(self), speech, nameKind);
}

// ANIM
// @fn 0x007B1800 void(ecx)
extern "C" void cAI_CommsManager_t_LoadModuleAnim_007B1800(cAI_CommsManager_t* self)
{
    int32_t purpose = ANIM_NONE;
    int32_t waitMode = WAIT_UNKNOWN;
    cAI_CommsManager_t_ReadAnim_007B1530(self, &purpose, &waitMode);
    aAI_CommsInstructions_AddAnim_0041CE20(CurrentModule(self), purpose, waitMode);
}

// ---- cAI_IdentifierManager_t ----

// Marks everything free. The entity and name pointers are left as they are; Reset clears them.
// @fn 0x007B188C eax(ecx)
extern "C" void* cAI_IdentifierManager_t_Construct_007B188C(cAI_IdentifierManager_t* self)
{
    memset(self->identifierUsed, 0, sizeof(self->identifierUsed));
    memset(self->subpackUsed, 0, sizeof(self->subpackUsed));
    memset(self->searchUsed, 0, sizeof(self->searchUsed));
    self->initialised = 0;
    return self;
}

// The game entity of an AI entity; without one, whatever identifier 0 holds.
// @fn 0x0042C222 eax(ecx,s0)
extern "C" CEntity* cAI_IdentifierManager_t_GetEntity_0042C222(cAI_IdentifierManager_t* self, AIEntity_t* aiEntity)
{
    int32_t id = aiEntity != nullptr ? aiEntity->id : (int32_t)ID_NONE;
    return self->entities[id];
}

// The index of the subpack with this name, or SUBPACK_NOT_FOUND.
// @fn 0x007B19A0 eax(ecx,s0)
extern "C" int32_t cAI_IdentifierManager_t_FindSubpack_007B19A0(cAI_IdentifierManager_t* self, const char* name)
{
    for (int32_t i = 0; i < MAX_SUBPACKS; i++) {
        if (self->subpackUsed[i] != 0 && cGEN_String_Equals_00569770(self->subpackNames[i], name) != 0)
            return i;
    }
    return SUBPACK_NOT_FOUND;
}

// @fn 0x00437F80 void(ecx,s0,s1)
extern "C" void cAI_IdentifierManager_t_GetSubpackName_00437F80(cAI_IdentifierManager_t* self, int32_t subpack, char* out)
{
    out[0] = '\0';
    cGEN_String_CopyTo_00569750(self->subpackNames[subpack], out);
}

// The index of the search details with this name (any case), SEARCH_NONE for "none",
// or MAX_SEARCHES when there are none of that name.
// @fn 0x007B1A00 eax(ecx,s0)
extern "C" int32_t cAI_IdentifierManager_t_FindSearchDetails_007B1A00(cAI_IdentifierManager_t* self, const char* name)
{
    char lowerName[NAME_SIZE];
    CopyLowercase_00569B90(name, lowerName);
    if (strcmp(lowerName, "none") == 0)
        return SEARCH_NONE;
    for (int32_t i = 0; i < MAX_SEARCHES; i++) {
        if (self->searchUsed[i] != 0 && cGEN_String_Equals_00569770(self->searchNames[i], lowerName) != 0)
            return i;
    }
    return MAX_SEARCHES;
}

// Clears all tables, unless the manager is already in use.
// @fn 0x007B1AE0 void(ecx)
extern "C" void cAI_IdentifierManager_t_Reset_007B1AE0(cAI_IdentifierManager_t* self)
{
    if (self->initialised != 0)
        return;
    for (int32_t i = 0; i < 65; i++) {
        self->identifierUsed[i] = 0;
        self->entities[i] = nullptr;
        self->aiEntities[i] = nullptr;
    }
    for (int32_t i = 0; i < MAX_SUBPACKS; i++) {
        self->subpackUsed[i] = 0;
        self->subpackNames[i] = nullptr;
    }
    for (int32_t i = 0; i < MAX_SEARCHES; i++) {
        self->searchUsed[i] = 0;
        self->searchNames[i] = nullptr;
    }
}

// Takes the first free identifier from first up to, not including, end; ID_NONE when all are used.
// @fn 0x0042CC60 eax(ecx,s0:w,s1:w)
extern "C" int32_t cAI_IdentifierManager_t_AllocateIdentifier_0042CC60(cAI_IdentifierManager_t* self, uint16_t first, uint16_t end)
{
    for (uint16_t id = first; id < end; id++) {
        if (self->identifierUsed[id] == 0) {
            self->identifierUsed[id] = 1;
            return id;
        }
    }
    return ID_NONE;
}

// @fn 0x007B1B60 void(ecx)
extern "C" void cAI_IdentifierManager_t_Initialise_007B1B60(cAI_IdentifierManager_t* self)
{
    if (self->initialised == 0) {
        cAI_IdentifierManager_t_Reset_007B1AE0(self);
        self->initialised = 1;
    }
}

// Gives a hunter or other AI entity its identifier. When all are taken it gets ID_NONE,
// and is stored there all the same.
// @fn 0x00435A80 eax(ecx,s0,s1)
extern "C" int32_t cAI_IdentifierManager_t_RegisterEntity_00435A80(cAI_IdentifierManager_t* self, CEntity* entity, AIEntity_t* aiEntity)
{
    int32_t id = cAI_IdentifierManager_t_AllocateIdentifier_0042CC60(self, ID_FIRST_ENTITY, ID_END_ENTITY);
    self->aiEntities[id] = aiEntity;
    self->entities[id] = entity;
    entity->aiIdentifier = id;
    return id;
}

// The same for the player.
// @fn 0x00463DF0 eax(ecx,s0,s1)
extern "C" int32_t cAI_IdentifierManager_t_RegisterPlayer_00463DF0(cAI_IdentifierManager_t* self, CEntity* entity, AIEntity_t* aiEntity)
{
    int32_t id = cAI_IdentifierManager_t_AllocateIdentifier_0042CC60(self, ID_FIRST_PLAYER, ID_END_PLAYER);
    self->aiEntities[id] = aiEntity;
    self->entities[id] = entity;
    entity->aiIdentifier = id;
    return id;
}

// Makes a subpack with this name and returns its index, or MAX_SUBPACKS when the name exists.
// Bug in the original: with all subpacks in use the name is still stored, one past the end of
// subpackNames (on searchUsed[0]).
// @fn 0x007B23C0 eax(ecx,s0)
extern "C" int32_t cAI_IdentifierManager_t_AllocateSubpack_007B23C0(cAI_IdentifierManager_t* self, const char* name)
{
    for (int32_t i = 0; i < MAX_SUBPACKS; i++) {
        if (self->subpackUsed[i] != 0 && cGEN_String_Equals_00569770(self->subpackNames[i], name) != 0)
            return MAX_SUBPACKS;
    }

    int32_t subpack = MAX_SUBPACKS;
    for (int32_t i = 0; i < MAX_SUBPACKS; i++) {
        if (self->subpackUsed[i] == 0) {
            self->subpackUsed[i] = 1;
            subpack = i;
            break;
        }
    }
    cGEN_String** names = self->subpackNames;
    names[subpack] = tGEN_SmallUsageMemory_cGEN_String_AllocateString_0045B400(name);
    return subpack;
}

// Who is to blame for a sound: for a door the one who last touched it, and for sound 0x14,
// or 0x15 made by a hunter, the player. Otherwise the source itself.
// @fn 0x0042D302 eax(s0,s1)
extern "C" CEntity* GetSoundSourceEntity_0042D302(int32_t soundType, CEntity* source)
{
    if (source == nullptr)
        return nullptr;

    if (source->classFlags == CLASS_DOOR) {
        // The door keeps an AI identifier here, not a pointer.
        int32_t toucherId = AT(int32_t, source, 0x268);
        if (toucherId != ID_NONE) {
            CEntity* toucher = g_AiIdentifierManager_006E5968.entities[toucherId];
            if (toucher != nullptr)
                return toucher;
        }
    }

    if ((source->classFlags == CLASS_HUNTER && soundType == 0x15) || soundType == 0x14)
        return g_AiIdentifierManager_006E5968.entities[ID_FIRST_PLAYER];
    return source;
}

// Makes search details with this name (any case) and returns their index; "default" always
// has index SEARCH_DEFAULT.
// Bug in the original: with all in use the name is still stored, one past the end of searchNames.
// @fn 0x0042D370 eax(ecx,s0)
extern "C" int32_t cAI_IdentifierManager_t_AllocateSearchDetails_0042D370(cAI_IdentifierManager_t* self, const char* name)
{
    char lowerName[NAME_SIZE];
    CopyLowercase_00569B90(name, lowerName);

    int32_t search = MAX_SEARCHES;
    if (strcmp(lowerName, "default") == 0) {
        search = SEARCH_DEFAULT;
        self->searchUsed[SEARCH_DEFAULT] = 1;
    } else {
        for (int32_t i = SEARCH_DEFAULT + 1; i < MAX_SEARCHES; i++) {
            if (self->searchUsed[i] == 0) {
                self->searchUsed[i] = 1;
                search = i;
                break;
            }
        }
    }
    cGEN_String** names = self->searchNames;
    names[search] = tGEN_SmallUsageMemory_cGEN_String_AllocateString_0045B400(lowerName);
    return search;
}

// ---- cAI_BanterManager_t ----

static inline BanterPosition* BanterPositions(cAI_BanterManager_t* self)
{
    return &AT(BanterPosition, self, 0x4);
}

static inline BanterPair* BanterPairs(cAI_BanterManager_t* self)
{
    return &AT(BanterPair, self, 0xA8);
}

// @fn 0x0042D460 al(ecx)
extern "C" uint8_t cAI_BanterManager_t_FindFreePosition_0042D460(cAI_BanterManager_t* self)
{
    if (self->numPositions != MAX_BANTER_POSITIONS) {
        for (uint8_t i = 0; i < MAX_BANTER_POSITIONS; i++) {
            if (BanterPositions(self)[i].expires == 0)
                return i;
        }
    }
    return MAX_BANTER_POSITIONS;
}

// Remembers for a few seconds that someone bantered here.
// @fn 0x0042D490 void(ecx,s0)
extern "C" void cAI_BanterManager_t_AddPosition_0042D490(cAI_BanterManager_t* self, const Vec4* position)
{
    if (position == nullptr || self->numPositions == MAX_BANTER_POSITIONS)
        return;
    uint8_t index = cAI_BanterManager_t_FindFreePosition_0042D460(self);
    if (index == MAX_BANTER_POSITIONS)
        return;

    cGEN_Timer_t timer;
    cGEN_Timer_t_Ctor_00569A90(&timer);
    uint32_t expires = (uint32_t)cGEN_Timer_t_GetTimeFromNow_00569B70(BANTER_POSITION_TIME);
    BanterPosition* entry = &BanterPositions(self)[index];
    entry->position.x = position->x;
    entry->position.y = position->y;
    entry->position.z = position->z;
    entry->position.w = position->w;
    entry->expires = expires;
    self->numPositions++;
    cGEN_Timer_t_Dtor_00569B60(&timer);
}

// @fn 0x007B24B0 void(ecx,s0:b)
extern "C" void cAI_BanterManager_t_RemovePosition_007B24B0(cAI_BanterManager_t* self, uint8_t index)
{
    cAI_BanterManager_t_ClearPosition_0042D430(self, index);
    self->numPositions--;
}

// @fn 0x0044B660 void(ecx,s0:b)
extern "C" void cAI_BanterManager_t_ClearPair_0044B660(cAI_BanterManager_t* self, uint8_t index)
{
    if (index < MAX_BANTER_PAIRS) {
        BanterPair* pair = &BanterPairs(self)[index];
        pair->firstId = 0;
        pair->secondId = 0;
        pair->expires = 0;
        pair->expired = 0;
    }
}

// The index of the pair with these two identifiers in this order, or MAX_BANTER_PAIRS.
// @fn 0x0042D690 al(ecx,s0,s1)
extern "C" uint8_t cAI_BanterManager_t_FindPair_0042D690(cAI_BanterManager_t* self, int32_t firstId, int32_t secondId)
{
    uint8_t count = self->numPairs;
    for (uint8_t i = 0; i < count; i++) {
        const BanterPair* pair = &BanterPairs(self)[i];
        if (pair->firstId == firstId && pair->secondId == secondId)
            return i;
    }
    return MAX_BANTER_PAIRS;
}
