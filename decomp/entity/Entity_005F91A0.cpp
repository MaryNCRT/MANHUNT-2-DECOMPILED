// Scripted searchlights: turning the beam towards a point, and the test against all lights.
#include "mh2/types.h"
#include "mh2/math.h"
#include "mh2/classes/CEntity.h"
#include "mh2/classes/SearchLight_t.h"
#include "mh2/classes/StringHashMap_t.h"

struct SearchLightEntry {
    SearchLight_t* light;
    const char* name;
};

// One bucket of the searchlight map: a std::vector<SearchLightEntry>.
struct SearchLightBucket {
    word_t unused;
    SearchLightEntry* begin;
    SearchLightEntry* end;
    SearchLightEntry* capacityEnd;
};

struct SearchLightIterator {
    StringHashMap_t* map;
    int32_t bucket;
    int32_t item;
};

enum { kSearchLightBuckets = 16 };

extern "C" {
extern uint32_t g_GameTimeMs_006ECE6C;
extern StringHashMap_t g_SearchLights_00796E88;

// @abi 0x0060D800 void(s0,s1,s2)
void Vec3_Add_0060D800(void* out, const void* a, const void* b);
// @abi 0x0060D830 void(s0,s1,s2)
void Vec3_Sub_0060D830(void* out, const void* a, const void* b);
// @abi 0x0060D860 void(s0,s1,s2)
void Vec3_Scale_0060D860(void* out, const void* a, float scale);
// @abi 0x00618954 void()
void _invalid_parameter_noinfo_00618954();
// @abi 0x005F8FC0 al(ecx,s0,s1)
bool SearchLight_t_CanSeeEntity_005F8FC0(SearchLight_t* self, CEntity* entity, float heightOffset);
// @abi 0x005F9030 void(ecx)
void StringHashMap_t_First_005F9030(SearchLightIterator* self);
// @abi 0x005F9D40 al(ecx)
bool StringHashMap_t_Next_005F9D40(SearchLightIterator* self);
}

// Moves the point the light is aimed at from where the turn began towards a position, over
// turnTime seconds. True once it has arrived.
// @fn 0x005F91A0 al(ecx,s0)
extern "C" bool SearchLight_t_MoveTargetTowards_005F91A0(SearchLight_t* self, const Vec4* position)
{
    float now = (float)((double)g_GameTimeMs_006ECE6C / 1000.0);
    float progress = (float)(((double)now - self->moveStartTime) / self->turnTime);
    if (progress < 0.0f) {
        progress = 0.0f;
    } else if (progress > 1.0f) {
        progress = 1.0f;
    }

    // The vector functions leave w alone, so it stays 0.
    Vec4 path = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Sub_0060D830(&path, position, self->moveStartPosition);
    Vec4 step = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Scale_0060D860(&step, &path, progress);
    Vec4 aim = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Add_0060D800(&aim, self->moveStartPosition, &step);

    self->aimPosition[0] = aim.x;
    self->aimPosition[1] = aim.y;
    self->aimPosition[2] = aim.z;
    self->aimPosition[3] = aim.w;
    return progress == 1.0f;
}

// The entry the iterator is at, or null past the end.
static const SearchLightEntry* CurrentSearchLight(const SearchLightIterator* it)
{
    if (!it->map || it->bucket >= kSearchLightBuckets) {
        return nullptr;
    }
    const SearchLightBucket* bucket = (const SearchLightBucket*)it->map + it->bucket;
    int32_t count = bucket->begin ? (int32_t)(bucket->end - bucket->begin) : 0;
    if (it->item >= count) {
        return nullptr;
    }
    if (!bucket->begin || (uint32_t)it->item >= (uint32_t)count) {
        _invalid_parameter_noinfo_00618954();  // checked vector access
    }
    return &bucket->begin[it->item];
}

// Whether any searchlight reaches the entity at some height above its origin.
// @fn 0x005F95C0 al(s0,s1)
extern "C" bool IsSeenByAnySearchLight_005F95C0(CEntity* entity, float heightOffset)
{
    SearchLightIterator it = {&g_SearchLights_00796E88, 0, 0};
    StringHashMap_t_First_005F9030(&it);
    while (const SearchLightEntry* entry = CurrentSearchLight(&it)) {
        if (SearchLight_t_CanSeeEntity_005F8FC0(entry->light, entity, heightOffset)) {
            return true;
        }
        StringHashMap_t_Next_005F9D40(&it);
    }
    return false;
}
