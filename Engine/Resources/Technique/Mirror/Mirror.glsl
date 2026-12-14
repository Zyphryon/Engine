// -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
// Copyright (C) 2021-2026 by Agustin L. Alvarez. All rights reserved.
//
// This work is licensed under the terms of the MIT license.
//
// For a copy, see <https://opensource.org/licenses/MIT>.
// -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

#include "Embedded://Shader/Vertex.glsl"
#include "Embedded://Shader/Packing.glsl"
#include "Embedded://Shader/Occlusion.glsl"

layout(std140, binding = 1) uniform cb_Pass
{
    mat4 u_Camera;
    mat4 u_Inverse;
    vec4 u_Toward;
    vec4 u_Eye;
    vec4 u_Shift;
};

// -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
// Vertex Shader
// -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

#ifdef VERTEX_SHADER

out vec2 v_Texture;

void main()
{
    vec4 Screen = ZyEmitScreen(gl_VertexID);

    gl_Position = vec4(Screen.xy, 0.0, 1.0);
    v_Texture   = Screen.zw;
}

#endif // VERTEX_SHADER

// -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
// Fragment Shader
// -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

#ifdef FRAGMENT_SHADER

layout(binding = 0) uniform sampler2D t_Normal;
layout(binding = 1) uniform highp sampler2D t_Reach;
layout(binding = 2) uniform sampler2D t_Glow;

in vec2 v_Texture;

layout(location = 0) out vec4 out_Color;

const int   kSteps = 16;
const float kReach = 16.0;
const float kThick = 2.0;
const float kEdge  = 0.1;
const float kFade  = 0.25;

#if defined(MIRROR_PERSPECTIVE)
vec3 Locate(vec2 Clip, float Along)
{
    vec4 Near  = u_Inverse * vec4(Clip, 0.0, 1.0);
    vec3 Start = Near.xyz / Near.w;
    vec3 Sight = Start - u_Eye.xyz;

    return Start + Sight * (Along / dot(Sight, u_Toward.xyz));
}
#endif

float Measure(vec2 Uv, vec2 Size)
{
    vec2 Spot = Uv * Size - 0.5;
    vec2 Base = floor(Spot);
    vec2 Part = Spot - Base;

#if ZY_TIER >= 3
    vec4 Reach = textureGather(t_Reach, (Base + 1.0) / Size).wzxy;
#else
    ivec2 First = ivec2(Base);
    ivec2 Last  = ivec2(Size) - 1;

    vec4 Reach = vec4(
        texelFetch(t_Reach, clamp(First,               ivec2(0), Last), 0).r,
        texelFetch(t_Reach, clamp(First + ivec2(1, 0), ivec2(0), Last), 0).r,
        texelFetch(t_Reach, clamp(First + ivec2(0, 1), ivec2(0), Last), 0).r,
        texelFetch(t_Reach, clamp(First + ivec2(1, 1), ivec2(0), Last), 0).r);
#endif

    return mix(mix(Reach.x, Reach.y, Part.x), mix(Reach.z, Reach.w, Part.x), Part.y);
}

void main()
{
    vec2  Size  = vec2(textureSize(t_Reach, 0));
    float Along = textureLod(t_Reach, v_Texture, 0.0).r;

    out_Color = vec4(0.0);

    if (Along >= ZY_OCCLUSION_OPEN)
    {
        return;
    }

    vec2 Screen = (v_Texture - 0.5) * vec2(2.0, -2.0);
    vec3 Normal = normalize(ZyDecodeNormalMap(textureLod(t_Normal, v_Texture, 0.0).rgb));

#if defined(MIRROR_PERSPECTIVE)
    vec3 Center = Locate(Screen, Along);
    vec3 Ray    = reflect(normalize(Center - u_Eye.xyz), Normal);
    vec3 Origin = (u_Camera * vec4(Center, 1.0)).xyw;
#else
    vec3 Ray    = reflect(u_Toward.xyz, Normal);
    vec3 Origin = vec3(Screen, 1.0);
#endif

    vec3  Travel = (u_Camera * vec4(Ray, 0.0)).xyw;
    float Slope  = dot(Ray, u_Toward.xyz);

    float Reached = 0.0;
    float Before  = 1.0;

    for (int Step = 1; Step < kSteps; ++Step)
    {
        float Far  = kReach * ZySquare(float(Step) / float(kSteps));
        vec3  Clip = Origin + Travel * Far;

        if (Clip.z <= 0.0 || any(greaterThan(abs(Clip.xy), vec2(Clip.z))))
        {
            break;
        }

        vec2  Uv  = Clip.xy / Clip.z * vec2(0.5, -0.5) + 0.5;
        float Gap = Along + Slope * Far - Measure(Uv, Size);

        if (Before <= 0.0 && Gap > 0.0 && Gap < (Far - Reached) * kThick)
        {
            vec3  Cross = Origin + Travel * mix(Reached, Far, Before / (Before - Gap));
            vec2  Hit   = Cross.xy / Cross.z * vec2(0.5, -0.5) + 0.5;
            vec2  Last  = (Hit - 0.5) * u_Shift.zw + 0.5 + u_Shift.xy * vec2(0.5, -0.5);

            if (Last != clamp(Last, 0.0, 1.0))
            {
                break;
            }

            vec3  Faced = ZyDecodeNormalMap(textureLod(t_Normal, Hit, 0.0).rgb);
            vec2  Edge  = 0.5 - max(abs(Hit - 0.5), abs(Last - 0.5));
            float Share = clamp(min(Edge.x, Edge.y) / kEdge, 0.0, 1.0)
                        * clamp((kReach - Far) / (kReach * kFade), 0.0, 1.0)
                        * step(dot(Faced, Ray), 0.0);

            out_Color = vec4(textureLod(t_Glow, Last, 0.0).rgb * Share, Share);
            return;
        }

        Reached = Far;
        Before  = Gap;
    }
}

#endif // FRAGMENT_SHADER