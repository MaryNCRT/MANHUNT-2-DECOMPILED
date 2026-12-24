// AI controllers, one per squad behaviour, each running up to 16 entity slots:
// the end of ControllerFollow, most of ControllerFollowThrough (run to where the target went,
// then search the nodes around it) and the slot helpers of ControllerGoto.
#include "mh2/call.h"
#include "mh2/math.h"
#include "mh2/types.h"
#include "mh2/classes/AIEntity_t.h"
#include "mh2/classes/AITaskParams_t.h"
#include "mh2/classes/CEntity.h"
#include "mh2/classes/EnvironmentalExecution.h"
#include "mh2/classes/LinkedListNode_t.h"
#include "mh2/classes/LinkedList_t.h"
#include "mh2/classes/aAI_Controller.h"
#include "mh2/classes/aAI_Coordinator.h"
#include "mh2/classes/cAI_ControllerFollow.h"
#include "mh2/classes/cAI_ControllerFollowThrough.h"
#include "mh2/classes/cAI_ControllerGoto.h"
#include "mh2/classes/cGEN_Timer_t.h"

extern "C" {
extern uint8_t vt_cAI_ControllerFollow_0063D5C8[];
extern uint8_t vt_cAI_ControllerFollowThrough_0063D60C[];
extern uint8_t vt_aAI_EntityIDArray_0063D178[];

extern CEntity* g_AiPeds_006E5A70[65];       // by AI id
extern AIEntity_t* g_AiEntities_006E5B74[65];  // by AI id

// Shared by all ControllerFollowThrough instances.
extern int8_t g_FollowThroughInstances_006E7AB0;
extern int8_t g_FollowThroughMembers_006E7AB1;
extern int32_t g_SearchListsBuilt_006E7AB4;
extern int32_t g_LeadSearchGiven_006E7AB8;
extern LinkedList_t g_UnusedSearchNodes_006E7ABC;
extern LinkedList_t g_SecondarySearchNodes_006E7ACC;
extern LinkedList_t g_UsedSearchNodes_006E7ADC;

int32_t Random_00401000();
void Mem_Free_00580EF0(void* memory);
void Vec3_Sub_0060D830(Vec4* out, const float* a, const float* b);
float Vec3_LengthSquared_0060DA30(const Vec4* v);
void* cGEN_Timer_t_Ctor_00569A90(cGEN_Timer_t* self);
uint32_t cGEN_Timer_t_GetTime_00569AA0();
int32_t cGEN_Timer_t_HasPassed_00569AB0(uint32_t timeMs);
void cGEN_Timer_t_Dtor_00569B60(cGEN_Timer_t* self);
void PtrList_t_Clear_00605A80(LinkedList_t* self);
void LinkedList_t_Remove_004EBA80(LinkedList_t* self, LinkedListNode_t* node);
void* cLinkedList_t_Append_007B7970(LinkedList_t* self, void* data);
EnvironmentalExecution* FindInCylinder_00537000(const float* position, bool skipUsed, float a3, float a4);

int32_t AITaskParams_t_GetSubjectId_00427B20(AITaskParams_t* self);
void* AITaskParams_t_GetNode_00427330(AITaskParams_t* self);
int32_t AITaskParams_t_GetReversePath_00427690(AITaskParams_t* self);
void AITaskParams_t_Destroy_00428850(AITaskParams_t* self);
void* DeleteAITaskParams_007AAFF0(AITaskParams_t* params);
void AIEntity_t_SetAlertState_00421130(AIEntity_t* self, int32_t state);

void aAI_Controller_ShutdownAndClear_00448C80(aAI_Controller* self);
void aAI_Controller_Shutdown_0043C620(aAI_Controller* self);
void aAI_Controller_ResetBase_0043C7F0(aAI_Controller* self);
void aAI_Controller_ResetSlotBase_0043B580(aAI_Controller* self, uint8_t slot);
int32_t aAI_Controller_GetSlotStatus_0043B5F0(aAI_Controller* self, uint8_t slot);
int32_t aAI_Controller_GetCurrentStatus_00445890(aAI_Controller* self);
int32_t aAI_Controller_IsSlotIdle_004346A0(aAI_Controller* self);
int32_t aAI_Controller_HandleTaskSucceeded_007C1580(aAI_Controller* self);
int32_t aAI_Controller_HandleTaskFailed_007BEF60(aAI_Controller* self);
void aAI_Controller_ClearCommandQueue_0043BB60(aAI_Controller* self);
void aAI_Controller_ReportEntityEvents_004CC990(aAI_Controller* self, int32_t targetId);
void aAI_Controller_EndSlotCommand_004926C0(aAI_Controller* self, uint8_t slot, word_t status);
int32_t aAI_Controller_GetSignalFlag_0043B500(aAI_Controller* self);
int32_t aAI_Controller_IsSignalSent_0043BCD0(aAI_Controller* self);
void aAI_Controller_SetSignalSent_0043BCC0(aAI_Controller* self, int32_t sent);

void cAI_ControllerFollow_CommandFollow_007BD2D0(cAI_ControllerFollow* self);

void cAI_ControllerFollowThrough_SetState_00445C00(cAI_ControllerFollowThrough* self, uint8_t slot, int32_t state);
void cAI_ControllerFollowThrough_SetSlotGoal_00445C20(cAI_ControllerFollowThrough* self, uint8_t slot, float* goal);
// Same slot layout as ControllerGotoGunfire, whose getter the original shares.
float* cAI_ControllerGotoGunfire_GetSlotGoal_00448B00(cAI_ControllerFollowThrough* self, uint8_t slot);
void cAI_ControllerFollowThrough_BuildSearchNodeLists_00446660(cAI_ControllerFollowThrough* self);
float* cAI_ControllerFollowThrough_FindNearestSearchNode_00446770(cAI_ControllerFollowThrough* self);
void cAI_ControllerFollowThrough_CommandRunToGoal_007BD4B0(cAI_ControllerFollowThrough* self);
void cAI_ControllerFollowThrough_CommandGoToGoal_007BD690(cAI_ControllerFollowThrough* self);
void cAI_ControllerFollowThrough_CommandLeadSearch_007BDCB0(cAI_ControllerFollowThrough* self);
void cAI_ControllerFollowThrough_CommandSearchPoint_00446930(cAI_ControllerFollowThrough* self);
void cAI_ControllerFollowThrough_UpdateEntity_00446DC0(cAI_ControllerFollowThrough* self);
}
// @abi 0x00401000 eax()
// @abi 0x00580EF0 void(s0)
// @abi 0x0060D830 void(s0,s1,s2)
// @abi 0x0060DA30 st0(s0)
// @abi 0x00569A90 eax(ecx)
// @abi 0x00569AA0 eax()
// @abi 0x00569AB0 eax(s0)
// @abi 0x00569B60 void(ecx)
// @abi 0x00605A80 void(ecx)
// @abi 0x004EBA80 void(ecx,s0)
// @abi 0x007B7970 eax(ecx,s0)
// @abi 0x00537000 eax(s0,s1:b,s2,s3)
// @abi 0x00427B20 eax(ecx)
// @abi 0x00427330 eax(ecx)
// @abi 0x00427690 eax(ecx)
// @abi 0x00428850 void(ecx)
// @abi 0x007AAFF0 eax(s0)
// @abi 0x00421130 void(ecx,s0)
// @abi 0x00448C80 void(ecx)
// @abi 0x0043C620 void(ecx)
// @abi 0x0043C7F0 void(ecx)
// @abi 0x0043B580 void(ecx,s0:b)
// @abi 0x0043B5F0 eax(ecx,s0:b)
// @abi 0x00445890 eax(ecx)
// @abi 0x004346A0 eax(ecx)
// @abi 0x007C1580 eax(ecx)
// @abi 0x007BEF60 eax(ecx)
// @abi 0x0043BB60 void(ecx)
// @abi 0x004CC990 void(ecx,s0)
// @abi 0x004926C0 void(ecx,s0:b,s1)
// @abi 0x0043B500 eax(ecx)
// @abi 0x0043BCD0 eax(ecx)
// @abi 0x0043BCC0 void(ecx,s0)
// @abi 0x007BD2D0 void(ecx)
// @abi 0x00445C00 void(ecx,s0:b,s1)
// @abi 0x00445C20 void(ecx,s0:b,s1)
// @abi 0x00448B00 eax(ecx,s0:b)
// @abi 0x00446660 void(ecx)
// @abi 0x00446770 eax(ecx)
// @abi 0x007BD4B0 void(ecx)
// @abi 0x007BD690 void(ecx)
// @abi 0x007BDCB0 void(ecx)
// @abi 0x00446930 void(ecx)
// @abi 0x00446DC0 void(ecx)

enum { kNumSlots = 16, kStatusPending = 1 };

// The data of a list's first node, null for an empty list.
static float* FirstNode(const LinkedList_t& list)
{
    return list.head ? (float*)list.head->data : nullptr;
}

// Squared distance between two positions.
static float DistanceSquared(const float* a, const float* b)
{
    Vec4 difference = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Sub_0060D830(&difference, a, b);
    return Vec3_LengthSquared_0060DA30(&difference);
}

// Where the entity in a slot stands (from its clump's frame), null if there is no such entity.
static const float* SlotEntityPosition(const aAI_Controller* self, uint8_t slot)
{
    CEntity* entity = g_AiPeds_006E5A70[g_AiEntities_006E5B74[self->ids[slot]]->id];
    if (!entity) {
        return nullptr;
    }
    uint8_t* frame = *(uint8_t**)entity->clump;
    return (const float*)(frame + 0x70);
}

// ---------------------------------------------------------------- ControllerFollow

// Destructor: shuts the controller down if it is still running.
// @fn 0x007BD420 void(ecx)
extern "C" void cAI_ControllerFollow_Destructor_007BD420(cAI_ControllerFollow* self)
{
    self->vtable = (void**)vt_cAI_ControllerFollow_0063D5C8;
    if (self->initialised) {
        aAI_Controller_ShutdownAndClear_00448C80(self);
    }
    self->vtable = (void**)vt_aAI_EntityIDArray_0063D178;
}

// Gives the current entity its follow command if it waits for one. Returns 1 if it did.
// @fn 0x007BD450 eax(ecx)
extern "C" int32_t cAI_ControllerFollow_StartIfPending_007BD450(cAI_ControllerFollow* self)
{
    if (aAI_Controller_GetSlotStatus_0043B5F0(self, self->currentSlot) != kStatusPending) {
        return 0;
    }
    cAI_ControllerFollow_CommandFollow_007BD2D0(self);
    return 1;
}

// @fn 0x00445A30 eax(ecx,s0:b)
extern "C" void* cAI_ControllerFollow_ScalarDeletingDestructor_00445A30(cAI_ControllerFollow* self, uint8_t flags)
{
    cAI_ControllerFollow_Destructor_007BD420(self);
    if (flags & 1) {
        Mem_Free_00580EF0(self);
    }
    return self;
}

// Updates the entity in the current slot: the first handler that applies ends it.
// @fn 0x00445A50 void(ecx)
extern "C" void cAI_ControllerFollow_UpdateEntity_00445A50(cAI_ControllerFollow* self)
{
    if (aAI_Controller_IsSlotIdle_004346A0(self)) {
        return;
    }
    if (cAI_ControllerFollow_StartIfPending_007BD450(self)) {
        return;
    }
    if (aAI_Controller_HandleTaskSucceeded_007C1580(self)) {
        return;
    }
    if (aAI_Controller_HandleTaskFailed_007BEF60(self)) {
        return;
    }
    aAI_Controller_GetCurrentStatus_00445890(self);  // result unused
}

// Updates every entity of the controller, then calls virtual 0x24.
// @fn 0x00445A90 void(ecx)
extern "C" void cAI_ControllerFollow_Update_00445A90(cAI_ControllerFollow* self)
{
    if (self->count == 0) {
        return;
    }
    aAI_Controller_ClearCommandQueue_0043BB60(self);
    uint8_t updated = 0;
    for (self->currentSlot = 0; self->currentSlot < kNumSlots; self->currentSlot++) {
        if (self->ids[self->currentSlot] == 0) {
            continue;
        }
        cAI_ControllerFollow_UpdateEntity_00445A50(self);
        aAI_Controller_ReportEntityEvents_004CC990(self, 0);
        updated++;
        if (updated == self->count) {
            break;
        }
    }
    CallThis<void>(VFUNC(self, 0x24), self);
}

// ---------------------------------------------------------------- ControllerFollowThrough

// Takes over the task's target and goal and frees the parameters. A goal at an environmental
// execution becomes the navigation node next to it.
// @fn 0x00445B00 void(ecx,s0,s1)
extern "C" void cAI_ControllerFollowThrough_ReadParams_00445B00(cAI_ControllerFollowThrough* self,
                                                                AITaskParams_t* params, aAI_Coordinator* coordinator)
{
    self->coordinator = coordinator;
    self->targetId = AITaskParams_t_GetSubjectId_00427B20(params);
    self->goalPosition = (float*)AITaskParams_t_GetNode_00427330(params);
    if (self->goalPosition) {
        EnvironmentalExecution* execution = FindInCylinder_00537000(self->goalPosition, false, 10.0f, 2.0f);
        if (execution) {
            self->goalPosition = (float*)execution->navNode;
        }
    }
    self->checkZones = AITaskParams_t_GetReversePath_00427690(params);
    AITaskParams_t_Destroy_00428850(params);
    DeleteAITaskParams_007AAFF0(params);
}

// An entity leaves the controller.
// @fn 0x00445B90 void(ecx,s0:b)
extern "C" void cAI_ControllerFollowThrough_OnEntityRemoved_00445B90(cAI_ControllerFollowThrough* self, uint8_t slot)
{
    AIEntity_t_SetAlertState_00421130(g_AiEntities_006E5B74[self->ids[slot]], 4);
    g_FollowThroughMembers_006E7AB1--;
}

// Sets the defaults, unless the controller is already running.
// @fn 0x00445BC0 void(ecx)
extern "C" void cAI_ControllerFollowThrough_Reset_00445BC0(cAI_ControllerFollowThrough* self)
{
    if (self->initialised) {
        return;
    }
    aAI_Controller_ResetBase_0043C7F0(self);
    self->searchRadius = 35.0f;
    self->targetId = 0;
    self->goalPosition = nullptr;
    self->checkZones = 0;
    AT(int32_t, self, 0x570) = 0;
}

// The entity's command was aborted: back to waiting for one, in state 4.
// @fn 0x00445F00 void(ecx,s0:b)
extern "C" void cAI_ControllerFollowThrough_OnCommandAborted_00445F00(cAI_ControllerFollowThrough* self, uint8_t slot)
{
    cAI_ControllerFollowThrough_SetState_00445C00(self, slot, 4);
    aAI_Controller_EndSlotCommand_004926C0(self, slot, kStatusPending);
}

// Is a node within 7 units of one that was already handed out?
// @fn 0x00446130 eax(s0)
extern "C" int32_t IsNearUsedNode_00446130(const float* node)
{
    LinkedList_t& list = g_UsedSearchNodes_006E7ADC;
    if (list.count == 0 || !node) {
        return 0;
    }
    list.iter = list.head;
    while (list.iter && list.iter->data) {
        if (DistanceSquared(node, (const float*)list.iter->data) <= 49.0f) {
            return 1;
        }
        if (list.iter) {
            list.iter = list.iter->next;
        }
    }
    return 0;
}

// Is the slot's entity within 8 units of the goal?
// @fn 0x004461D0 eax(ecx,s0:b)
extern "C" int32_t cAI_ControllerFollowThrough_IsNearGoal_004461D0(cAI_ControllerFollowThrough* self, uint8_t slot)
{
    const float* position = SlotEntityPosition(self, slot);
    return position && DistanceSquared(position, self->goalPosition) < 64.0f;
}

// Is the slot's entity more than 20 units from the goal?
// @fn 0x00446260 eax(ecx,s0:b)
extern "C" int32_t cAI_ControllerFollowThrough_IsFarFromGoal_00446260(cAI_ControllerFollowThrough* self, uint8_t slot)
{
    const float* position = SlotEntityPosition(self, slot);
    return position && DistanceSquared(position, self->goalPosition) > 400.0f;
}

// Empties the three lists of search nodes; they have to be built again.
// @fn 0x004A7640 void()
extern "C" void ClearSearchNodeLists_004A7640()
{
    g_SearchListsBuilt_006E7AB4 = 0;
    PtrList_t_Clear_00605A80(&g_UnusedSearchNodes_006E7ABC);
    PtrList_t_Clear_00605A80(&g_UsedSearchNodes_006E7ADC);
    PtrList_t_Clear_00605A80(&g_SecondarySearchNodes_006E7ACC);
    g_LeadSearchGiven_006E7AB8 = 0;
}

// Takes the next unused node that is not close to a used one and marks it used.
// The ones skipped on the way go to the secondary list. Null when none is left.
// @fn 0x007BDB83 eax(ecx)
extern "C" float* TakeUnusedSearchNode_007BDB83(cAI_ControllerFollowThrough* /*self*/)
{
    while (g_UnusedSearchNodes_006E7ABC.count > 0) {
        float* node = FirstNode(g_UnusedSearchNodes_006E7ABC);
        LinkedList_t_Remove_004EBA80(&g_UnusedSearchNodes_006E7ABC, g_UnusedSearchNodes_006E7ABC.head);
        if (!IsNearUsedNode_00446130(node)) {
            cLinkedList_t_Append_007B7970(&g_UsedSearchNodes_006E7ADC, node);
            return node;
        }
        cLinkedList_t_Append_007B7970(&g_SecondarySearchNodes_006E7ACC, node);
    }
    return nullptr;
}

// Takes the first or (half of the time) second node of the secondary list and marks it used.
// @fn 0x004132B0 eax()
extern "C" float* TakeSecondaryNode_004132B0()
{
    LinkedList_t& list = g_SecondarySearchNodes_006E7ACC;
    if (list.count == 0) {
        return nullptr;
    }
    if ((Random_00401000() & 1) == 0) {
        // move the first node to the end
        float* first = FirstNode(list);
        LinkedList_t_Remove_004EBA80(&list, list.head);
        cLinkedList_t_Append_007B7970(&list, first);
    }
    float* node = FirstNode(list);
    LinkedList_t_Remove_004EBA80(&list, list.head);
    cLinkedList_t_Append_007B7970(&g_UsedSearchNodes_006E7ADC, node);
    return node;
}

// Rotates the used list by up to three nodes at random and returns its first node, which stays in it.
// @fn 0x004CA1B0 eax()
extern "C" float* TakeUsedNode_004CA1B0()
{
    LinkedList_t& list = g_UsedSearchNodes_006E7ADC;
    if (list.count == 0) {
        return nullptr;
    }
    uint8_t choices = 4;
    while ((uint32_t)Random_00401000() % choices != 0) {
        float* first = FirstNode(list);
        LinkedList_t_Remove_004EBA80(&list, list.head);
        cLinkedList_t_Append_007B7970(&list, first);
        choices--;
    }
    return FirstNode(list);
}

// @fn 0x0043E420 void(ecx)
extern "C" void cAI_ControllerFollowThrough_Shutdown_0043E420(cAI_ControllerFollowThrough* self)
{
    ClearSearchNodeLists_004A7640();
    aAI_Controller_Shutdown_0043C620(self);
    self->initialised = 0;
    g_FollowThroughInstances_006E7AB0--;
}

// The next place to search: a fresh node, a secondary one, a used one, or else the goal itself.
// @fn 0x00446740 eax(ecx)
extern "C" float* cAI_ControllerFollowThrough_ChooseSearchPoint_00446740(cAI_ControllerFollowThrough* self)
{
    float* node = TakeUnusedSearchNode_007BDB83(self);
    if (!node) {
        node = TakeSecondaryNode_004132B0();
    }
    if (!node) {
        node = TakeUsedNode_004CA1B0();
    }
    if (!node) {
        node = self->goalPosition;
    }
    return node;
}

// Destructor: shuts the controller down if it is still running.
// @fn 0x0045D870 void(ecx)
extern "C" void cAI_ControllerFollowThrough_Destructor_0045D870(cAI_ControllerFollowThrough* self)
{
    self->vtable = (void**)vt_cAI_ControllerFollowThrough_0063D60C;
    if (self->initialised) {
        cAI_ControllerFollowThrough_Shutdown_0043E420(self);
    }
    self->vtable = (void**)vt_aAI_EntityIDArray_0063D178;
}

// An entity joins: the first one clears the search lists, each later one makes sure they are built.
// @fn 0x00446880 void(ecx,s0:b)
extern "C" void cAI_ControllerFollowThrough_OnEntityAdded_00446880(cAI_ControllerFollowThrough* self, uint8_t slot)
{
    AIEntity_t_SetAlertState_00421130(g_AiEntities_006E5B74[self->ids[slot]], 1);
    g_FollowThroughMembers_006E7AB1++;
    if (g_FollowThroughMembers_006E7AB1 == 1) {
        ClearSearchNodeLists_004A7640();
    } else {
        cAI_ControllerFollowThrough_BuildSearchNodeLists_00446660(self);
    }
}

// Gives the slot a new place to search; one at an environmental execution becomes the node next to it.
// @fn 0x004468C0 void(ecx,s0:b)
extern "C" void cAI_ControllerFollowThrough_AssignSearchPoint_004468C0(cAI_ControllerFollowThrough* self, uint8_t slot)
{
    float* goal = cAI_ControllerFollowThrough_ChooseSearchPoint_00446740(self);
    if (goal) {
        EnvironmentalExecution* execution = FindInCylinder_00537000(goal, false, 10.0f, 2.0f);
        if (execution) {
            goal = (float*)execution->navNode;
        }
    }
    cAI_ControllerFollowThrough_SetSlotGoal_00445C20(self, slot, goal);
}

// @fn 0x007BDC60 void(ecx,s0:b)
extern "C" void cAI_ControllerFollowThrough_AssignNearestSearchNode_007BDC60(cAI_ControllerFollowThrough* self,
                                                                             uint8_t slot)
{
    float* goal = cAI_ControllerFollowThrough_FindNearestSearchNode_00446770(self);
    cAI_ControllerFollowThrough_SetSlotGoal_00445C20(self, slot, goal);
}

// @fn 0x00446B30 eax(ecx,s0:b)
extern "C" void* cAI_ControllerFollowThrough_ScalarDeletingDestructor_00446B30(cAI_ControllerFollowThrough* self,
                                                                               uint8_t flags)
{
    cAI_ControllerFollowThrough_Destructor_0045D870(self);
    if (flags & 1) {
        Mem_Free_00580EF0(self);
    }
    return self;
}

// Picks a command for the current entity if it waits for one. Returns 0 if it does not.
// Without a goal of its own it runs to the shared goal. The first one after that leads the search;
// the others search too once the lists are built, until then they go to the goal.
// @fn 0x007BDED0 eax(ecx)
extern "C" int32_t cAI_ControllerFollowThrough_StartIfPending_007BDED0(cAI_ControllerFollowThrough* self)
{
    if (aAI_Controller_GetSlotStatus_0043B5F0(self, self->currentSlot) != kStatusPending) {
        return 0;
    }
    if (AT(int32_t, self, 0x570) != 0) {  // holds back all commands (?)
        return 1;
    }
    if (!cAI_ControllerGotoGunfire_GetSlotGoal_00448B00(self, self->currentSlot)) {
        cAI_ControllerFollowThrough_CommandRunToGoal_007BD4B0(self);
    } else if (!g_LeadSearchGiven_006E7AB8) {
        cAI_ControllerFollowThrough_CommandLeadSearch_007BDCB0(self);
    } else if (!g_SearchListsBuilt_006E7AB4) {
        cAI_ControllerFollowThrough_CommandGoToGoal_007BD690(self);
    } else {
        cAI_ControllerFollowThrough_CommandSearchPoint_00446930(self);
    }
    return 1;
}

// Updates every entity of the controller, then calls virtual 0x24.
// @fn 0x00446DF0 void(ecx)
extern "C" void cAI_ControllerFollowThrough_Update_00446DF0(cAI_ControllerFollowThrough* self)
{
    if (self->count == 0) {
        return;
    }
    aAI_Controller_ClearCommandQueue_0043BB60(self);
    uint8_t updated = 0;
    for (self->currentSlot = 0; self->currentSlot < kNumSlots; self->currentSlot++) {
        if (self->ids[self->currentSlot] == 0) {
            continue;
        }
        cAI_ControllerFollowThrough_UpdateEntity_00446DC0(self);
        aAI_Controller_ReportEntityEvents_004CC990(self, self->targetId);
        updated++;
        if (updated == self->count) {
            break;
        }
    }
    CallThis<void>(VFUNC(self, 0x24), self);
}

// ---------------------------------------------------------------- ControllerGoto

// @fn 0x00446E60 void(ecx,s0)
extern "C" void cAI_ControllerGoto_SetAvoidEnemies_00446E60(cAI_ControllerGoto* self, uint32_t avoid)
{
    self->avoidEnemies = avoid;
}

// Sets the direction to face on arrival; null or a zero vector is ignored.
// @fn 0x00446E70 void(ecx,s0)
extern "C" void cAI_ControllerGoto_SetArriveFacing_00446E70(cAI_ControllerGoto* self, const Vec4* facing)
{
    if (!facing || (facing->x == 0.0f && facing->y == 0.0f && facing->z == 0.0f)) {
        return;
    }
    self->arriveFacing.x = facing->x;
    self->arriveFacing.y = facing->y;
    self->arriveFacing.z = facing->z;
    AT(float, self, 0x6C4) = facing->w;
    self->hasArriveFacing = 1;
}

// Tells the coordinator about the current entity (its virtual 0x30), once, if a signal was asked for.
// @fn 0x00446F30 void(ecx)
extern "C" void cAI_ControllerGoto_TrySignalCoordinator_00446F30(cAI_ControllerGoto* self)
{
    if (!aAI_Controller_GetSignalFlag_0043B500(self) || aAI_Controller_IsSignalSent_0043BCD0(self)) {
        return;
    }
    CallThis<void>(VFUNC(self->coordinator, 0x30), self->coordinator, self->ids[self->currentSlot]);
    aAI_Controller_SetSignalSent_0043BCC0(self, 1);
}

// @fn 0x00446F70 void(ecx,s0:b)
extern "C" void cAI_ControllerGoto_ResetSlot_00446F70(cAI_ControllerGoto* self, uint8_t slot)
{
    AIGotoSlot_t& record = self->gotoSlots[slot];
    record.state = 4;
    record.arriveTimer = 0;
    record.retryTimer = 0;
    record.targetEntityId = 0;
    record.finished = 0;
    record.staggerTimer = 0;
    aAI_Controller_ResetSlotBase_0043B580(self, slot);
}

// @fn 0x00446FD0 void(ecx,s0:b,s1)
extern "C" void cAI_ControllerGoto_SetState_00446FD0(cAI_ControllerGoto* self, uint8_t slot, int32_t state)
{
    self->gotoSlots[slot].state = state;
}

// @fn 0x00446FF0 eax(ecx,s0:b)
extern "C" int32_t cAI_ControllerGoto_GetState_00446FF0(cAI_ControllerGoto* self, uint8_t slot)
{
    return self->gotoSlots[slot].state;
}

// @fn 0x00447010 void(ecx,s0:b)
extern "C" void cAI_ControllerGoto_ClearArriveTimer_00447010(cAI_ControllerGoto* self, uint8_t slot)
{
    self->gotoSlots[slot].arriveTimer = 0;
}

// @fn 0x00447030 void(ecx,s0:b)
extern "C" void cAI_ControllerGoto_ClearRetryTimer_00447030(cAI_ControllerGoto* self, uint8_t slot)
{
    self->gotoSlots[slot].retryTimer = 0;
}

// @fn 0x00447050 void(ecx,s0:b,s1)
extern "C" void cAI_ControllerGoto_SetTargetEntityId_00447050(cAI_ControllerGoto* self, uint8_t slot, int32_t entityId)
{
    self->gotoSlots[slot].targetEntityId = entityId;
}

// @fn 0x00447070 eax(ecx,s0:b)
extern "C" int32_t cAI_ControllerGoto_GetTargetEntityId_00447070(cAI_ControllerGoto* self, uint8_t slot)
{
    return self->gotoSlots[slot].targetEntityId;
}

// @fn 0x00447090 void(ecx,s0:b,s1)
extern "C" void cAI_ControllerGoto_SetSlotFinished_00447090(cAI_ControllerGoto* self, uint8_t slot, uint32_t finished)
{
    self->gotoSlots[slot].finished = finished;
}

// @fn 0x004470B0 eax(ecx,s0:b)
extern "C" uint32_t cAI_ControllerGoto_IsSlotFinished_004470B0(cAI_ControllerGoto* self, uint8_t slot)
{
    return self->gotoSlots[slot].finished;
}

// Makes the slot wait 200 to 1499 ms, so that a group does not set off all at once.
// @fn 0x007BE250 void(ecx,s0:b)
extern "C" void cAI_ControllerGoto_StartStaggerTimer_007BE250(cAI_ControllerGoto* self, uint8_t slot)
{
    uint32_t delayMs = (uint32_t)Random_00401000() % 1300 + 200;
    cGEN_Timer_t timer;
    cGEN_Timer_t_Ctor_00569A90(&timer);
    self->gotoSlots[slot].staggerTimer = cGEN_Timer_t_GetTime_00569AA0() + delayMs;
    cGEN_Timer_t_Dtor_00569B60(&timer);
}

// Returns 1, once, when the slot's stagger time is over.
// @fn 0x00466090 eax(ecx,s0:b)
extern "C" int32_t cAI_ControllerGoto_ConsumeStaggerTimer_00466090(cAI_ControllerGoto* self, uint8_t slot)
{
    uint32_t endTime = self->gotoSlots[slot].staggerTimer;
    if (endTime == 0) {
        return 0;
    }
    cGEN_Timer_t timer;
    cGEN_Timer_t_Ctor_00569A90(&timer);
    if (!cGEN_Timer_t_HasPassed_00569AB0(endTime)) {
        cGEN_Timer_t_Dtor_00569B60(&timer);
        return 0;
    }
    self->gotoSlots[slot].staggerTimer = 0;
    cGEN_Timer_t_Dtor_00569B60(&timer);
    return 1;
}

// @fn 0x004471A0 void(ecx,s0:b)
extern "C" void cAI_ControllerGoto_ClearStaggerTimer_004471A0(cAI_ControllerGoto* self, uint8_t slot)
{
    self->gotoSlots[slot].staggerTimer = 0;
}
