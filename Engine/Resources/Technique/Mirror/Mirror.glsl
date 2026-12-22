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
layout(binding = 3) uniform sampler2D t_Rough;

in vec2 v_Texture;

layout(location = 0) out vec4 out_Color;

const int   kSteps = 16;
const float kReach = 16.0;
const float kThick = 2.0;
const float kEdge  = 0.1;
const float kFade  = 0.25;
const float kRough = 0.75;

#if defined(MIRROR_PERSPECTIVE)
vec3 Locate(vec2 Clip, float Along)
{
    vec4 Near  = u_Inverse * vec4(Clip, 0.0, 1.0);
    vec3 Start = Near.xyz / Near.w;
    vec3 Sight = Start - u_Eye.xyz;

    return Start + Sight * (Along / dot(Sight, u_Toward.xyz));
}
#endif

void main()
{
    float Along = textureLod(t_Reach, v_Texture, 0.0).r;
    float Gloss = clamp((kRough - textureLod(t_Rough, v_Texture, 0.0).r) / kFade, 0.0, 1.0);

    out_Color = vec4(0.0);

    if (Along >= ZY_OCCLUSION_OPEN || Gloss <= 0.0)
    {
        return;
    }

    vec2 Screen = (v_Texture - 0.5) * vec2(2.0, -2.0);
    vec3 Normal = normalize(ZyDecodeNormalMap(textureLod(t_Normal, v_Texture, 0.0).rgb));

#if defined(MIRROR_PERSPECTIVE)
    vec3 Center = Locate(Screen, Along);
    vec3 Sight  = normalize(Center - u_Eye.xyz);
    vec3 Origin = (u_Camera * vec4(Center, 1.0)).xyw;
#else
    vec3 Sight  = u_Toward.xyz;
    vec3 Origin = vec3(Screen, 1.0);
#endif

    vec3 Ray    = reflect(Sight, Normal);
    vec4 Travel = u_Camera * vec4(Ray, 0.0);

#if defined(MIRROR_PERSPECTIVE)
    float Slope = dot(Ray, u_Toward.xyz);
#else
    // A sheared projection measures depth along a different axis from the view direction.
    float Slope = Travel.z * u_Toward.w;
#endif

    float Reached = 0.0;
    float Before  = 1.0;

    for (int Step = 1; Step < kSteps; ++Step)
    {
        float Far  = kReach * ZySquare(float(Step) / float(kSteps));
        vec3  Clip = Origin + Travel.xyw * Far;

        if (Clip.z <= 0.0 || any(greaterThan(abs(Clip.xy), vec2(Clip.z))))
        {
            break;
        }

        vec2  Uv  = Clip.xy / Clip.z * vec2(0.5, -0.5) + 0.5;
        float Gap = Along + Slope * Far - textureLod(t_Reach, Uv, 0.0).r;

        if (Before <= 0.0 && Gap > 0.0 && Gap < (Far - Reached) * kThick)
        {
            float Time  = mix(Reached, Far, Before / (Before - Gap));
            vec3  Cross = Origin + Travel.xyw * Time;
            vec2  Hit   = Cross.xy / Cross.z * vec2(0.5, -0.5) + 0.5;

            if (textureLod(t_Reach, Hit, 0.0).r > Along + Slope * Time + 0.05)
            {
                Hit = Uv;
            }

            vec2 Last = (Hit - 0.5) * u_Shift.zw + 0.5 + u_Shift.xy * vec2(0.5, -0.5);

            if (Last != clamp(Last, 0.0, 1.0))
            {
                break;
            }

            vec3  Faced = ZyDecodeNormalMap(textureLod(t_Normal, Hit, 0.0).rgb);
            vec2  Edge  = 0.5 - max(abs(Hit - 0.5), abs(Last - 0.5));
            float Share = clamp(min(Edge.x, Edge.y) / kEdge, 0.0, 1.0)
                        * clamp((kReach - Far) / (kReach * kFade), 0.0, 1.0)
                        * clamp(1.0 - dot(Faced, Ray), 0.0, 1.0) * Gloss;

            out_Color = vec4(textureLod(t_Glow, Last, 0.0).rgb * Share, Share);
            return;
        }

        Reached = Far;
        Before  = Gap;
    }
}

#endif // FRAGMENT_SHADER