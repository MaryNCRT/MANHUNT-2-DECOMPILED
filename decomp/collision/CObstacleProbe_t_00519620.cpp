// The obstacle probe's full test: a sphere goes up the obstacle, over its top and down the far
// side to find out whether, and how, a ped can climb it.
#include "mh2/types.h"
#include "mh2/math.h"
#include "mh2/crt.h"
#include "mh2/classes/CAutoPed.h"
#include "mh2/classes/CObstacleProbe_t.h"
#include "mh2/classes/CPed.h"
#include "mh2/classes/Clump_t.h"
#include "mh2/classes/ColLine_t.h"
#include "mh2/classes/ColResult_t.h"
#include "mh2/classes/ColSphere_t.h"
#include "mh2/classes/Frame_t.h"
#include "mh2/classes/LinkedListNode_t.h"

static const uint32_t PROBE_COLLISION_MASK = 0x8007210;
static const float NO_HIT_DISTANCE = 3.4028234663852886e+38f;  // FLT_MAX
static const float MIN_CLIMB = 0.5f;
static const float MAX_CLIMB = 2.75f;
static const float HIGH_CLIMB = 1.7f;  // from here on the "high" results
static const int32_t MAX_STEEP_CONTACTS = 4;

enum { HIT_KIND_ENTITY = 8 };        // ColResult_t::hitKind
enum { ACT_STATE_DEAD = 0x1B };      // CAutoPed::actState
enum : uint32_t {
    ENTITY_MESH_COLLISION = 8,       // CEntity::flags
    ENTITY_FLAG_80000 = 0x80000,
    CLASS_PLAYER = 0x20F,            // CEntity::classFlags
    CLASS_60001 = 0x60001,
};

// What the probe found (CObstacleProbe_t+D0)
enum {
    PROBE_REJECTED = 1,
    PROBE_NO_ROOM = 2,
    PROBE_CLIMB_ON = 3,
    PROBE_CLIMB_OVER = 4,
    PROBE_CLIMB_ON_HIGH = 5,
    PROBE_CLIMB_OVER_HIGH = 6,
};

// The way of the probe, in this order
enum {
    STAGE_TOUCH = 2,
    STAGE_UP = 3,
    STAGE_ACROSS = 4,
    STAGE_DOWN = 5,
    STAGE_END = 6,
};

extern "C" {
extern ColResult_t** g_QueryResults_00705268;
extern uint32_t g_QueryResultCount_0070526C;
extern float g_ProbeSphereRadius_0069C3C0;
extern float g_ProbeMinDistance_00758814;
extern LinkedListNode_t* g_PedList_00758838;
extern int32_t g_ObstacleSpotKnown_00758800;
extern Vec4 g_ObstacleSpot_00758804;

// Vectors: these read and write three floats
// @abi 0x0060D800 void(s0,s1,s2)
void Vec3_Add_0060D800(Vec4* out, const Vec4* a, const Vec4* b);
// @abi 0x0060D830 void(s0,s1,s2)
void Vec3_Sub_0060D830(Vec4* out, const Vec4* a, const Vec4* b);
// @abi 0x0060D860 void(s0,s1,s2)
void Vec3_Scale_0060D860(Vec4* out, const Vec4* a, float scale);
// @abi 0x0060D8C0 void(s0,s1)
void Vec3_Negate_0060D8C0(Vec4* out, const Vec4* v);
// @abi 0x0060D8E0 st0(s0,s1)
float Vec3_Dot_0060D8E0(const Vec4* a, const Vec4* b);
// @abi 0x0060D910 void(s0,s1,s2)
void Vec3_Cross_0060D910(Vec4* out, const Vec4* a, const Vec4* b);
// @abi 0x0060DA30 st0(s0)
float Vec3_LengthSquared_0060DA30(const Vec4* v);
// @abi 0x0060DA40 st0(s0)
float Vec3_Length_0060DA40(const Vec4* v);
// @abi 0x0041A300 eax(ecx)
int32_t Vec3IsZero_0041A300(const Vec4* self);
// @abi 0x0041A840 void(ecx)
void Vec3Normalise_0041A840(Vec4* self);
// @abi 0x0057E6F0 void(ecx,s0)
void Matrix_Assign_0057E6F0(Matrix* self, const Matrix* other);
// @abi 0x0057F5B0 void(ecx,s0)
void Matrix_Scale_0057F5B0(Matrix* self, const Vec4* scale);

// Collision
// @abi 0x00414A60 eax(ecx)
ColLine_t* ColLine_t_ColLine_t_00414A60(ColLine_t* self);
// @abi 0x00414CD0 void(ecx)
void ColLine_t_UpdateDirection_00414CD0(ColLine_t* self);
// @abi 0x004D6410 eax(ecx,s0,s1,s2)
int32_t ColLine_t_FindClosestHit_004D6410(ColLine_t* self, uint32_t mask, ColResult_t* result, float* distance);
// @abi 0x004DEB10 eax(ecx)
void* ColResult_t_Constructor_004DEB10(ColResult_t* self);
// @abi 0x004D8540 eax(s0,s1)
int32_t Sphere_TestSphere_004D8540(const ColSphere_t* a, const ColSphere_t* b);

// Probe
// @abi 0x00518610 void(ecx)
void CObstacleProbe_t_UpdateSpherePos_00518610(CObstacleProbe_t* self);
// @abi 0x005181D0 al(ecx)
bool CObstacleProbe_t_TestCapsule_005181D0(CObstacleProbe_t* self);
// @abi 0x00427FC6 void(ecx,s0)
void CObstacleProbe_t_AddDebugPoint_00427FC6(CObstacleProbe_t* self, ColSphere_t* sphere);
// @abi 0x005186A0 void(ecx,s0)
void CObstacleProbe_t_PushOutOfCollision_005186A0(CObstacleProbe_t* self, ColResult_t* hit);
// @abi 0x00518230 al(ecx)
bool CObstacleProbe_t_RecordHeight_00518230(CObstacleProbe_t* self);
// @abi 0x00519060 void(ecx)
void CObstacleProbe_t_Reset_00519060(CObstacleProbe_t* self);
// @abi 0x00518860 al(ecx,s0:b)
bool CObstacleProbe_t_CheckDistance_00518860(CObstacleProbe_t* self, bool keepLargest);
// @abi 0x00519200 st0(s0)
float CObstacleProbe_t_RayDown_00519200(const Vec4* position);
}

// State of one probe while it goes through its stages. The vectors are locals of the probe function.
struct ProbeSearch {
    Vec4& direction;       // towards the obstacle, a unit vector
    Vec4& side;            // level, at a right angle to it
    float step;            // how far the probe moves between two tests
    Vec4& position;        // where the current stage starts
    int32_t stage;
    bool done;             // no more stages
    bool decided;          // the result stands: skip the general check after the stage
    bool wallOnTop;        // a wall stands on the obstacle: it cannot be climbed over
    bool tooSteep;         // the top is too steep to stand on
    bool countSteep;       // still counting steep contacts
    int32_t steepContacts;
    float drop;            // how far the probe got down on the far side
    Vec4& aboveTop;        // over the near edge, one radius up
    Vec4& aboveFarSide;    // over the far edge, one radius up
};

// Vectors here take 16 bytes and are copied whole, the unused fourth word included.
static inline Vec4& Whole(Vec3& v)
{
    return *(Vec4*)&v;
}

static inline Vec4& PositionOf(Matrix* matrix)
{
    return *(Vec4*)matrix->m[3];
}

// The matrix of the root frame of an entity.
static inline Matrix* RootMatrix(CEntity* entity)
{
    return &((Clump_t*)entity->clump)->rootFrame->local;
}

// Fields the class header does not have yet
static inline int32_t& Result(CObstacleProbe_t* self) { return AT(int32_t, self, 0xD0); }
static inline float& Furthest(CObstacleProbe_t* self) { return AT(float, self, 0xD8); }
static inline Vec4& ObstaclePosition(CObstacleProbe_t* self) { return AT(Vec4, self, 0xE0); }
static inline bool& ObstacleKnown(CObstacleProbe_t* self) { return AT(bool, self, 0xF0); }
static inline Vec4& ObstacleDirection(CObstacleProbe_t* self) { return AT(Vec4, self, 0xF4); }
static inline bool& BlockedAtSide(CObstacleProbe_t* self) { return AT(bool, self, 0x104); }
static inline Vec4& StartPosition(CObstacleProbe_t* self) { return AT(Vec4, self, 0x10C); }
static inline float& FarSideDrop(CObstacleProbe_t* self) { return AT(float, self, 0x120); }

static inline bool IsClimbOn(int32_t result)
{
    return result == PROBE_CLIMB_ON || result == PROBE_CLIMB_ON_HIGH;
}

static inline bool IsClimbOver(int32_t result)
{
    return result == PROBE_CLIMB_OVER || result == PROBE_CLIMB_OVER_HIGH;
}

static inline int32_t ClimbOnResult(const CObstacleProbe_t* self)
{
    return self->maxClimb > HIGH_CLIMB ? PROBE_CLIMB_ON_HIGH : PROBE_CLIMB_ON;
}

static inline void Reject(CObstacleProbe_t* self)
{
    CObstacleProbe_t_Reset_00519060(self);
    Result(self) = PROBE_REJECTED;
}

static inline bool IsNearlyZero(const Vec4& v)
{
    return fabs(v.x) <= 1e-5f && fabs(v.y) <= 1e-5f && fabs(v.z) <= 1e-5f;
}

static inline void NormaliseUnlessZero(Vec4* v)
{
    if (!IsNearlyZero(*v)) {
        float scale = (float)(1.0 / (double)Vec3_Length_0060DA40(v));
        Vec3_Scale_0060D860(v, v, scale);
    }
}

// Puts the probe's sphere somewhere and tells whether it touches anything there.
static bool TestAt(CObstacleProbe_t* self, const Vec4& position)
{
    PositionOf(self->matrix) = position;
    CObstacleProbe_t_UpdateSpherePos_00518610(self);
    return CObstacleProbe_t_TestCapsule_005181D0(self);
}

static bool TouchesPlazaLift(const CObstacleProbe_t* self)
{
    return self->contact.hitKind == HIT_KIND_ENTITY && self->contact.entity != nullptr
        && strcmp(self->contact.entity->name, "Plaza_Lift_coll") == 0;
}

static void SetLineStart(ColLine_t* line, const Vec4& start)
{
    Whole(line->Start) = start;
    ColLine_t_UpdateDirection_00414CD0(line);
}

static void SetLineEnd(ColLine_t* line, const Vec4& end)
{
    Whole(line->End) = end;
    ColLine_t_UpdateDirection_00414CD0(line);
}

// The same as ColLine_t_UpdateDirection, which the original has inlined in the later checks.
static void UpdateLine(ColLine_t* line)
{
    Vec3_Sub_0060D830(&Whole(line->Delta), &Whole(line->End), &Whole(line->Start));
    line->LengthSquared = Vec3_LengthSquared_0060DA30(&Whole(line->Delta));
    line->Length = (float)sqrt(line->LengthSquared);
    if (line->Length > 0.0f) {
        Vec3_Scale_0060D860(&Whole(line->Direction), &Whole(line->Delta), (float)(1.0 / (double)line->Length));
    }
}

static void SetLine(ColLine_t* line, const Vec4& start, const Vec4& end)
{
    Whole(line->Start) = start;
    UpdateLine(line);
    Whole(line->End) = end;
    UpdateLine(line);
}

// ---- The stages. Each returns true if the probe goes on to the next one. ----

// Touches the obstacle at the height of the feet, or else of the chest.
static bool TouchObstacle(CObstacleProbe_t* self, ProbeSearch& search)
{
    Vec4 position = search.position;
    position.y = (float)((double)PositionOf(RootMatrix(self->ped)).y + 0.25);
    bool touches = TestAt(self, position);
    if (!touches) {
        position.y = (float)((double)PositionOf(RootMatrix(self->ped)).y + 0.9f);
        touches = TestAt(self, position);
    }
    CObstacleProbe_t_AddDebugPoint_00427FC6(self, self->sphere);

    if (touches) {
        if (self->contact.hitKind == HIT_KIND_ENTITY) {
            const CEntity* entity = self->contact.entity;
            if ((entity->flags & ENTITY_MESH_COLLISION) == 0 || (entity->flags & ENTITY_FLAG_80000) != 0
                || entity->classFlags == CLASS_60001) {
                search.done = true;
                Result(self) = PROBE_REJECTED;
                search.decided = true;
            }
        }
        Vec4 back = {0.0f, 0.0f, 0.0f, 0.0f};
        Vec3_Negate_0060D8C0(&back, &search.direction);
        if (Vec3_Dot_0060D8E0(&Whole(self->contact.normal), &back) > 0.5f) {
            CObstacleProbe_t_PushOutOfCollision_005186A0(self, nullptr);
            search.position = PositionOf(self->matrix);
            StartPosition(self) = search.position;
            return true;
        }
    }
    Result(self) = PROBE_NO_ROOM;
    return false;
}

// Goes up along the obstacle until there is room 0.2 further ahead.
static bool GoUp(CObstacleProbe_t* self, ProbeSearch& search)
{
    Vec4 toObstacle = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Scale_0060D860(&toObstacle, &search.direction, g_ProbeSphereRadius_0069C3C0);
    Vec4 obstacle = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Add_0060D800(&obstacle, &StartPosition(self), &toObstacle);
    ObstaclePosition(self) = obstacle;
    ObstacleKnown(self) = true;

    float height = 0.0f;
    do {
        if (search.done) {
            return false;
        }
        const Vec4 up = {0.0f, height, 0.0f, 0.0f};
        Vec4 raised = {0.0f, 0.0f, 0.0f, 0.0f};
        Vec3_Add_0060D800(&raised, &search.position, &up);
        Vec4 forward = {0.0f, 0.0f, 0.0f, 0.0f};
        Vec3_Scale_0060D860(&forward, &search.direction, 0.2f);
        Vec4 ahead = {0.0f, 0.0f, 0.0f, 0.0f};
        Vec3_Add_0060D800(&ahead, &raised, &forward);

        bool touches = TestAt(self, ahead);
        // The lift in the plaza counts as free from a height of 1.
        if ((TouchesPlazaLift(self) && height > 1.0f) || !touches) {
            CObstacleProbe_t_AddDebugPoint_00427FC6(self, self->sphere);
            const Vec4 lower = {0.0f, 0.1f, 0.0f, 0.0f};
            Vec4 further = {0.0f, 0.0f, 0.0f, 0.0f};
            Vec3_Scale_0060D860(&further, &search.direction, 0.1f);
            Vec4 above = {0.0f, 0.0f, 0.0f, 0.0f};
            Vec3_Add_0060D800(&above, &ahead, &further);
            Vec4 top = {0.0f, 0.0f, 0.0f, 0.0f};
            Vec3_Sub_0060D830(&top, &above, &lower);
            search.position = top;
            return true;
        }

        for (uint32_t i = 0; i < g_QueryResultCount_0070526C; i++) {
            if (g_QueryResults_00705268[i]->normal.y < -0.9f) {  // a ceiling
                search.done = true;
                Result(self) = PROBE_REJECTED;
                search.decided = true;
                break;
            }
        }
        PositionOf(self->matrix) = raised;
        CObstacleProbe_t_UpdateSpherePos_00518610(self);
        CObstacleProbe_t_AddDebugPoint_00427FC6(self, self->sphere);
        if (CObstacleProbe_t_RecordHeight_00518230(self)) {
            search.done = true;
            Result(self) = PROBE_REJECTED;
        }
        height += search.step;
    } while (height < MAX_CLIMB);
    return false;
}

// Looks at everything the probe touches on top of the obstacle, `distance` past the edge: a wall
// ends the way across, and a slope that is too steep is noted. Returns false if there was a
// floor among the contacts.
static bool CheckContactsOnTop(CObstacleProbe_t* self, ProbeSearch& search, float distance)
{
    bool noFloor = true;
    for (uint32_t i = 0; i < g_QueryResultCount_0070526C; i++) {
        ColResult_t* contact = g_QueryResults_00705268[i];
        Vec4 back = {0.0f, 0.0f, 0.0f, 0.0f};
        Vec3_Negate_0060D8C0(&back, &search.direction);
        if (Vec3_Dot_0060D8E0(&Whole(contact->normal), &back) > 0.87f) {
            search.done = true;
            if (distance >= 0.69f) {
                search.wallOnTop = true;
                Result(self) = ClimbOnResult(self);
            } else {
                Reject(self);
            }
            search.decided = true;
            break;
        }
        if (!(contact->normal.y > 0.6f)) {
            continue;
        }

        noFloor = false;
        float limit = (float)((double)g_ProbeSphereRadius_0069C3C0 * 1.5 + 0.3f);
        if (!search.countSteep || distance < 0.3f || !(limit > distance)) {
            continue;
        }
        Vec4 slope = Whole(contact->normal);
        slope.y = 0.0f;
        float steepness = Vec3_Length_0060DA40(&slope);
        if (steepness > 0.0f && !Vec3IsZero_0041A300(&slope)) {
            Vec3Normalise_0041A840(&slope);
            float facing = Vec3_Dot_0060D8E0(&slope, &search.direction);
            if (facing < -0.5f && steepness > 0.35f) {
                search.steepContacts++;
                search.countSteep = true;
            }
        }
        if (search.steepContacts > MAX_STEEP_CONTACTS) {
            search.countSteep = false;
            search.tooSteep = true;
        }
    }
    return noFloor;
}

// Whether something stands beside the probe, one radius up.
static void CheckSide(CObstacleProbe_t* self, const ProbeSearch& search)
{
    ColLine_t line;
    ColLine_t_ColLine_t_00414A60(&line);
    float distance = 4.0f;  // squared
    ColResult_t hit;
    ColResult_t_Constructor_004DEB10(&hit);

    const Vec4 up = {0.0f, g_ProbeSphereRadius_0069C3C0, 0.0f, 0.0f};
    Vec4 start = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Add_0060D800(&start, &PositionOf(self->matrix), &up);
    Vec4 end = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Add_0060D800(&end, &start, &search.side);
    SetLineStart(&line, start);
    SetLineEnd(&line, end);
    if (ColLine_t_FindClosestHit_004D6410(&line, PROBE_COLLISION_MASK, &hit, &distance) != 0) {
        BlockedAtSide(self) = true;
    }
}

// Goes across the top until there is nothing under the probe any more.
static bool GoAcross(CObstacleProbe_t* self, ProbeSearch& search)
{
    const Vec4 oneRadiusUp = {0.0f, g_ProbeSphereRadius_0069C3C0, 0.0f, 0.0f};
    Vec4 aboveTop = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Add_0060D800(&aboveTop, &search.position, &oneRadiusUp);
    search.aboveTop = aboveTop;

    bool foundFarSide = false;
    float distance = 0.0f;
    while ((double)g_ProbeSphereRadius_0069C3C0 * 3.0 + g_ProbeMinDistance_00758814 > distance && !search.done) {
        Vec4 start = search.position;
        start.y = PositionOf(self->matrix).y;
        const Vec4 lower = {0.0f, 0.1f, 0.0f, 0.0f};
        Vec4 forward = {0.0f, 0.0f, 0.0f, 0.0f};
        Vec3_Scale_0060D860(&forward, &search.direction, distance);
        Vec4 ahead = {0.0f, 0.0f, 0.0f, 0.0f};
        Vec3_Add_0060D800(&ahead, &start, &forward);
        Vec4 position = {0.0f, 0.0f, 0.0f, 0.0f};
        Vec3_Sub_0060D830(&position, &ahead, &lower);

        bool touches = TestAt(self, position);
        if ((TouchesPlazaLift(self) && distance < 0.15f) || !touches) {
            if (distance > (double)g_ProbeSphereRadius_0069C3C0 + g_ProbeSphereRadius_0069C3C0 - 0.15f) {
                search.position = PositionOf(self->matrix);
                foundFarSide = true;
                break;
            }
        } else {
            bool noFloor = CheckContactsOnTop(self, search, distance);
            CObstacleProbe_t_PushOutOfCollision_005186A0(self, nullptr);
            CheckSide(self, search);
            if (noFloor && distance > (double)g_ProbeSphereRadius_0069C3C0 + g_ProbeSphereRadius_0069C3C0) {
                foundFarSide = true;  // search.position stays as it was here
                break;
            }
        }

        CObstacleProbe_t_AddDebugPoint_00427FC6(self, self->sphere);
        if (CObstacleProbe_t_RecordHeight_00518230(self)) {
            search.done = true;
            Result(self) = PROBE_REJECTED;
            search.decided = true;
        }
        distance += search.step;
    }

    if (CObstacleProbe_t_CheckDistance_00518860(self, true)) {  // too wide to climb over
        search.done = true;
        Result(self) = ClimbOnResult(self);
        search.decided = true;
    }
    return foundFarSide;
}

// Goes down on the far side.
static bool GoDown(CObstacleProbe_t* self, ProbeSearch& search)
{
    const Vec4 oneRadiusUp = {0.0f, g_ProbeSphereRadius_0069C3C0, 0.0f, 0.0f};
    Vec4 aboveFarSide = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Add_0060D800(&aboveFarSide, &PositionOf(self->matrix), &oneRadiusUp);
    search.aboveFarSide = aboveFarSide;

    float depth = 0.0f;
    while ((double)self->maxClimb + 1.0 > depth && !search.done) {
        // From the last position, not from the top: the steps get longer and longer.
        const Vec4 down = {0.0f, depth, 0.0f, 0.0f};
        Vec4 position = {0.0f, 0.0f, 0.0f, 0.0f};
        Vec3_Sub_0060D830(&position, &PositionOf(self->matrix), &down);

        if (TestAt(self, position)) {
            Vec4 forward = search.direction;
            forward.y = 0.0f;
            NormaliseUnlessZero(&forward);
            Vec4 normal = Whole(self->contact.normal);
            normal.y = 0.0f;
            if (!Vec3IsZero_0041A300(&normal)) {
                NormaliseUnlessZero(&normal);
            }
            if (!(Vec3_Dot_0060D8E0(&normal, &forward) > 0.8f)) {
                search.done = true;
                return true;  // not the obstacle's own far side: the ground, or something else
            }

            // Still against the far side: move away from it, in up to three goes.
            if (PositionOf(RootMatrix(self->ped)).y <= PositionOf(self->matrix).y) {
                CObstacleProbe_t_PushOutOfCollision_005186A0(self, nullptr);
                if (CObstacleProbe_t_TestCapsule_005181D0(self)) {
                    CObstacleProbe_t_PushOutOfCollision_005186A0(self, nullptr);
                }
                if (CObstacleProbe_t_TestCapsule_005181D0(self)) {
                    CObstacleProbe_t_PushOutOfCollision_005186A0(self, nullptr);
                }
                if (CObstacleProbe_t_TestCapsule_005181D0(self)) {
                    search.done = true;
                    Reject(self);
                    search.decided = true;
                }
            }
        }

        search.drop = (float)(search.aboveFarSide.y - ((double)PositionOf(self->matrix).y + g_ProbeSphereRadius_0069C3C0));
        CObstacleProbe_t_AddDebugPoint_00427FC6(self, self->sphere);
        depth += search.step;
    }
    return false;
}

// ---- Checks of the result ----

// Works out the result so far after a stage that did not decide it.
static void JudgeStage(CObstacleProbe_t* self, ProbeSearch& search)
{
    if (CObstacleProbe_t_CheckDistance_00518860(self, true)) {  // too wide to climb over
        search.done = true;
        Result(self) = ClimbOnResult(self);
        ObstacleKnown(self) = true;
    } else if (search.stage > STAGE_ACROSS && search.drop >= 0.299f) {
        if (Furthest(self) < 1e-4f) {
            Reject(self);
        } else {
            Result(self) = self->maxClimb > HIGH_CLIMB ? PROBE_CLIMB_OVER_HIGH : PROBE_CLIMB_OVER;
            ObstacleKnown(self) = true;
        }
    }
}

// Climbing over: a sphere half as large again must fit above the obstacle. This leaves the
// probe's matrix scaled.
static void CheckRoomAbove(CObstacleProbe_t* self, float step, const Vec4* direction)
{
    const Vec4 scale = {1.5f, 1.5f, 1.5f, 0.0f};
    float radius = g_ProbeSphereRadius_0069C3C0;
    float largeRadius = (float)(1.5 * radius);
    float growth = largeRadius - radius;
    const Vec4 offset = {growth * direction->x, growth, growth * direction->z, 0.0f};
    Vec4 position = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Add_0060D800(&position, &PositionOf(self->matrix), &offset);
    // Divided by the step, so far above everything; probably a slip in the original (?)
    position.y = (float)(((double)self->maxClimb + 1.0) / step + position.y);
    Matrix_Scale_0057F5B0(self->matrix, &scale);
    if (TestAt(self, position)) {
        Reject(self);
    }
}

// Climbing on: nothing may be between the ped's head and the probe on top.
static void CheckWayUp(CObstacleProbe_t* self)
{
    ColLine_t line;
    ColLine_t_ColLine_t_00414A60(&line);
    float distance = 9.0f;  // squared
    ColResult_t hit;
    ColResult_t_Constructor_004DEB10(&hit);

    Vec4 head = PositionOf(RootMatrix(self->ped));
    head.y = (float)((double)head.y + 1.8f);
    SetLineStart(&line, head);
    Vec4 top = Whole(self->sphere->centre);
    top.y = g_ProbeSphereRadius_0069C3C0 + self->highestY;
    SetLineEnd(&line, top);
    if (ColLine_t_FindClosestHit_004D6410(&line, PROBE_COLLISION_MASK, &hit, &distance) != 0) {
        Reject(self);
    }
}

// Rejects the obstacle if there is something between two points on the way over it.
static void CheckLineIsFree(CObstacleProbe_t* self, const Vec4& start, const Vec4& end)
{
    ColLine_t line;
    ColLine_t_ColLine_t_00414A60(&line);
    float distance = 9.0f;  // squared
    ColResult_t hit;
    ColResult_t_Constructor_004DEB10(&hit);
    SetLine(&line, start, end);
    if (ColLine_t_FindClosestHit_004D6410(&line, PROBE_COLLISION_MASK, &hit, &distance) != 0) {
        Reject(self);
    }
}

// A high climb needs one unit more than its height free above the ped.
static void CheckCeilingAbovePed(CObstacleProbe_t* self)
{
    ColLine_t line;
    ColLine_t_ColLine_t_00414A60(&line);
    ColResult_t hit;
    ColResult_t_Constructor_004DEB10(&hit);
    float distance = 100.0f;  // squared

    const Vec4 offset = {0.0f, 0.1f, 0.0f, 0.0f};
    Vec4 start = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Add_0060D800(&start, &PositionOf(RootMatrix(self->ped)), &offset);
    Vec4 end = start;
    end.y = (float)((double)start.y + 7.0);
    SetLine(&line, start, end);
    float room = 10.0f;
    if (ColLine_t_FindClosestHit_004D6410(&line, PROBE_COLLISION_MASK, &hit, &distance) != 0) {
        room = (float)sqrt(hit.distance);
    }
    if ((double)self->maxClimb + 1.0 > room) {
        Reject(self);
    }
}

// Measures how much room there is above a point on top of the obstacle, up to 4 units, and
// keeps the smallest. `distance` goes from one query to the next as the last one left it.
static void MeasureRoomAbove(CObstacleProbe_t* self, ColLine_t* line, ColResult_t* hit, float* distance, Vec4 point, float* least)
{
    point.y = (float)((double)self->highestY + 0.05f);
    Vec4 end = point;
    end.y = (float)((double)point.y + 4.0);
    SetLine(line, point, end);
    if (ColLine_t_FindClosestHit_004D6410(line, PROBE_COLLISION_MASK, hit, distance) != 0) {
        float room = (float)sqrt(hit->distance);
        if (!(room > *least)) {
            *least = room;
        }
    }
}

// Climbing on: a ped must be able to stand on top, 1.9 high, at five points around the edge.
static void CheckRoomToStand(CObstacleProbe_t* self, const ProbeSearch& search)
{
    float least = NO_HIT_DISTANCE;
    ColLine_t line;
    ColLine_t_ColLine_t_00414A60(&line);
    ColResult_t hit;
    ColResult_t_Constructor_004DEB10(&hit);
    float distance = 100.0f;  // squared
    const Vec4* edge = &ObstaclePosition(self);

    // 0.1, 0.2 and 0.3 past the edge
    for (int32_t i = 0; i < 3; i++) {
        Vec4 forward = {0.0f, 0.0f, 0.0f, 0.0f};
        Vec3_Scale_0060D860(&forward, &search.direction, (float)(i * (double)0.1f + 0.1f));
        Vec4 point = {0.0f, 0.0f, 0.0f, 0.0f};
        Vec3_Add_0060D800(&point, edge, &forward);
        MeasureRoomAbove(self, &line, &hit, &distance, point, &least);
    }

    // 0.2 past the edge and 0.2 to each side
    for (int32_t i = -1; i < 2; i++) {
        if (i == 0) {
            continue;
        }
        Vec4 sideways = {0.0f, 0.0f, 0.0f, 0.0f};
        Vec3_Scale_0060D860(&sideways, &search.side, (float)(i * (double)0.2f));
        Vec4 forward = {0.0f, 0.0f, 0.0f, 0.0f};
        Vec3_Scale_0060D860(&forward, &search.direction, 0.2f);
        Vec4 middle = {0.0f, 0.0f, 0.0f, 0.0f};
        Vec3_Add_0060D800(&middle, edge, &forward);
        Vec4 point = {0.0f, 0.0f, 0.0f, 0.0f};
        Vec3_Add_0060D800(&point, &middle, &sideways);
        MeasureRoomAbove(self, &line, &hit, &distance, point, &least);
    }

    if (least < 1.9f) {
        Reject(self);
    }
}

// The point half a unit past the edge of the obstacle.
static Vec4 PointPastEdge(CObstacleProbe_t* self)
{
    Vec4 forward = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Scale_0060D860(&forward, &ObstacleDirection(self), 0.5f);
    Vec4 point = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Add_0060D800(&point, &ObstaclePosition(self), &forward);
    return point;
}

// Notes where the climb leads to. Anyone but the player finds no room if another living ped is
// close to that spot.
static void CheckSpotIsFree(CObstacleProbe_t* self)
{
    int32_t result = Result(self);
    if (IsClimbOn(result)) {
        g_ObstacleSpot_00758804 = PointPastEdge(self);
        g_ObstacleSpot_00758804.y = self->highestY;
    } else if (IsClimbOver(result)) {
        g_ObstacleSpot_00758804 = Whole(self->sphere->centre);
        g_ObstacleSpot_00758804.y = PositionOf(RootMatrix(self->ped)).y;
    } else {
        g_ObstacleSpotKnown_00758800 = 0;
        return;
    }
    g_ObstacleSpotKnown_00758800 = 1;

    if (self->ped->classFlags == CLASS_PLAYER) {
        return;
    }
    ColSphere_t pedSphere = {};
    for (LinkedListNode_t* node = g_PedList_00758838; node != nullptr; node = node->next) {
        CAutoPed* other = (CAutoPed*)node->data;
        if (other->actState == ACT_STATE_DEAD || self->ped == other) {
            continue;
        }
        Whole(pedSphere.centre) = PositionOf(RootMatrix(other));
        pedSphere.radius = (float)((double)g_ProbeSphereRadius_0069C3C0 * 2.8f);
        pedSphere.radiusSq = pedSphere.radius * pedSphere.radius;

        ColSphere_t spot;
        Whole(spot.centre) = g_ObstacleSpot_00758804;
        spot.radius = self->sphere->radius;
        spot.radiusSq = spot.radius * spot.radius;
        Whole(spot.prevCentre) = Whole(spot.centre);
        if (Sphere_TestSphere_004D8540(&spot, &pedSphere) != 0) {
            CObstacleProbe_t_Reset_00519060(self);
            Result(self) = PROBE_NO_ROOM;
            return;
        }
    }
}

// Climbing on: corrects the height with the floor half a unit past the edge.
static void CorrectHeight(CObstacleProbe_t* self)
{
    Vec4 point = PointPastEdge(self);
    point.y = self->highestY;
    point.y = CObstacleProbe_t_RayDown_00519200(&point);
    float excess = self->highestY - point.y;
    self->maxClimb = self->maxClimb - excess;
    self->highestY = self->highestY - excess;
    Result(self) = ClimbOnResult(self);
}

// Climbing over: how far the ground on the far side is below the ped.
static void MeasureFarSideDrop(CObstacleProbe_t* self, const ProbeSearch& search)
{
    ColLine_t line = {};
    ColResult_t hit;
    ColResult_t_Constructor_004DEB10(&hit);
    float distance = 400.0f;  // squared

    Vec4 start = search.aboveFarSide;
    start.y = self->highestY;
    const Vec4 down = {0.0f, -20.0f, 0.0f, 0.0f};
    Vec4 end = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Add_0060D800(&end, &start, &down);
    SetLine(&line, start, end);
    FarSideDrop(self) = 0.0f;
    if (ColLine_t_FindClosestHit_004D6410(&line, PROBE_COLLISION_MASK, &hit, &distance) != 0) {
        FarSideDrop(self) = PositionOf(RootMatrix(self->ped)).y - hit.point.y;
    }
}

// Finds out whether the obstacle in `direction` can be climbed and stores what was found, its
// height and its place in the probe. Starts from the ped, or with `keepPosition` from where the
// probe's matrix already is. The third argument (always 3) is not used.
// @fn 0x00519620 void(ecx,s0:b,s1,s2,s3)
extern "C" void CObstacleProbe_t_Probe_00519620(CObstacleProbe_t* self, bool keepPosition, float, float step, const Vec4* direction)
{
    if (!keepPosition) {
        Matrix_Assign_0057E6F0(self->matrix, RootMatrix(self->ped));
        Result(self) = 0;
        self->startY = PositionOf(self->matrix).y;
    }

    Vec4 towards, side, position, aboveTop, aboveFarSide;
    ProbeSearch search = {towards, side, step, position, 0, false, false, false, false, false, 0, 0.0f, aboveTop, aboveFarSide};
    search.direction = *direction;
    NormaliseUnlessZero(&search.direction);
    ObstacleDirection(self) = search.direction;

    search.side = {0.0f, 0.0f, 0.0f, 0.0f};

    Vec4 back = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Negate_0060D8C0(&back, &search.direction);
    const Vec4 up = {0.0f, 1.0f, 0.0f, 0.0f};
    Vec3_Cross_0060D910(&search.side, &up, &back);

    self->maxClimb = 0.0f;
    ObstacleKnown(self) = false;
    Furthest(self) = 0.0f;
    BlockedAtSide(self) = false;
    self->highestY = -NO_HIT_DISTANCE;
    search.position = PositionOf(self->matrix);
    StartPosition(self) = search.position;
    search.countSteep = true;
    search.aboveTop = {0.0f, 0.0f, 0.0f, 0.0f};
    search.aboveFarSide = {0.0f, 0.0f, 0.0f, 0.0f};

    search.stage = STAGE_TOUCH;
    while (search.stage < STAGE_END && !search.done) {
        bool goOn = false;
        switch (search.stage) {
        case STAGE_TOUCH:
            goOn = TouchObstacle(self, search);
            break;
        case STAGE_UP:
            goOn = GoUp(self, search);
            break;
        case STAGE_ACROSS:
            goOn = GoAcross(self, search);
            break;
        case STAGE_DOWN:
            goOn = GoDown(self, search);
            break;
        }
        if (goOn) {
            search.stage++;
        } else {
            search.done = true;
        }

        if (Result(self) != PROBE_NO_ROOM && !search.decided) {
            JudgeStage(self, search);
        }
        if (self->maxClimb > MAX_CLIMB || self->maxClimb < MIN_CLIMB) {
            Reject(self);
        }
    }

    if (search.wallOnTop && IsClimbOver(Result(self))) {
        Reject(self);
    }
    if (search.tooSteep && IsClimbOn(Result(self))) {
        Reject(self);
    }
    if (IsClimbOver(Result(self))) {
        CheckRoomAbove(self, step, direction);
    }
    if (Result(self) == PROBE_CLIMB_ON) {
        CheckWayUp(self);
    }
    if (IsClimbOver(Result(self))) {
        CheckLineIsFree(self, search.aboveTop, search.aboveFarSide);
    }
    if (IsClimbOver(Result(self))) {
        CheckLineIsFree(self, StartPosition(self), search.aboveTop);
    }
    if (Result(self) == PROBE_CLIMB_OVER_HIGH || Result(self) == PROBE_CLIMB_ON_HIGH) {
        CheckCeilingAbovePed(self);
    }
    if (IsClimbOn(Result(self))) {
        CheckRoomToStand(self, search);
    }
    CheckSpotIsFree(self);
    if (IsClimbOn(Result(self))) {
        CorrectHeight(self);
    }
    if (Result(self) == PROBE_CLIMB_OVER) {
        MeasureFarSideDrop(self, search);
    }
}
