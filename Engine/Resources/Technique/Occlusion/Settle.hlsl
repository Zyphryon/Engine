// -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
// Copyright (C) 2021-2026 by Agustin L. Alvarez. All rights reserved.
//
// This work is licensed under the terms of the MIT license.
//
// For a copy, see <https://opensource.org/licenses/MIT>.
// -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

#include "Embedded://Shader/Vertex.hlsl"

cbuffer cb_Pass : register(b1)
{
    float4 u_Settle;
};

struct fs_Input
{
    float4 Position : SV_POSITION;
    float2 Texture  : TEXCOORD0;
};

// -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
// Vertex Shader
// -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

#ifdef VERTEX_SHADER

fs_Input main(uint VertexID : SV_VertexID)
{
    const float4 Screen = ZyEmitScreen(VertexID);

    fs_Input Result;

    Result.Position = float4(Screen.xy, 0.0, 1.0);
    Result.Texture  = Screen.zw;

    return Result;
}

#endif // VERTEX_SHADER

// -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
// Fragment Shader
// -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

#ifdef FRAGMENT_SHADER

Texture2D    t_Reach     : register(t0);
SamplerState s_Reach     : register(s0);
Texture2D    t_Occlusion : register(t1);
SamplerState s_Occlusion : register(s1);
Texture2D    t_Bounce    : register(t2);
SamplerState s_Bounce    : register(s2);

struct fs_Output
{
    float4 Occlusion : SV_Target0;
    float4 Bounce    : SV_Target1;
};

fs_Output main(fs_Input Input)
{
    float2 Size;
    t_Reach.GetDimensions(Size.x, Size.y);

    const float2 Texel = 1.0 / Size;

    const float Along = t_Reach.SampleLevel(s_Reach, Input.Texture, 0).r;

    float4 Total  = 0.0;
    float4 Glow   = 0.0;
    float  Weight = 0.0;

    [unroll]
    for (int Y = -1; Y <= 1; ++Y)
    {
        [unroll]
        for (int X = -1; X <= 1; ++X)
        {
            const float2 Way   = float2(X, Y);
            const float2 Uv    = Input.Texture + Way * Texel * (4.0 / 3.0);
            const float2 Share = 2.0 + abs(Way);
            const float  Reach = t_Reach.SampleLevel(s_Reach, Input.Texture + Way * Texel, 0).r;
            const float  Near  = saturate(1.0 - abs(Reach - Along) / u_Settle.y) * Share.x * Share.y;

            Total  += t_Occlusion.SampleLevel(s_Occlusion, Uv, 0) * Near;
            Glow   += t_Bounce.SampleLevel(s_Bounce, Uv, 0) * Near;
            Weight += Near;
        }
    }
    const float4 Settled = Total / max(Weight, 1e-4);
    const float3 Open    = normalize(Settled.rgb * 2.0 - 1.0 + 1e-6);

    fs_Output Result;
    Result.Occlusion = float4(Open * 0.5 + 0.5, lerp(1.0, Settled.a, u_Settle.x));
    Result.Bounce    = Glow / max(Weight, 1e-4) * float4(u_Settle.xxx, 1.0);
    return Result;
}

#endif // FRAGMENT_SHADER