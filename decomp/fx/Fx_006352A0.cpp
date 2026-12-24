// Start-up constructors of the rat, rain drop and light cone arrays, and the destructor of
// the light cone configurations.
#include "mh2/types.h"
#include "mh2/crt.h"
#include "mh2/math.h"
#include "mh2/classes/LightConeConfig_t.h"
#include "mh2/classes/RainDrop_t.h"
#include "mh2/classes/Rat_t.h"
#include "mh2/classes/String_t.h"

enum { MAX_RATS = 16, MAX_RAIN_DROPS = 25, NUM_LIGHT_CONE_BUCKETS = 16 };

// One bucket of the light cone map: a std::vector of entries.
struct LightConeBucket {
    uint8_t unk_0[4];
    void* begin;
    void* end;
    void* capacityEnd;
};

// A std::vector of light cone configurations.
struct LightConeConfigVector {
    uint8_t unk_0[4];
    LightConeConfig_t* begin;
    LightConeConfig_t* end;
    LightConeConfig_t* capacityEnd;
};

extern "C" {
// @abi 0x005FDB40 void(ecx)
void String_t_Dtor_005FDB40(String_t* self);
// @abi 0x00580EF0 void(s0)
void Mem_Free_00580EF0(void* memory);

// Destructors registered with atexit
// @abi 0x006371E0 void()
void StaticDtorRats_006371E0();
// @abi 0x00637250 void()
void StaticDtorRainDrops_00637250();
// @abi 0x00637270 void()
void StaticDtorLightConeMap_00637270();

extern Rat_t g_Rats_007942F0[MAX_RATS];
extern RainDrop_t g_RainDrops_00796270[MAX_RAIN_DROPS];
extern LightConeBucket g_LightCones_00796F90[NUM_LIGHT_CONE_BUCKETS];  // the PtrHashMap_t
extern LightConeConfigVector g_LightConeConfigs_00797090;
}

// Rats and rain drops both start with three vectors, which their constructors clear.
static void ClearVectors(void* object)
{
    Vec4* vectors = (Vec4*)object;
    for (int32_t i = 0; i < 3; i++) {
        vectors[i] = Vec4{0.0f, 0.0f, 0.0f, 0.0f};
    }
}

// @fn 0x006352A0 void()
extern "C" void StaticInitRats_006352A0()
{
    for (int32_t i = 0; i < MAX_RATS; i++) {
        ClearVectors(&g_Rats_007942F0[i]);
    }
    atexit(StaticDtorRats_006371E0);
}

// @fn 0x006353A0 void()
extern "C" void StaticInitRainDrops_006353A0()
{
    for (int32_t i = 0; i < MAX_RAIN_DROPS; i++) {
        ClearVectors(&g_RainDrops_00796270[i]);
    }
    atexit(StaticDtorRainDrops_00637250);
}

// Makes every bucket of the light cone map an empty vector.
// @fn 0x00635420 void()
extern "C" void StaticInitLightConeMap_00635420()
{
    for (int32_t i = 0; i < NUM_LIGHT_CONE_BUCKETS; i++) {
        LightConeBucket* bucket = &g_LightCones_00796F90[i];
        bucket->begin = nullptr;
        bucket->end = nullptr;
        bucket->capacityEnd = nullptr;
    }
    atexit(StaticDtorLightConeMap_00637270);
}

// Destroys the light cone configurations and frees the vector's memory.
// @fn 0x00637280 void()
extern "C" void StaticDtorLightConeConfigs_00637280()
{
    LightConeConfigVector* configs = &g_LightConeConfigs_00797090;
    if (configs->begin) {
        for (LightConeConfig_t* config = configs->begin; config != configs->end; config++) {
            String_t_Dtor_005FDB40(&config->name);
        }
        Mem_Free_00580EF0(configs->begin);
    }
    configs->begin = nullptr;
    configs->end = nullptr;
    configs->capacityEnd = nullptr;
}
