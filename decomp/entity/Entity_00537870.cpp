// The scripted helicopter (searchlight, player detection, named flight points and paths), model lists,
// scripted searchlights and a few entity setters used by the script commands.
#include "mh2/types.h"
#include "mh2/call.h"
#include "mh2/crt.h"
#include "mh2/math.h"
#include "mh2/classes/CEntity.h"
#include "mh2/classes/CEntityLight.h"
#include "mh2/classes/CTrigger.h"
#include "mh2/classes/Clump_t.h"
#include "mh2/classes/Frame_t.h"
#include "mh2/classes/HeliDetector_t.h"
#include "mh2/classes/HeliPath_t.h"
#include "mh2/classes/HeliPoint_t.h"
#include "mh2/classes/HeliSearchlight_t.h"
#include "mh2/classes/LightCone_t.h"
#include "mh2/classes/ListItem_t.h"
#include "mh2/classes/ModelEntry_t.h"
#include "mh2/classes/ModelList_t.h"
#include "mh2/classes/PtrListNode_t.h"
#include "mh2/classes/PtrList_t.h"
#include "mh2/classes/SearchLight_t.h"
#include "mh2/classes/StringHashMap_t.h"
#include "mh2/classes/String_t.h"
#include "mh2/classes/neo_CHelicopter.h"

// What StringHashMap_t_Find returns for the two helicopter maps.
struct HeliPointEntry {
    HeliPoint_t* point;
    const char* name;
};
struct HeliPathEntry {
    HeliPath_t* path;
    const char* name;
};

// Node of the circular list walked by ModelList_t_ForAllClumps; the list itself is the end marker.
struct ClumpListNode {
    ClumpListNode* next;
    ClumpListNode* prev;
    void* clump;
};

extern "C" {
extern bool g_PlayerSpottedByHeli_00759318;
extern StringHashMap_t g_HeliPoints_00759320;
extern StringHashMap_t g_HeliPaths_00759420;
extern PtrListNode_t* g_ShotListHead_0077B660;    // head of the PtrList_t at 0077B65C
extern PtrListNode_t* g_ShotListCursor_0077B668;  // cursor of the same list
extern TextureDictionary_t* g_SharedTexDictionary_0078B2B0;  // never destroyed with a model list
extern uint32_t g_GameTimeMs_006ECE6C;

word_t Mem_Alloc_00580ED0(word_t size);
void Mem_Free_00580EF0(void* memory);
void Vec3_Sub_0060D830(float* out, const float* a, const float* b);
float Vec3_Length_0060DA40(const float* v);

void* String_t_String_t_005FDA60(String_t* self);
void String_t_Dtor_005FDB40(String_t* self);
void* String_t_AssignString_005FDD40(String_t* self, const String_t* source);
String_t* CStrId_t_SetString_005FDD60(String_t* self, const char* text);

// @abi 0x00539D70 eax(ecx,s0)
void* StringHashMap_t_Find_00539D70(StringHashMap_t* self, const char* const* name);
// @abi 0x0053A690 void(ecx,s0,s1)
void StringHashMap_t_Insert_0053A690(StringHashMap_t* self, const void* value, const char* const* name);

void CEntity_SetPosition_004E8620(CEntity* self, const Vec4* position, int32_t resetPhysics);
// @abi 0x005DFCC0 eax(s0,s1)
int32_t TriggerEntityEvent_005DFCC0(CEntity* entity, int32_t eventId);
// @abi 0x0052D410 void(ecx)
void CEntityLight_TurnOn_0052D410(CEntityLight* self);
// @abi 0x0052D490 void(ecx)
void CEntityLight_TurnOff_0052D490(CEntityLight* self);

// @abi 0x00537450 st0()
float GetBobOffset_00537450();
void* HeliDetector_t_SetDetector_00537410(HeliDetector_t* self, void* target, float tolerance, word_t enabled);
void HeliSearchlight_t_SetTargetPosition_00537260(HeliSearchlight_t* self, const float* position, bool lookAt);
// @abi 0x00537BA0 void(ecx,s0)
void HeliSearchlight_t_AimLight_00537BA0(HeliSearchlight_t* self, const float* position);
// @abi 0x00538580 al(ecx,s0)
bool HeliSearchlight_t_IsEntityInBeam_00538580(HeliSearchlight_t* self, CEntity* entity);
void* HeliPoint_t_HeliPoint_t_00537A50(HeliPoint_t* self, float x, float y, float z, bool stop);
// @abi 0x0053A270 al(ecx,s0)
bool HeliPath_t_Parse_0053A270(HeliPath_t* self, const char* pointNames);
void* ListItem_t_ListItem_t_0057A1D0(ListItem_t* self);
void Sub_005386B0(neo_CHelicopter* self);
void CHelicopter_SetSearchlightLookAt_00537880(neo_CHelicopter* self, const float* position);

// @abi 0x005BBC40 eax(ecx,s0,s1)
Clump_t* Clump_t_ForAllAtomics_005BBC40(Clump_t* self, void* callback, void* data);
// @abi 0x005BBC90 eax(s0)
int32_t Clump_t_ReleaseAllGeometry_005BBC90(Clump_t* clump);
// @abi 0x005BC140 eax(s0)
int32_t Clump_t_Destroy_005BC140(Clump_t* clump);
void* Clump_t_Clone_005BC110(Clump_t* self);
void Clump_t_ForAllAtomicMaterialsCB_005BC1A0(uint8_t* atomic);
void* Frame_t_GetName_005C07A0(Frame_t* self);
// @abi 0x005CA550 al(s0,s1)
bool TextureDictionary_t_Destroy_005CA550(TextureDictionary_t* dictionary, word_t unused);

// @abi 0x005F9B40 st0(ecx,s0)
float LightCone_t_GetIntensityAtPoint_005F9B40(LightCone_t* self, const Vec4* point);
}

static const int32_t kEventHeliSpottedTarget = 0x5F;
static const int32_t kSearchlightFollowEntity = 2;
static const int32_t kSearchLightLookAt = 2;
static const uint8_t kHeliPointStop = 1;
static const char* const kDefaultHeliPath = "_default_heli_path_";

static inline HeliSearchlight_t* SearchlightOf(neo_CHelicopter* heli)
{
    return (HeliSearchlight_t*)heli->searchlight;
}

static inline HeliDetector_t* DetectorOf(neo_CHelicopter* heli)
{
    return (HeliDetector_t*)heli->detector;
}

static inline const Vec4* PositionOf(const CEntity* entity)
{
    return (const Vec4*)((Clump_t*)entity->clump)->rootFrame->local.m[3];
}

// ---- Helicopter: searchlight and detection -------------------------------------------------------

// Makes the searchlight follow an entity, remembered by name.
// @fn 0x00537870 void(ecx,s0)
extern "C" void CHelicopter_SetSearchlightFollowEntity_00537870(neo_CHelicopter* self, CEntity* entity)
{
    HeliSearchlight_t* searchlight = SearchlightOf(self);
    searchlight->mode = kSearchlightFollowEntity;
    String_t_AssignString_005FDD40((String_t*)&searchlight->targetName, (const String_t*)&entity->name);
    searchlight->changed = true;
}

// Chooses the entity the helicopter looks for and starts looking.
// @fn 0x005378A0 void(ecx,s0)
extern "C" void CHelicopter_SetDetectTarget_005378A0(neo_CHelicopter* self, CEntity* target)
{
    HeliDetector_t settings;
    *DetectorOf(self) = *(HeliDetector_t*)HeliDetector_t_SetDetector_00537410(&settings, target, 0.5f, 1);
    DetectorOf(self)->enabled = true;
}

// Turns the approach option on, with a detection tolerance, or off. Turning it on needs a target.
// @fn 0x005378F0 al(ecx,s0,s1)
extern "C" bool CHelicopter_SetDetectOption_005378F0(neo_CHelicopter* self, float tolerance, int32_t enable)
{
    if (!enable) {
        self->approachOption = false;
        return false;
    }
    HeliDetector_t* detector = DetectorOf(self);
    if (!detector->target) {
        return false;
    }
    detector->tolerance = tolerance;
    detector->enabled = true;
    self->approachOption = true;
    return true;
}

// Limits how far the helicopter turns, in degrees; negative means no limit.
// @fn 0x00537920 al(ecx,s0)
extern "C" bool CHelicopter_SetMaxTurnAngle_00537920(neo_CHelicopter* self, float degrees)
{
    if (degrees < 0.0f) {
        degrees = 180.0f;
    }
    self->maxTurnAngle = degrees;
    return true;
}

// Name of the flight point the helicopter has reached, or null while it is moving or has none.
// @fn 0x005379F0 eax(ecx)
extern "C" char* CHelicopter_GetArrivedPointName_005379F0(neo_CHelicopter* self)
{
    if (((String_t*)&self->pointName)->length != 0 && !self->isMoving) {
        return self->pointName;
    }
    return nullptr;
}

// @fn 0x00537A10 al(ecx)
extern "C" bool CHelicopter_PausePath_00537A10(neo_CHelicopter* self)
{
    if (self->pathActive != 1) {
        return false;
    }
    self->pathPaused = 1;
    self->pathActive = 0;
    String_t_Dtor_005FDB40((String_t*)&self->pointName);
    return true;
}

// ---- Helicopter paths ---------------------------------------------------------------------------

// Destroys the array of point names (a new[] array, its length stored in front). Leaves the pointer set.
// @fn 0x00537A80 void(ecx)
extern "C" void HeliPath_t_FreePoints_00537A80(HeliPath_t* self)
{
    String_t* points = self->points;
    if (!points) {
        return;
    }
    int32_t* allocation = (int32_t*)points - 1;
    for (int32_t i = *allocation - 1; i >= 0; i--) {
        String_t_Dtor_005FDB40(&points[i]);
    }
    Mem_Free_00580EF0(allocation);
}

// @fn 0x00537AC0 eax(ecx,s0)
extern "C" char* HeliPath_t_GetPointName_00537AC0(HeliPath_t* self, uint32_t index)
{
    if (index >= self->count) {
        return nullptr;
    }
    return self->points[index].text;
}

// @fn 0x00537AE0 eax(ecx)
extern "C" HeliSearchlight_t* HeliSearchlight_t_HeliSearchlight_t_00537AE0(HeliSearchlight_t* self)
{
    self->mode = 0;
    for (int i = 0; i < 4; i++) {
        self->target[i] = 0.0f;
        AT(float, self, 0x18 + i * 4) = 0.0f;
        AT(float, self, 0x28 + i * 4) = 0.0f;
    }
    String_t_String_t_005FDA60((String_t*)&self->targetName);
    self->light = nullptr;
    String_t_String_t_005FDA60((String_t*)&self->lightName);

    AT(float, self, 0x4C) = 1.0f;
    self->jitterMax = 0.0f;
    self->jitterSpeedMax = 0.05f;
    self->jitterRange = 1.0f;
    for (int i = 0; i < 4; i++) {
        self->jitterVelocity[i] = 0.0f;
        self->jitterOffset[i] = 0.0f;
    }
    // A vector (0, 0, 1, 0); the word after it is left alone.
    AT(float, self, 0x7C) = 0.0f;
    AT(float, self, 0x80) = 0.0f;
    AT(float, self, 0x84) = 1.0f;
    AT(float, self, 0x88) = 0.0f;
    for (int i = 0; i < 4; i++) {
        AT(float, self, 0x90 + i * 4) = 0.0f;
    }
    self->changed = false;
    return self;
}

// Places the helicopter; the entity itself is drawn a little higher or lower as it bobs.
// @fn 0x005386F0 void(ecx,s0,s1)
extern "C" void CHelicopter_SetPosition_005386F0(neo_CHelicopter* self, const Vec4* position, int32_t /*resetPhysics*/)
{
    Vec4 bobbed = *position;
    self->currentPosition[0] = position->x;
    self->currentPosition[1] = position->y;
    self->currentPosition[2] = position->z;
    self->currentPosition[3] = position->w;
    bobbed.y = GetBobOffset_00537450() + bobbed.y;
    CEntity_SetPosition_004E8620(self, &bobbed, 0);
    self->positionSet = true;
}

// Checks whether the target is in the searchlight's beam and tells the scripts when it first is.
// @fn 0x00539110 void(ecx)
extern "C" void CHelicopter_UpdateDetection_00539110(neo_CHelicopter* self)
{
    HeliDetector_t* detector = DetectorOf(self);
    g_PlayerSpottedByHeli_00759318 = false;
    if (detector->enabled && detector->target
        && HeliSearchlight_t_IsEntityInBeam_00538580(SearchlightOf(self), (CEntity*)detector->target)) {
        if (!self->targetSpotted) {
            TriggerEntityEvent_005DFCC0(self, kEventHeliSpottedTarget);
            self->targetSpotted = true;
        }
        g_PlayerSpottedByHeli_00759318 = true;
        return;
    }
    self->targetSpotted = false;
}

// @fn 0x005399F0 void(ecx,s0)
extern "C" void CHelicopter_SetSearchlightTargetAndAim_005399F0(neo_CHelicopter* self, const float* position)
{
    HeliSearchlight_t* searchlight = SearchlightOf(self);
    HeliSearchlight_t_SetTargetPosition_00537260(searchlight, position, false);
    HeliSearchlight_t_AimLight_00537BA0(searchlight, position);
}

// Distance on the ground between an entity and the searchlight's light; height is ignored.
// @fn 0x00539A10 st0(ecx,s0)
extern "C" float CHelicopter_GetFlatDistanceToSearchlight_00539A10(neo_CHelicopter* self, CEntity* entity)
{
    Vec4 entityPosition = *PositionOf(entity);
    Vec4 lightPosition = *PositionOf(SearchlightOf(self)->light);
    entityPosition.y = 0.0f;
    lightPosition.y = 0.0f;
    Vec4 difference = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Sub_0060D830(&difference.x, &entityPosition.x, &lightPosition.x);
    return Vec3_Length_0060DA40(&difference.x);
}

// @fn 0x00539CF0 eax(ecx,s0:b)
extern "C" neo_CHelicopter* CHelicopter_ScalarDeletingDtor_00539CF0(neo_CHelicopter* self, uint8_t flags)
{
    Sub_005386B0(self);
    if (flags & 1) {
        Mem_Free_00580EF0(self);
    }
    return self;
}

// Points the searchlight at a position, at once or by turning towards it.
// @fn 0x00539D10 void(ecx,s0,s1:b)
extern "C" void CHelicopter_SetSearchlightTarget_00539D10(neo_CHelicopter* self, const float* position, bool atOnce)
{
    if (atOnce) {
        CHelicopter_SetSearchlightTargetAndAim_005399F0(self, position);
    } else {
        HeliSearchlight_t_SetTargetPosition_00537260(SearchlightOf(self), position, false);
    }
}

// @fn 0x00539E20 eax(s0)
extern "C" HeliPoint_t* FindHeliPoint_00539E20(const char* name)
{
    HeliPointEntry* entry = (HeliPointEntry*)StringHashMap_t_Find_00539D70(&g_HeliPoints_00759320, &name);
    return entry ? entry->point : nullptr;
}

// @fn 0x00539E40 eax(s0)
extern "C" HeliPath_t* FindHeliPath_00539E40(const char* name)
{
    HeliPathEntry* entry = (HeliPathEntry*)StringHashMap_t_Find_00539D70(&g_HeliPaths_00759420, &name);
    return entry ? entry->path : nullptr;
}

// Sends the helicopter to a named point. It slows down there if asked to, or if the point is a stop.
// @fn 0x00539ED0 al(ecx,s0,s1:b,s2:b)
extern "C" bool CHelicopter_FlyToPoint_00539ED0(neo_CHelicopter* self, const char* pointName, bool snap, bool slowDown)
{
    HeliPoint_t* point = FindHeliPoint_00539E20(pointName);
    if (!point) {
        return false;
    }
    for (int i = 0; i < 4; i++) {
        self->targetPosition[i] = point->position[i];
    }
    self->isMoving = true;
    self->snapToTarget = snap;
    self->slowAtTarget = slowDown || (point->flags & kHeliPointStop);
    CStrId_t_SetString_005FDD60((String_t*)&self->pointName, pointName);
    return true;
}

// Starts flying a named path from its first point, with the searchlight on lookAt.
// @fn 0x00539F50 al(ecx,s0,s1:b,s2)
extern "C" bool CHelicopter_StartPath_00539F50(neo_CHelicopter* self, const char* pathName, bool loops, const float* lookAt)
{
    HeliPath_t* path = FindHeliPath_00539E40(pathName);
    if (!path) {
        return false;
    }
    self->pathActive = 1;
    self->pathPaused = 0;
    CStrId_t_SetString_005FDD60((String_t*)&self->pathName, pathName);
    self->pathLoops = loops;
    self->pathIndex = 0;
    for (int i = 0; i < 4; i++) {
        self->pathLookAt[i] = lookAt[i];
    }
    bool isLastPoint = (uint32_t)self->pathIndex == path->count - 1;
    CHelicopter_FlyToPoint_00539ED0(self, HeliPath_t_GetPointName_00537AC0(path, self->pathIndex), false, isLastPoint);
    CHelicopter_SetSearchlightLookAt_00537880(self, self->pathLookAt);
    return true;
}

// Registers a named flight point. A name starting with ~ marks a point to stop at.
// @fn 0x0053A810 al(s0,s1,s2,s3)
extern "C" bool AddHeliPoint_0053A810(const char* name, float x, float y, float z)
{
    if (!name || !*name) {
        return false;
    }
    bool stop = false;
    if (*name == '~') {
        name++;
        stop = true;
    }
    HeliPoint_t* point = (HeliPoint_t*)Mem_Alloc_00580ED0(sizeof(HeliPoint_t));
    if (point) {
        point = (HeliPoint_t*)HeliPoint_t_HeliPoint_t_00537A50(point, x, y, z, stop);
    }
    StringHashMap_t_Insert_0053A690(&g_HeliPoints_00759320, &point, &name);
    return true;
}

// Creates a named path from a comma separated list of point names, or replaces the points of an
// existing one. A new path that does not parse is leaked, and a failed allocation is not caught.
// @fn 0x0053A8A0 al(s0,s1)
extern "C" bool AddHeliPath_0053A8A0(const char* name, const char* pointNames)
{
    HeliPathEntry* entry = (HeliPathEntry*)StringHashMap_t_Find_00539D70(&g_HeliPaths_00759420, &name);
    if (entry) {
        return HeliPath_t_Parse_0053A270(entry->path, pointNames);
    }
    HeliPath_t* path = (HeliPath_t*)Mem_Alloc_00580ED0(sizeof(HeliPath_t));
    if (path) {
        // The path's constructor only clears its two words, so it was merged with ListItem_t's.
        path = (HeliPath_t*)ListItem_t_ListItem_t_0057A1D0((ListItem_t*)path);
    }
    if (!HeliPath_t_Parse_0053A270(path, pointNames)) {
        return false;
    }
    StringHashMap_t_Insert_0053A690(&g_HeliPaths_00759420, &path, &name);
    return true;
}

// Flies an unnamed path given as a list of points.
// @fn 0x0053A910 al(ecx,s0,s1:b,s2)
extern "C" bool CHelicopter_StartDefaultPath_0053A910(neo_CHelicopter* self, const char* pointNames, bool loops,
                                                      const float* lookAt)
{
    if (!AddHeliPath_0053A8A0(kDefaultHeliPath, pointNames)) {
        return false;
    }
    CHelicopter_StartPath_00539F50(self, kDefaultHeliPath, loops, lookAt);
    return true;
}

// ---- Entities told about a shot -----------------------------------------------------------------

// Next object of the list, moving the shared cursor past it so the object may leave the list.
static CEntity* NextShotListener()
{
    PtrListNode_t* node = g_ShotListCursor_0077B668;
    if (!node) {
        return nullptr;
    }
    g_ShotListCursor_0077B668 = node->next;
    return (CEntity*)node->data;
}

// Called before a shot is traced. Objects whose word at 1B8 is 0x1001 are left out (?).
// @fn 0x005B6E30 void()
extern "C" void Sub_005B6E30()
{
    g_ShotListCursor_0077B668 = g_ShotListHead_0077B660;
    while (CEntity* entity = NextShotListener()) {
        if (AT(int32_t, entity, 0x1B8) != 0x1001) {
            CallThis<void>(VFUNC(entity, 0xAC), entity);
        }
    }
}

// Called once the shot is done; the counterpart of the function above, without its exception.
// @fn 0x005B6E90 void()
extern "C" void Sub_005B6E90()
{
    g_ShotListCursor_0077B668 = g_ShotListHead_0077B660;
    while (CEntity* entity = NextShotListener()) {
        CallThis<void>(VFUNC(entity, 0xB0), entity);
    }
}

// ---- Model lists --------------------------------------------------------------------------------

// @fn 0x005BC1C0 void(ecx)
extern "C" void ModelList_t_ReleaseAllGeometry_005BC1C0(ModelList_t* self)
{
    if (!self->entries) {
        return;
    }
    for (int32_t i = 0; i < self->count; i++) {
        Clump_t_ReleaseAllGeometry_005BBC90(self->entries[i].clump);
    }
}

// Compares two model names over at most 23 characters. If b is exactly 22 characters long, a may be
// longer (b is a frame's name, probably cut to that length (?)); the reverse does not match.
// @fn 0x005BC200 eax(s0,s1,s2:b)
extern "C" int32_t ModelList_t_CompareName_005BC200(const char* a, const char* b, bool ignoreCase)
{
    for (uint32_t i = 0; i <= 22; i++) {
        if (b[i] == '\0' && (a[i] == '\0' || i == 22)) {
            return 1;
        }
        bool same;
        if (ignoreCase) {
            int lowerA = tolower((signed char)a[i]);
            same = lowerA == tolower((signed char)b[i]);
        } else {
            same = a[i] == b[i];
        }
        if (!same) {
            return 0;
        }
    }
    return 1;
}

// Runs the all-materials callback over every atomic of every model.
// @fn 0x005BC270 void(ecx)
extern "C" void Sub_005BC270(ModelList_t* self)
{
    for (int32_t i = 0; i < self->count; i++) {
        Clump_t_ForAllAtomics_005BBC40(self->entries[i].clump, (void*)&Clump_t_ForAllAtomicMaterialsCB_005BC1A0, nullptr);
    }
}

// Finds a model by the name of its root frame, ignoring case.
// @fn 0x005BC2B0 eax(ecx,s0)
extern "C" ModelEntry_t* ModelList_t_FindByName_005BC2B0(ModelList_t* self, const char* name)
{
    for (int32_t i = 0; i < self->count; i++) {
        ModelEntry_t* entry = &self->entries[i];
        const char* modelName = (const char*)Frame_t_GetName_005C07A0(entry->clump->rootFrame);
        if (ModelList_t_CompareName_005BC200(name, modelName, true)) {
            return entry;
        }
    }
    return nullptr;
}

// @fn 0x005BC300 eax(ecx,s0)
extern "C" Clump_t* ModelList_t_CloneByName_005BC300(ModelList_t* self, const char* name)
{
    ModelEntry_t* entry = ModelList_t_FindByName_005BC2B0(self, name);
    if (!entry) {
        return nullptr;
    }
    return (Clump_t*)Clump_t_Clone_005BC110(entry->clump);
}

// Frees the models and their textures. Models that share one block (clumpData) go with it;
// otherwise each clump is destroyed. clumpData keeps its stale pointer.
// @fn 0x005BC330 void(ecx)
extern "C" void ModelList_t_Unload_005BC330(ModelList_t* self)
{
    if (self->clumpData) {
        ModelList_t_ReleaseAllGeometry_005BC1C0(self);
        Mem_Free_00580EF0(self->clumpData);
        Mem_Free_00580EF0(self->entries);
        self->entries = nullptr;
    } else if (self->entries) {
        for (int32_t i = 0; i < self->count; i++) {
            ModelEntry_t* entry = &self->entries[i];
            Clump_t_ForAllAtomics_005BBC40(entry->clump, (void*)&Clump_t_ForAllAtomicMaterialsCB_005BC1A0, nullptr);
            Clump_t_ReleaseAllGeometry_005BBC90(entry->clump);
            Clump_t_Destroy_005BC140(entry->clump);
        }
        Mem_Free_00580EF0(self->entries);
        self->entries = nullptr;
    }

    if (self->texDictionary) {
        if (self->texDictionary != g_SharedTexDictionary_0078B2B0) {
            TextureDictionary_t_Destroy_005CA550(self->texDictionary, 0);
        }
        self->texDictionary = nullptr;
    }
}

// Calls callback(clump, data) for every clump of a loaded file until one call returns 0.
// Works on a circular linked list, not on a ModelList_t.
// @fn 0x005BC510 void(ecx,s0,s1)
extern "C" void ModelList_t_ForAllClumps_005BC510(ClumpListNode* self, void* callback, void* data)
{
    for (ClumpListNode* node = self->next; node != self; node = node->next) {
        if (!CallC<int32_t>(callback, node->clump, data)) {
            break;
        }
    }
}

// ---- Script helpers -----------------------------------------------------------------------------

// Whether the entity was in the trigger last frame. Walks with the list's own cursor.
// @fn 0x005D2AD0 eax(ecx,s0)
extern "C" int32_t CTrigger_WasEntityInside_005D2AD0(CTrigger* self, CEntity* entity)
{
    PtrList_t* list = self->previousEntities;
    list->cursor = list->head;
    while (list->cursor && list->cursor->data) {
        if (list->cursor->data == entity) {
            return 1;
        }
        list->cursor = list->cursor->next;
    }
    return 0;
}

// Clears entity flag 0x8000 when on, sets it when off.
// @fn 0x005DA0F0 void(ecx,s0:b)
extern "C" void SetFlag8000_005DA0F0(CEntity* self, bool on)
{
    if (on) {
        self->flags &= ~0x8000u;
    } else {
        self->flags |= 0x8000u;
    }
}

// Switches the helicopter's searchlight on or off; the only caller checks for a helicopter.
// @fn 0x005DA180 void(ecx,s0)
extern "C" void SetLightOn_005DA180(neo_CHelicopter* self, int32_t on)
{
    CEntityLight* light = SearchlightOf(self)->light;
    if (!light) {
        return;
    }
    if (on) {
        CEntityLight_TurnOn_0052D410(light);
    } else {
        CEntityLight_TurnOff_0052D490(light);
    }
}

// Stores a script value that must not be zero. The next function belongs to the same command.
// @fn 0x005DA1B0 void(ecx,s0)
extern "C" void Sub_005DA1B0(CEntity* self, float value)
{
    if (value == 0.0f) {
        value = 0.01f;
    }
    AT(float, self, 0x1164) = value;
}

// Stores a script value limited to 0..1.
// @fn 0x005DA1E0 void(ecx,s0)
extern "C" void Sub_005DA1E0(CEntity* self, float value)
{
    if (value > 1.0f) {
        value = 1.0f;
    } else if (value < 0.0f) {
        value = 0.0f;
    }
    AT(float, self, 0x1170) = value;
}

// Stores 1 / value in two neighbouring fields.
// @fn 0x005DA230 void(ecx,s0)
extern "C" void Sub_005DA230(CEntity* self, float value)
{
    float inverse = 1.0f / value;
    AT(float, self, 0x2DC) = inverse;
    AT(float, self, 0x2D8) = inverse;
}

// ---- Scripted searchlights ----------------------------------------------------------------------

// @fn 0x005F8DF0 eax(ecx)
extern "C" SearchLight_t* SearchLight_t_SearchLight_t_005F8DF0(SearchLight_t* self)
{
    static const float kUp[4] = {0.0f, 1.0f, 0.0f, 0.0f};

    self->angle = 0.1f;  // set again by Init
    self->mode = 0;
    for (int i = 0; i < 4; i++) {
        AT(float, self, 0x8 + i * 4) = 0.0f;
        self->target[i] = kUp[i];
        self->aimPosition[i] = kUp[i];
        self->moveStartPosition[i] = kUp[i];
    }
    self->turnTime = 1.0f;
    self->entity = nullptr;
    AT(float, self, 0x30) = 0.0f;
    self->moveStartTime = 0.0f;
    self->cone = nullptr;
    return self;
}

// Starts turning the light towards a position, and switches its cone on.
// @fn 0x005F8F40 void(ecx,s0,s1,s2,s3)
extern "C" void SearchLight_t_LookAt_005F8F40(SearchLight_t* self, float x, float y, float z, float w)
{
    if (self->cone) {
        self->cone->enabled = 1;
    }
    self->mode = kSearchLightLookAt;
    for (int i = 0; i < 4; i++) {
        self->moveStartPosition[i] = self->aimPosition[i];
    }
    self->target[0] = x;
    self->target[1] = y;
    self->target[2] = z;
    self->target[3] = w;
    self->moveStartTime = (float)((double)g_GameTimeMs_006ECE6C / 1000.0);
}

// Whether the light's cone reaches the entity at some height above its origin.
// @fn 0x005F8FC0 al(ecx,s0,s1)
extern "C" bool SearchLight_t_CanSeeEntity_005F8FC0(SearchLight_t* self, CEntity* entity, float heightOffset)
{
    if (!self->mode) {
        return false;
    }
    Vec4 point = *PositionOf(entity);
    point.y += heightOffset;
    if (!self->cone) {
        return false;
    }
    return LightCone_t_GetIntensityAtPoint_005F9B40(self->cone, &point) > 0.0f;
}
