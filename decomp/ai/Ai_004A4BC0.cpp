// AI senses (AiSenses_t with its vision and hearing), the melee traits that choose a hunter's next
// attack, and the start of the blind combat acts.
#include "mh2/call.h"
#include "mh2/math.h"
#include "mh2/types.h"
#include "mh2/classes/AITaskParams_t.h"
#include "mh2/classes/AiHearing_t.h"
#include "mh2/classes/AiKnownTarget_t.h"
#include "mh2/classes/AiSenses_t.h"
#include "mh2/classes/AiVisionRecord_t.h"
#include "mh2/classes/AiVision_t.h"
#include "mh2/classes/CCombatRepeats.h"
#include "mh2/classes/CMeleeTraits.h"
#include "mh2/classes/CNavPoint.h"
#include "mh2/classes/CPedActBlindGunCombat.h"
#include "mh2/classes/CPedActBlindMeleeCombat.h"
#include "mh2/classes/CPedActController.h"
#include "mh2/classes/CPedMotion.h"
#include "mh2/classes/String_t.h"
#include "mh2/classes/cGEN_Timer_t.h"

enum {
    LEVEL_NONE = 9,  // nothing seen or heard
    MAX_VISION_RECORDS = 32,
    MIN_VISION_GROUPS = 4,

    NUM_ATTACK_WEIGHTS = 4,
    NUM_STANCE_WEIGHTS = 4,
    NUM_DEFENSIVE_WEIGHTS = 7,
    NUM_ATTACK_ROWS = 12,

    // Columns of an attack weight row
    WEIGHT_QUICK = 1,
    WEIGHT_HARD = 2,
    WEIGHT_GRAPPLE = 3,
};

extern "C" {
extern uint8_t vt_CCombatRepeats_0063DD14[];
extern uint8_t vt_CMeleeTraits_0063DD1C[];
extern uint8_t vt_CPedAct_0063E1F8[];
extern uint8_t vt_CNavPoint_0063E214[];

extern uint8_t g_AiIdentifierManager_006E5968[];
extern uint32_t g_AiFrameCounter_0075F71C;
extern CMeleeTraits g_MeleeTraits_006E7B80[33];

// @abi 0x00427F30 eax(ecx)
int32_t AITaskParams_t_GetSenseKind_00427F30(AITaskParams_t* self);
// @abi 0x00427A00 eax(ecx)
int32_t AITaskParams_t_GetContactLevel_00427A00(AITaskParams_t* self);
// @abi 0x00427B20 eax(ecx)
int32_t AITaskParams_t_GetSubjectId_00427B20(AITaskParams_t* self);
// @abi 0x0046CBC0 eax(ecx,s0,s1,s2,s3,s4)
int32_t AiKnownTarget_t_IsEvidenceBetter_0046CBC0(AiKnownTarget_t* self, int32_t kind, int32_t level, int32_t otherKind,
                                                  int32_t otherLevel, int32_t sourceId);

// @abi 0x0046B950 void(ecx,s0,s1)
void AiHearing_t_Update_0046B950(AiHearing_t* self, word_t a1, word_t a2);
// @abi 0x0046AC40 void(ecx)
void AiHearing_t_ClearHeardSound_0046AC40(AiHearing_t* self);
// @abi 0x0041F280 void(ecx,s0)
void AiHearing_t_Init_0041F280(AiHearing_t* self, void* entity);
// @abi 0x0041C300 eax()
AiHearing_t* CreateAIHearing_0041C300();
// @abi 0x0046A3A0 void(s0)
void DeleteAIGoalData_0046A3A0(void* object);

// @abi 0x0046D4B0 eax(ecx,s0,s1,s2)
int32_t AiVision_t_TestVisibility_0046D4B0(AiVision_t* self, int32_t entityId, float range, int32_t* level);
// @abi 0x0046D6D0 void(ecx,s0:b)
void AiVision_t_ClearRecordPosition_0046D6D0(AiVision_t* self, uint8_t index);
// @abi 0x0046DB00 void(ecx,s0:b)
void AiVision_t_ClearRecord_0046DB00(AiVision_t* self, uint8_t index);
// @abi 0x007CC980 void(ecx)
void AiVision_t_SyncTargetList_007CC980(AiVision_t* self);
// @abi 0x0046DE30 eax(ecx,s0)
int32_t AiVision_t_TestCurrentTarget_0046DE30(AiVision_t* self, int32_t a1);
// @abi 0x007CC650 void(ecx)
void AiVision_t_ReportVisible_007CC650(AiVision_t* self);
// @abi 0x007CC7D0 void(ecx,s0)
void AiVision_t_UpdateScheduler_007CC7D0(AiVision_t* self, int32_t a1);
// @abi 0x0046D2D0 void(ecx)
void AiSenses_t_CreateVision_0046D2D0(AiSenses_t* self);
// @abi 0x0046D3B0 void(ecx)
void AiSenses_t_Shutdown_0046D3B0(AiSenses_t* self);

// @abi 0x0042C222 eax(ecx,s0)
void* cAI_IdentifierManager_t_GetEntity_0042C222(void* self, void* aiEntity);

int32_t Random_00401000();
// @abi 0x0057DC70 st0(s0,s1)
float RandomFloatInRange_0057DC70(float low, float high);

void* cGEN_Timer_t_Ctor_00569A90(cGEN_Timer_t* self);
int32_t cGEN_Timer_t_HasPassed_00569AB0(uint32_t timeMs);
void cGEN_Timer_t_Dtor_00569B60(cGEN_Timer_t* self);
word_t cGEN_Timer_t_GetTimeFromNow_00569B70(word_t delay);

// @abi 0x005FDB40 void(ecx)
void String_t_Dtor_005FDB40(String_t* self);
String_t* CStrId_t_SetString_005FDD60(String_t* self, const char* text);
word_t Mem_Alloc_00580ED0(word_t size);
void Mem_Free_00580EF0(void* memory);

// @abi 0x0046FCD0 void(s0)
void CMeleeTraits_InitNothing_0046FCD0(int32_t index);
// @abi 0x0046E980 void(ecx,s0,s1,s2,s3,s4,s5,s6)
void CMeleeTraits_SetAttackWeights_0046E980(CMeleeTraits* self, int32_t lastAction, float weight0, float quick, float hard,
                                            float unused4, float grapple, float unused6);
void CMeleeTraits_SetDefensiveWeights_0046EBC0(CMeleeTraits* self, float a1, float a2, float a3, float a4, float a5);

// @abi 0x00474410 void(ecx)
void CPedActController_Dtor_00474410(CPedActController* self);
// @abi 0x00474C10 eax(ecx,s0)
CPedActBlindMeleeCombat* CPedActBlindMeleeCombat_Ctor_00474C10(CPedActBlindMeleeCombat* self, CAutoPed* ped);
// @abi 0x00474CB0 eax(ecx,s0)
CPedActBlindGunCombat* CPedActBlindGunCombat_Ctor_00474CB0(CPedActBlindGunCombat* self, CAutoPed* ped);

void AiSenses_t_ClearActive_004265E6(void* self);
void AiSenses_t_ResetFields_0046D360(AiSenses_t* self);
void AiSenses_t_CreateHearing_007CC550(AiSenses_t* self);
void AiVision_t_UpdateBlindTimer_007CC590(AiVision_t* self);
void AiVision_t_UpdateGroupCount_0046D700(AiVision_t* self);
int32_t AiVision_t_Update_007CCCA0(AiVision_t* self, int32_t a1);
void CMeleeTraits_ScaleWeightsForRepeatsA_0046E600(CMeleeTraits* self, float* weights, int32_t lastAction);
void CMeleeTraits_ScaleWeightsForRepeatsB_0046E680(CMeleeTraits* self, float* weights, int32_t lastAction);
void CMeleeTraits_ScaleWeightsForRepeatsD_0046E730(CMeleeTraits* self, float* weights, int32_t lastAction);
void CMeleeTraits_ApplyRepeatScaling_00473C90(CMeleeTraits* self, float* weights, int32_t lastAction, int32_t noQuick,
                                              int32_t noHard, int32_t unused);
uint32_t CMeleeTraits_PickWeighted4_0046E570(const float* weights);
}

static AiVisionRecord_t* VisionRecords(AiVision_t* self)
{
    return (AiVisionRecord_t*)self->records;
}

// The repeat counters are a CCombatRepeats embedded at +4.
static CCombatRepeats* Repeats(CMeleeTraits* self)
{
    return &AT(CCombatRepeats, self, 0x4);
}

// ---- Known targets ----

// Whether a report beats the evidence that is already waiting to be taken in.
// @fn 0x004A4BC0 eax(ecx,s0)
extern "C" int32_t AiKnownTarget_t_IsReportBetterThanIncoming_004A4BC0(AiKnownTarget_t* self, AITaskParams_t* report)
{
    if (!self->hasIncomingEvidence) {
        return 1;
    }
    int32_t kind = AITaskParams_t_GetSenseKind_00427F30(report);
    int32_t level = AITaskParams_t_GetContactLevel_00427A00(report);
    int32_t subjectId = AITaskParams_t_GetSubjectId_00427B20(report);
    return AiKnownTarget_t_IsEvidenceBetter_0046CBC0(self, kind, level, self->incomingKind, self->incomingLevel, subjectId);
}

// ---- Senses ----

// Updates vision, then hearing. Returns what the vision update returned.
// @fn 0x007CC4E0 eax(ecx,s0,s1)
extern "C" int32_t AiSenses_t_Update_007CC4E0(AiSenses_t* self, int32_t a1, word_t a2)
{
    int32_t result = 0;
    if (self->vision) {
        result = AiVision_t_Update_007CCCA0(self->vision, a1);
    }
    if (self->hearing) {
        AiHearing_t_Update_0046B950(self->hearing, a1, a2);
    }
    return result;
}

// Switches sight on or off; switching it off forgets everything that was seen.
// @fn 0x0046D210 void(ecx,s0)
extern "C" void AiSenses_t_SetVisionEnabled_0046D210(AiSenses_t* self, int32_t enabled)
{
    AiVision_t* vision = self->vision;
    if (!vision || enabled == vision->enabled) {
        return;
    }
    vision->enabled = enabled;
    if (enabled) {
        return;
    }
    for (uint8_t i = 0; i < vision->targetCount; i++) {
        VisionRecords(vision)[i].level = LEVEL_NONE;
        AiVision_t_ClearRecordPosition_0046D6D0(vision, i);
    }
}

// Switches hearing on or off; switching it off forgets the heard sound.
// @fn 0x0046D220 void(ecx,s0)
extern "C" void AiSenses_t_SetHearingEnabled_0046D220(AiSenses_t* self, int32_t enabled)
{
    AiHearing_t* hearing = self->hearing;
    if (!hearing || enabled == hearing->enabled) {
        return;
    }
    hearing->enabled = enabled;
    if (!enabled) {
        AiHearing_t_ClearHeardSound_0046AC40(hearing);
    }
}

// Whether the entity can be seen within the range; how well goes to *level.
// @fn 0x0046D290 eax(ecx,s0,s1,s2)
extern "C" int32_t AiSenses_t_CheckVisibility_0046D290(AiSenses_t* self, int32_t entityId, float range, int32_t* level)
{
    if (!self->vision) {
        return 0;
    }
    return AiVision_t_TestVisibility_0046D4B0(self->vision, entityId, range, level);
}

// @fn 0x007CC550 void(ecx)
extern "C" void AiSenses_t_CreateHearing_007CC550(AiSenses_t* self)
{
    self->hearing = CreateAIHearing_0041C300();
    AiHearing_t_Init_0041F280(self->hearing, self->entity);
}

// Shuts down and frees hearing and vision.
// @fn 0x0043E510 void(ecx)
extern "C" void AiSenses_t_DestroyChildren_0043E510(AiSenses_t* self)
{
    if (self->hearing) {
        AiSenses_t_ClearActive_004265E6(self->hearing);
        DeleteAIGoalData_0046A3A0(self->hearing);
        self->hearing = nullptr;
    }
    if (self->vision) {
        AiSenses_t_ClearActive_004265E6(self->vision);
        DeleteAIGoalData_0046A3A0(self->vision);
        self->vision = nullptr;
    }
}

// @fn 0x0046D360 void(ecx)
extern "C" void AiSenses_t_ResetFields_0046D360(AiSenses_t* self)
{
    if (!self->active) {
        self->entity = nullptr;
        self->vision = nullptr;
        self->hearing = nullptr;
    }
}

// @fn 0x00466970 void(ecx,s0)
extern "C" void AiSenses_t_Init_00466970(AiSenses_t* self, void* entity)
{
    AiSenses_t_ResetFields_0046D360(self);
    self->entity = entity;
    AiSenses_t_CreateVision_0046D2D0(self);
    AiSenses_t_CreateHearing_007CC550(self);
    self->active = 1;
}

// @fn 0x0046D3C0 void(ecx)
extern "C" void AiSenses_t_ShutdownIfActive_0046D3C0(AiSenses_t* self)
{
    if (self->active) {
        AiSenses_t_Shutdown_0046D3B0(self);
    }
}

// Marks an object inactive. The linker shares this one among many AI classes whose first field is "active".
// @fn 0x004265E6 void(ecx)
extern "C" void AiSenses_t_ClearActive_004265E6(void* self)
{
    AT(int32_t, self, 0) = 0;
}

// ---- Vision ----

// Defaults for a vision that is not in use. The first record to test is random, so that not
// everyone looks at the same target in the same frame.
// @fn 0x0046D5C0 void(ecx)
extern "C" void AiVision_t_ResetFields_0046D5C0(AiVision_t* self)
{
    if (self->active) {
        return;
    }
    self->enabled = 1;
    self->entity = nullptr;
    self->eyeData = nullptr;
    self->groupCount = MIN_VISION_GROUPS;
    uint32_t random = (uint32_t)Random_00401000();
    uint8_t first = (uint8_t)(random % self->groupCount);
    self->previousIndex = 0;
    self->lastFrame = 0;
    self->blind = 0;
    self->blindExpiry = 0;
    AT(int32_t, self, 0x420) = 0;
    self->currentIndex = first;
}

// Ends the blindness once its time is up.
// @fn 0x007CC590 void(ecx)
extern "C" void AiVision_t_UpdateBlindTimer_007CC590(AiVision_t* self)
{
    if (!self->blindExpiry) {
        return;
    }
    cGEN_Timer_t timer;
    cGEN_Timer_t_Ctor_00569A90(&timer);
    if (cGEN_Timer_t_HasPassed_00569AB0(self->blindExpiry)) {
        self->blindExpiry = 0;
        self->blind = 0;
    }
    cGEN_Timer_t_Dtor_00569B60(&timer);
}

// One group per target, but at least 4.
// @fn 0x0046D700 void(ecx)
extern "C" void AiVision_t_UpdateGroupCount_0046D700(AiVision_t* self)
{
    uint8_t count = self->targetCount;
    self->groupCount = count > MIN_VISION_GROUPS ? count : (uint8_t)MIN_VISION_GROUPS;
}

// Remembers the owner's eye data (a field of what its virtual 0x5C returns).
// @fn 0x0046D720 void(ecx)
extern "C" void AiVision_t_CacheEyeData_0046D720(AiVision_t* self)
{
    void* ped = cAI_IdentifierManager_t_GetEntity_0042C222(g_AiIdentifierManager_006E5968, self->entity);
    void* senses = CallThis<void*>(VFUNC(ped, 0x5C), ped);
    self->eyeData = AT(void*, senses, 0x4);
}

// Whether the current record sees nothing and has no timer left.
// @fn 0x0046D750 eax(ecx)
extern "C" int32_t AiVision_t_IsRecordForgotten_0046D750(AiVision_t* self)
{
    const AiVisionRecord_t* record = &VisionRecords(self)[self->currentIndex];
    return record->level == LEVEL_NONE && record->expiry == 0;
}

// While the current target is seen its timer is pushed to 10 from now; afterwards it runs out.
// @fn 0x004893C0 void(ecx)
extern "C" void AiVision_t_UpdateRecordTimer_004893C0(AiVision_t* self)
{
    const AiVisionRecord_t* record = &VisionRecords(self)[self->currentIndex];
    cGEN_Timer_t timer;
    if (record->level != LEVEL_NONE) {
        cGEN_Timer_t_Ctor_00569A90(&timer);
        int32_t expiry = (int32_t)cGEN_Timer_t_GetTimeFromNow_00569B70(10);
        VisionRecords(self)[self->currentIndex].expiry = expiry;
        cGEN_Timer_t_Dtor_00569B60(&timer);
        return;
    }
    int32_t expiry = record->expiry;
    if (expiry) {
        cGEN_Timer_t_Ctor_00569A90(&timer);
        if (cGEN_Timer_t_HasPassed_00569AB0(expiry)) {
            VisionRecords(self)[self->currentIndex].expiry = 0;
        }
        cGEN_Timer_t_Dtor_00569B60(&timer);
    }
}

// @fn 0x0046D830 void(ecx)
extern "C" void AiVision_t_ShutdownIfActive_0046D830(AiVision_t* self)
{
    if (self->active) {
        AiSenses_t_ClearActive_004265E6(self);
    }
}

// Appends a target to watch. The group count is worked out before the new target is counted.
// @fn 0x004665C0 void(ecx,s0)
extern "C" void AiVision_t_AddTarget_004665C0(AiVision_t* self, int32_t entityId)
{
    AiVision_t_ClearRecord_0046DB00(self, self->targetCount);
    VisionRecords(self)[self->targetCount].entityId = entityId;
    AiVision_t_UpdateGroupCount_0046D700(self);
    self->targetCount++;
}

// Removes a target and moves the later ones down. The group count is worked out before the
// target is taken off the count.
// @fn 0x0046DB60 void(ecx,s0:b)
extern "C" void AiVision_t_RemoveRecordAt_0046DB60(AiVision_t* self, uint8_t index)
{
    AiVisionRecord_t* records = VisionRecords(self);
    for (uint8_t next = index + 1; next < self->targetCount; next++) {
        records[index] = records[next];
        index++;
    }
    AiVision_t_ClearRecord_0046DB00(self, index);
    AiVision_t_UpdateGroupCount_0046D700(self);
    self->targetCount--;
}

// @fn 0x0046E130 void(ecx)
extern "C" void AiVision_t_ClearAllRecords_0046E130(AiVision_t* self)
{
    for (uint8_t i = 0; i < MAX_VISION_RECORDS; i++) {
        AiVision_t_ClearRecord_0046DB00(self, i);
    }
    self->targetCount = 0;
}

// Tests one target per update, in turn. Returns the result of that test.
// @fn 0x007CCCA0 eax(ecx,s0)
extern "C" int32_t AiVision_t_Update_007CCCA0(AiVision_t* self, int32_t a1)
{
    if (!self->enabled) {
        return 0;
    }
    self->previousIndex = self->currentIndex;
    self->currentIndex++;
    if (self->currentIndex >= self->groupCount) {
        self->currentIndex = 0;
    }
    self->lastFrame = g_AiFrameCounter_0075F71C;
    AiVision_t_UpdateBlindTimer_007CC590(self);
    AiVision_t_SyncTargetList_007CC980(self);
    if (!self->targetCount) {
        return 0;
    }
    int32_t result = AiVision_t_TestCurrentTarget_0046DE30(self, a1);
    if (!a1) {
        AiVision_t_ReportVisible_007CC650(self);
    }
    AiVision_t_UpdateScheduler_007CC7D0(self, a1);
    return result;
}

// ---- Melee traits ----

// @fn 0x0046E4C0 eax(ecx,s0:b)
extern "C" CCombatRepeats* CCombatRepeats_ScalarDeletingDtor_0046E4C0(CCombatRepeats* self, uint8_t flags)
{
    self->vtable = (void**)vt_CCombatRepeats_0063DD14;
    if (flags & 1) {
        Mem_Free_00580EF0(self);
    }
    return self;
}

// @fn 0x0046E4E0 eax(ecx,s0:b)
extern "C" CMeleeTraits* CMeleeTraits_ScalarDeletingDtor_0046E4E0(CMeleeTraits* self, uint8_t flags)
{
    self->vtable = (void**)vt_CMeleeTraits_0063DD1C;
    String_t_Dtor_005FDB40((String_t*)&self->name);
    Repeats(self)->vtable = (void**)vt_CCombatRepeats_0063DD14;
    if (flags & 1) {
        Mem_Free_00580EF0(self);
    }
    return self;
}

// A random number between 0 and the sum of the weights.
static float RollAgainstWeights(const float* weights, uint32_t count)
{
    float total = 0.0f;
    for (uint32_t i = 0; i < count; i++) {
        total += weights[i];
    }
    return RandomFloatInRange_0057DC70(0.0f, total);
}

// Picks an index at random, in proportion to its weight. Returns 4 if rounding leaves none.
// @fn 0x0046E570 eax(s0)
extern "C" uint32_t CMeleeTraits_PickWeighted4_0046E570(const float* weights)
{
    float roll = RollAgainstWeights(weights, NUM_ATTACK_WEIGHTS);
    float sum = 0.0f;
    uint32_t i;
    for (i = 0; i < NUM_ATTACK_WEIGHTS; i++) {
        sum += weights[i];
        if (sum >= roll) {
            break;
        }
    }
    return i;
}

// After too many quick attacks in a row, multiplies the weight of the attack that breaks the
// series by how far the count is over the limit.
// @fn 0x0046E600 void(ecx,s0,s1)
extern "C" void CMeleeTraits_ScaleWeightsForRepeatsA_0046E600(CMeleeTraits* self, float* weights, int32_t lastAction)
{
    int32_t excess = Repeats(self)->countA - self->maxRepeatA;
    float excessScale = (float)((double)excess * self->repeatScaleA);
    float scale = self->repeatScaleA;
    switch (lastAction) {
    case 4:
        weights[WEIGHT_GRAPPLE] *= excessScale;
        break;
    case 5:
        weights[WEIGHT_QUICK] *= scale;
        weights[WEIGHT_HARD] *= excessScale;
        break;
    case 6:
        weights[WEIGHT_QUICK] *= excessScale;
        break;
    }
}

// The same for the second counter (actions 7 to 9).
// @fn 0x0046E680 void(ecx,s0,s1)
extern "C" void CMeleeTraits_ScaleWeightsForRepeatsB_0046E680(CMeleeTraits* self, float* weights, int32_t lastAction)
{
    int32_t excess = Repeats(self)->countB - self->maxRepeatB;
    float excessScale = (float)((double)excess * self->repeatScaleB);
    float scale = self->repeatScaleB;
    switch (lastAction) {
    case 7:
        weights[WEIGHT_GRAPPLE] *= excessScale;
        break;
    case 8:
        weights[WEIGHT_GRAPPLE] *= scale;
        weights[WEIGHT_QUICK] *= excessScale;
        break;
    case 9:
        weights[WEIGHT_QUICK] *= excessScale;
        weights[WEIGHT_GRAPPLE] *= scale;
        break;
    case 10:
        weights[WEIGHT_QUICK] *= excessScale;
        break;
    }
}

// The same for the fourth counter (action 3), favouring hard attacks after actions 0 to 3.
// @fn 0x0046E730 void(ecx,s0,s1)
extern "C" void CMeleeTraits_ScaleWeightsForRepeatsD_0046E730(CMeleeTraits* self, float* weights, int32_t lastAction)
{
    if (lastAction >= 0 && lastAction <= 3) {
        int32_t excess = Repeats(self)->countD - self->maxRepeatD;
        float excessScale = (float)((double)excess * self->repeatScaleD);
        weights[WEIGHT_HARD] *= excessScale;
    }
}

// Picks a defensive action at random, by weight. Returns 7 if rounding leaves none.
// @fn 0x0046E770 eax(ecx)
extern "C" uint32_t CMeleeTraits_PickDefensiveAction_0046E770(CMeleeTraits* self)
{
    float roll = RollAgainstWeights(self->defensiveWeights, NUM_DEFENSIVE_WEIGHTS);
    float sum = 0.0f;
    uint32_t i;
    for (i = 0; i < NUM_DEFENSIVE_WEIGHTS; i++) {
        sum += self->defensiveWeights[i];
        if (sum >= roll) {
            break;
        }
    }
    return i;
}

// Picks a stance action at random, by weight. Unlike the others it needs the sum to be above the
// roll, so it returns 4 when all weights are 0.
// @fn 0x0046E840 eax(ecx)
extern "C" uint32_t CMeleeTraits_PickStanceAction_0046E840(CMeleeTraits* self)
{
    float roll = RollAgainstWeights(self->stanceWeights, NUM_STANCE_WEIGHTS);
    float sum = 0.0f;
    uint32_t i;
    for (i = 0; i < NUM_STANCE_WEIGHTS; i++) {
        sum += self->stanceWeights[i];
        if (sum > roll) {
            break;
        }
    }
    return i;
}

// @fn 0x0046E8E0 eax(ecx)
extern "C" int32_t CMeleeTraits_RollChance12C_0046E8E0(CMeleeTraits* self)
{
    float roll = RandomFloatInRange_0057DC70(0.0f, 100.0f);
    return self->chance12C > roll;
}

// @fn 0x0046E930 eax(ecx)
extern "C" int32_t CMeleeTraits_RollChance130_0046E930(CMeleeTraits* self)
{
    float roll = RandomFloatInRange_0057DC70(0.0f, 100.0f);
    return self->chance130 > roll;
}

// Sets up a trait that only ever makes quick attacks.
// @fn 0x00472B70 void(s0)
extern "C" void CMeleeTraits_InitQuickOnly_00472B70(int32_t index)
{
    CMeleeTraits_InitNothing_0046FCD0(index);
    CMeleeTraits* traits = &g_MeleeTraits_006E7B80[index];
    CStrId_t_SetString_005FDD60((String_t*)&traits->name, "quick only");
    CMeleeTraits_SetAttackWeights_0046E980(traits, 0, 0.0f, 10.0f, 0.0f, 0.0f, 0.0f, 0.0f);
    CMeleeTraits_SetAttackWeights_0046E980(traits, 1, 0.0f, 10.0f, 0.0f, 0.0f, 0.0f, 0.0f);
    CMeleeTraits_SetAttackWeights_0046E980(traits, 2, 0.0f, 10.0f, 0.0f, 0.0f, 0.0f, 0.0f);
    CMeleeTraits_SetDefensiveWeights_0046EBC0(traits, 0.0f, 0.0f, 0.0f, 10.0f, 0.0f);
}

// Rules out quick or hard attacks, or else adjusts the weights when an attack was repeated too often.
// @fn 0x00473C90 void(ecx,s0,s1,s2,s3,s4)
extern "C" void CMeleeTraits_ApplyRepeatScaling_00473C90(CMeleeTraits* self, float* weights, int32_t lastAction,
                                                         int32_t noQuick, int32_t noHard, int32_t /*unused*/)
{
    if (noQuick) {
        weights[WEIGHT_QUICK] = 0.0f;
    } else if (Repeats(self)->countA > self->maxRepeatA) {
        CMeleeTraits_ScaleWeightsForRepeatsA_0046E600(self, weights, lastAction);
    }
    if (noHard) {
        weights[WEIGHT_HARD] = 0.0f;
    } else if (Repeats(self)->countB > self->maxRepeatB) {
        CMeleeTraits_ScaleWeightsForRepeatsB_0046E680(self, weights, lastAction);
    }
    if (Repeats(self)->countD > self->maxRepeatD) {
        CMeleeTraits_ScaleWeightsForRepeatsD_0046E730(self, weights, lastAction);
    }
}

// Counts the last action as a repeat, then picks the kind of attack to follow it (a weight column).
// @fn 0x00473D90 eax(ecx,s0,s1,s2,s3)
extern "C" uint32_t CMeleeTraits_PickNextAttack_00473D90(CMeleeTraits* self, int32_t lastAction, int32_t noQuick,
                                                         int32_t noHard, int32_t a4)
{
    if (lastAction >= NUM_ATTACK_ROWS) {
        return 0;
    }
    CCombatRepeats* repeats = Repeats(self);
    switch (lastAction) {
    case 3:
        repeats->countD++;
        break;
    case 4:
        repeats->countA++;
        repeats->countC = 0;
        repeats->countD = 0;
        repeats->countB = 0;
        break;
    case 7:
    case 8:
    case 9:
        repeats->countB++;
        repeats->countA = 0;
        repeats->countC = 0;
        repeats->countD = 0;
        break;
    case 11:
        repeats->countC++;
        repeats->countA = 0;
        repeats->countD = 0;
        repeats->countB = 0;
        break;
    }

    const float* row = &self->attackWeights[lastAction * NUM_ATTACK_WEIGHTS];
    float weights[NUM_ATTACK_WEIGHTS] = {row[0], row[1], row[2], row[3]};
    CMeleeTraits_ApplyRepeatScaling_00473C90(self, weights, lastAction, noQuick, noHard, a4);
    return CMeleeTraits_PickWeighted4_0046E570(weights);
}

// ---- Ped acts ----

// Whether the ped is not crouching (?): state 0, or state 2 with the crouch flag clear.
// @fn 0x004742B0 eax(ecx)
extern "C" int32_t CPedMotion_IsNotCrouching_004742B0(CPedMotion* self)
{
    int32_t state = AT(int32_t, self, 0x40);
    if (state == 2) {
        return self->m_crouch == 0;
    }
    return state == 0;
}

// The three embedded CNavPoints and the base class have nothing to free.
// @fn 0x00474D50 eax(ecx,s0:b)
extern "C" CPedActBlindGunCombat* CPedActBlindGunCombat_ScalarDeletingDtor_00474D50(CPedActBlindGunCombat* self, uint8_t flags)
{
    AT(CNavPoint, self, 0x48).vtable = (void**)vt_CNavPoint_0063E214;
    AT(CNavPoint, self, 0x2C).vtable = (void**)vt_CNavPoint_0063E214;
    AT(CNavPoint, self, 0x10).vtable = (void**)vt_CNavPoint_0063E214;
    self->vtable = (void**)vt_CPedAct_0063E1F8;
    if (flags & 1) {
        Mem_Free_00580EF0(self);
    }
    return self;
}

// @fn 0x00474D80 eax(ecx,s0:b)
extern "C" CPedActController* CPedActController_ScalarDeletingDtor_00474D80(CPedActController* self, uint8_t flags)
{
    CPedActController_Dtor_00474410(self);
    if (flags & 1) {
        Mem_Free_00580EF0(self);
    }
    return self;
}

// Stops the current act and starts blind melee combat, creating that act on first use.
// The original ends in a tail jump, so the act's start function takes node and target straight off the stack.
// @fn 0x00474DA0 void(ecx,s0,s1)
extern "C" void CPedActController_StartBlindMeleeCombat_00474DA0(CPedActController* self, void* node, const Vec3* target)
{
    if (self->subAct) {
        CallThis<void>(VFUNC(self->subAct, 0x8), self->subAct);
    }
    if (!self->blindMeleeCombat) {
        CPedActBlindMeleeCombat* act = (CPedActBlindMeleeCombat*)Mem_Alloc_00580ED0(sizeof(CPedActBlindMeleeCombat));
        if (act) {
            act = CPedActBlindMeleeCombat_Ctor_00474C10(act, self->m_pPed);
        }
        self->blindMeleeCombat = act;
    }
    self->subAct = (CPedAct*)self->blindMeleeCombat;
    CallThis<void>(VFUNC(self->subAct, 0x18), self->subAct, node, target);
}

// Stops the current act and starts blind gun combat, creating that act on first use.
// @fn 0x00474DF0 void(ecx,s0,s1,s2,s3)
extern "C" void CPedActController_StartBlindGunCombatV8_00474DF0(CPedActController* self, void* node, const void* from,
                                                                 const Vec3* target, float distance)
{
    if (self->subAct) {
        CallThis<void>(VFUNC(self->subAct, 0x8), self->subAct);
    }
    if (!self->blindGunCombat) {
        CPedActBlindGunCombat* act = (CPedActBlindGunCombat*)Mem_Alloc_00580ED0(sizeof(CPedActBlindGunCombat));
        if (act) {
            act = CPedActBlindGunCombat_Ctor_00474CB0(act, self->m_pPed);
        }
        self->blindGunCombat = act;
    }
    self->subAct = (CPedAct*)self->blindGunCombat;
    CallThis<void>(VFUNC(self->subAct, 0x20), self->subAct, node, from, target, distance);
}
