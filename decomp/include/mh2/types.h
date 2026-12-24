// types.h - basic types and layout checks shared by all decompiled code.
#pragma once
#include <stddef.h>
#include <stdint.h>

// Layout checks hold for the original's 32-bit layout; a 64-bit build has wider pointers.
#define MH2_SIZE(T, n) static_assert(sizeof(void*) != 4 || sizeof(T) == (n), #T " size")
#define MH2_OFFSET(T, field, n) static_assert(sizeof(void*) != 4 || __builtin_offsetof(T, field) == (n), #T "::" #field)

// Field of an object whose layout is not worked out yet: AT(int32_t, obj, 0x1C).
#define AT(T, p, off) (*(T*)((uint8_t*)(p) + (off)))

// A machine word whose meaning (number or pointer) is not known yet; wide enough for both.
typedef uintptr_t word_t;
