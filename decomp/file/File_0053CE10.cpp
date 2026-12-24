// Paths of the player character's ("Cash") files, and the named parameters of a level's entities.
//
// CInstanceData_t reads a block of parameters into a map from name hash to value;
// CInstanceDataWriter_t writes such a block.
#include "mh2/types.h"
#include "mh2/call.h"
#include "mh2/crt.h"
#include "mh2/classes/CInstanceData_t.h"
#include "mh2/classes/CInstanceDataWriter_t.h"
#include "mh2/classes/String_t.h"

// What a parameter holds.
enum InstanceValueType : int32_t {
    kValueString = 0,
    kValueInt = 1,
    kValueFloat = 2,
    kValueBool = 3,
};

// Node of the parameter map (a std::map keyed by name hash). The head node is the end.
struct InstanceMapNode {
    InstanceMapNode* left;  // of the head node: the first parameter
    InstanceMapNode* parent;
    InstanceMapNode* right;
    uint32_t nameHash;
    int32_t type;  // InstanceValueType
    union {
        const char* text;
        int32_t integer;
        float number;
        uint8_t flag;
    } value;
    uint8_t color;
    uint8_t isHead;
};

// The std::map itself, at 0xC in CInstanceData_t.
struct InstanceMap {
    word_t allocator;
    InstanceMapNode* head;
    int32_t size;
};

// Checked iterator: remembers which map it belongs to.
struct InstanceMapIterator {
    InstanceMap* map;
    InstanceMapNode* node;
};

extern "C" {
extern String_t g_CashModelPath_0075962C;
extern String_t g_CashTexturePath_007596DC;
extern String_t g_CashName3_007596D4;
extern String_t g_TextFileGerman_007595AC;

void* String_t_String_t_005FDA60(String_t* self);
void String_t_Dtor_005FDB40(String_t* self);
void* String_t_AssignString_005FDD40(String_t* self, const String_t* other);
String_t* CStrId_t_SetString_005FDD60(String_t* self, const char* text);
void Mem_Free_00580EF0(void* memory);
uint32_t HashStringUpper_005890A0(const char* text);
int32_t CInstanceDataWriter_t_WriteString_005876D0(CInstanceDataWriter_t* self, const char* text);
void _invalid_parameter_noinfo_00618954();
void StaticDtorPathGAMEGERGXT_00636570();

InstanceMapIterator* MapFind_00586CE0(InstanceMap* self, InstanceMapIterator* result, const uint32_t* nameHash);
// Takes two iterators by value, spelled out here as their words.
void MapEraseRange_00587450(InstanceMap* self, InstanceMapIterator* result,
                            InstanceMap* firstMap, InstanceMapNode* firstNode,
                            InstanceMap* lastMap, InstanceMapNode* lastNode);
}
// @abi 0x005890A0 eax(s0)
// @abi 0x005876D0 eax(ecx,s0)
// @abi 0x00586CE0 eax(ecx,s0,s1)
// @abi 0x00587450 void(ecx,s0,s1,s2,s3,s4)

static inline InstanceMap* ParameterMap(CInstanceData_t* self)
{
    return &AT(InstanceMap, self, 0xC);
}

// Finds a parameter by name; false if there is none. The checks are those of the
// library's checked iterators: comparing with end(), then dereferencing.
static inline bool FindParameter(CInstanceData_t* self, const char* name, const InstanceMapNode*& parameter)
{
    InstanceMap* map = ParameterMap(self);
    uint32_t nameHash = HashStringUpper_005890A0(name);
    InstanceMapIterator storage;
    InstanceMapIterator found = *MapFind_00586CE0(map, &storage, &nameHash);

    const InstanceMapNode* end = map->head;
    if (!found.map || found.map != map) {
        _invalid_parameter_noinfo_00618954();
    }
    if (found.node == end) {
        return false;
    }
    if (!found.map) {
        _invalid_parameter_noinfo_00618954();
    }
    if (found.node == found.map->head) {
        _invalid_parameter_noinfo_00618954();
    }
    parameter = found.node;
    return true;
}

// ---- Cash paths ----

// Frees the three player file strings that own memory.
// @fn 0x0053CE10 void()
extern "C" void Paths_ClearCashNames_0053CE10()
{
    if (g_CashModelPath_0075962C.capacity > 0) {
        String_t_Dtor_005FDB40(&g_CashModelPath_0075962C);
    }
    if (g_CashTexturePath_007596DC.capacity > 0) {
        String_t_Dtor_005FDB40(&g_CashTexturePath_007596DC);
    }
    if (g_CashName3_007596D4.capacity > 0) {
        String_t_Dtor_005FDB40(&g_CashName3_007596D4);
    }
}

// Sets the path of the player's model (.mdl). The string comes by value, so it is destroyed here.
// @fn 0x0053CE70 void(s0:2)
extern "C" void Paths_SetCashModel_0053CE70(String_t path)
{
    String_t_AssignString_005FDD40(&g_CashModelPath_0075962C, &path);
    String_t_Dtor_005FDB40(&path);
}

// Sets the path of the player's textures (.tex).
// @fn 0x0053CEB0 void(s0:2)
extern "C" void Paths_SetCashTexture_0053CEB0(String_t path)
{
    String_t_AssignString_005FDD40(&g_CashTexturePath_007596DC, &path);
    String_t_Dtor_005FDB40(&path);
}

// Sets the name of the player's model, which the two paths above are built from.
// @fn 0x0053CEF0 void(s0:2)
extern "C" void Paths_SetCashName3_0053CEF0(String_t name)
{
    String_t_AssignString_005FDD40(&g_CashName3_007596D4, &name);
    String_t_Dtor_005FDB40(&name);
}

// Creates the empty path string of GAME_GER.GXT at program start.
// @fn 0x006341A0 eax()
extern "C" int32_t StaticInitPathGAMEGERGXT_006341A0()
{
    String_t_String_t_005FDA60(&g_TextFileGerman_007595AC);
    return atexit(StaticDtorPathGAMEGERGXT_00636570);
}

// ---- Reading parameters ----

// Returns the zero-terminated string at the cursor and moves the cursor past it, to the
// next multiple of 4 from the start of the buffer. Null if it runs over the end.
// @fn 0x00586810 eax(ecx)
extern "C" char* CInstanceData_t_ReadString_00586810(CInstanceData_t* self)
{
    // Addresses are compared as unsigned numbers, whatever the size field holds.
    uintptr_t buffer = (uintptr_t)self->buffer;
    uintptr_t end = buffer + self->size;
    char* text = (char*)self->cursor;

    uintptr_t next = (uintptr_t)text;
    do {
        if (next >= end) {
            return nullptr;
        }
    } while (*(const char*)next++ != '\0');

    next = buffer + ((next - buffer + 3) & ~(uintptr_t)3);
    self->cursor = (void*)next;
    return next > end ? nullptr : text;
}

// Reads a yes/no parameter; one of another type reads as false.
// Returns false, leaving `value` alone, if there is no such parameter.
// @fn 0x00586D50 al(ecx,s0,s1)
extern "C" bool CInstanceData_t_GetBool_00586D50(CInstanceData_t* self, const char* name, bool* value)
{
    const InstanceMapNode* parameter;
    if (!FindParameter(self, name, parameter)) {
        return false;
    }
    *value = parameter->type == kValueBool && parameter->value.flag != 0;
    return true;
}

// Reads a float parameter; one of another type reads as -1.
// @fn 0x00586E80 al(ecx,s0,s1)
extern "C" bool CInstanceData_t_GetFloat_00586E80(CInstanceData_t* self, const char* name, float* value)
{
    const InstanceMapNode* parameter;
    if (!FindParameter(self, name, parameter)) {
        return false;
    }
    *value = parameter->type == kValueFloat ? parameter->value.number : -1.0f;
    return true;
}

// Reads a string parameter; one of another type reads as empty.
// @fn 0x00586F20 al(ecx,s0,s1)
extern "C" bool CInstanceData_t_GetString_00586F20(CInstanceData_t* self, const char* name, String_t* value)
{
    const InstanceMapNode* parameter;
    if (!FindParameter(self, name, parameter)) {
        return false;
    }
    CStrId_t_SetString_005FDD60(value, parameter->type == kValueString ? parameter->value.text : "");
    return true;
}

// Destructor: empties the parameter map and frees its head node.
// @fn 0x005875E0 void(ecx)
extern "C" void CInstanceData_t_Dtor_005875E0(CInstanceData_t* self)
{
    InstanceMap* map = ParameterMap(self);
    InstanceMapIterator next;
    MapEraseRange_00587450(map, &next, map, map->head->left, map, map->head);
    Mem_Free_00580EF0(map->head);
    map->head = nullptr;
    map->size = 0;
}

// ---- Writing parameters ----

// Writes a string parameter: name hash, type tag, text. Returns the bytes written.
// @fn 0x00587760 eax(ecx,s0,s1)
extern "C" int32_t CInstanceDataWriter_t_WriteStringParam_00587760(CInstanceDataWriter_t* self, const char* name,
                                                                   const char* value)
{
    uint32_t nameHash = HashStringUpper_005890A0(name);
    *(uint32_t*)*self->cursor = nameHash;
    *self->cursor = (uint8_t*)*self->cursor + 4;

    int32_t written = 4;
    written += CInstanceDataWriter_t_WriteString_005876D0(self, "str");
    written += CInstanceDataWriter_t_WriteString_005876D0(self, value);
    return written;
}
