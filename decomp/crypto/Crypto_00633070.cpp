// The CRC-32 lookup table, filled in once at start-up.
#include "mh2/types.h"

extern "C" uint32_t g_Crc32Table_00704A48[256];

// Static initialiser: builds the table for the usual reflected CRC-32 polynomial.
// (The original jumps into the table's constructor at 0x004CFDB0, with the table in ecx.)
// @fn 0x00633070 void()
extern "C" void StaticInit_633070_00633070()
{
    constexpr uint32_t kPolynomial = 0xEDB88320;

    for (int32_t byte = 0; byte < 256; ++byte) {
        uint32_t crc = (uint32_t)byte;
        for (int bit = 0; bit < 8; ++bit)
            crc = (crc & 1) ? (crc >> 1) ^ kPolynomial : crc >> 1;
        g_Crc32Table_00704A48[byte] = crc;
    }
}
