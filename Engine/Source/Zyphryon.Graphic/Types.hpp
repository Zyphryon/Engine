// -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
// Copyright (C) 2021-2026 by Agustin L. Alvarez. All rights reserved.
//
// This work is licensed under the terms of the MIT license.
//
// For a copy, see <https://opensource.org/licenses/MIT>.
// -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

#pragma once

// -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
// [  HEADER  ]
// -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

#include "Zyphryon.Math/Color.hpp"
#include "Zyphryon.Math/Vector4.hpp"

// -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
// [   CODE   ]
// -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

namespace ZyGraphic
{
    /// \brief Specifies the graphic configuration constants.
    enum : UInt32
    {
        /// \brief The identifier of the default display used for rendering.
        kDisplay        = 0x0000,

        /// \brief The brightness in nits an HDR display shows a value of one at, the white of scRGB.
        kNits           = 0x0050,

        /// \brief The maximum number of color attachments in a render pass.
        kMaxAttachments = 0x0008,

        /// \brief The maximum number of vertex attributes in a vertex buffer.
        kMaxAttributes  = 0x0010,

        /// \brief The maximum number of buffer resources.
        kMaxBuffers     = 0x2000,

        /// \brief The maximum number of frames in flight.
        kMaxFrames      = 0x0002,

        /// \brief The maximum number of material resources.
        kMaxMaterials   = 0x2000,

        /// \brief The maximum number of mipmap levels for a texture.
        kMaxMipmaps     = 0x0010,

        /// \brief The maximum number of render pass resources.
        kMaxPasses      = 0x0040,

        /// \brief The maximum number of pipeline resources.
        kMaxPipelines   = 0x0200,

        /// \brief The maximum number of sampler resources.
        kMaxSamplers    = 0x0100,

        /// \brief The maximum number of texture resources.
        kMaxTextures    = 0x1000,
    };

    /// \brief Specifies the operation to perform on render targets at the beginning and end of a render pass.
    enum class Action : UInt8
    {
        Load,    ///< Preserve existing contents.
        Clear,   ///< Clear to a specified value.
        Store,   ///< Write contents to memory.
        Discard, ///< Discard contents after rendering.
    };

    /// \brief Specifies how source and destination colors are factored in blending.
    enum class BlendFactor : UInt8
    {
        Zero,              ///< Use 0.0 as blend factor.
        One,               ///< Use 1.0 as blend factor.
        SrcColor,          ///< Use the source color.
        OneMinusSrcColor,  ///< Use 1.0 minus the source color.
        SrcAlpha,          ///< Use the source alpha.
        OneMinusSrcAlpha,  ///< Use 1.0 minus the source alpha.
        DstColor,          ///< Use the destination color.
        OneMinusDstColor,  ///< Use 1.0 minus the destination color.
        DstAlpha,          ///< Use the destination alpha.
        OneMinusDstAlpha,  ///< Use 1.0 minus the destination alpha.
    };

    /// \brief Specifies the blending function used to combine source and destination.
    enum class BlendFunction : UInt8
    {
        Add,             ///< Add source and destination.
        Subtract,        ///< Subtract destination from source.
        ReverseSubtract, ///< Subtract source from destination.
        Min,             ///< Use the minimum of source and destination.
        Max,             ///< Use the maximum of source and destination.
    };

    /// \brief Specifies which color channels are affected by certain operations.
    enum class Channel : UInt8
    {
        RGBA = 0b00001111, ///< Red, Green, Blue, Alpha.
        RGB  = 0b00000111, ///< Red, Green, Blue.
        RGA  = 0b00001011, ///< Red, Green, Alpha.
        RBA  = 0b00001101, ///< Red, Blue, Alpha.
        RG   = 0b00000011, ///< Red, Green.
        RB   = 0b00000101, ///< Red, Blue.
        RA   = 0b00001001, ///< Red, Alpha.
        R    = 0b00000001, ///< Red.
        GBA  = 0b00001110, ///< Green, Blue, Alpha.
        GB   = 0b00000110, ///< Green, Blue.
        GA   = 0b00001010, ///< Green, Alpha.
        G    = 0b00000010, ///< Green.
        BA   = 0b00001100, ///< Blue, Alpha.
        B    = 0b00000100, ///< Blue.
        A    = 0b00001000, ///< Alpha.
        None = 0b00000000, ///< No channels.
    };
    ZY_DEFINE_BITWISE_ENUM(Channel)

    /// \brief Specifies face culling behavior in rasterization.
    enum class Cull : UInt8
    {
        None,  ///< Do not cull faces.
        Back,  ///< Cull back-facing triangles.
        Front, ///< Cull front-facing triangles.
    };

    /// \brief Specifies the polygon fill mode used in rasterization.
    enum class Fill : UInt8
    {
        Solid,     ///< Render filled triangles.
        Wireframe, ///< Render triangles as wireframes.
    };

    /// \brief Specifies how often a binding group is rebound.
    enum class Frequency : UInt8
    {
        Frame,    ///< Rebound once per frame and shared by every draw.
        Pass,     ///< Rebound when a render pass begins and shared by all draws in that pass.
        Material, ///< Rebound when the bound material changes.
        Instance, ///< Rebound for every draw call.
    };

    /// \brief Specifies the type of geometric primitive to render.
    enum class Primitive : UInt8
    {
        PointList,      ///< Independent points (1 vertex per point).
        LineList,       ///< Independent lines (2 vertices per line).
        LineStrip,      ///< Connected lines (1 vertex per segment after the first).
        TriangleList,   ///< Independent triangles (3 vertices per triangle).
        TriangleStrip,  ///< Connected triangles (1 triangle per vertex after the first two).
    };

    /// \brief Describes shader source languages used by the shader compiler frontend.
    enum class ShaderLanguage : UInt8
    {
        None,   ///< No shading language.
        HLSL,   ///< High-Level Shading Language used primarily with Direct3D.
        GLSL,   ///< OpenGL Shading Language used for OpenGL pipelines.
    };

    /// \brief Describes the shader stage in the graphics pipeline.
    enum class ShaderStage : UInt8
    {
        Vertex,   ///< Vertex shader stage.
        Fragment, ///< Fragment (pixel) shader stage.
    };

    /// \brief Specifies the intended storage pattern of a GPU resource in terms of CPU and GPU access.
    enum class Storage : UInt8
    {
        Immutable, ///< Initialized once at creation and only read by the GPU after.
        Dynamic,   ///< Written frequently by the CPU through a mapping and read by the GPU.
        Stream,    ///< Written occasionally by the CPU through explicit uploads and read by the GPU.
    };

    /// \brief Specifies the action to perform when a test (e.g., stencil) passes or fails.
    enum class TestAction : UInt8
    {
        Keep,              ///< Keep the current value.
        Replace,           ///< Replace with the reference value.
        Zero,              ///< Set to zero.
        Decrement,         ///< Decrement the value, wrapping if necessary.
        DecrementSaturate, ///< Decrement the value, but clamp to zero.
        Invert,            ///< Bitwise invert the current value.
        Increment,         ///< Increment the value, wrapping if necessary.
        IncrementSaturate, ///< Increment the value, but clamp to the maximum.
    };

    /// \brief Specifies the comparison condition used in depth or stencil tests.
    enum class TestCondition : UInt8
    {
        None,         ///< No test.
        Always,       ///< Always passes the test.
        Never,        ///< Never passes the test.
        Greater,      ///< Passes if source > destination.
        GreaterEqual, ///< Passes if source >= destination.
        Equal,        ///< Passes if source == destination.
        NotEqual,     ///< Passes if source != destination.
        Less,         ///< Passes if source < destination.
        LessEqual,    ///< Passes if source <= destination.
    };

    /// \brief Specifies how texture coordinates outside the [0,1] range are handled.
    enum class TextureAddress : UInt8
    {
        Clamp,   ///< Clamp coordinates to the nearest edge texel.
        Border,  ///< Read the border color for coordinates outside the range.
        Repeat,  ///< Wrap coordinates around.
        Mirror,  ///< Mirror texture at every integer boundary.
    };

    /// \brief Specifies the border color used when border addressing mode is selected.
    enum class TextureBorder : UInt8
    {
        OpaqueBlack,        ///< Opaque black border color.
        OpaqueWhite,        ///< Opaque white border color.
        TransparentBlack,   ///< Transparent black border color.
    };

    /// \brief Specifies the sampling method used when accessing textures.
    enum class TextureFilter : UInt8
    {
        Point,           ///< Nearest-neighbor filtering.
        PointMipPoint,   ///< Nearest-neighbor filtering with point mipmaps.
        PointMipLinear,  ///< Nearest-neighbor filtering with linear mipmaps.
        Linear,          ///< Bilinear filtering.
        LinearMipPoint,  ///< Bilinear filtering with point mipmaps.
        LinearMipLinear, ///< Bilinear filtering with linear mipmaps.
        Anisotropic2x,   ///< Anisotropic filtering with max 2x samples.
        Anisotropic4x,   ///< Anisotropic filtering with max 4x samples.
        Anisotropic8x,   ///< Anisotropic filtering with max 8x samples.
        Anisotropic16x,  ///< Anisotropic filtering with max 16x samples.
    };

    /// \brief Describes the format of texture data.
    enum class TextureFormat : UInt8
    {
        Unspecified,                ///< Unspecified format.
        BC1UIntNorm,                ///< Block-compressed RGB (DXT1), unsigned normalized.
        BC1UIntNorm_sRGB,           ///< Block-compressed RGB (DXT1), sRGB gamma-corrected.
        BC2UIntNorm,                ///< Block-compressed RGBA (DXT3), unsigned normalized.
        BC2UIntNorm_sRGB,           ///< Block-compressed RGBA (DXT3), sRGB gamma-corrected.
        BC3UIntNorm,                ///< Block-compressed RGBA (DXT5), unsigned normalized.
        BC3UIntNorm_sRGB,           ///< Block-compressed RGBA (DXT5), sRGB gamma-corrected.
        BC4UIntNorm,                ///< Block-compressed single-channel (red), unsigned normalized.
        BC4SIntNorm,                ///< Block-compressed single-channel (red), signed normalized.
        BC5UIntNorm,                ///< Block-compressed two-channel (red-green), unsigned normalized.
        BC5SIntNorm,                ///< Block-compressed two-channel (red-green), signed normalized.
        BC6UFloat,                  ///< Block-compressed HDR RGB, unsigned float.
        BC6SFloat,                  ///< Block-compressed HDR RGB, signed float.
        BC7UIntNorm,                ///< High-quality block-compressed RGBA.
        BC7UIntNorm_sRGB,           ///< High-quality block-compressed RGBA, sRGB.
        ETC2RGBUIntNorm,            ///< Block-compressed RGB (ETC2), unsigned normalized.
        ETC2RGBUIntNorm_sRGB,       ///< Block-compressed RGB (ETC2), sRGB gamma-corrected.
        ETC2RGBA1UIntNorm,          ///< Block-compressed RGB (ETC2) with punch-through alpha, unsigned normalized.
        ETC2RGBA1UIntNorm_sRGB,     ///< Block-compressed RGB (ETC2) with punch-through alpha, sRGB gamma-corrected.
        ETC2RGBAUIntNorm,           ///< Block-compressed RGBA (ETC2/EAC), unsigned normalized.
        ETC2RGBAUIntNorm_sRGB,      ///< Block-compressed RGBA (ETC2/EAC), sRGB gamma-corrected.
        EACR11UIntNorm,             ///< Block-compressed single-channel (red, EAC), unsigned normalized.
        EACR11SIntNorm,             ///< Block-compressed single-channel (red, EAC), signed normalized.
        EACRG11UIntNorm,            ///< Block-compressed two-channel (red-green, EAC), unsigned normalized.
        EACRG11SIntNorm,            ///< Block-compressed two-channel (red-green, EAC), signed normalized.
        R8SInt,                     ///< 8-bit signed integer.
        R8SIntNorm,                 ///< 8-bit signed normalized.
        R8UInt,                     ///< 8-bit unsigned integer.
        R8UIntNorm,                 ///< 8-bit unsigned normalized.
        R16SInt,                    ///< 16-bit signed integer.
        R16SIntNorm,                ///< 16-bit signed normalized.
        R16UInt,                    ///< 16-bit unsigned integer.
        R16UIntNorm,                ///< 16-bit unsigned normalized.
        R16Float,                   ///< 16-bit floating-point.
        R32SInt,                    ///< 32-bit signed integer.
        R32UInt,                    ///< 32-bit unsigned integer.
        R32Float,                   ///< 32-bit floating-point.
        RG8SInt,                    ///< 2×8-bit signed integers.
        RG8SIntNorm,                ///< 2×8-bit signed normalized.
        RG8UInt,                    ///< 2×8-bit unsigned integers.
        RG8UIntNorm,                ///< 2×8-bit unsigned normalized.
        RG16SInt,                   ///< 2×16-bit signed integers.
        RG16SIntNorm,               ///< 2×16-bit signed normalized.
        RG16UInt,                   ///< 2×16-bit unsigned integers.
        RG16UIntNorm,               ///< 2×16-bit unsigned normalized.
        RG16Float,                  ///< 2×16-bit floating-point.
        RG32SInt,                   ///< 2×32-bit signed integers.
        RG32UInt,                   ///< 2×32-bit unsigned integers.
        RG32Float,                  ///< 2×32-bit floating-point.
        RGB32SInt,                  ///< 3×32-bit signed integers.
        RGB32UInt,                  ///< 3×32-bit unsigned integers.
        RGB32Float,                 ///< 3×32-bit floating-point.
        RGBA8SInt,                  ///< 4×8-bit signed integers.
        RGBA8SIntNorm,              ///< 4×8-bit signed normalized.
        RGBA8UInt,                  ///< 4×8-bit unsigned integers.
        RGBA8UIntNorm,              ///< 4×8-bit unsigned normalized.
        RGBA8UIntNorm_sRGB,         ///< 4×8-bit unsigned normalized with sRGB correction.
        RGBA16SInt,                 ///< 4×16-bit signed integers.
        RGBA16SIntNorm,             ///< 4×16-bit signed normalized.
        RGBA16UInt,                 ///< 4×16-bit unsigned integers.
        RGBA16UIntNorm,             ///< 4×16-bit unsigned normalized.
        RGBA16Float,                ///< 4×16-bit floating-point.
        RGBA32SInt,                 ///< 4×32-bit signed integers.
        RGBA32UInt,                 ///< 4×32-bit unsigned integers.
        RGBA32Float,                ///< 4×32-bit floating-point.
        RGB10A2UInt,                ///< 10-bit RGB + 2-bit alpha, unsigned integer.
        RGB10A2UIntNorm,            ///< 10-bit RGB + 2-bit alpha, unsigned normalized.
        R11G11B10Float,             ///< 11-bit red and green + 10-bit blue, unsigned floating-point.
        RGB9E5Float,                ///< 9-bit RGB mantissas sharing a 5-bit exponent, sampled but never rendered to.
        D16UIntNorm,                ///< 16-bit unsigned normalized depth.
        D32Float,                   ///< 32-bit floating-point depth.
        D24S8UIntNorm,              ///< 24-bit unsigned normalized depth + 8-bit stencil.
        D32S8UIntNorm,              ///< 32-bit floating-point depth + 8-bit stencil.
    };

    /// \brief Describes the layout of a texture resource.
    enum class TextureLayout : UInt8
    {
        Texture2D,      ///< 2D texture.
        Texture2DArray, ///< Array of 2D slices addressed by an integer layer, never filtered between layers.
        TextureCube,    ///< Six square faces addressed by a direction vector.
        Texture3D,      ///< Volume of one level addressed by three coordinates, filtered between its slices.
    };

    /// \brief Describes the feature tier of the graphics backend, indicating supported capabilities.
    enum class Tier : UInt8
    {
        Level1, ///< D3D9    | GL 2.1  | GLES 2.0 (Unsupported)
        Level2, ///< D3D10   | GL 3.3  | GLES 3.0 (Uniform blocks, instancing, MRT, transform feedback)
        Level3, ///< D3D11   | GL 4.3  | GLES 3.1 (Compute, storage buffers, image load/store, indirect)
        Level4, ///< FL12_0  | VK 1.1  | Metal 2  (Descriptor indexing, typed UAV loads, subgroups)
        Level5, ///< FL12_2  | VK 1.3  | Metal 3  (Dynamic rendering, enhanced barriers)
    };

    /// \brief Specifies the intended usage of a GPU resource.
    enum class Usage : UInt8
    {
        Vertex  = 0b00000001,   ///< Resource is used as a vertex buffer.
        Index   = 0b00000010,   ///< Resource is used as an index buffer.
        Uniform = 0b00000100,   ///< Resource is used as a uniform buffer.
        Sample  = 0b00001000,   ///< Resource is used as a shader resource for sampling (e.g., texture).
        Target  = 0b00010000,   ///< Resource is used as a render target or depth/stencil attachment.
    };
    ZY_DEFINE_BITWISE_ENUM(Usage)

    /// \brief Specifies the data type of a uniform variable.
    enum class Uniform : UInt8
    {
        Bool,       ///< Boolean value.
        Color,      ///< Color value (RGBA floating-point components).
        IntColor8,  ///< Color value (RGBA integer components).
        Float,      ///< Single 32-bit floating-point value.
        Float2,     ///< Two-component 32-bit floating-point vector.
        Float3,     ///< Three-component 32-bit floating-point vector.
        Float4,     ///< Four-component 32-bit floating-point vector.
        Int,        ///< Single 32-bit signed integer value.
        Int2,       ///< Two-component 32-bit signed integer vector.
        Int3,       ///< Three-component 32-bit signed integer vector.
        Int4,       ///< Four-component 32-bit signed integer vector.
        UInt,       ///< Single 32-bit unsigned integer value.
        UInt2,      ///< Two-component 32-bit unsigned integer vector.
        UInt3,      ///< Three-component 32-bit unsigned integer vector.
        UInt4,      ///< Four-component 32-bit unsigned integer vector.
    };

    /// \brief Describes the format of vertex attributes in a vertex buffer.
    enum class VertexFormat : UInt8
    {
        Float16x2,          ///< Two 16-bit floating-point.
        Float16x4,          ///< Four 16-bit floating-point.
        Float32x1,          ///< One 32-bit floating-point.
        Float32x2,          ///< Two 32-bit floating-point.
        Float32x3,          ///< Three 32-bit floating-point.
        Float32x4,          ///< Four 32-bit floating-point.
        SInt8x4,            ///< Four 8-bit signed integers.
        SIntNorm8x4,        ///< Four normalized 8-bit signed integers.
        UInt8x4,            ///< Four 8-bit unsigned integers.
        UIntNorm8x4,        ///< Four normalized 8-bit unsigned integers.
        SInt16x2,           ///< Two 16-bit signed integers.
        SIntNorm16x2,       ///< Two normalized 16-bit signed integers.
        UInt16x2,           ///< Two 16-bit unsigned integers.
        UIntNorm16x2,       ///< Two normalized 16-bit unsigned integers.
        SInt16x4,           ///< Four 16-bit signed integers.
        SIntNorm16x4,       ///< Four normalized 16-bit signed integers.
        UInt16x4,           ///< Four 16-bit unsigned integers.
        UIntNorm16x4,       ///< Four normalized 16-bit unsigned integers.
        SInt32x1,           ///< One 32-bit signed integer.
        UInt32x1,           ///< One 32-bit unsigned integer.
        SInt32x2,           ///< Two 32-bit signed integers.
        UInt32x2,           ///< Two 32-bit unsigned integers.
        SInt32x3,           ///< Three 32-bit signed integers.
        UInt32x3,           ///< Three 32-bit unsigned integers.
        SInt32x4,           ///< Four 32-bit signed integers.
        UInt32x4,           ///< Four 32-bit unsigned integers.
        UInt10_10_10_2,     ///< Three 10-bit unsigned integers + 2-bit unsigned integer.
        UIntNorm10_10_10_2, ///< Three 10-bit unsigned normalized integers + 2-bit unsigned integer.
    };

    /// \brief Describes the logical buffer slots for a vertex buffer in a shader.
    enum class VertexSlot : UInt8
    {
        Position,      ///< Defines the vertex position.
        Normal,        ///< Defines the vertex normal vector.
        Tangent,       ///< Defines the vertex tangent vector.
        Bitangent,     ///< Defines the vertex bitangent vector.
        Color0,        ///< Defines the primary vertex color.
        Color1,        ///< Defines the secondary vertex color.
        BlendIndices,  ///< Defines the bone indices for skinning.
        BlendWeights,  ///< Defines the bone weights for skinning.
        TexCoord0,     ///< Defines the first set of texture coordinates.
        TexCoord1,     ///< Defines the second set of texture coordinates.
        TexCoord2,     ///< Defines the third set of texture coordinates.
        TexCoord3,     ///< Defines the fourth set of texture coordinates.
        TexCoord4,     ///< Defines the fifth set of texture coordinates.
        TexCoord5,     ///< Defines the sixth set of texture coordinates.
        TexCoord6,     ///< Defines the seventh set of texture coordinates.
        TexCoord7,     ///< Defines the eighth set of texture coordinates.
        Custom0,       ///< Defines the first custom vertex attribute.
        Custom1,       ///< Defines the second custom vertex attribute.
        Custom2,       ///< Defines the third custom vertex attribute.
        Custom3,       ///< Defines the fourth custom vertex attribute.
        None,          ///< No semantic assigned.
    };

    /// \brief Represents the value of a shader parameter.
    using Parameter = Variant<
        Bool,       Color,          IntColor8,
        Real32,     Vector2,        Vector3,        Array<Real32, 4>,
        SInt32,     IntVector2,     IntVector3,     Array<SInt32, 4>,
        UInt32,     UIntVector2,    UIntVector3,    Array<UInt32, 4>
    >;

    /// \brief Defines the handle used for identifying GPU resources.
    using Object = UInt16;

    /// \brief Represents a display mode supported by the graphics device.
    struct Resolution final
    {
        /// The width of the display mode in pixels.
        UInt16 Width;

        /// The height of the display mode in pixels.
        UInt16 Height;

        /// The refresh rate of the display mode in hertz (Hz).
        UInt16 Frequency;
    };

    /// \brief Describes a graphics adapter (GPU) available on the system.
    struct Adapter final
    {
        /// The human-readable description string of the graphics adapter.
        Str                  Description;

        /// The dedicated video memory available on the graphics adapter in MBs.
        UInt32               Memory;

        /// The display modes supported by the graphics adapter.
        Sequence<Resolution> Resolutions;
    };

    /// \brief Describes the capabilities and limits of the graphics device.
    struct Capabilities final
    {
        /// `true` when the graphics device supports S3TC texture compression.
        Bool   SupportsFormatS3TC    = false;

        /// `true` when the graphics device supports RGTC texture compression.
        Bool   SupportsFormatRGTC    = false;

        /// `true` when the graphics device supports BPTC texture compression.
        Bool   SupportsFormatBPTC    = false;

        /// `true` when the graphics device supports ETC2 texture compression.
        Bool   SupportsFormatETC2    = false;

        /// `true` when the graphics device supports a base vertex offset.
        Bool   SupportsBaseVertex    = false;

        /// `true` when the graphics device can show HDR on a display that is in HDR.
        Bool   SupportsDisplayHDR    = false;

        /// The maximum supported texture dimension (width and height) in pixels.
        UInt32 MaxTextureDimension   = 0;

        /// The maximum number of texture layers (array slices or cube faces) supported by the device.
        UInt16 MaxTextureLayers      = 0;

        /// The maximum number of mipmap levels supported for textures.
        UInt8  MaxTextureMipmaps     = 0;

        /// The maximum number of texture units (samplers) available in shader stages.
        UInt8  MaxTextureSlots       = 0;

        /// The maximum number of render targets that can be bound simultaneously in a render pass.
        UInt8  MaxRenderTargets      = 0;

        /// The maximum number of vertex attributes that can be used in a vertex buffer and accessed in a vertex shader.
        UInt8  MaxVertexAttributes   = 0;

        /// The maximum number of vertex input streams that can be used simultaneously in a draw call.
        UInt8  MaxVertexStreams      = 0;

        /// The maximum anisotropy level supported for texture sampling.
        UInt8  MaxAnisotropy         = 0;

        /// The alignment requirement for uniform buffer objects in bytes.
        UInt16 UniformBlockAlignment = 0;

        /// The maximum capacity of a uniform buffer block in bytes.
        UInt32 UniformBlockCapacity  = 0;
    };

    /// \brief Describes the configuration settings for the graphics device.
    struct Configuration final
    {
        /// `true` when presentation waits for the vertical blank.
        Bool          Tearless;

        /// The width of the graphics device in pixels.
        UInt32        Width;

        /// The height of the graphics device in pixels.
        UInt32        Height;

        /// The color format used by the graphics device.
        TextureFormat ColorFormat;

        /// The depth format used by the graphics device.
        TextureFormat DepthFormat;
    };

    /// \brief Describes the graphics device and its capabilities.
    struct Description final
    {
        /// The name of the graphics backend in use, such as Direct3D 11 or OpenGL.
        Str16             Backend      = "None";

        /// The feature tier the graphics device reaches.
        Tier              Tier         = Tier::Level1;

        /// The shader language supported by the driver.
        ShaderLanguage    Language     = ShaderLanguage::None;

        /// The capabilities and limits of the graphics device.
        Capabilities      Capabilities;

        /// The list of graphics adapters (GPUs) available on the system.
        Sequence<Adapter> Adapters;
    };

    /// \brief Holds the pixels of a texture or of the display, read back from the graphics device.
    struct Capture final
    {
        /// The width in pixels.
        UInt16        Width  = 0;

        /// The height in pixels.
        UInt16        Height = 0;

        /// The format of the pixels, which is that of the texture or of the display.
        TextureFormat Format = TextureFormat::Unspecified;

        /// The pixels in tightly packed rows from the top down, or empty when they could not be read.
        Blob          Data;
    };

    /// \brief Describes what the passes of a frame drew and what they cost the graphics device.
    struct Statistics final
    {
        /// \brief Describes what one pass, or a whole frame, drew and cost.
        struct Section final
        {
            /// The name the pass was prepared with, or empty for a whole frame.
            Str32  Name;

            /// The number of batches submitted, one for each draw call.
            UInt32 Batches   = 0;

            /// The number of instances the batches drew.
            UInt32 Instances = 0;

            /// The number of triangles submitted, counted before any is culled.
            UInt32 Triangles = 0;

            /// The time spent on the graphics device in milliseconds, or zero when the device cannot be timed.
            Real64 Time      = 0.0;
        };

        /// The passes of the frame, in the order they were drawn.
        Sequence<Section> Passes;

        /// The video memory the process holds in MBs, or zero when the backend does not tell.
        UInt32            Memory = 0;

        /// The video memory the system lets the process hold in MBs, or zero when the backend does not tell.
        UInt32            Budget = 0;

        /// \brief Adds up every pass of the frame.
        ///
        /// \return The sum of the passes, without a name.
        ZY_INLINE Section GetTotal() const
        {
            Section Total;

            for (ConstRef<Section> Pass : Passes)
            {
                Total.Batches   += Pass.Batches;
                Total.Instances += Pass.Instances;
                Total.Triangles += Pass.Triangles;
                Total.Time      += Pass.Time;
            }
            return Total;
        }
    };

    /// \brief Describes a rectangular scissor region for pixel clipping during rendering.
    struct Scissor final
    {
        /// The X screen coordinate of the region's origin, in pixels.
        UInt16 X      = 0;

        /// The Y screen coordinate of the region's origin, in pixels.
        UInt16 Y      = 0;

        /// The width of the scissor region, in pixels.
        UInt16 Width  = 0;

        /// The height of the scissor region, in pixels.
        UInt16 Height = 0;
    };

    /// \brief Describes a rectangular viewport for transforming normalized device coordinates.
    struct Viewport final
    {
        /// The X coordinate of the top-left corner in screen space.
        Real32 X        = 0.0f;

        /// The Y coordinate of the top-left corner in screen space.
        Real32 Y        = 0.0f;

        /// The width of the viewport in pixels.
        Real32 Width    = 0.0f;

        /// The height of the viewport in pixels.
        Real32 Height   = 0.0f;

        /// The minimum depth value for depth range mapping.
        Real32 MinDepth = 0.0f;

        /// The maximum depth value for depth range mapping.
        Real32 MaxDepth = 1.0f;
    };

    /// \brief Describes the configuration for a color attachment in a render pass.
    struct ColorAttachment final
    {
        /// The texture object used as the render target for this attachment.
        Object Target      = 0;

        /// The mipmap level of the render target (if applicable).
        UInt8  TargetLevel = 0;

        /// The array slice or cube face of the render target.
        UInt16 TargetLayer = 0;

        /// The operation to perform on the color buffer at the beginning of a render pass.
        Action LoadAction  = Action::Clear;

        /// The operation to perform on the color buffer at the end of a render pass.
        Action StoreAction = Action::Store;
    };

    /// \brief Describes the configuration for a depth/stencil attachment in a render pass.
    struct DepthAttachment final
    {
        /// The texture object used as the render target for this attachment.
        Object Target             = 0;

        /// The mipmap level of the render target (if applicable).
        UInt8  TargetLevel        = 0;

        /// The array slice or cube face of the render target.
        UInt16 TargetLayer        = 0;

        /// The operation to perform on the depth buffer at the beginning of a render pass.
        Action DepthLoadAction    = Action::Clear;

        /// The operation to perform on the depth buffer at the end of a render pass.
        Action DepthStoreAction   = Action::Store;

        /// The operation to perform on the stencil buffer at the beginning of a render pass.
        Action StencilLoadAction  = Action::Clear;

        /// The operation to perform on the stencil buffer at the end of a render pass.
        Action StencilStoreAction = Action::Store;
    };

    /// \brief Describes the layout of a vertex attribute within a vertex buffer.
    struct Attribute final
    {
        /// The location of the vertex attribute in the shader.
        UInt8        Location = 0;

        /// The data format of the vertex attribute.
        VertexFormat Format   = VertexFormat::Float32x4;

        /// The byte offset of the attribute within the vertex structure.
        UInt16       Offset   = 0;

        /// The input stream index for the attribute.
        UInt8        Stream   = 0;

        /// The divisor for instanced rendering (0 = per-vertex, 1 = per-instance, n = per-step).
        UInt8        Divisor  = 0;
    };

    /// \brief Represents the vertex attributes a program's input stage consumes.
    using Attributes = Sequence<Attribute, kMaxAttributes>;

    /// \brief Describes a buffer stream used for vertex, index, or uniform input.
    struct Stream final
    {
        /// The buffer object providing the data for this stream.
        Object Buffer = 0;

        /// The byte stride between consecutive elements in the buffer.
        UInt16 Stride = 0;

        /// The byte offset within the buffer where the stream data begins.
        UInt32 Offset = 0;

        /// \brief Checks whether two streams name the same range of the same buffer.
        ///
        /// \param Other The stream to compare against.
        /// \return `true` if every field matches, otherwise `false`.
        ZY_INLINE constexpr Bool operator==(ConstRef<Stream> Other) const = default;
    };

    /// \brief Describes the sampling parameters for texture access in shaders.
    struct Sampler final
    {
        /// The wrapping mode for the U (horizontal) texture coordinate.
        TextureAddress AddressModeU = TextureAddress::Clamp;

        /// The wrapping mode for the V (vertical) texture coordinate.
        TextureAddress AddressModeV = TextureAddress::Clamp;

        /// The wrapping mode for the W (depth) texture coordinate.
        TextureAddress AddressModeW = TextureAddress::Clamp;

        /// The filtering method used when sampling the texture.
        TextureFilter  Filter       = TextureFilter::LinearMipLinear;

        /// The comparison function used for comparison sampling (shadow/depth maps).
        TestCondition  Comparison   = TestCondition::None;

        /// The border color used when wrap mode border is selected.
        TextureBorder  Border       = TextureBorder::OpaqueBlack;

        /// \brief Checks whether the sampler configuration is the default configuration.
        ///
        /// \return `true` if the sampler is in its default state, `false` otherwise.
        ZY_INLINE Bool IsDefault() const
        {
            return AddressModeU == TextureAddress::Clamp &&
                   AddressModeV == TextureAddress::Clamp &&
                   AddressModeW == TextureAddress::Clamp &&
                   Filter       == TextureFilter::LinearMipLinear &&
                   Comparison   == TestCondition::None &&
                   Border       == TextureBorder::OpaqueBlack;
        }
    };

    /// \brief Represents a preprocessor macro used in shader compilation.
    struct Macro final
    {
        /// The name of the preprocessor macro.
        Str32 Name;

        /// The value assigned to the preprocessor macro (optional).
        Str32 Value;
    };

    /// \brief Represents a complete shader program composed of multiple shader modules.
    struct Program final
    {
        /// The shader modules for each pipeline stage (vertex, fragment, etc.).
        Array<Blob, ZyEnum::Count<ShaderStage>()> Modules;

        /// The preprocessor macros used during shader compilation.
        Sequence<Macro>                           Macros;
    };

    /// \brief Describes the resource interface of a shader program.
    struct Signature final
    {
        /// The vertex attributes consumed by the program's input stage.
        Attributes Attributes;
    };

    /// \brief Describes the fixed-function GPU state for a rendering pipeline.
    struct States final
    {
        /// The face culling mode.
        Cull           Cull                  = Cull::Back;

        /// The polygon fill mode.
        Fill           Fill                  = Fill::Solid;

        /// `true` when the scissor test is enabled.
        Bool           Scissor               = false;

        /// The source blend factor for the color channels.
        BlendFactor    BlendSrcColor         = BlendFactor::One;

        /// The destination blend factor for the color channels.
        BlendFactor    BlendDstColor         = BlendFactor::Zero;

        /// The blend equation for the color channels.
        BlendFunction  BlendEquationColor    = BlendFunction::Add;

        /// The source blend factor for the alpha channel.
        BlendFactor    BlendSrcAlpha         = BlendFactor::One;

        /// The destination blend factor for the alpha channel.
        BlendFactor    BlendDstAlpha         = BlendFactor::Zero;

        /// The blend equation for the alpha channel.
        BlendFunction  BlendEquationAlpha    = BlendFunction::Add;

        /// The write mask selecting which color channels are written.
        Channel        Channel               = Channel::RGBA;

        /// `true` when fragments are clipped against the depth range.
        Bool           DepthClip             = true;

        /// `true` when the depth buffer is written.
        Bool           DepthMask             = true;

        /// The comparison used for the depth test.
        TestCondition  DepthTest             = TestCondition::LessEqual;

        /// The constant offset added to each fragment's depth.
        Real32         DepthBias             = 0.0f;

        /// The multiplier applied to a fragment's slope when biasing its depth.
        Real32         DepthBiasSlope        = 0.0f;

        /// The largest depth bias applied.
        Real32         DepthBiasClamp        = 0.0f;

        /// The bitmask selecting the stencil bits read.
        UInt8          StencilReadMask       = 0xFF;

        /// The bitmask selecting the stencil bits written.
        UInt8          StencilWriteMask      = 0xFF;

        /// The stencil comparison for front-facing geometry.
        TestCondition  StencilFrontTest      = TestCondition::Always;

        /// The action when the stencil test fails on front faces.
        TestAction     StencilFrontFail      = TestAction::Keep;

        /// The action when the stencil test passes but the depth test fails on front faces.
        TestAction     StencilFrontDepthFail = TestAction::Keep;

        /// The action when both the stencil and depth tests pass on front faces.
        TestAction     StencilFrontDepthPass = TestAction::Keep;

        /// The stencil comparison for back-facing geometry.
        TestCondition  StencilBackTest       = TestCondition::Always;

        /// The action when the stencil test fails on back faces.
        TestAction     StencilBackFail       = TestAction::Keep;

        /// The action when the stencil test passes but the depth test fails on back faces.
        TestAction     StencilBackDepthFail  = TestAction::Keep;

        /// The action when both the stencil and depth tests pass on back faces.
        TestAction     StencilBackDepthPass  = TestAction::Keep;

        /// The primitive topology vertices are assembled into.
        Primitive      Topology              = Primitive::TriangleList;

        /// \brief Checks whether blending does anything a plain write would not.
        ///
        /// \return `true` if any blend factor or equation departs from source-over-nothing, otherwise `false`.
        ZY_INLINE constexpr Bool UsesBlending() const
        {
            return BlendSrcColor      != BlendFactor::One
                || BlendSrcAlpha      != BlendFactor::One
                || BlendDstColor      != BlendFactor::Zero
                || BlendDstAlpha      != BlendFactor::Zero
                || BlendEquationColor != BlendFunction::Add
                || BlendEquationAlpha != BlendFunction::Add;
        }

        /// \brief Checks whether the depth buffer is read or written at all.
        ///
        /// \return `true` if depth is tested or written, otherwise `false`.
        ZY_INLINE constexpr Bool UsesDepth() const
        {
            return DepthTest != TestCondition::Always || DepthMask;
        }

        /// \brief Checks whether the stencil buffer is read or written at all.
        ///
        /// \return `true` if either face tests or acts on the stencil, otherwise `false`.
        ZY_INLINE constexpr Bool UsesStencil() const
        {
            return StencilFrontTest      != TestCondition::Always
                || StencilFrontFail      != TestAction::Keep
                || StencilFrontDepthFail != TestAction::Keep
                || StencilFrontDepthPass != TestAction::Keep
                || StencilBackTest       != TestCondition::Always
                || StencilBackFail       != TestAction::Keep
                || StencilBackDepthFail  != TestAction::Keep
                || StencilBackDepthPass  != TestAction::Keep;
        }
    };

    /// \brief Describes the parameters for a draw call.
    struct Invocation final
    {
        /// The number of vertices or indices to draw.
        UInt32 Count     = 0;

        /// The base vertex index for non-indexed draw calls or the vertex offset for indexed draw calls.
        SInt32 Base      = 0;

        /// The first index to draw for indexed draw calls, or the first vertex for non-indexed draw calls.
        UInt32 Offset    = 0;

        /// The number of instances to draw for instanced rendering (1 for non-instanced draws).
        UInt32 Instances = 1;
    };

    /// \brief Represents a complete draw item, encapsulating all state and resources needed for a single draw call.
    struct Command final
    {
        /// \brief The maximum number of sampler bindings allowed per draw command.
        static constexpr UInt8 kMaxSamplers = 0x10;

        /// \brief The maximum number of texture bindings allowed per draw command.
        static constexpr UInt8 kMaxTextures = 0x10;

        /// \brief The maximum number of uniform buffer bindings allowed per draw command.
        static constexpr UInt8 kMaxUniforms = 0x04;

        /// \brief The maximum number of vertex buffer streams allowed per draw command.
        static constexpr UInt8 kMaxVertices = 0x08;

        /// The scissor rectangle defining the pixel area affected by rendering.
        Scissor                         Scissor;

        /// The stencil reference value used in stencil testing and operations.
        UInt8                           Stencil    = 0;

        /// The pipeline state object defining the fixed-function state and shader program for rendering.
        Object                          Pipeline   = 0;

        /// The list of vertex buffer streams providing vertex data for the draw call.
        Sequence<Stream, kMaxVertices>  Vertices;

        /// The stream providing index data for indexed draw calls (optional).
        Stream                          Indices;

        /// The list of uniform buffer streams providing shader constants for the draw call.
        Array<Stream, kMaxUniforms>     Uniforms;

        /// The list of sampler bindings for the shader stages used in the draw call.
        Sequence<Object, kMaxSamplers>  Samplers;

        /// The list of texture bindings for the shader stages used in the draw call.
        Sequence<Object, kMaxTextures>  Textures;

        /// The parameters defining the draw call, including vertex count, instance count, and offsets.
        Invocation                      Parameters;
    };
}