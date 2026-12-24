// Small straight-line functions of the core code: getters, setters, wrappers.
// Written by tools/autooracle/lift.py from the machine code.
#include "mh2/types.h"
#include "mh2/crt.h"

extern "C" {
void StaticDtorCollectableEntityList_00635E00();
void StaticDtorEntitySoundDataList_00635E10();
void Sub_00635E40();
void Sub_00635E50();
void Sub_00635E60();
void Sub_00635E70();
void Sub_00635E80();
void Sub_00635E90();
void Sub_00635EA0();
void Sub_00635EC0();
void Sub_00635EB0();
void Sub_00635ED0();
void StaticDtorHunterList_00635EE0();
void Sub_00635EF0();
void Sub_00635F40();
void StaticDtorBufferedStream_00635F90();
extern uint8_t g_ProbeSphereRadius_0069C3C0[];
extern uint8_t g_ProbeMinDistance_00758814[];
}
// @abi 0x00635E00 eax()
// @abi 0x00635E10 eax()
// @abi 0x00635E40 void()
// @abi 0x00635E50 void()
// @abi 0x00635E60 void()
// @abi 0x00635E70 void()
// @abi 0x00635E80 void()
// @abi 0x00635E90 void()
// @abi 0x00635EA0 void()
// @abi 0x00635EC0 void()
// @abi 0x00635EB0 void()
// @abi 0x00635ED0 void()
// @abi 0x00635EE0 eax()
// @abi 0x00635EF0 eax()
// @abi 0x00635F40 void()
// @abi 0x00635F90 void()

// @fn 0x006332F0 eax()
extern "C" word_t StaticInit_6332F0_006332F0()
{
    word_t v1 = (word_t)atexit(StaticDtorCollectableEntityList_00635E00);
    return v1;
}

// @fn 0x00633300 eax()
extern "C" word_t StaticInit_633300_00633300()
{
    word_t v1 = (word_t)atexit(StaticDtorEntitySoundDataList_00635E10);
    return v1;
}

// @fn 0x00633440 eax()
extern "C" word_t StaticInit_633440_00633440()
{
    word_t v1 = (word_t)atexit(Sub_00635E40);
    return v1;
}

// @fn 0x00633450 eax()
extern "C" word_t StaticInit_633450_00633450()
{
    word_t v1 = (word_t)atexit(Sub_00635E50);
    return v1;
}

// @fn 0x00633460 eax()
extern "C" word_t StaticInit_633460_00633460()
{
    word_t v1 = (word_t)atexit(Sub_00635E60);
    return v1;
}

// @fn 0x00633470 eax()
extern "C" word_t StaticInit_633470_00633470()
{
    word_t v1 = (word_t)atexit(Sub_00635E70);
    return v1;
}

// @fn 0x00633480 eax()
extern "C" word_t StaticInit_633480_00633480()
{
    word_t v1 = (word_t)atexit(Sub_00635E80);
    return v1;
}

// @fn 0x00633490 eax()
extern "C" word_t StaticInit_633490_00633490()
{
    word_t v1 = (word_t)atexit(Sub_00635E90);
    return v1;
}

// @fn 0x006334A0 eax()
extern "C" word_t StaticInit_6334A0_006334A0()
{
    word_t v1 = (word_t)atexit(Sub_00635EA0);
    return v1;
}

// @fn 0x006334B0 eax()
extern "C" word_t StaticInit_6334B0_006334B0()
{
    word_t v1 = (word_t)atexit(Sub_00635EC0);
    return v1;
}

// @fn 0x006334C0 eax()
extern "C" word_t StaticInit_6334C0_006334C0()
{
    word_t v1 = (word_t)atexit(Sub_00635EB0);
    return v1;
}

// @fn 0x006334D0 void()
extern "C" void StaticInit_6334D0_006334D0()
{
    AT(float, g_ProbeMinDistance_00758814, 0) = AT(float, g_ProbeSphereRadius_0069C3C0, 0);
}

// @fn 0x006334E0 eax()
extern "C" word_t StaticInit_6334E0_006334E0()
{
    word_t v1 = (word_t)atexit(Sub_00635ED0);
    return v1;
}

// @fn 0x006334F0 eax()
extern "C" word_t StaticInit_6334F0_006334F0()
{
    word_t v1 = (word_t)atexit(StaticDtorHunterList_00635EE0);
    return v1;
}

// @fn 0x00633500 eax()
extern "C" word_t StaticInit_633500_00633500()
{
    word_t v1 = (word_t)atexit(Sub_00635EF0);
    return v1;
}

// @fn 0x00633550 eax()
extern "C" word_t StaticInit_633550_00633550()
{
    word_t v1 = (word_t)atexit(Sub_00635F40);
    return v1;
}

// @fn 0x006335F0 eax()
extern "C" word_t StaticInit_6335F0_006335F0()
{
    word_t v1 = (word_t)atexit(StaticDtorBufferedStream_00635F90);
    return v1;
}

// @fn 0x00635790 void()
extern "C" void Sub_00635790() {}
