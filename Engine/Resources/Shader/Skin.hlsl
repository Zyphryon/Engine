// -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
// Copyright (C) 2021-2026 by Agustin L. Alvarez. All rights reserved.
//
// This work is licensed under the terms of the MIT license.
//
// For a copy, see <https://opensource.org/licenses/MIT>.
// -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

#ifndef ZY_SKIN_INCLUDED
#define ZY_SKIN_INCLUDED

#include "Embedded://Shader/Affine.hlsl"

/// The texels one line of a palette texture holds, as a power of two.
#define ZY_SKIN_WIDTH_BITS 10u

/// Reads one row of a palette texture, its texels laid line after line.
float4 ZySkinRow(Texture2D<float4> Palette, uint Texel)
{
    return Palette.Load(int3(Texel & ((1u << ZY_SKIN_WIDTH_BITS) - 1u), Texel >> ZY_SKIN_WIDTH_BITS, 0));
}

/// Blends the first bones of a vertex by weight, from three palette rows per bone after a texel, all read at once.
ZyAffine ZySkinBones(Texture2D<float4> Palette, uint Base, uint4 Joints, float4 Weights, uint Count)
{
    float4 Row0 = float4(0.0, 0.0, 0.0, 0.0);
    float4 Row1 = float4(0.0, 0.0, 0.0, 0.0);
    float4 Row2 = float4(0.0, 0.0, 0.0, 0.0);

    [unroll]
    for (uint Slot = 0; Slot < Count; ++Slot)
    {
        const uint Row = Base + Joints[Slot] * 3u;

        Row0 += Weights[Slot] * ZySkinRow(Palette, Row);
        Row1 += Weights[Slot] * ZySkinRow(Palette, Row + 1u);
        Row2 += Weights[Slot] * ZySkinRow(Palette, Row + 2u);
    }
    return ZyReadAffine(Row0, Row1, Row2);
}

/// Blends a vertex's bones by weights listed heaviest first, reading only one or two where the rest weigh nothing.
ZyAffine ZySkin(Texture2D<float4> Palette, uint Base, uint4 Joints, float4 Weights)
{
    [branch]
    if (Weights.z > 0.0)
    {
        return ZySkinBones(Palette, Base, Joints, Weights, 4u);
    }

    [branch]
    if (Weights.y > 0.0)
    {
        return ZySkinBones(Palette, Base, Joints, Weights, 2u);
    }
    return ZySkinBones(Palette, Base, Joints, Weights, 1u);
}

/// Keeps the two heaviest of weights listed heaviest first, scaled back to a whole, for a body too small to show more.
float4 ZySkinPair(float4 Weights)
{
    return float4(Weights.xy / (Weights.x + Weights.y), 0.0, 0.0);
}

#endif // ZY_SKIN_INCLUDED