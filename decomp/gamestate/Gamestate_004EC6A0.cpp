// Writing the state of every entity of the level into a save buffer.
#include "mh2/types.h"
#include "mh2/call.h"
#include "mh2/classes/CEntity.h"
#include "mh2/classes/CPed.h"
#include "mh2/classes/LinkedListNode_t.h"

constexpr uint32_t kClassHunter = 0x1F;
constexpr uint32_t kPedFlagStartsDead = 0x200000;  // (?) such a ped is saved even without health

// MSVC 2005 std::vector and its checked iterator.
template <class T> struct StdVector {
    void* allocator;
    T* first;
    T* last;
    T* end;
};
template <class T> struct StdVectorIterator {
    StdVector<T>* container;
    T* position;
};

extern "C" {
extern CEntity** g_EntityInstances_00757520;
extern uint32_t g_NumEntityInstances_00757524;
extern int32_t g_InstFileLoaded_00757584;
extern LinkedListNode_t* g_PedList_00758838;

void _invalid_parameter_noinfo_00618954();
// @abi 0x004ACA20 void(ecx,s0)
void VectorPushBack4_004ACA20(StdVector<CPed*>* self, CPed* const* value);
// @abi 0x007D0540 eax(ecx,s0,s1,s2,s3)
StdVectorIterator<CPed*>* VectorInsert4_007D0540(StdVector<CPed*>* self, StdVectorIterator<CPed*>* result,
                                                 StdVector<CPed*>* container, CPed** position, CPed* const* value);
// Writes one record at *cursor and its size into (*sizes)[index]. Without `entity` it takes the
// entity from the instance table; `written`, `start` and `saved` only return what it worked on.
// @abi 0x004E9E40 void(s0,s1,s2,s3,s4,s5,s6,s7)
void SaveEntityState_004E9E40(int32_t index, int32_t* written, uint8_t** start, uint8_t** cursor, CEntity** saved,
                              int32_t** sizes, int32_t* writeNull, CEntity* entity);
// @abi 0x00580EF0 void(s0)
void Mem_Free_00580EF0(void* memory);
}

// Saves all entities: the number of records, the size of each, then the records themselves. The
// records are the instance table followed by the flagged peds that are no longer in that table.
// @fn 0x004EC6A0 void(s0)
extern "C" void SaveEntityStates_004EC6A0(int32_t* buffer)
{
    StdVector<CPed*> tablePeds;
    tablePeds.first = nullptr;
    tablePeds.last = nullptr;
    tablePeds.end = nullptr;
    for (uint32_t i = 0; i < g_NumEntityInstances_00757524; i++) {
        CPed* ped = (CPed*)g_EntityInstances_00757520[i];
        if (ped && (ped->classFlags & kClassHunter) == kClassHunter && (ped->pedFlags & kPedFlagStartsDead)) {
            VectorPushBack4_004ACA20(&tablePeds, &ped);
        }
    }

    StdVector<CPed*> extraPeds;
    extraPeds.first = nullptr;
    extraPeds.last = nullptr;
    extraPeds.end = nullptr;
    for (LinkedListNode_t* node = g_PedList_00758838; node; node = node->next) {
        CPed* ped = (CPed*)node->data;
        if (!(ped->pedFlags & kPedFlagStartsDead)) {
            continue;
        }

        // An inlined std::find; each of its three iterators is checked.
        for (int32_t check = 0; check < 3; check++) {
            if (tablePeds.first > tablePeds.last) {
                _invalid_parameter_noinfo_00618954();
            }
        }
        CPed** found = tablePeds.first;
        while (found != tablePeds.last && *found != ped) {
            found++;
        }
        if (found != tablePeds.last) {
            continue;
        }

        // An inlined push_back.
        if (extraPeds.first &&
            (uint32_t)(extraPeds.last - extraPeds.first) < (uint32_t)(extraPeds.end - extraPeds.first)) {
            *extraPeds.last = ped;
            extraPeds.last++;
        } else {
            CPed** position = extraPeds.last;
            if (extraPeds.first > position) {
                _invalid_parameter_noinfo_00618954();
            }
            StdVectorIterator<CPed*> inserted;
            VectorInsert4_007D0540(&extraPeds, &inserted, &extraPeds, position, &ped);
        }
    }

    int32_t numExtra = extraPeds.first ? (int32_t)(extraPeds.last - extraPeds.first) : 0;
    int32_t count = (int32_t)g_NumEntityInstances_00757524 + numExtra;
    g_InstFileLoaded_00757584 = 0;
    buffer[0] = count;
    int32_t* sizes = buffer + 1;
    uint8_t* cursor = (uint8_t*)(sizes + count);
    int32_t writeNull = 0;
    int32_t written;
    uint8_t* start;
    CEntity* saved;
    for (int32_t i = 0; i < count; i++) {
        int32_t numInstances = (int32_t)g_NumEntityInstances_00757524;
        CEntity* entity = nullptr;
        if (i >= numInstances) {
            uint32_t extra = (uint32_t)(i - numInstances);
            if (!extraPeds.first || extra >= (uint32_t)(extraPeds.last - extraPeds.first)) {
                _invalid_parameter_noinfo_00618954();  // checked vector access
            }
            entity = (CEntity*)extraPeds.first[extra];
        }
        SaveEntityState_004E9E40(i, &written, &start, &cursor, &saved, &sizes, &writeNull, entity);
    }

    if (extraPeds.first) {
        Mem_Free_00580EF0(extraPeds.first);
    }
    if (tablePeds.first) {
        Mem_Free_00580EF0(tablePeds.first);
    }
}
