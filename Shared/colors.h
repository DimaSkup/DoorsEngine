/**********************************************************************************\

    ******     ******    ******   ******    ********
    **    **  **    **  **    **  **    **  **    **
    **    **  **    **  **    **  **    **  **
    **    **  **    **  **    **  **    **  ********
    **    **  **    **  **    **  ******          **
    **    **  **    **  **    **  **  ***   **    **
    ******     ******    ******   **    **  ********

    Filename: colors.h
    Desc:     just defines of different colors (RGB triplets)

    Created:  19.05.2026 by DimaSkup
\**********************************************************************************/
#pragma once

#include "types.h"

#define COLOR_RED       { 1, 0, 0 }
#define COLOR_GREEN     { 0, 1, 0 }
#define COLOR_BLUE      { 0, 0, 1 }
#define COLOR_CYAN      { 0, 1, 1 }
#define COLOR_YELLOW    { 1, 1, 0 }
#define COLOR_ORANGE    { 1, 0.5f, 0.125f }
#define COLOR_MAGENTA   { 1, 0, 1 }

//---------------------------------------------------------
// convert float3 RGB color into uint32
//---------------------------------------------------------
inline uint32 GetU32Color(const Vec3& color)
{
    const uint8 r = (uint8)(color.r * 255);
    const uint8 g = (uint8)(color.g * 255);
    const uint8 b = (uint8)(color.b * 255);
    const uint32 c = (r << 24) | (g << 16) | (b << 8);
    return c;
}
