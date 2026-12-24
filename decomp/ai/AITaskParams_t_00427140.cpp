// AIContactInfo_t (what an AI knows about a contact) and the accessors of AITaskParams_t.
//
// AITaskParams_t is a tagged record: `type` says what the task is and `data` points to a block
// whose layout depends on it (allocated in 004285D0, defaults in 004280C0). Each accessor below
// knows where its value sits for every type that has one. Setters ignore the other types;
// getters return a default for them.
#include "mh2/types.h"
#include "mh2/math.h"
#include "mh2/classes/AIContactInfo_t.h"
#include "mh2/classes/AITaskParams_t.h"

enum {
    CONTACT_VALID = 1,
    CONTACT_LEVEL_NONE = 9,

    TASK_ANIM = 0x0E,    // plays an animation chosen by purpose
    TASK_PHRASE = 0x0F,  // says one phrase

    ANIM_PURPOSE_NONE = 0x22,
    ANIM_WAIT_MODE_DEFAULT = 3,
    PHRASE_NONE = 0x45,
    MOVE_SPEED_DEFAULT = 2,
};

extern "C" void AIContactInfo_t_ClearValid_00427130(AIContactInfo_t* self);

// ---- AIContactInfo_t ----

// Puts the contact back to "nothing known", unless it is in use (valid).
// @fn 0x00427140 void(ecx)
extern "C" void AIContactInfo_t_Reset_00427140(AIContactInfo_t* self)
{
    if (self->flags & CONTACT_VALID) {
        return;
    }
    self->flags = 0;
    self->sightLevel = CONTACT_LEVEL_NONE;
    self->hearingLevel = CONTACT_LEVEL_NONE;
    AT(int32_t, self, 0x0C) = 0;
    self->position = nullptr;
    AT(int32_t, self, 0x18) = 0;
    AT(uint8_t, self, 0x1C) = 0;
}

// Constructor.
// @fn 0x00427170 eax(ecx)
extern "C" AIContactInfo_t* AIContactInfo_t_AIContactInfo_t_00427170(AIContactInfo_t* self)
{
    self->flags = 0;
    AIContactInfo_t_Reset_00427140(self);
    return self;
}

// Gives the contact up if it is in use. Also serves as the destructor.
// @fn 0x00427180 void(ecx)
extern "C" void AIContactInfo_t_Release_00427180(AIContactInfo_t* self)
{
    if (self->flags & CONTACT_VALID) {
        AIContactInfo_t_ClearValid_00427130(self);
    }
}

// Resets the contact and marks it as in use.
// @fn 0x00427190 void(ecx)
extern "C" void AIContactInfo_t_Init_00427190(AIContactInfo_t* self)
{
    AIContactInfo_t_Reset_00427140(self);
    self->flags |= CONTACT_VALID;
}

// ---- AITaskParams_t ----

// The optional vector, or null when none was set.
// @fn 0x00427230 eax(ecx)
extern "C" Vec3* AITaskParams_t_GetOptionalVector_00427230(AITaskParams_t* self)
{
    return self->hasVector ? &self->vector : nullptr;
}

// Sets the path to follow; null is ignored.
// @fn 0x00489C14 void(ecx,s0)
extern "C" void AITaskParams_t_SetPath_00489C14(AITaskParams_t* self, void* path)
{
    if (!path) {
        return;
    }
    switch (self->type) {
    case 0x03:
        AT(void*, self->data, 0x00) = path;
        break;
    case 0x12:
    case 0x16:
        AT(void*, self->data, 0x0C) = path;
        break;
    }
}

// The path to follow, or null.
// @fn 0x0044F330 eax(ecx)
extern "C" void* AITaskParams_t_GetPath_0044F330(AITaskParams_t* self)
{
    switch (self->type) {
    case 0x03:
        return AT(void*, self->data, 0x00);
    case 0x12:
    case 0x16:
        return AT(void*, self->data, 0x0C);
    default:
        return nullptr;
    }
}

// Sets the graph node the task is about; null is ignored.
// @fn 0x004272B0 void(ecx,s0)
extern "C" void AITaskParams_t_SetNode_004272B0(AITaskParams_t* self, void* node)
{
    if (!node) {
        return;
    }
    switch (self->type) {
    case 0x04:
    case 0x05:
    case 0x13:
        AT(void*, self->data, 0x00) = node;
        break;
    case 0x0C:
    case 0x0D:
    case 0x12:
    case 0x15:
    case 0x16:
        AT(void*, self->data, 0x04) = node;
        break;
    case 0x14:
        AT(void*, self->data, 0x08) = node;
        break;
    }
}

// The graph node the task is about, or null.
// @fn 0x00427330 eax(ecx)
extern "C" void* AITaskParams_t_GetNode_00427330(AITaskParams_t* self)
{
    switch (self->type) {
    case 0x04:
    case 0x05:
    case 0x13:
        return AT(void*, self->data, 0x00);
    case 0x0C:
    case 0x0D:
    case 0x12:
    case 0x15:
    case 0x16:
        return AT(void*, self->data, 0x04);
    case 0x14:
        return AT(void*, self->data, 0x08);
    default:
        return nullptr;
    }
}

// Sets the entity the task is aimed at; null is ignored.
// @fn 0x004273A0 void(ecx,s0)
extern "C" void AITaskParams_t_SetTarget_004273A0(AITaskParams_t* self, void* target)
{
    if (!target) {
        return;
    }
    switch (self->type) {
    case 0x06:
    case 0x07:
    case 0x08:
    case 0x09:
    case 0x0A:
    case 0x0B:
    case 0x0C:
    case 0x0D:
        AT(void*, self->data, 0x00) = target;
        break;
    case 0x15:
        AT(void*, self->data, 0x0C) = target;
        break;
    }
}

// The entity the task is aimed at, or null.
// @fn 0x00427400 eax(ecx)
extern "C" void* AITaskParams_t_GetTarget_00427400(AITaskParams_t* self)
{
    switch (self->type) {
    case 0x06:
    case 0x07:
    case 0x08:
    case 0x09:
    case 0x0A:
    case 0x0B:
    case 0x0C:
    case 0x0D:
        return AT(void*, self->data, 0x00);
    case 0x15:
        return AT(void*, self->data, 0x0C);
    default:
        return nullptr;
    }
}

// Copies a position into the params and points the data block at the copy.
// Null and the exact origin count as "no position" and are ignored. The copy is made for every
// type, also those whose data has no position. All four floats are copied.
// @fn 0x00427460 void(ecx,s0)
extern "C" void AITaskParams_t_SetPosition_00427460(AITaskParams_t* self, const Vec4* position)
{
    if (!position || (position->x == 0.0f && position->y == 0.0f && position->z == 0.0f)) {
        return;
    }
    Vec4* copy = &AT(Vec4, self, 0x40);  // self->position and the float after it
    switch (self->type) {
    case 0x05:
        AT(Vec4*, self->data, 0x04) = copy;
        break;
    case 0x0D:
    case 0x12:
    case 0x15:
    case 0x16:
        AT(Vec4*, self->data, 0x08) = copy;
        break;
    case 0x14:
        AT(Vec4*, self->data, 0x0C) = copy;
        break;
    }
    copy->x = position->x;
    copy->y = position->y;
    copy->z = position->z;
    copy->w = position->w;
}

// The position the data block points at, or null.
// @fn 0x00427510 eax(ecx)
extern "C" Vec4* AITaskParams_t_GetPosition_00427510(AITaskParams_t* self)
{
    switch (self->type) {
    case 0x05:
        return AT(Vec4*, self->data, 0x04);
    case 0x0D:
    case 0x12:
    case 0x15:
    case 0x16:
        return AT(Vec4*, self->data, 0x08);
    case 0x14:
        return AT(Vec4*, self->data, 0x0C);
    default:
        return nullptr;
    }
}

// Same as SetPosition for the second position, which only type 0D has in its data.
// @fn 0x00427570 void(ecx,s0)
extern "C" void AITaskParams_t_SetSecondPosition_00427570(AITaskParams_t* self, const Vec4* position)
{
    if (!position || (position->x == 0.0f && position->y == 0.0f && position->z == 0.0f)) {
        return;
    }
    Vec4* copy = &AT(Vec4, self, 0x50);  // self->secondPosition and the float after it
    if (self->type == 0x0D) {
        AT(Vec4*, self->data, 0x0C) = copy;
    }
    copy->x = position->x;
    copy->y = position->y;
    copy->z = position->z;
    copy->w = position->w;
}

// The second position, or null.
// @fn 0x004275D0 eax(ecx)
extern "C" Vec4* AITaskParams_t_GetSecondPosition_004275D0(AITaskParams_t* self)
{
    return self->type == 0x0D ? AT(Vec4*, self->data, 0x0C) : nullptr;
}

// Sets the task's yes/no option. For paths it picks the end to start from; other readers use it
// as "run", "strong attack" or "say comms".
// @fn 0x004275E0 void(ecx,s0)
extern "C" void AITaskParams_t_SetReversePath_004275E0(AITaskParams_t* self, int32_t reverse)
{
    switch (self->type) {
    case 0x03:
        AT(int32_t, self->data, 0x04) = reverse;
        break;
    case 0x0D:
    case 0x14:
        AT(int32_t, self->data, 0x14) = reverse;
        break;
    case 0x12:
        AT(int32_t, self->data, 0x20) = reverse;
        break;
    case 0x13:
        AT(int32_t, self->data, 0x0C) = reverse;
        break;
    case 0x15:
        AT(int32_t, self->data, 0x28) = reverse;
        break;
    case 0x16:
        AT(int32_t, self->data, 0x1C) = reverse;
        break;
    }
}

// The task's yes/no option (see SetReversePath); 0 when the type has none.
// @fn 0x00427690 eax(ecx)
extern "C" int32_t AITaskParams_t_GetReversePath_00427690(AITaskParams_t* self)
{
    switch (self->type) {
    case 0x03:
        return AT(int32_t, self->data, 0x04);
    case 0x0D:
    case 0x14:
        return AT(int32_t, self->data, 0x14);
    case 0x12:
        return AT(int32_t, self->data, 0x20);
    case 0x13:
        return AT(int32_t, self->data, 0x0C);
    case 0x15:
        return AT(int32_t, self->data, 0x28);
    case 0x16:
        return AT(int32_t, self->data, 0x1C);
    default:
        return 0;
    }
}

// Sets how fast to move.
// @fn 0x00427720 void(ecx,s0)
extern "C" void AITaskParams_t_SetMoveSpeedKind_00427720(AITaskParams_t* self, int32_t kind)
{
    switch (self->type) {
    case 0x03:
    case 0x05:
    case 0x0C:
    case 0x13:
        AT(int32_t, self->data, 0x08) = kind;
        break;
    case 0x04:
    case 0x0B:
        AT(int32_t, self->data, 0x04) = kind;
        break;
    case 0x12:
        AT(int32_t, self->data, 0x24) = kind;
        break;
    case 0x15:
    case 0x16:
        AT(int32_t, self->data, 0x10) = kind;
        break;
    }
}

// How fast to move; 2 when the type has no speed.
// @fn 0x004277C0 eax(ecx)
extern "C" int32_t AITaskParams_t_GetMoveSpeedKind_004277C0(AITaskParams_t* self)
{
    switch (self->type) {
    case 0x03:
    case 0x05:
    case 0x0C:
    case 0x13:
        return AT(int32_t, self->data, 0x08);
    case 0x04:
    case 0x0B:
        return AT(int32_t, self->data, 0x04);
    case 0x12:
        return AT(int32_t, self->data, 0x24);
    case 0x15:
    case 0x16:
        return AT(int32_t, self->data, 0x10);
    default:
        return MOVE_SPEED_DEFAULT;
    }
}

// Adds an animation purpose: the first one set goes in the first slot, any later one in the second.
// @fn 0x00427840 void(ecx,s0)
extern "C" void AITaskParams_t_SetAnimPurpose_00427840(AITaskParams_t* self, int32_t purpose)
{
    if (self->type != TASK_ANIM) {
        return;
    }
    if (AT(int32_t, self->data, 0x00) == ANIM_PURPOSE_NONE) {
        AT(int32_t, self->data, 0x00) = purpose;
    } else {
        AT(int32_t, self->data, 0x08) = purpose;
    }
}

// The first animation purpose.
// @fn 0x00427870 eax(ecx)
extern "C" int32_t AITaskParams_t_GetAnimPurpose_00427870(AITaskParams_t* self)
{
    return self->type == TASK_ANIM ? AT(int32_t, self->data, 0x00) : ANIM_PURPOSE_NONE;
}

// The second animation purpose, played after the first.
// @fn 0x00427890 eax(ecx)
extern "C" int32_t AITaskParams_t_GetSecondAnimPurpose_00427890(AITaskParams_t* self)
{
    return self->type == TASK_ANIM ? AT(int32_t, self->data, 0x08) : ANIM_PURPOSE_NONE;
}

// Sets how the queue waits for the animation: 0 ToFinish, 1 NoWait, 2 Continuous (3 = not set).
// @fn 0x004278B0 void(ecx,s0)
extern "C" void AITaskParams_t_SetAnimWaitMode_004278B0(AITaskParams_t* self, int32_t waitMode)
{
    if (self->type == TASK_ANIM) {
        AT(int32_t, self->data, 0x04) = waitMode;
    }
}

// How the queue waits for the animation (see SetAnimWaitMode).
// @fn 0x004278D0 eax(ecx)
extern "C" int32_t AITaskParams_t_GetAnimWaitMode_004278D0(AITaskParams_t* self)
{
    return self->type == TASK_ANIM ? AT(int32_t, self->data, 0x04) : ANIM_WAIT_MODE_DEFAULT;
}

// Sets the phrase to say.
// @fn 0x0044895C void(ecx,s0)
extern "C" void AITaskParams_t_SetPhrase_0044895C(AITaskParams_t* self, int32_t phrase)
{
    switch (self->type) {
    case TASK_ANIM:
        AT(int32_t, self->data, 0x10) = phrase;
        break;
    case TASK_PHRASE:
        AT(int32_t, self->data, 0x00) = phrase;
        break;
    }
}

// The phrase to say.
// @fn 0x0046D32C eax(ecx)
extern "C" int32_t AITaskParams_t_GetPhrase_0046D32C(AITaskParams_t* self)
{
    switch (self->type) {
    case TASK_ANIM:
        return AT(int32_t, self->data, 0x10);
    case TASK_PHRASE:
        return AT(int32_t, self->data, 0x00);
    default:
        return PHRASE_NONE;
    }
}

// Sets whether the phrase is really spoken: AISpeech_t_PlaySpeech (0043AF30) plays nothing when it is 0.
// The default is 3.
// @fn 0x00427940 void(ecx,s0)
extern "C" void AITaskParams_t_SetPhraseAudible_00427940(AITaskParams_t* self, int32_t audible)
{
    if (self->type == TASK_PHRASE) {
        AT(int32_t, self->data, 0x04) = audible;
    }
}

// Not a function: the middle of the loop in cAI_CoordinateInvestigate_RefreshController (0045A180),
// which jumps here and back. It runs on that function's stack frame and registers, pops them and
// returns for it, so it can only be written there: SetPosition(params, self->targetPosition),
// SetMoveSpeedKind(params, second argument), WriteMemberMemory(self), then the controller's
// virtual 0x2C(params, self), and on to the next controller.
// @skip 0x00427926 fragment of 0045A180 (jumped to, shares its stack frame); belongs in that function
