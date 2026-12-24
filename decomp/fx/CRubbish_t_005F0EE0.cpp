// The rats (where they appear, how they run about) and the newspaper sheets that blow over the
// ground round the camera.
#include "mh2/call.h"
#include "mh2/crt.h"
#include "mh2/math.h"
#include "mh2/classes/CEntity.h"
#include "mh2/classes/CPed.h"
#include "mh2/classes/CPlayer.h"
#include "mh2/classes/Camera_t.h"
#include "mh2/classes/Clump_t.h"
#include "mh2/classes/ColLine_t.h"
#include "mh2/classes/ColResult_t.h"
#include "mh2/classes/Frame_t.h"
#include "mh2/classes/ModelList_t.h"
#include "mh2/classes/PtrListNode_t.h"
#include "mh2/classes/Rat_t.h"
#include "mh2/classes/RubbishSheet_t.h"
#include "mh2/classes/String_t.h"

enum { MAX_RATS = 16, NUM_RUBBISH_SHEETS = 32 };
enum { kClass_Ped = 7 };  // CEntity::classFlags
enum { kMaterialType_NoRubbish = 13 };  // sheets never land on it; water (?)

enum RatState : uint8_t {
    RAT_SITTING = 0,
    RAT_WALKING = 1,  // two seconds to the target
    RAT_RUNNING = 2,  // 0.6 seconds, and it goes there however bright it is
};

enum SheetState : uint8_t {
    SHEET_FREE = 0,
    SHEET_AT_REST = 1,
    SHEET_MOVING = 2,
};

enum SheetMotion : uint8_t {
    MOTION_NONE = 0,
    MOTION_DRIFT = 1,  // straight, with the wind
    MOTION_WHIRL = 2,  // in circles round a point
};

// The whole of a Rat_t.
struct RatData {
    Vec4 position;
    Vec4 startPosition;
    Vec4 targetPosition;
    Vec4 colour;  // light it is drawn with
    Vec4 startColour;
    Vec4 targetColour;  // colour of the ground at the target
    float heading;      // radians
    float targetHeading;
    Clump_t* clump;
    uint32_t moveStartTime;    // ms
    uint32_t twitchStartTime;  // ms; it trembles for two seconds from then on (?)
    uint8_t state;             // RatState
    bool active;
};
MH2_OFFSET(RatData, clump, 0x68);
MH2_OFFSET(RatData, active, 0x75);
MH2_SIZE(RatData, 0x78);

// The whole of a RubbishSheet_t.
struct SheetData {
    Vec3 restPosition;
    Vec3 movingPosition;
    float landingY;  // height of the ground where the movement ends
    float whirlX;    // centre of the whirl
    float whirlZ;
    uint8_t state;   // SheetState
    uint8_t motion;  // SheetMotion
    uint8_t whirlTurns;
    uint32_t moveStartTime;  // ms
    uint32_t moveDuration;   // ms
    float liftHeight;        // how high it is blown up
    float driftX;            // the way it goes in all
    float driftZ;
    float heading;  // radians
    float sinHeading;
    float cosHeading;
    uint8_t unknown48;  // takes the value of unknown49 when the sheet lands
    uint8_t unknown49;
    SheetData* next;
    SheetData* prev;
};
MH2_OFFSET(SheetData, state, 0x24);
MH2_OFFSET(SheetData, moveStartTime, 0x28);
MH2_OFFSET(SheetData, heading, 0x3C);
MH2_OFFSET(SheetData, next, 0x4C);
MH2_SIZE(SheetData, 0x54);

// Two curves over the time of a movement, 16 steps each.
struct SheetCurves {
    float way[17];
    float height[17];
};

extern "C" {
// @abi 0x005F0190 void()
void CVermin_t_UpdateCrows_005F0190();
// @abi 0x005EE9F0 al(ecx,s0:4,s4:b)
bool Rat_t_MoveTo_005EE9F0(Rat_t* self, Vec4 target, uint8_t state);
// @abi 0x005EED00 void(ecx)
void Rat_t_Kill_005EED00(Rat_t* self);
// @abi 0x005F24D0 void(ecx,s0)
void RubbishSheet_t_AddToList_005F24D0(SheetData* self, SheetData* previous);
// @abi 0x005F24F0 void(ecx)
void RubbishSheet_t_RemoveFromList_005F24F0(SheetData* self);
// @abi 0x005F1E60 void(ecx)
void CRubbish_t_UpdateSinCos_005F1E60(SheetData* self);
// @abi 0x0053DEE0 eax()
int32_t Sub_0053DEE0();  // a flag of the frontend

// @abi 0x0060D800 void(s0,s1,s2)
void Vec3_Add_0060D800(void* out, const void* a, const void* b);
// @abi 0x0060D830 void(s0,s1,s2)
void Vec3_Sub_0060D830(void* out, const void* a, const void* b);
// @abi 0x0060D860 void(s0,s1,s2)
void Vec3_Scale_0060D860(void* out, const void* v, float scale);
// @abi 0x0060DA40 st0(s0)
float Vec3_Length_0060DA40(const void* v);
// @abi 0x0041A840 void(ecx)
void Vec3Normalise_0041A840(void* self);
// @abi 0x004890D0 st0(s0,s1)
float Atan2Safe_004890D0(float y, float x);
// @abi 0x00401000 eax()
int32_t Random_00401000();
// @abi 0x00401040 st0()
float RandomFloat_00401040();
// @abi 0x004892F0 st0()
float GetFrameDelta_004892F0();

// @abi 0x00415CF0 eax(ecx,s0,s1)
ColLine_t* ColLine_t_ColLine_t_00415CF0(ColLine_t* self, const Vec4* start, const Vec4* end);
// @abi 0x00414CD0 void(ecx)
void ColLine_t_UpdateDirection_00414CD0(ColLine_t* self);
// @abi 0x004D5BC0 eax(ecx,s0,s1)
int32_t ColLine_t_FindWorldHit_004D5BC0(ColLine_t* self, ColResult_t* result, float* distance);
// @abi 0x004DEB10 eax(ecx)
void* ColResult_t_Constructor_004DEB10(ColResult_t* self);
// @abi 0x00414C80 void(ecx)
void ColResult_t_Reset_00414C80(ColResult_t* self);
// @abi 0x004DEBD0 ax(ecx)
uint16_t ColResult_t_GetMaterial_004DEBD0(ColResult_t* self);
// @abi 0x005CFAE0 eax(ecx,s0,s1)
Vec4* WorldSector_t_GetTriangleColour_005CFAE0(WorldSector_t* self, Vec4* colour, int32_t triangle);
// @abi 0x005BC300 eax(ecx,s0)
Clump_t* ModelList_t_CloneByName_005BC300(ModelList_t* self, const char* name);
// @abi 0x005BC140 eax(s0)
int32_t Clump_t_Destroy_005BC140(Clump_t* clump);

extern Camera_t* g_Camera_00789488;
extern CPlayer* g_Player_00789490;
extern uint32_t g_GameTimeMs_006ECE6C;
extern uint32_t g_ClockUnknown_006ECE74;
extern ModelList_t g_ModelList_006ECE38;
extern PtrListNode_t* g_EntityListHead_00757628;
extern PtrListNode_t* g_EntityListIter_00757630;
extern int16_t g_MaterialTypes_0077E918[];  // material id to material type
extern uint8_t g_LightningActive_00796136;
extern float g_WindStrength_00796158;

extern int32_t g_NumRats_007942AC;
extern uint8_t g_RatsHaveBody_007942B2;  // a body near the camera draws the rats
extern int32_t g_MaxRats_007942B4;
extern Vec4 g_RatsBodyPosition_007942C0;
extern RatData g_Rats_007942F0[MAX_RATS];
extern String_t g_RatModelName_00794A70;

// Three lists of sheets (free, at rest, moving), each with a head and a tail node of its own.
extern SheetData g_FreeSheetsHead_00795380;
extern SheetData g_FreeSheetsTail_00795FB8;
extern SheetData g_RestingSheetsHead_00795F60;
extern SheetData g_RestingSheetsTail_00795E58;
extern SheetData g_MovingSheetsHead_00795F08;
extern SheetData g_MovingSheetsTail_00795EB0;
extern SheetData g_RubbishSheets_007953D8[NUM_RUBBISH_SHEETS];
extern uint8_t g_FrontendFlagBefore_007953D4;  // Sub_0053DEE0 in the previous update
extern uint8_t g_RubbishHidden_007953D5;
extern int32_t g_RubbishAlpha_00795EAC;
extern const SheetCurves g_SheetCurves_006D8570[3];  // by SheetMotion
}

static const double kByteToRadians = 0.024531250819563866;  // 6.28 / 256

// Position (row 3) or direction (row 2) of the camera.
static const Vec4* CameraRow(int32_t row)
{
    return (const Vec4*)((const Frame_t*)g_Camera_00789488->frame)->local.m[row];
}

static const Vec4* RootPosition(const CEntity* entity)
{
    return (const Vec4*)((const Clump_t*)entity->clump)->rootFrame->local.m[3];
}

// Distance over the ground, with the rounding of the original.
static float LengthXZ(float x, float z)
{
    float squared = (float)((double)x * x + (double)z * z);
    return (float)sqrt(squared);
}

static float DistanceXZ(double ax, double az, double bx, double bz)
{
    double z = az - bz;
    double x = ax - bx;
    float squared = (float)(x * x + z * z);
    return (float)sqrt(squared);
}

static CEntity* NextEntity()
{
    PtrListNode_t* node = g_EntityListIter_00757630;
    if (!node) {
        return nullptr;
    }
    CEntity* entity = (CEntity*)node->data;
    g_EntityListIter_00757630 = node->next;
    return entity;
}

// The ColLine_t constructor, compiled in place in the original.
static void SetLine(ColLine_t* line, const Vec4* start, const Vec4* end)
{
    const Vec4 zero = {0.0f, 0.0f, 0.0f, 0.0f};
    AT(Vec4, line, 0x00) = *start;
    AT(Vec4, line, 0x10) = *end;
    AT(Vec4, line, 0x20) = zero;  // Delta
    AT(Vec4, line, 0x30) = zero;  // Direction
    ColLine_t_UpdateDirection_00414CD0(line);
}

// ColResult_t_Reset, compiled in place in the original.
static void ResetResult(ColResult_t* result)
{
    const Vec4 zero = {0.0f, 0.0f, 0.0f, 0.0f};
    AT(Vec4, result, 0x00) = zero;  // point
    AT(Vec4, result, 0x10) = zero;  // normal
    result->distance = 3.4028234663852886e+38f;
    result->queryShape = nullptr;
    result->queryShapeType = 0;
    result->hitShape = nullptr;
    result->hitShapeType = 0;
    result->entity = nullptr;
    result->hitKind = 0;
    result->noResponse = 0;
    result->worldSector = nullptr;
    result->triangleIndex = -1;
    result->blocked = 0;
    result->worldAtomic = nullptr;
}

// Makes the direction one unit long, unless it is as good as zero.
static void NormaliseIfNotZero(Vec4* direction)
{
    const float epsilon = 9.999999747378752e-06f;
    bool isZero = (float)fabs(direction->x) <= epsilon && (float)fabs(direction->y) <= epsilon
        && (float)fabs(direction->z) <= epsilon;
    if (!isZero) {
        float scale = (float)(1.0 / Vec3_Length_0060DA40(direction));
        Vec3_Scale_0060D860(direction, direction, scale);
    }
}

// ---------------------------------------------------------------------------------------------
// Rats

// Looks for something that draws the rats: the nearest body (?) within 25 units of the camera.
static void FindBodyForRats(const Vec4* camera)
{
    float nearest = 25.0f;
    g_RatsHaveBody_007942B2 = 0;
    g_EntityListIter_00757630 = g_EntityListHead_00757628;
    for (CEntity* entity = NextEntity(); entity; entity = NextEntity()) {
        if ((entity->classFlags & kClass_Ped) != kClass_Ped || (((CPed*)entity)->pedFlags & 0x4000000) == 0) {
            continue;
        }
        Vec4 offset = {0.0f, 0.0f, 0.0f, 0.0f};
        Vec3_Sub_0060D830(&offset, camera, RootPosition(entity));
        float distance = Vec3_Length_0060DA40(&offset);
        if (nearest > distance) {
            g_RatsHaveBody_007942B2 = 1;
            nearest = distance;
            g_RatsBodyPosition_007942C0 = *RootPosition(entity);
        }
    }
}

// Tries to put one more rat 27 units from the camera, half the time in the direction it looks.
// The ground there must be dark and at about the camera's height.
static void AddRat(const Vec4* camera)
{
    int32_t index = 0;
    while (index < MAX_RATS && g_Rats_007942F0[index].active) {
        index++;
    }
    if (index >= MAX_RATS) {
        return;
    }
    RatData* rat = &g_Rats_007942F0[index];

    float angle;
    if (Random_00401000() & 1) {
        angle = (float)((Random_00401000() & 0xFF) * kByteToRadians);
    } else {
        Vec4 direction = *CameraRow(2);
        direction.y = 0.0f;
        if (direction.x == 0.0f) {
            direction.x = 0.01f;
        }
        Vec3Normalise_0041A840(&direction);
        float ahead = Atan2Safe_004890D0(direction.x, direction.z);
        angle = (float)(((Random_00401000() & 0xFF) - 128) * 0.00390625 + ahead);
    }
    float sine = (float)sin(angle);
    rat->position.x = (float)(sine * 27.0 + camera->x);
    float cosine = (float)cos(angle);
    float z = (float)(cosine * 27.0 + camera->z);
    rat->position.z = z;

    Vec4 start = {rat->position.x, (float)(camera->y + 2.0), z, 0.0f};
    Vec4 end = {start.x, (float)(start.y - 22.0), z, 0.0f};
    ColLine_t line;
    ColLine_t_ColLine_t_00415CF0(&line, &start, &end);
    ColResult_t hit;
    ColResult_t_Constructor_004DEB10(&hit);
    ColResult_t_Reset_00414C80(&hit);
    float distance = 1000.0f;
    if (!ColLine_t_FindWorldHit_004D5BC0(&line, &hit, &distance)) {
        return;
    }
    float height = (float)((double)hit.point.y - camera->y);
    height = (float)fabs(height);
    if (!(height < 7.0f)) {
        return;
    }
    // For a hit with the world the entity field points to the triangle; its number is at 10.
    int32_t triangle = AT(int32_t, hit.entity, 0x10);
    Vec4 buffer;
    rat->colour = *WorldSector_t_GetTriangleColour_005CFAE0((WorldSector_t*)hit.worldSector, &buffer, triangle);
    if (!((double)rat->colour.y + rat->colour.x + rat->colour.z < 1.5)) {
        return;
    }
    rat->active = true;
    rat->position.y = hit.point.y;
    rat->state = RAT_SITTING;
    float heading = (float)((Random_00401000() & 0xFF) * kByteToRadians);
    rat->targetHeading = heading;
    rat->heading = heading;
    Clump_t* clump = ModelList_t_CloneByName_005BC300(&g_ModelList_006ECE38, g_RatModelName_00794A70.text);
    g_NumRats_007942AC++;
    rat->clump = clump;
}

// Checks one rat per frame: makes it twitch now and then, and removes it when it is more than 30
// units from the camera.
static void CheckOneRat(const Vec4* camera)
{
    RatData* rat = &g_Rats_007942F0[g_ClockUnknown_006ECE74 & 0xF];
    if (rat->active != 1) {
        return;
    }
    if ((Random_00401000() & 0xF) == 3) {
        rat->twitchStartTime = g_GameTimeMs_006ECE6C;
    }
    double z = (double)rat->position.z - camera->z;
    double x = (double)rat->position.x - camera->x;
    if (x * x + z * z > 900.0) {
        Clump_t* clump = rat->clump;
        rat->active = false;
        if (clump) {
            Clump_t_Destroy_005BC140(clump);
            rat->clump = nullptr;
        }
        g_NumRats_007942AC--;
    }
}

// A point up to 2.3 units (but at most three quarters of the way) from the rat to a place.
static Vec4 StepTowards(const RatData* rat, const Vec4* place, float distance)
{
    Vec4 target = rat->position;
    float part = (float)((double)2.3f / distance);
    if (!(part < 0.75f)) {
        part = 0.75f;
    }
    target.x = (float)(((double)place->x - rat->position.x) * part + target.x);
    target.z = (float)(((double)place->z - rat->position.z) * part + target.z);
    return target;
}

// Runs from the player: straight away from him, or else to one side, or else to the other.
static void RunFromPlayer(RatData* rat, float toPlayerX, float toPlayerZ, float distance)
{
    double scale = 3.0 / distance;
    double awayX = toPlayerX * scale;
    double awayZ = scale * toPlayerZ;

    Vec4 target = rat->position;
    target.x = (float)(target.x - awayX);
    target.z = (float)(target.z - awayZ);
    if (Rat_t_MoveTo_005EE9F0((Rat_t*)rat, target, RAT_RUNNING)) {
        return;
    }
    target = rat->position;
    target.x = (float)(target.x + awayZ);
    target.z = (float)(target.z - awayX);
    if (Rat_t_MoveTo_005EE9F0((Rat_t*)rat, target, RAT_RUNNING)) {
        return;
    }
    target = rat->position;
    target.x = (float)(target.x - awayZ);
    target.z = (float)(target.z + awayX);
    Rat_t_MoveTo_005EE9F0((Rat_t*)rat, target, RAT_RUNNING);
}

// Picks something to do for a rat that sits: go to the body, walk about, or join another rat.
static void MoveSittingRat(RatData* rat, int32_t index, float playerX, float playerZ)
{
    if (g_RatsHaveBody_007942B2) {
        const Vec4* body = &g_RatsBodyPosition_007942C0;
        float distance = DistanceXZ(rat->position.x, rat->position.z, body->x, body->z);
        if (distance < 10.0f) {
            if (1.0f < distance) {
                Rat_t_MoveTo_005EE9F0((Rat_t*)rat, StepTowards(rat, body, distance), RAT_RUNNING);
            }
            return;
        }
    }

    if (Random_00401000() & 8) {
        Vec4 target = rat->position;
        target.x = (float)(((Random_00401000() & 0xFF) - 128) * (double)0.03f + (double)0.01f + target.x);
        target.z = (float)(((Random_00401000() & 0xFF) - 128) * (double)0.03f + target.z);
        float x = (float)((double)playerX - target.x);
        float z = (float)((double)playerZ - target.z);
        if (3.0f < LengthXZ(x, z)) {
            Rat_t_MoveTo_005EE9F0((Rat_t*)rat, target, RAT_WALKING);
        }
        return;
    }

    float nearest = 1000.0f;
    int32_t nearestIndex = -1;
    for (int32_t i = 0; i < MAX_RATS; i++) {
        const RatData* other = &g_Rats_007942F0[i];
        if (i == index || !other->active) {
            continue;
        }
        float distance = DistanceXZ(rat->position.x, rat->position.z, other->position.x, other->position.z);
        if (nearest > distance) {
            nearest = distance;
            nearestIndex = i;
        }
    }
    if (nearest < 20.0f && 1.0f < nearest) {
        Vec4 target = StepTowards(rat, &g_Rats_007942F0[nearestIndex].position, nearest);
        float x = (float)((double)playerX - target.x);
        float z = (float)((double)playerZ - target.z);
        if (3.0f < LengthXZ(x, z)) {
            Rat_t_MoveTo_005EE9F0((Rat_t*)rat, target, RAT_RUNNING);
        }
    }
}

static float Blend(float from, float to, double part)
{
    return (float)(((double)to - from) * part + from);
}

// Moves a rat along the way to its target and lets its light change with it.
static void AdvanceRat(RatData* rat, uint32_t duration)
{
    uint32_t elapsed = g_GameTimeMs_006ECE6C - rat->moveStartTime;
    if (elapsed > duration) {
        rat->state = RAT_SITTING;
        rat->position = rat->targetPosition;
        return;
    }
    Vec4 way = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Sub_0060D830(&way, &rat->targetPosition, &rat->startPosition);
    Vec4 done = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Scale_0060D860(&done, &way, (float)(elapsed / (double)duration));
    Vec4 position = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Add_0060D800(&position, &rat->startPosition, &done);
    rat->position = position;

    // The light always takes two seconds, also when the rat runs and is there in 0.6 (sic).
    double part = elapsed / 2000.0;
    rat->colour.x = Blend(rat->startColour.x, rat->targetColour.x, part);
    rat->colour.y = Blend(rat->startColour.y, rat->targetColour.y, part);
    rat->colour.z = Blend(rat->startColour.z, rat->targetColour.z, part);
}

// Turns a rat towards its target heading, the short way round and at most 0.4 radians.
static void TurnRat(RatData* rat)
{
    const double pi = 3.1415927410125732;
    const double fullTurn = 6.2831854820251465;
    float turn = (float)((double)rat->targetHeading - rat->heading);
    while (turn < pi) {
        turn = (float)(turn + fullTurn);
    }
    while (turn > pi) {
        turn = (float)(turn - fullTurn);
    }
    if ((float)fabs(turn) < 0.4f) {
        rat->heading = rat->targetHeading;
    } else if (turn < 0.0f) {
        rat->heading = (float)(rat->heading - (double)0.4f);
    } else {
        rat->heading = (float)(rat->heading + (double)0.4f);
    }
}

// Updates the crows and the rats. Rats appear out of sight, gather at bodies and at each other,
// run from the player, and die when he steps on them.
// @fn 0x005F0EE0 void()
extern "C" void CVermin_t_Update_005F0EE0()
{
    const Vec4* camera = CameraRow(3);
    CVermin_t_UpdateCrows_005F0190();
    if ((g_ClockUnknown_006ECE74 & 0x3F) == 0x36) {
        FindBodyForRats(camera);
    }
    if (0.0f > g_Player_00789490->health) {
        g_RatsHaveBody_007942B2 = 1;
        g_RatsBodyPosition_007942C0 = *RootPosition(g_Player_00789490);
    }
    if (g_NumRats_007942AC < g_MaxRats_007942B4 && (g_ClockUnknown_006ECE74 & 0xF) == 6) {
        AddRat(camera);
    }
    CheckOneRat(camera);

    const Vec4* player = RootPosition(g_Player_00789490);
    const float playerX = player->x;
    const float playerZ = player->z;
    for (int32_t i = 0; i < MAX_RATS; i++) {
        RatData* rat = &g_Rats_007942F0[i];
        if (rat->active != 1) {
            continue;
        }
        float toPlayerX = (float)((double)playerX - rat->position.x);
        float toPlayerZ = (float)((double)playerZ - rat->position.z);
        float distance = LengthXZ(toPlayerX, toPlayerZ);
        switch (rat->state) {
        case RAT_SITTING:
            if (3.0f > distance && 0.0f <= g_Player_00789490->health) {
                RunFromPlayer(rat, toPlayerX, toPlayerZ, distance);
            } else if ((Random_00401000() & 0x3F) == 0x12 || g_LightningActive_00796136 != 0) {
                MoveSittingRat(rat, i, playerX, playerZ);
            }
            break;
        case RAT_WALKING:
            AdvanceRat(rat, 2000);
            break;
        case RAT_RUNNING:
            AdvanceRat(rat, 600);
            break;
        }
        TurnRat(rat);
        if (0.35f > distance && g_Player_00789490->health > 0.1f) {
            Rat_t_Kill_005EED00((Rat_t*)rat);
        }
    }
}

// ---------------------------------------------------------------------------------------------
// Rubbish blowing about

static void MoveToList(SheetData* sheet, SheetData* head)
{
    RubbishSheet_t_RemoveFromList_005F24F0(sheet);
    RubbishSheet_t_AddToList_005F24D0(sheet, head);
}

// Starts a whirlwind near the camera, if there is a place for it: under the open sky and with at
// least two units of room on all four sides. The sheets at rest within its reach go round it,
// the nearer the more often.
// @fn 0x005F2520 void()
extern "C" void CRubbish_t_StartWhirlwind_005F2520()
{
    Vec4 centre = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec4 direction = {0.0f, 0.0f, 0.0f, 0.0f};
    ColResult_t hit;
    ColResult_t_Constructor_004DEB10(&hit);
    centre = *CameraRow(3);
    direction = *CameraRow(2);
    NormaliseIfNotZero(&direction);

    // Around a point five units before the camera, up to six units off.
    Vec4 ahead = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Scale_0060D860(&ahead, &direction, 5.0f);
    Vec3_Add_0060D800(&centre, &centre, &ahead);
    float offset = (float)(RandomFloat_00401040() * 12.0 - 6.0);
    centre.x = (float)((double)offset + centre.x);
    offset = (float)(RandomFloat_00401040() * 12.0 - 6.0);
    centre.z = (float)((double)offset + centre.z);

    Vec4 end = centre;
    end.y = (float)(centre.y + 100.0);
    ColLine_t line;
    ColLine_t_ColLine_t_00415CF0(&line, &centre, &end);
    ResetResult(&hit);
    float distance = 1000.0f;
    if (ColLine_t_FindWorldHit_004D5BC0(&line, &hit, &distance)) {
        return;
    }

    // Look to all sides, each time as far as the reach left by the side before: nine units, or the
    // way to the last wall found. FindWorldHit takes and gives the square of the distance, so with
    // a limit of 9 it only finds walls within three units (sic).
    float reach = 9.0f;
    for (int32_t side = 0; side < 4; side++) {
        end = centre;
        switch (side) {
        case 0:
            end.x = (float)(centre.x + 9.0);
            break;
        case 1:
            end.x = (float)((double)centre.x - reach);
            break;
        case 2:
            end.z = (float)((double)reach + centre.z);
            break;
        case 3:
            end.z = (float)((double)centre.z - reach);
            break;
        }
        AT(Vec4, &line, 0x00) = centre;
        AT(Vec4, &line, 0x10) = end;
        ColLine_t_UpdateDirection_00414CD0(&line);
        if (side < 2) {
            ResetResult(&hit);
        } else {
            ColResult_t_Reset_00414C80(&hit);  // the same, but not compiled in place
        }
        distance = 9.0f;
        if (ColLine_t_FindWorldHit_004D5BC0(&line, &hit, &distance)) {
            reach = (float)sqrt(distance);
            if (2.0f > reach) {
                return;
            }
        }
    }

    SheetData* sheet = g_RestingSheetsHead_00795F60.next;
    while (sheet != &g_RestingSheetsTail_00795E58) {
        float x = (float)((double)sheet->restPosition.x - centre.x);
        float z = (float)((double)sheet->restPosition.z - centre.z);
        float toCentre = LengthXZ(x, z);
        if (!(reach > toCentre)) {
            sheet = sheet->next;
            continue;
        }
        sheet->moveStartTime = g_GameTimeMs_006ECE6C;
        sheet->moveDuration = (Random_00401000() & 0x7FF) + 10000;
        int32_t lift = Random_00401000() & 0x7FF;
        sheet->motion = MOTION_WHIRL;
        sheet->state = SHEET_MOVING;
        sheet->liftHeight = (float)(lift * (double)0.001f + 3.0);
        sheet->driftX = 0.0f;
        sheet->driftZ = 0.0f;
        sheet->movingPosition = sheet->restPosition;
        sheet->landingY = sheet->restPosition.y;
        sheet->whirlX = centre.x;
        sheet->whirlZ = centre.z;
        sheet->motion = MOTION_WHIRL;
        int32_t turns = (int32_t)((1.0 - (double)toCentre / reach) * 10.0);
        if (turns < 1) {
            turns = 1;
        }
        SheetData* next = sheet->next;
        sheet->whirlTurns = (uint8_t)turns;
        MoveToList(sheet, &g_MovingSheetsHead_00795F08);
        sheet = next;
    }
}

// Looks for ground below start on which a sheet can lie: not steep and of the right material.
// Gives the height just above it.
static bool FindGroundForSheet(const Vec4* start, const Vec4* end, float* height)
{
    ColLine_t line;
    SetLine(&line, start, end);
    ColResult_t hit;
    ColResult_t_Constructor_004DEB10(&hit);
    ResetResult(&hit);
    float distance = 1000.0f;
    if (!ColLine_t_FindWorldHit_004D5BC0(&line, &hit, &distance) || !(0.5f < hit.normal.y)) {
        return false;
    }
    int16_t material = (int16_t)ColResult_t_GetMaterial_004DEBD0(&hit);
    if (g_MaterialTypes_0077E918[material] == kMaterialType_NoRubbish) {
        return false;
    }
    *height = (float)(hit.point.y + (double)0.1f);
    return true;
}

// Takes a free sheet and lays it down round the camera: about 20 units away, or anywhere within 20
// for a burst.
static void PlaceSheet(SheetData* sheet, bool burst)
{
    int32_t random = Random_00401000() & 0xFF;
    float distance = burst ? (float)(random * 0.0784313753247261)
                           : (float)(random * 0.003921568859368563 + 19.0);
    float angle;
    if (Random_00401000() & 1) {
        angle = (float)((Random_00401000() & 0xFF) * kByteToRadians);
    } else {
        Vec4 direction = *CameraRow(2);
        direction.y = 0.0f;
        if (direction.x == 0.0f) {
            direction.x = 0.01f;
        }
        NormaliseIfNotZero(&direction);
        float ahead = 0.0f;
        if (direction.x != 0.0f || direction.z != 0.0f) {
            ahead = (float)atan2(direction.x, direction.z);
        }
        angle = (float)(((Random_00401000() & 0xFF) - 128) * 0.00390625 + ahead);
    }
    float sine = (float)sin(angle);
    sheet->restPosition.x = (float)((double)sine * distance + CameraRow(3)->x);
    float cosine = (float)cos(angle);
    float z = (float)((double)cosine * distance + CameraRow(3)->z);
    sheet->restPosition.z = z;

    Vec4 start = {sheet->restPosition.x, CameraRow(3)->y, z, 0.0f};
    Vec4 end = {start.x, (float)(start.y - 20.0), z, 0.0f};
    float ground;
    if (!FindGroundForSheet(&start, &end, &ground)) {
        return;
    }
    sheet->restPosition.y = ground;
    sheet->heading = (float)((Random_00401000() & 0xFF) * kByteToRadians);
    CRubbish_t_UpdateSinCos_005F1E60(sheet);
    sheet->state = SHEET_AT_REST;
    MoveToList(sheet, &g_RestingSheetsHead_00795F60);
}

// Moves a sheet that is in the air.
static void AdvanceSheet(SheetData* sheet, uint32_t elapsed, uint32_t duration)
{
    // Where it is in the curves: the step, and the part of the way to the next one.
    int32_t step = (int16_t)((elapsed << 4) / duration);
    int32_t stepLength = (int32_t)(duration >> 4);
    uint32_t sinceStep = elapsed - (uint32_t)(step * stepLength);
    float part = (float)((double)sinceStep / stepLength);
    float time = (float)((double)elapsed / duration);

    const SheetCurves* curves = &g_SheetCurves_006D8570[sheet->motion];
    double rest = 1.0 - part;
    float way = (float)((double)curves->way[step + 1] * part + curves->way[step] * rest);
    double height = (double)curves->height[step + 1] * part + curves->height[step] * rest;
    sheet->movingPosition.y = (float)((1.0 - time) * sheet->restPosition.y + (double)sheet->landingY * time
        + height * sheet->liftHeight);

    if (sheet->motion == MOTION_WHIRL) {
        float cosine = (float)cos((float)(time * (double)3.14f));
        float eased = (float)(0.5 - cosine * 0.5);  // slow at the start and the end
        float angle = (float)(sheet->whirlTurns * (double)6.28f * eased);
        float x = (float)((double)sheet->restPosition.x - sheet->whirlX);
        float z = (float)((double)sheet->restPosition.z - sheet->whirlZ);
        cosine = (float)cos(angle);
        float sine = (float)sin(angle);
        sheet->movingPosition.x = (float)((double)cosine * x + sheet->whirlX + (double)sine * z);
        sheet->movingPosition.z = (float)((double)cosine * z + sheet->whirlZ - (double)sine * x);
    } else {
        sheet->movingPosition.x = (float)((double)sheet->driftX * way + sheet->restPosition.x);
        sheet->movingPosition.z = (float)((double)way * sheet->driftZ + sheet->restPosition.z);
    }

    float delta = GetFrameDelta_004892F0();
    float heading = (float)((double)delta + delta + sheet->heading);
    sheet->heading = heading;
    if (heading > 6.28f) {
        sheet->heading = (float)(heading - (double)6.28f);
    }
    CRubbish_t_UpdateSinCos_005F1E60(sheet);
}

// Lets the wind take one random sheet now and then, the stronger the wind the more often.
static void BlowSheetAway()
{
    uint32_t frameMask;
    if (g_WindStrength_00796158 < 0.1f) {
        frameMask = 0x1F;
    } else if (g_WindStrength_00796158 < 0.4f) {
        frameMask = 7;
    } else if (g_WindStrength_00796158 < 0.7f) {
        frameMask = 1;
    } else {
        frameMask = 0;
    }
    if ((g_ClockUnknown_006ECE74 & frameMask) != 0) {
        return;
    }
    SheetData* sheet = &g_RubbishSheets_007953D8[Random_00401000() & (NUM_RUBBISH_SHEETS - 1)];
    if (sheet->state != SHEET_AT_REST) {
        return;
    }
    float wind = g_WindStrength_00796158;
    sheet->moveStartTime = g_GameTimeMs_006ECE6C;
    sheet->moveDuration = (uint32_t)(int64_t)(wind * 1500.0 + 1000.0);
    sheet->liftHeight = 0.2f;
    float drift = (float)(wind * 3.0);
    sheet->driftX = drift;
    sheet->driftZ = drift;

    Vec4 start = {(float)((double)drift + sheet->restPosition.x), (float)(sheet->restPosition.y + 3.0),
        (float)((double)drift + sheet->restPosition.z), 0.0f};
    Vec4 end = {start.x, (float)(start.y - 10.0), start.z, 0.0f};
    float ground;
    if (!FindGroundForSheet(&start, &end, &ground)) {
        return;
    }
    sheet->landingY = ground;
    float climb = (float)((double)ground - sheet->restPosition.y);
    if (!((float)fabs(climb) < 1.5f)) {
        return;
    }
    sheet->state = SHEET_MOVING;
    sheet->motion = MOTION_DRIFT;
    MoveToList(sheet, &g_MovingSheetsHead_00795F08);
    sheet->movingPosition = sheet->restPosition;
}

// Fades the sheets in or out, takes back the ones more than 20 units from the camera, lays down
// new ones, and moves those the wind has taken.
// @fn 0x005F2D00 void()
extern "C" void CRubbish_t_Update_005F2D00()
{
    int32_t alpha = g_RubbishAlpha_00795EAC;
    if (g_RubbishHidden_007953D5) {
        alpha -= 5;
        if (alpha < 0) {
            g_RubbishAlpha_00795EAC = 0;
            return;
        }
    } else {
        alpha += 5;
        if (alpha > 255) {
            alpha = 255;
        }
    }
    g_RubbishAlpha_00795EAC = alpha;
    if (alpha == 0) {
        return;
    }

    // When the frontend flag has just gone off, everything is laid out anew at once.
    bool burst = Sub_0053DEE0() == 0 && g_FrontendFlagBefore_007953D4 != 0;
    int32_t numToPlace = burst ? 30 : 1;
    g_FrontendFlagBefore_007953D4 = Sub_0053DEE0() != 0;

    int32_t first = (int32_t)(g_ClockUnknown_006ECE74 & 0xF) * 2;
    int32_t last = first + 2;
    if (burst) {
        first = 0;
        last = NUM_RUBBISH_SHEETS;
    }
    for (int32_t i = first; i < last; i++) {
        SheetData* sheet = &g_RubbishSheets_007953D8[i];
        if (sheet->state != SHEET_AT_REST) {
            continue;
        }
        const Vec4* camera = CameraRow(3);
        double z = (double)sheet->restPosition.z - camera->z;
        double x = (double)sheet->restPosition.x - camera->x;
        if (x * x + z * z > 400.0) {
            sheet->state = SHEET_FREE;
            MoveToList(sheet, &g_FreeSheetsHead_00795380);
        }
    }

    for (; numToPlace > 0; numToPlace--) {
        SheetData* sheet = g_FreeSheetsHead_00795380.next;
        if (sheet != &g_FreeSheetsTail_00795FB8 && g_RubbishAlpha_00795EAC != 0) {
            PlaceSheet(sheet, burst);
        }
    }

    SheetData* sheet = g_MovingSheetsHead_00795F08.next;
    while (sheet != &g_MovingSheetsTail_00795EB0) {
        uint32_t elapsed = g_GameTimeMs_006ECE6C - sheet->moveStartTime;
        uint32_t duration = sheet->moveDuration;
        if (elapsed < duration) {
            AdvanceSheet(sheet, elapsed, duration);
            sheet = sheet->next;
            continue;
        }
        SheetData* next = sheet->next;
        sheet->state = SHEET_AT_REST;
        sheet->restPosition.x = (float)((double)sheet->driftX + sheet->restPosition.x);
        sheet->unknown48 = sheet->unknown49;
        sheet->motion = MOTION_NONE;
        sheet->restPosition.z = (float)((double)sheet->driftZ + sheet->restPosition.z);
        sheet->restPosition.y = sheet->landingY;
        MoveToList(sheet, &g_RestingSheetsHead_00795F60);
        sheet = next;
    }

    if (g_WindStrength_00796158 > 0.15f && (g_ClockUnknown_006ECE74 & 0x7F) == 0x4C) {
        CRubbish_t_StartWhirlwind_005F2520();
    }
    BlowSheetAway();
}
