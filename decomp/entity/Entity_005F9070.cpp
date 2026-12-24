// The script controlled search lights: a map from name to SearchLight_t with its creation,
// lookup, update and cleanup, plus the static destructor of the entity name table.
#include "mh2/crt.h"
#include "mh2/types.h"
#include "mh2/classes/CEntity.h"
#include "mh2/classes/LightCone_t.h"
#include "mh2/classes/SearchLight_t.h"

// A std::vector as MSVC 2005 lays it out; the first word is not used here.
struct RawVector {
    uint32_t unused;
    void* begin;
    void* end;
    void* capacityEnd;
};
MH2_SIZE(RawVector, 0x10);

struct SearchLightEntry {
    SearchLight_t* light;
    const char* name;
};
MH2_SIZE(SearchLightEntry, 0x8);

// One bucket of the search light map: a std::vector<SearchLightEntry>.
struct SearchLightBucket {
    uint32_t unused;
    SearchLightEntry* begin;
    SearchLightEntry* end;
    SearchLightEntry* capacityEnd;
};
MH2_SIZE(SearchLightBucket, 0x10);

enum { kSearchLightBuckets = 16, kEntityNameBuckets = 256 };

// Walks every entry of the map.
struct SearchLightIterator {
    SearchLightBucket* buckets;
    int32_t bucket;
    int32_t item;
};
MH2_SIZE(SearchLightIterator, 0xC);

extern "C" {
extern SearchLightBucket g_SearchLights_00796E88[kSearchLightBuckets];
extern RawVector g_EntityNameHash_00757638[kEntityNameBuckets];

// @abi 0x00580ED0 eax(s0)
void* Mem_Alloc_00580ED0(uint32_t size);
// @abi 0x00580EF0 void(s0)
void Mem_Free_00580EF0(void* memory);
// @abi 0x00618954 void()
void _invalid_parameter_noinfo_00618954();

// @abi 0x005F9030 void(ecx)
void StringHashMap_t_First_005F9030(SearchLightIterator* self);
// @abi 0x005F9D40 al(ecx)
bool StringHashMap_t_Next_005F9D40(SearchLightIterator* self);
// @abi 0x00539D70 eax(ecx,s0)
SearchLightEntry* StringHashMap_t_Find_00539D70(SearchLightBucket* self, const char** name);
// @abi 0x0053A600 void(ecx)
void StringHashMap_t_ClearBuckets_0053A600(SearchLightBucket* self);
// @abi 0x00537A40 eax(s0)
int32_t HashString_00537A40(const char** text);
// @abi 0x007D21D0 void(ecx,s0)
void VectorPushBack8_007D21D0(SearchLightBucket* self, const SearchLightEntry* entry);

// @abi 0x005FC3A0 void(ecx)
void LightCone_t_Dtor_005FC3A0(LightCone_t* self);
// @abi 0x005F8DF0 eax(ecx)
SearchLight_t* SearchLight_t_SearchLight_t_005F8DF0(SearchLight_t* self);
// @abi 0x005F8FC0 al(ecx,s0,s1)
uint8_t SearchLight_t_CanSeeEntity_005F8FC0(SearchLight_t* self, CEntity* entity, float heightOffset);
// @abi 0x005F9090 void(ecx,s0,s1,s2)
void SearchLight_t_Init_005F9090(SearchLight_t* self, CEntity* entity, float angle, float length);
// @abi 0x005F92C0 void(ecx)
void SearchLight_t_Update_005F92C0(SearchLight_t* self);
// @abi 0x005F95C0 al(s0,s1)
bool IsSeenByAnySearchLight_005F95C0(CEntity* entity, float heightOffset);
// @abi 0x00637260 void()
void StaticDtorSearchLightMap_00637260();
}

static inline int32_t BucketSize(const SearchLightBucket* bucket)
{
    return bucket->begin ? (int32_t)(bucket->end - bucket->begin) : 0;
}

// True while the iterator stands on an entry.
static inline bool IsValid(const SearchLightIterator* it)
{
    return it->buckets && it->bucket < kSearchLightBuckets && it->item < BucketSize(&it->buckets[it->bucket]);
}

// The light the iterator stands on, with the checked vector's range test.
static inline SearchLight_t* CurrentLight(const SearchLightIterator* it)
{
    const SearchLightBucket* bucket = &it->buckets[it->bucket];
    if (!bucket->begin || (uint32_t)it->item >= (uint32_t)(bucket->end - bucket->begin)) {
        _invalid_parameter_noinfo_00618954();
    }
    return bucket->begin[it->item].light;
}

// Destroys a search light: deletes its light cone.
// @fn 0x005F9070 void(ecx)
extern "C" void SearchLight_t_Dtor_005F9070(SearchLight_t* self)
{
    LightCone_t* cone = self->cone;
    if (cone) {
        LightCone_t_Dtor_005FC3A0(cone);
        Mem_Free_00580EF0(cone);
    }
}

// Updates every search light.
// @fn 0x005F9530 void()
extern "C" void UpdateSearchLights_005F9530()
{
    SearchLightIterator it = {g_SearchLights_00796E88, 0, 0};
    StringHashMap_t_First_005F9030(&it);
    while (IsValid(&it)) {
        SearchLight_t_Update_005F92C0(CurrentLight(&it));
        StringHashMap_t_Next_005F9D40(&it);
    }
}

// Does the named search light see the entity? With an unknown name, does any of them?
// @fn 0x005F9670 al(s0,s1,s2)
extern "C" bool IsSeenBySearchLight_005F9670(const char* name, CEntity* entity, float heightOffset)
{
    SearchLightEntry* entry = StringHashMap_t_Find_00539D70(g_SearchLights_00796E88, &name);
    if (entry) {
        return SearchLight_t_CanSeeEntity_005F8FC0(entry->light, entity, heightOffset) != 0;
    }
    return IsSeenByAnySearchLight_005F95C0(entity, heightOffset);
}

// Returns the search light with that name, or null.
// @fn 0x005F96B0 eax(s0)
extern "C" SearchLight_t* FindSearchLight_005F96B0(const char* name)
{
    SearchLightEntry* entry = StringHashMap_t_Find_00539D70(g_SearchLights_00796E88, &name);
    return entry ? entry->light : nullptr;
}

// Deletes every search light and empties the map.
// @fn 0x005F9710 void()
extern "C" void DeleteSearchLights_005F9710()
{
    SearchLightIterator it = {g_SearchLights_00796E88, 0, 0};
    StringHashMap_t_First_005F9030(&it);
    while (IsValid(&it)) {
        SearchLight_t* light = CurrentLight(&it);
        if (light) {
            SearchLight_t_Dtor_005F9070(light);
            Mem_Free_00580EF0(light);
        }
        StringHashMap_t_Next_005F9D40(&it);
    }
    StringHashMap_t_ClearBuckets_0053A600(g_SearchLights_00796E88);
}

// Makes a search light on an entity and adds it to the map. The map keeps the name pointer,
// not a copy. A failed allocation is not handled: Init is then called on null.
// @fn 0x005F97B0 void(s0,s1,s2,s3)
extern "C" void CreateSearchLight_005F97B0(const char* name, CEntity* entity, float angle, float length)
{
    SearchLight_t* light = (SearchLight_t*)Mem_Alloc_00580ED0(sizeof(SearchLight_t));
    if (light) {
        light = SearchLight_t_SearchLight_t_005F8DF0(light);
    }
    SearchLight_t_Init_005F9090(light, entity, angle, length);

    int32_t hash = HashString_00537A40(&name);
    uint32_t absHash = hash < 0 ? 0u - (uint32_t)hash : (uint32_t)hash;
    SearchLightEntry entry = {light, name};
    VectorPushBack8_007D21D0(&g_SearchLights_00796E88[absHash % kSearchLightBuckets], &entry);
}

// Static constructor of the search light map: empties the 16 buckets.
// @fn 0x006353F0 void()
extern "C" void StaticInitSearchLightMap_006353F0()
{
    for (int i = 0; i < kSearchLightBuckets; i++) {
        g_SearchLights_00796E88[i].begin = nullptr;
        g_SearchLights_00796E88[i].end = nullptr;
        g_SearchLights_00796E88[i].capacityEnd = nullptr;
    }
    atexit(StaticDtorSearchLightMap_00637260);
}

// Static destructor of the entity name table: frees the 256 buckets, last one first.
// @fn 0x00635E20 void()
extern "C" void StaticDtorEntityNameHash_00635E20()
{
    for (int i = kEntityNameBuckets - 1; i >= 0; i--) {
        RawVector* bucket = &g_EntityNameHash_00757638[i];
        if (bucket->begin) {
            Mem_Free_00580EF0(bucket->begin);
        }
        bucket->begin = nullptr;
        bucket->end = nullptr;
        bucket->capacityEnd = nullptr;
    }
}
