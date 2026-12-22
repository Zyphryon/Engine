// -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
// Copyright (C) 2021-2026 by Agustin L. Alvarez. All rights reserved.
//
// This work is licensed under the terms of the MIT license.
//
// For a copy, see <https://opensource.org/licenses/MIT>.
// -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

#include "Embedded://Shader/Vertex.hlsl"
#include "Embedded://Shader/Packing.hlsl"
#include "Embedded://Shader/Occlusion.hlsl"

cbuffer cb_Pass : register(b1)
{
    float4x4 u_Camera;
    float4x4 u_Inverse;
    float4   u_Toward;
    float4   u_Eye;
    float4   u_Shift;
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

Texture2D    t_Normal : register(t0);
SamplerState s_Normal : register(s0);
Texture2D    t_Reach  : register(t1);
SamplerState s_Reach  : register(s1);
Texture2D    t_Glow   : register(t2);
SamplerState s_Glow   : register(s2);
Texture2D    t_Rough  : register(t3);
SamplerState s_Rough  : register(s3);

static const int   kSteps = 16;
static const float kReach = 16.0;
static const float kThick = 2.0;
static const float kEdge  = 0.1;
static const float kFade  = 0.25;
static const float kRough = 0.75;

#if defined(MIRROR_PERSPECTIVE)
float3 Locate(float2 Clip, float Along)
{
    const float4 Near  = mul(u_Inverse, float4(Clip, 0.0, 1.0));
    const float3 Start = Near.xyz / Near.w;
    const float3 Sight = Start - u_Eye.xyz;

    return Start + Sight * (Along / dot(Sight, u_Toward.xyz));
}
#endif

float4 main(fs_Input Input) : SV_Target0
{
    const float Along = t_Reach.SampleLevel(s_Reach, Input.Texture, 0).r;
    const float Gloss = saturate((kRough - t_Rough.SampleLevel(s_Rough, Input.Texture, 0).r) / kFade);

    if (Along >= ZY_OCCLUSION_OPEN || Gloss <= 0.0)
    {
        return 0.0;
    }

    const float2 Screen = (Input.Texture - 0.5) * float2(2.0, -2.0);
    const float3 Normal = normalize(ZyDecodeNormalMap(t_Normal.SampleLevel(s_Normal, Input.Texture, 0).rgb));

#if defined(MIRROR_PERSPECTIVE)
    const float3 Center = Locate(Screen, Along);
    const float3 Sight  = normalize(Center - u_Eye.xyz);
    const float3 Origin = mul(u_Camera, float4(Center, 1.0)).xyw;
#else
    const float3 Sight  = u_Toward.xyz;
    const float3 Origin = float3(Screen, 1.0);
#endif

    const float3 Ray    = reflect(Sight, Normal);
    const float4 Travel = mul(u_Camera, float4(Ray, 0.0));

#if defined(MIRROR_PERSPECTIVE)
    const float Slope = dot(Ray, u_Toward.xyz);
#else
    // A sheared projection measures depth along a different axis from the view direction.
    const float Slope = Travel.z * u_Toward.w;
#endif

    float Reached = 0.0;
    float Before  = 1.0;

    [loop]
    for (int Step = 1; Step < kSteps; ++Step)
    {
        const float  Far  = kReach * ZySquare(float(Step) / float(kSteps));
        const float3 Clip = Origin + Travel.xyw * Far;

        if (Clip.z <= 0.0 || any(abs(Clip.xy) > Clip.z))
        {
            break;
        }

        const float2 Uv  = Clip.xy / Clip.z * float2(0.5, -0.5) + 0.5;
        const float  Gap = Along + Slope * Far - t_Reach.SampleLevel(s_Reach, Uv, 0).r;

        if (Before <= 0.0 && Gap > 0.0 && Gap < (Far - Reached) * kThick)
        {
            const float  Time  = lerp(Reached, Far, Before / (Before - Gap));
            const float3 Cross = Origin + Travel.xyw * Time;

            float2 Hit = Cross.xy / Cross.z * float2(0.5, -0.5) + 0.5;

            // At a silhouette the interpolated point can fall back onto the background.
            if (t_Reach.SampleLevel(s_Reach, Hit, 0).r > Along + Slope * Time + 0.05)
            {
                Hit = Uv;
            }

            const float2 Last = (Hit - 0.5) * u_Shift.zw + 0.5 + u_Shift.xy * float2(0.5, -0.5);

            if (any(Last != saturate(Last)))
            {
                break;
            }

            const float3 Faced = ZyDecodeNormalMap(t_Normal.SampleLevel(s_Normal, Hit, 0).rgb);
            const float2 Edge  = 0.5 - max(abs(Hit - 0.5), abs(Last - 0.5));
            const float  Share = saturate(min(Edge.x, Edge.y) / kEdge) * saturate((kReach - Far) / (kReach * kFade))
                               * saturate(1.0 - dot(Faced, Ray)) * Gloss;

            return float4(t_Glow.SampleLevel(s_Glow, Last, 0).rgb * Share, Share);
        }

        Reached = Far;
        Before  = Gap;
    }
    return 0.0;
}

#endif // FRAGMENT_SHADER