// math.h - plain vector types shared by all decompiled code.
#pragma once
#include "types.h"
struct Vec2 { float x, y; };
struct Vec3 { float x, y, z; };
struct Vec4 { float x, y, z, w; };
struct Quat { float x, y, z, w; };
struct Matrix { float m[4][4]; };
MH2_SIZE(Vec3, 12);
MH2_SIZE(Matrix, 64);
