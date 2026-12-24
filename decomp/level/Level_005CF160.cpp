// Puts the entities of the freshly loaded world in their level sectors.
#include "mh2/types.h"
#include "mh2/classes/CEntity.h"
#include "mh2/classes/PtrListNode_t.h"

enum {
    kEntityGridExcluded = 0x800,  // set by CEntity_SetGridExcluded; clearing it updates sector and grid
};

extern "C" {
// Two entity lists, each with a global iterator holding the node to visit next.
extern PtrListNode_t* g_EntityListHead_00757628;
extern PtrListNode_t* g_EntityListIter_00757630;
extern PtrListNode_t* g_WorldEntityList_007575F0;
extern PtrListNode_t* g_NextSoundEntity_007575F8;

StreamedLevelSector* CEntity_FindSector_004E34D0(CEntity* self);
void CEntity_SetSector_004E2260(CEntity* self, StreamedLevelSector* sector);
}
// @abi 0x004E34D0 eax(ecx)
// @abi 0x004E2260 void(ecx,s0)

// Returns the entity at the iterator and steps the iterator; null at the end.
static CEntity* NextEntity(PtrListNode_t*& iterator)
{
    PtrListNode_t* node = iterator;
    if (node == nullptr) {
        return nullptr;
    }
    CEntity* entity = (CEntity*)node->data;
    iterator = node->next;
    return entity;
}

static void AssignListSectors(PtrListNode_t* head, PtrListNode_t*& iterator)
{
    iterator = head;
    while (CEntity* entity = NextEntity(iterator)) {
        if (entity->flags & kEntityGridExcluded) {
            continue;
        }
        // The search runs even for an entity without a clump, whose result is not used.
        StreamedLevelSector* sector = CEntity_FindSector_004E34D0(entity);
        if (entity->clump != nullptr && sector != nullptr) {
            CEntity_SetSector_004E2260(entity, sector);
        }
    }
}

// Finds and sets the sector of the entities in both lists (grid-excluded ones are skipped), once the world is loaded.
// @fn 0x005CF160 void()
extern "C" void AssignEntitySectors_005CF160()
{
    AssignListSectors(g_EntityListHead_00757628, g_EntityListIter_00757630);
    AssignListSectors(g_WorldEntityList_007575F0, g_NextSoundEntity_007575F8);
}
