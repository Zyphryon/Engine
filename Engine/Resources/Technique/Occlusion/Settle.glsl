// -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
// Copyright (C) 2021-2026 by Agustin L. Alvarez. All rights reserved.
//
// This work is licensed under the terms of the MIT license.
//
// For a copy, see <https://opensource.org/licenses/MIT>.
// -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

#include "Embedded://Shader/Vertex.glsl"

layout(std140, binding = 1) uniform cb_Pass
{
    vec4 u_Settle;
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

layout(binding = 0) uniform highp sampler2D t_Reach;
layout(binding = 1) uniform sampler2D t_Occlusion;
layout(binding = 2) uniform sampler2D t_Bounce;

in vec2 v_Texture;

layout(location = 0) out vec4 out_Occlusion;
layout(location = 1) out vec4 out_Bounce;

void main()
{
    vec2 Size  = vec2(textureSize(t_Reach, 0));
    vec2 Texel = 1.0 / Size;

    float Along = textureLod(t_Reach, v_Texture, 0.0).r;

    vec4  Total  = vec4(0.0);
    vec4  Glow   = vec4(0.0);
    float Weight = 0.0;

    for (int Y = -1; Y <= 1; ++Y)
    {
        for (int X = -1; X <= 1; ++X)
        {
            vec2  Way   = vec2(X, Y);
            vec2  Uv    = v_Texture + Way * Texel * (4.0 / 3.0);
            vec2  Share = 2.0 + abs(Way);
            float Reach = textureLod(t_Reach, v_Texture + Way * Texel, 0.0).r;
            float Near  = clamp(1.0 - abs(Reach - Along) / u_Settle.y, 0.0, 1.0) * Share.x * Share.y;

            Total  += textureLod(t_Occlusion, Uv, 0.0) * Near;
            Glow   += textureLod(t_Bounce, Uv, 0.0) * Near;
            Weight += Near;
        }
    }
    vec4 Settled = Total / max(Weight, 1e-4);
    vec3 Open    = normalize(Settled.rgb * 2.0 - 1.0 + 1e-6);

    out_Occlusion = vec4(Open * 0.5 + 0.5, mix(1.0, Settled.a, u_Settle.x));
    out_Bounce    = Glow / max(Weight, 1e-4) * vec4(vec3(u_Settle.x), 1.0);
}

#endif // FRAGMENT_SHADER