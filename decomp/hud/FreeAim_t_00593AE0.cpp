// Free aim: the per frame update of the crosshair, its snap to a target's head, and the reticle.
#include "mh2/types.h"
#include "mh2/call.h"
#include "mh2/math.h"
#include "mh2/classes/CPed.h"
#include "mh2/classes/CPedHead.h"
#include "mh2/classes/CPlayer.h"
#include "mh2/classes/CSphere_t.h"
#include "mh2/classes/Camera_t.h"
#include "mh2/classes/CameraShake_t.h"
#include "mh2/classes/Clump_t.h"
#include "mh2/classes/Frame_t.h"
#include "mh2/classes/FreeAim_t.h"
#include "mh2/classes/MenuManager_t.h"

enum {
    kDifficultyHardcore = 1,
    kPlayerFreeLook = 0x40000,  // CPlayer::playerFlags
    kPedAimObstructed = 0x1000000,  // CPed::pedFlags, set by 004FC3E0
};

// Reticle types, the index into FreeAim_t::reticleTextures.
enum {
    kReticleNormal = 0,
    kReticleOnTarget = 1,
    kReticleOnHead = 2,
    kReticleNotAiming = 4,
    kReticleThrowing = 5,  // also used in free look
};

extern "C" {
extern CPlayer* g_Player_00789490;
extern Camera_t* g_Camera_00789488;
extern float g_CrosshairX_0075B11C;  // 0 to 1
extern float g_CrosshairY_0075B120;
extern float g_HeadSnapRadius_006CE0EC;  // in screen units, 0 to 1
extern Vec4 g_CameraVector_0077D770;     // minus the camera's position

// @abi 0x004F8A20 eax(ecx)
int32_t CPed_IsHoldingThrowable_004F8A20(CPed* self);
// @abi 0x00599290 al(ecx)
bool CPlayer_IsFreeAiming_00599290(CPlayer* self);
// @abi 0x004F89E0 eax(ecx)
int32_t CPed_IsHoldingScopedWeapon_004F89E0(CPed* self);
// @abi 0x00547CC0 eax()
word_t SaveProfile_t_GetDifficulty_00547CC0();
// @abi 0x00595630 void(ecx,s0:b)
void CameraShake_t_SetEnabled_00595630(CameraShake_t* self, uint8_t enabled);
// @abi 0x00562DF0 eax()
MenuManager_t* MenuManager_t_GetInstance_00562DF0();
// @abi 0x0056F560 void()
void ResetMousePosition_0056F560();
// @abi 0x0053E0D0 void(s0)
void CentredToScreen_0053E0D0(Vec2* point);
// @abi 0x00476DE0 eax(ecx)
void* Sub_00476DE0(void* self);  // constructor of Matrix
// @abi 0x0057F450 void(ecx,s0,s1:b)
void Matrix_Invert_0057F450(Matrix* self, const Matrix* source, bool general);
// @abi 0x00592BB0 void(ecx,s0,s1)
void FreeAim_t_UpdateDirectionFromCursor_00592BB0(FreeAim_t* self, const float* camera, const float* projection);
// @abi 0x00592200 void(ecx,s0:b)
void FreeAim_t_UpdateTurnInput_00592200(FreeAim_t* self, bool freeAiming);
// @abi 0x00598150 eax()
int32_t IsScopeOverlayActive_00598150();
// @abi 0x00435336 eax(ecx)
int32_t FreeAim_t_FindTarget_00435336(FreeAim_t* self);
// @abi 0x00414AE0 eax(ecx)
void* ColSphere_t_Constructor_00414AE0(void* self);
// @abi 0x005230B0 void(ecx,s0)
void CPedHead_GetMouthSphere_005230B0(CPedHead* self, CSphere_t* out);
// @abi 0x004308D0 eax(s0,s1,s2)
void* VectorAdd_004308D0(void* out, const void* a, const void* b);
// @abi 0x00592AB0 eax(ecx,s0,s1)
Vec4* TransformPoint_00592AB0(const Vec4* self, Vec4* out, const Matrix* matrix);
// @abi 0x0043DB80 eax(ecx,s0)
Vec3* Vec3DivideScalar_0043DB80(Vec3* self, float divisor);
// @abi 0x0042D516 void(ecx,s0:b)
void FreeAim_t_SetPlayerFaded_0042D516(FreeAim_t* self, uint8_t faded);
// @abi 0x00592460 void(ecx,s0,s1)
void FreeAim_t_StartBlend_00592460(FreeAim_t* self, float seconds, float startScale);
// @abi 0x005924B0 void(ecx,s0,s1,s2)
void FreeAim_t_AddReticle_005924B0(FreeAim_t* self, int32_t type, float scale, int32_t colour);
// @abi 0x00414DA0 st0()
float GetGameTimeSeconds_00414DA0();
}

// Works out where on the screen (0 to 1) the mouth of a head is.
static Vec2 HeadOnScreen(CPedHead* head, const Camera_t* camera, const Matrix* projection)
{
    CSphere_t mouth;
    ColSphere_t_Constructor_00414AE0(&mouth);
    CPedHead_GetMouthSphere_005230B0(head, &mouth);

    Vec4 fromCamera;
    VectorAdd_004308D0(&fromCamera, &mouth, &g_CameraVector_0077D770);
    Vec4 transformed;
    Vec4 position = *TransformPoint_00592AB0(&fromCamera, &transformed, &camera->viewMatrix);
    Vec3DivideScalar_0043DB80((Vec3*)&position, -position.z);

    position.x = projection->m[0][0] * position.x;
    position.y = projection->m[1][1] * position.y;
    Vec2 screen;
    screen.x = (float)(((double)position.x + 1.0) * 0.5);
    screen.y = (float)((1.0 - (double)position.y) * 0.5);
    return screen;
}

// How much the reticle on a head grows at this moment: up to a tenth and back, once a second.
static double PulseAmount(FreeAim_t* self)
{
    float now = GetGameTimeSeconds_00414DA0();
    float phase = (float)((double)now - self->pulseTime);
    if (phase > 1.0f) {
        do {
            phase = (float)((double)phase - 1.0);
        } while (phase > 1.0f);
        self->pulseTime = (float)((double)now - phase);
    }

    phase = (float)((double)phase * 2.0);
    if (phase < 0.0f) {
        phase = 0.0f;
    } else if (phase >= 2.0f) {
        phase = 2.0f;
    }
    if (phase <= 1.0f) {
        return (double)phase * 0.10000000149011612;
    }
    return (2.0 - (double)phase) * 0.10000000149011612;
}

// Called each frame: moves the crosshair, finds what the player aims at (snapping to the head of
// a target near the crosshair) and chooses, scales and rotates the reticle.
// @fn 0x00593AE0 void(ecx)
extern "C" void FreeAim_t_Process_00593AE0(FreeAim_t* self)
{
    self->reticleCount = 0;
    CPlayer* player = g_Player_00789490;
    if (!player) {
        return;
    }

    if (CPed_IsHoldingThrowable_004F8A20(player)) {
        // Throw straight ahead: the third row of the player's root frame, all four floats.
        const Frame_t* frame = ((Clump_t*)player->clump)->rootFrame;
        AT(Vec4, self, 0x0) = *(const Vec4*)frame->local.m[2];
        return;
    }

    bool freeAiming = CPlayer_IsFreeAiming_00599290(player) && !CPed_IsHoldingScopedWeapon_004F89E0(player)
                      && !CPed_IsHoldingThrowable_004F8A20(player);
    bool freeLook = (player->playerFlags & kPlayerFreeLook) != 0;
    bool hardcore = SaveProfile_t_GetDifficulty_00547CC0() == kDifficultyHardcore;
    CameraShake_t_SetEnabled_00595630(player->cameraShake, 1);
    AT(bool, self, 0x96) = true;
    bool tranquilised = player->tranqHits != 0;

    if (!MenuManager_t_GetInstance_00562DF0()->active) {
        ResetMousePosition_0056F560();
    }

    // Keep the crosshair away from the edges. The limits are doubles that no float equals.
    Vec2 centre = {0.0f, 0.0f};
    CentredToScreen_0053E0D0(&centre);
    AT(float, self, 0xC8) = g_CrosshairX_0075B11C;
    AT(float, self, 0xCC) = g_CrosshairY_0075B120;
    g_CrosshairX_0075B11C = (double)centre.x < 0.9800000004470348 ? centre.x : 0.98f;
    if (!(g_CrosshairX_0075B11C > 0.02f)) {
        g_CrosshairX_0075B11C = 0.02f;
    }
    g_CrosshairY_0075B120 = (double)centre.y < 0.9499999992549419 ? centre.y : 0.95f;
    if (!(g_CrosshairY_0075B120 > 0.05f)) {
        g_CrosshairY_0075B120 = 0.05f;
    }
    if (g_CrosshairX_0075B11C == centre.x && g_CrosshairY_0075B120 == centre.y) {
        AT(bool, self, 0x95) = false;
    } else if (!freeAiming) {
        AT(bool, self, 0x95) = true;
    }
    if (AT(bool, self, 0x96) && freeAiming) {
        AT(bool, self, 0x96) = false;
    }

    Camera_t* camera = g_Camera_00789488;
    if (!camera) {
        return;
    }
    Matrix cameraMatrix;
    Sub_00476DE0(&cameraMatrix);
    Matrix_Invert_0057F450(&cameraMatrix, &camera->viewMatrix, true);
    const Matrix* projection = &AT(Matrix, camera, 0x40);
    FreeAim_t_UpdateDirectionFromCursor_00592BB0(self, &cameraMatrix.m[0][0], &projection->m[0][0]);
    FreeAim_t_UpdateTurnInput_00592200(self, freeAiming);
    if (IsScopeOverlayActive_00598150()) {
        return;
    }

    // +78: FindTarget found the head of a living target, which is then in `target`.
    bool wasOnHead = AT(bool, self, 0x78);
    int32_t found = 0;
    if (!freeLook && freeAiming) {
        found = FreeAim_t_FindTarget_00435336(self);
        if (hardcore) {
            // no snapping to heads
            AT(bool, self, 0x78) = false;
            self->target = nullptr;
            found = 0;
        } else if (tranquilised) {
            self->target = nullptr;
        }

        CPed* target = (CPed*)self->target;
        bool snapped = false;
        if (target && target->head) {
            Vec2 head = HeadOnScreen(target->head, camera, projection);
            // A target that is no longer hit is kept while its head is near the crosshair.
            bool keep = true;
            if (!AT(bool, self, 0x78)) {
                float dx = (float)((double)g_CrosshairX_0075B11C - head.x);
                float dy = (float)((double)g_CrosshairY_0075B120 - head.y);
                float distanceSq = (float)((double)dx * dx + (double)dy * dy);
                keep = (double)distanceSq < (double)g_HeadSnapRadius_006CE0EC * g_HeadSnapRadius_006CE0EC;
            }
            if (keep) {
                g_CrosshairX_0075B11C = head.x;
                g_CrosshairY_0075B120 = head.y;
                FreeAim_t_UpdateDirectionFromCursor_00592BB0(self, &cameraMatrix.m[0][0], &projection->m[0][0]);
                if (!AT(bool, self, 0x78)) {
                    found = FreeAim_t_FindTarget_00435336(self);
                }
                snapped = true;
            }
        }
        if (!snapped) {
            self->target = nullptr;
        }
        if (!AT(bool, self, 0x94) && !AT(bool, self, 0x95)) {
            AT(bool, self, 0x94) = true;
        }
    } else {
        self->target = nullptr;
        FreeAim_t_SetPlayerFaded_0042D516(self, 0);
        AT(bool, self, 0x94) = false;
        FreeAim_t_FindTarget_00435336(self);  // the result is not used
    }

    int32_t reticle;
    if (freeLook || (CPlayer_IsFreeAiming_00599290(player) && CPed_IsHoldingThrowable_004F8A20(player))) {
        reticle = kReticleThrowing;
    } else if (freeAiming && found && AT(bool, self, 0x78)) {
        reticle = kReticleOnHead;
        if (!wasOnHead) {
            FreeAim_t_StartBlend_00592460(self, 0.07f, 8.0f);
        }
    } else if (freeAiming && (found || AT(bool, self, 0x79))) {  // +79: aims at a padlock
        reticle = kReticleOnTarget;
    } else if (player->pedFlags & kPedAimObstructed) {
        reticle = kReticleNormal;
    } else {
        reticle = freeAiming ? kReticleNormal : kReticleNotAiming;
    }

    if (reticle == kReticleOnHead) {
        if (self->blend < 1.0f) {
            // Shrinks from the start scale to 1 while it fades in.
            double startScale = self->blendStartScale;
            int32_t alpha = (int32_t)((double)self->blend * 230.0 + 25.0);
            float scale = (float)(startScale - (startScale - 1.0) * self->blend);
            FreeAim_t_AddReticle_005924B0(self, reticle, scale, alpha);
            float elapsed = (float)((double)GetGameTimeSeconds_00414DA0() - self->blendStart);
            self->blend = (float)((double)elapsed / self->blendTime);
        } else {
            FreeAim_t_AddReticle_005924B0(self, kReticleOnHead, (float)(1.0 + PulseAmount(self)), 0xFF);
        }
    } else {
        FreeAim_t_AddReticle_005924B0(self, reticle, 1.0f, 0xFF);
        if (reticle == kReticleNotAiming || reticle == kReticleThrowing) {
            self->rotation = 0.0f;
            return;
        }
    }

    // Degrees per frame; much slower once the reticle on a head has blended in.
    float speed = reticle == kReticleOnHead && self->blend >= 1.0f ? 0.15f : 1.0f;
    self->rotation = (float)((double)speed * 15.0 + self->rotation);
    if (self->rotation >= 360.0f) {
        self->rotation = 0.0f;
    }
}
