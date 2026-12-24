// FaceAnim_t: the per-frame update of a ped's talking face.
#include "mh2/types.h"
#include "mh2/call.h"
#include "mh2/classes/CAnimBlendClumpData_t.h"
#include "mh2/classes/CPed.h"
#include "mh2/classes/CPlayer.h"
#include "mh2/classes/Clump_t.h"
#include "mh2/classes/FaceAnim_t.h"
#include "mh2/classes/ScriptedStream_t.h"
#include "mh2/classes/cSpeechManager.h"
#include "mh2/classes/neo_CriAdxStream.h"

namespace {

const uint32_t CLASS_PLAYER = 0x20F;
const uint32_t ENTITY_VISIBLE_MASK = 0x11;
const int32_t NO_SPEECH_CHANNEL = -1;
const uint32_t STREAM_IS_FINISHED = 0x28;  // vtable offset

}  // namespace

extern "C" {
extern CPlayer* g_Player_00789490;
extern float g_FrameTime_006ECE68;

bool GetStartTime_00599F60(uint32_t* milliseconds);
CPed* FaceAnim_t_GetPed_005F8500(FaceAnim_t* self);
cSpeechManager* cSpeechManager_GetInstance_004CB2A0();
ScriptedStream_t* cSpeechManager_GetScriptedStreamOf_004CB6F0(cSpeechManager* self, void* entity);
void cSpeechManager_ClearScriptedSpeaker_004CB6E0(cSpeechManager* self);
bool ScriptedStream_t_IsPrepared_004CABA0(ScriptedStream_t* self);
bool ScriptedStream_t_IsFinished_004CAB60(ScriptedStream_t* self);
uint32_t ScriptedStream_t_GetPosition_004CABE0(ScriptedStream_t* self);
int32_t CPed_GetSpeechChannel_004F9360(CPed* self);
bool CriAdxStream_IsPlaying_004C3E50(neo_CriAdxStream* self);
uint32_t CriAdxStream_GetPosition_004C4170(neo_CriAdxStream* self);
int32_t aGEN_Array_IsAllocated_0056A9C0(FaceAnim_t* self);  // returns the word at +4, here "playing"
int32_t FaceAnim_t_StartSpeech_005F8A60(FaceAnim_t* self);
void FaceAnim_t_Stop_005F8800(FaceAnim_t* self);
void FaceAnim_t_UpdateLipSync_005F8890(FaceAnim_t* self);
void FaceAnim_t_ApplyEmotion_005F86F0(FaceAnim_t* self);
Clump_t* FaceAnim_t_GetFaceClump_005F8510(FaceAnim_t* self);
void CAnimBlendClumpData_t_UpdateAnims_004AC860(CAnimBlendClumpData_t* self, Hierarchy_t* hierarchy, float timeStep, int32_t a3);
}
// @abi 0x0056A9C0 eax(ecx)
// @abi 0x005F8A60 eax(ecx)
// @abi 0x005F8890 void(ecx)
// @abi 0x005F86F0 void(ecx)
// @abi 0x004AC860 void(ecx,s0,s1,s2)

// Starts or stops the lip sync to follow the ped's speech, moves the mouth to the speech's position
// and applies the emotion. The speech is a scripted stream or, for peds other than the player, the
// ped's speech channel. The victim of a running execution does not lip sync.
// With updateAnims the face's animations are advanced here too.
// @fn 0x005F8C30 void(ecx,s0)
extern "C" void FaceAnim_t_Update_005F8C30(FaceAnim_t* self, int32_t updateAnims)
{
    CPlayer* player = g_Player_00789490;
    uint32_t executionStart;
    bool isBeingExecuted = player != nullptr && GetStartTime_00599F60(&executionStart)
        && player->executionTarget == FaceAnim_t_GetPed_005F8500(self);

    cSpeechManager* speech = cSpeechManager_GetInstance_004CB2A0();
    ScriptedStream_t* scripted =
        cSpeechManager_GetScriptedStreamOf_004CB6F0(speech, FaceAnim_t_GetPed_005F8500(self));
    neo_CriAdxStream* stream = nullptr;
    bool isSpeaking = false;
    if (scripted != nullptr) {
        isSpeaking = ScriptedStream_t_IsPrepared_004CABA0(scripted) && !ScriptedStream_t_IsFinished_004CAB60(scripted);
    } else if (FaceAnim_t_GetPed_005F8500(self)->classFlags != CLASS_PLAYER) {
        int32_t channel = CPed_GetSpeechChannel_004F9360(FaceAnim_t_GetPed_005F8500(self));
        if (channel != NO_SPEECH_CHANNEL) {
            stream = (neo_CriAdxStream*)speech->streams[channel];
            isSpeaking = stream != nullptr && CriAdxStream_IsPlaying_004C3E50(stream)
                && !CallThis<bool>(VFUNC(stream, STREAM_IS_FINISHED), stream);
        }
    }

    if (aGEN_Array_IsAllocated_0056A9C0(self) == 0 && isSpeaking && !isBeingExecuted) {
        if (FaceAnim_t_StartSpeech_005F8A60(self) == 0 && scripted != nullptr) {
            cSpeechManager_ClearScriptedSpeaker_004CB6E0(speech);
        }
    }
    if (aGEN_Array_IsAllocated_0056A9C0(self) != 0 && (!isSpeaking || isBeingExecuted)) {
        FaceAnim_t_Stop_005F8800(self);
        if (scripted != nullptr) {
            cSpeechManager_ClearScriptedSpeaker_004CB6E0(speech);
        }
    }

    if (aGEN_Array_IsAllocated_0056A9C0(self) != 0
        && (FaceAnim_t_GetPed_005F8500(self)->flags & ENTITY_VISIBLE_MASK) != 0) {
        if (stream != nullptr) {
            self->position = CriAdxStream_GetPosition_004C4170(stream);
        } else if (scripted != nullptr) {
            self->position = ScriptedStream_t_GetPosition_004CABE0(scripted);
        }
        FaceAnim_t_UpdateLipSync_005F8890(self);
    }
    FaceAnim_t_ApplyEmotion_005F86F0(self);

    Clump_t* clump = FaceAnim_t_GetFaceClump_005F8510(self);
    if (updateAnims != 0 && clump != nullptr) {
        float timeStep = g_FrameTime_006ECE68 > 0.0f ? g_FrameTime_006ECE68 : 0.0001f;
        CAnimBlendClumpData_t* animData = (CAnimBlendClumpData_t*)clump->extraData;
        if (animData != nullptr) {
            CAnimBlendClumpData_t_UpdateAnims_004AC860(animData, clump->hierarchy, timeStep, 1);
        }
    }
}
