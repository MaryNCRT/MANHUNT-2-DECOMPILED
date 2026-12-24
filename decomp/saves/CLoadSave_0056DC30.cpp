// The top of CLoadSave, the save/load/delete state machine: the per-frame update that picks the
// handler for the running operation, the dispatcher for saving, and deleting a save.
//
// A handler returns the state it moved to, or 1 when it stays where it is.
#include "mh2/types.h"
#include "mh2/crt.h"
#include "mh2/classes/CLoadSave.h"
#include "mh2/classes/SaveSlot_t.h"
#include "mh2/classes/SaveSlots_t.h"

extern "C" {
uint8_t ReturnFalse_005D13C0();
void ShowFatalNandError_0054A4A0();
float GetElapsedSeconds_004C5980();

int32_t GetSaveResult_004156FC();
void SaveSlots_t_ScanSlots_00434796(SaveSlots_t* self);
void DeleteSlotFile_0056EF30(SaveSlots_t* self);

int32_t CLoadSave_InitialisingGameScreenHandler_0042E7E8(CLoadSave* self, int32_t operation);
int32_t CLoadSave_IsAcceptPressed_0056C4A0(CLoadSave* self);
word_t CLoadSave_ShowMessage_0056C570(word_t message, word_t a2);
int32_t CLoadSave_HandleRetryPrompt10_0056C580(CLoadSave* self);
int32_t CLoadSave_HandleRetryPrompt11_0056C5C0(CLoadSave* self);
int32_t CLoadSave_WaitSaveMessage_0056C6E0(CLoadSave* self);
int32_t CLoadSave_HandleAcceptCancel_0056C7B0(CLoadSave* self);
int32_t CLoadSave_BeginCheckDevice_0056C8E0(CLoadSave* self);
int32_t CLoadSave_CheckDevice_0056C940(CLoadSave* self);
int32_t CLoadSave_HandleNoSpace_0056C960(CLoadSave* self);
int32_t CLoadSave_HandleSpaceCheck_0056C9B0(CLoadSave* self);
void CLoadSave_HandleDeviceMissing_0056CA50(CLoadSave* self);
int32_t CLoadSave_WriteSlotAndReport_0056CA70(CLoadSave* self);
void CLoadSave_BeginSave_0056CAD0(CLoadSave* self);
int32_t CLoadSave_HandleOverwritePrompt_0056CB00(CLoadSave* self);
int32_t CLoadSave_HandleSlotState_0056CB60(CLoadSave* self);
int32_t CLoadSave_Finish_0056CC20(CLoadSave* self);
void CLoadSave_AbandonSave_0056CD80(CLoadSave* self);
int32_t CLoadSave_HandleSaveFailedPrompt_0056CDC0(CLoadSave* self);
int32_t CLoadSave_HandleFinishPrompt_0056CE20(CLoadSave* self);
int32_t CLoadSave_HandleContinuePrompt_0056CE50(CLoadSave* self);
int32_t CLoadSave_HandleCancelPrompt_0056D4A0(CLoadSave* self);
int32_t CLoadSave_HandleSaveDevicePrompt_0056D680(CLoadSave* self);
int32_t CLoadSave_HandleSaving_0056D700(CLoadSave* self);
int32_t CLoadSave_HandleOverwriteAnswer_0056D8E0(CLoadSave* self);

extern int32_t g_UseMemoryCard_0076B334;                         // (?) nothing is loaded or saved while it is 0
extern int32_t g_MessageBoxResult_0075CAC8;        // -1 while open, then the chosen answer
extern uint8_t g_SaveConfirmed_007064D7;           // (?)
extern uint8_t g_NewGameSaveStarted_0075F0F0;
extern uint8_t g_SaveOperationActive_0075F0F2;
extern uint8_t g_DeleteOperationActive_0075F0F8;   // set by the DeleteGame menu item
}
// @abi 0x005D13C0 al()
// @abi 0x0054A4A0 void()
// @abi 0x004C5980 st0()
// @abi 0x004156FC eax()
// @abi 0x00434796 void(ecx)
// @abi 0x0056EF30 void(ecx)
// @abi 0x0042E7E8 eax(ecx,s0)
// @abi 0x0056C4A0 eax(ecx)
// @abi 0x0056C570 eax(s0,s1)
// @abi 0x0056C580 eax(ecx)
// @abi 0x0056C5C0 eax(ecx)
// @abi 0x0056C6E0 eax(ecx)
// @abi 0x0056C7B0 eax(ecx)
// @abi 0x0056C8E0 eax(ecx)
// @abi 0x0056C940 eax(ecx)
// @abi 0x0056C960 eax(ecx)
// @abi 0x0056C9B0 eax(ecx)
// @abi 0x0056CA50 void(ecx)
// @abi 0x0056CA70 eax(ecx)
// @abi 0x0056CAD0 void(ecx)
// @abi 0x0056CB00 eax(ecx)
// @abi 0x0056CB60 eax(ecx)
// @abi 0x0056CC20 eax(ecx)
// @abi 0x0056CD80 void(ecx)
// @abi 0x0056CDC0 eax(ecx)
// @abi 0x0056CE20 eax(ecx)
// @abi 0x0056CE50 eax(ecx)
// @abi 0x0056D4A0 eax(ecx)
// @abi 0x0056D680 eax(ecx)
// @abi 0x0056D700 eax(ecx)
// @abi 0x0056D8E0 eax(ecx)

// Values of CLoadSave::state. The names say what the dispatchers do in that state.
enum LoadSaveState {
    kStateIdle = 0,
    kStay = 1,  // returned only: no change of state
    kStateCheckDevice = 0x02,
    kStateSaveDevicePrompt = 0x04,
    kStateBeginCheckDevice = 0x05,
    kStateCancelPrompt = 0x06,
    kStateDeviceFound = 0x07,
    kStateWait8 = 0x08,
    kStateWait10 = 0x0A,
    kStateSlotCheck = 0x0C,
    kStateOverwriteAnswer = 0x0D,
    kStateWriteSlotNow = 0x0E,
    kStateSaving = 0x0F,
    kStateNoSpace = 0x10,
    kStateSpaceCheck = 0x11,
    kStateNoSpacePrompt = 0x12,
    kStateDeviceErrorPrompt = 0x13,
    kStateRetryPrompt10 = 0x15,
    kStateSaveFailed = 0x16,
    kStateSaveMessage = 0x17,
    kStateWriteSlot = 0x18,
    kStateAbandonSave = 0x19,
    kStateAcceptCancel = 0x1A,
    kStateRetryPrompt11 = 0x1B,
    kStateOverwriteAccepted = 0x1C,
    kStateOverwritePrompt = 0x1D,
    kStateFinished = 0x1F,
    kStateFinishPrompt = 0x20,
    kStateSaved = 0x21,
    kStateFinished23 = 0x23,
    kStateLoadFailed = 0x25,
    kStateDeviceMissing = 0x2E,
    kStateDone = 0x32,
    kStateDeleteBegin = 0x35,
    kStateDeletePrompt = 0x36,
    kStateDeleting = 0x37,
    kStateDeleted = 0x38,
    kStateDeleteFailedPrompt = 0x39,
};

// Values of CLoadSave::operation.
enum LoadSaveOperation {
    kOperationLoad1 = 1,
    kOperationSave2 = 2,
    kOperationSave4 = 4,
    kOperationLoad5 = 5,
    kOperationLoad6 = 6,
    kOperationLoad7 = 7,
    kOperationDelete = 8,
    kOperationWaitAccept = 18,  // only waits for the player to accept a message (?)
};

// Arguments of ShowMessage.
enum Message {
    kMessageDeletePrompt = 0x11,
    kMessageDeleting = 0x12,
    kMessageDeleted = 0x13,
    kMessageDeleteFailed = 0x14,
};

// Answers of the message box.
enum { kAnswerNo = 0, kAnswerYes = 1 };

enum SlotStatus { kSlotBad = -1, kSlotUsed = 0, kSlotEmpty = 1 };

static const int32_t kSaveResultError = 5;    // GetSaveResult
static const double kMessageSeconds = 3.0;    // how long a message stays up

static inline int32_t SetState(CLoadSave* self, int32_t state)
{
    self->state = state;
    return state;
}

static inline SaveSlots_t* Slots(CLoadSave* self)
{
    return (SaveSlots_t*)self->slots;
}

static inline SaveSlot_t* GetSlot(SaveSlots_t* slots, int32_t index)
{
    return &AT(SaveSlot_t, slots, 8) + index;
}

// Runs the current state of a save operation. The first call starts `operation`. Returns the new
// state, or 1 (mostly) while nothing changes; 0 when saving is impossible or the state is unknown.
// @fn 0x0056DC30 eax(ecx,s0,s1)
extern "C" int32_t CLoadSave_SaveHandler_0056DC30(CLoadSave* self, int32_t operation, int32_t /*unused*/)
{
    if (g_UseMemoryCard_0076B334 == 0) {
        return 0;
    }
    if (self->firstCall != 0) {
        self->firstCall = 0;
        self->operation = operation;
        self->state = kStateCheckDevice;
        return kStay;
    }

    switch (self->state) {
    case kStateCheckDevice:
        return CLoadSave_CheckDevice_0056C940(self);
    case kStateDeviceMissing:
        CLoadSave_HandleDeviceMissing_0056CA50(self);
        return kStateSaveDevicePrompt;  // the state that function sets and returns
    case kStateSaveDevicePrompt:
        return CLoadSave_HandleSaveDevicePrompt_0056D680(self);
    case kStateBeginCheckDevice:
        return CLoadSave_BeginCheckDevice_0056C8E0(self);
    case kStateCancelPrompt:
        return CLoadSave_HandleCancelPrompt_0056D4A0(self);
    case kStateDeviceFound:
        return SetState(self, kStateSlotCheck);
    case kStateWait8:
        return kStateWait8;
    case kStateWait10:
        return kStateWait10;
    case kStateSlotCheck:
        return CLoadSave_HandleSlotState_0056CB60(self);
    case kStateOverwriteAnswer:
        return CLoadSave_HandleOverwriteAnswer_0056D8E0(self);
    case kStateWriteSlotNow:
    case kStateWriteSlot:
        return CLoadSave_WriteSlotAndReport_0056CA70(self);
    case kStateSaving:
        return CLoadSave_HandleSaving_0056D700(self);
    case kStateNoSpace:
        return CLoadSave_HandleNoSpace_0056C960(self);
    case kStateSpaceCheck:
        return CLoadSave_HandleSpaceCheck_0056C9B0(self);
    case kStateNoSpacePrompt:
    case kStateDeviceErrorPrompt:
        return CLoadSave_HandleContinuePrompt_0056CE50(self);
    case kStateRetryPrompt10:
        return CLoadSave_HandleRetryPrompt10_0056C580(self);
    case kStateSaveFailed:
        return CLoadSave_HandleSaveFailedPrompt_0056CDC0(self);
    case kStateSaveMessage:
        return CLoadSave_WaitSaveMessage_0056C6E0(self);
    case kStateAbandonSave:
    case kStateDone:
        CLoadSave_AbandonSave_0056CD80(self);
        return 0;  // what that function returns
    case kStateAcceptCancel:
        return CLoadSave_HandleAcceptCancel_0056C7B0(self);
    case kStateRetryPrompt11:
        return CLoadSave_HandleRetryPrompt11_0056C5C0(self);
    case kStateOverwriteAccepted:
        CLoadSave_BeginSave_0056CAD0(self);
        return kStateSaving;  // the state that function sets and returns
    case kStateOverwritePrompt:
        return CLoadSave_HandleOverwritePrompt_0056CB00(self);
    case kStateFinishPrompt:
        return CLoadSave_HandleFinishPrompt_0056CE20(self);

    case kStateFinished:
    case kStateSaved:
    case kStateFinished23:
        g_SaveConfirmed_007064D7 = 0;
        return CLoadSave_Finish_0056CC20(self);
    case kStateIdle:
        return CLoadSave_Finish_0056CC20(self);

    default: {
        // The text is not used; a debug build surely printed it. It names the wrong handler.
        char message[256] = {};
        _snprintf(message, 255, "CLoadSave::InitialisingGameScreenHandler caught unsupported case %d\n",
                  self->state);
        return 0;
    }
    }
}

// Shows a delete message and notes the time, so that it can go away after a while.
static void ShowTimedMessage(CLoadSave* self, int32_t message)
{
    self->messageTime = (int32_t)GetElapsedSeconds_004C5980();
    CLoadSave_ShowMessage_0056C570(message, 1);
}

static bool IsMessageTimeOver(const CLoadSave* self)
{
    return (double)GetElapsedSeconds_004C5980() - self->messageTime > kMessageSeconds;
}

// Tells the player that the delete worked.
static int32_t ReportDeleted(CLoadSave* self)
{
    ShowTimedMessage(self, kMessageDeleted);
    return SetState(self, kStateDeleted);
}

static int32_t ReportDeleteFailed(CLoadSave* self)
{
    CLoadSave_ShowMessage_0056C570(kMessageDeleteFailed, 1);
    return SetState(self, kStateDeleteFailedPrompt);
}

// Ends the delete operation with a fresh slot list.
static int32_t FinishDelete(CLoadSave* self)
{
    g_DeleteOperationActive_0075F0F8 = 0;
    SaveSlots_t_ScanSlots_00434796(Slots(self));
    return CLoadSave_Finish_0056CC20(self);
}

// Runs the current state of deleting the chosen slot (0056D190, only reached by a jump from
// Update): ask, show "deleting" for three seconds, delete, show the result. Returns the state.
static int32_t HandleDelete(CLoadSave* self)
{
    if (self->firstCall != 0) {
        self->firstCall = 0;
        self->state = kStateDeleteBegin;
    }

    // An empty slot counts as deleted already.
    if (GetSlot(Slots(self), self->slot)->status == kSlotEmpty && self->state != kStateDeleted) {
        self->messageTime = 0;
        return SetState(self, kStateDeleted);
    }

    switch (self->state) {
    case kStateDeleteBegin:
        CLoadSave_ShowMessage_0056C570(kMessageDeletePrompt, 1);
        return SetState(self, kStateDeletePrompt);

    case kStateDeletePrompt:
        if (g_MessageBoxResult_0075CAC8 == kAnswerYes) {
            g_SaveConfirmed_007064D7 = 1;
            ShowTimedMessage(self, kMessageDeleting);
            return SetState(self, kStateDeleting);
        }
        if (g_MessageBoxResult_0075CAC8 == kAnswerNo) {
            g_DeleteOperationActive_0075F0F8 = 0;
            return CLoadSave_Finish_0056CC20(self);
        }
        break;

    case kStateDeleting:
        if (IsMessageTimeOver(self)) {
            DeleteSlotFile_0056EF30(Slots(self));
            if (GetSaveResult_004156FC() == kSaveResultError) {
                return ReportDeleteFailed(self);
            }
            return ReportDeleted(self);
        }
        break;

    case kStateDeleted:
        if (IsMessageTimeOver(self)) {
            return FinishDelete(self);
        }
        break;

    case kStateDeleteFailedPrompt:
        if (g_MessageBoxResult_0075CAC8 == kAnswerYes) {  // try again
            DeleteSlotFile_0056EF30(Slots(self));
            if (GetSaveResult_004156FC() == kSaveResultError) {
                g_DeleteOperationActive_0075F0F8 = 0;
                return ReportDeleteFailed(self);
            }
            // Only the retry reads the slots again here; the first try leaves that to FinishDelete.
            SaveSlots_t_ScanSlots_00434796(Slots(self));
            return ReportDeleted(self);
        }
        if (g_MessageBoxResult_0075CAC8 == kAnswerNo) {
            return FinishDelete(self);
        }
        break;
    }
    return self->state;
}

// Runs one step of the current operation. Returns the state after it (see the handlers), or 0
// when there is nothing to do.
// @fn 0x0056E0B0 eax(ecx)
extern "C" int32_t CLoadSave_Update_0056E0B0(CLoadSave* self)
{
    if (ReturnFalse_005D13C0()) {
        ShowFatalNandError_0054A4A0();
    }

    self->inputChecked = 0;
    if (self->operation == 0) {
        return self->state;
    }
    if (g_UseMemoryCard_0076B334 == 0) {
        self->operation = 0;
    }

    switch (self->operation) {
    case kOperationLoad1:
    case kOperationLoad5:
    case kOperationLoad6:
    case kOperationLoad7:
        return CLoadSave_InitialisingGameScreenHandler_0042E7E8(self, self->operation);
    case kOperationSave2:
        return CLoadSave_SaveHandler_0056DC30(self, kOperationSave2, 1);
    case kOperationSave4:
        return CLoadSave_SaveHandler_0056DC30(self, kOperationSave4, 0);
    case kOperationDelete:
        return HandleDelete(self);
    case kOperationWaitAccept:
        if (CLoadSave_IsAcceptPressed_0056C4A0(self)) {
            g_NewGameSaveStarted_0075F0F0 = 0;
            g_SaveOperationActive_0075F0F2 = 0;
            g_DeleteOperationActive_0075F0F8 = 0;
            CLoadSave_Finish_0056CC20(self);
            return SetState(self, kStateLoadFailed);
        }
        return 0;
    default:
        return 0;
    }
}
