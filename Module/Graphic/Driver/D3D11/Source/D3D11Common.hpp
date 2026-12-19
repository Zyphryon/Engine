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

#include "Zyphryon.Graphic/Types.hpp"
#include <d3d11_1.h>
#include <wrl/client.h>

// -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
// [   CODE   ]
// -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

namespace ZyGraphic::D3D11
{
    /// \brief Represents a smart pointer for COM objects.
    template<typename Type>
    using ComPtr = Microsoft::WRL::ComPtr<Type>;

    /// \brief Converts \ref BlendFactor into the matching Direct3D 11 enumeration.
    constexpr D3D11_BLEND Convert(BlendFactor Value)
    {
        static constexpr Array kMapping = {
            D3D11_BLEND_ZERO,                           // BlendFactor::Zero
            D3D11_BLEND_ONE,                            // BlendFactor::One
            D3D11_BLEND_SRC_COLOR,                      // BlendFactor::SrcColor
            D3D11_BLEND_INV_SRC_COLOR,                  // BlendFactor::OneMinusSrcColor
            D3D11_BLEND_SRC_ALPHA,                      // BlendFactor::SrcAlpha
            D3D11_BLEND_INV_SRC_ALPHA,                  // BlendFactor::OneMinusSrcAlpha
            D3D11_BLEND_DEST_COLOR,                     // BlendFactor::DstColor
            D3D11_BLEND_INV_DEST_COLOR,                 // BlendFactor::OneMinusDstColor
            D3D11_BLEND_DEST_ALPHA,                     // BlendFactor::DstAlpha
            D3D11_BLEND_INV_DEST_ALPHA,                 // BlendFactor::OneMinusDstAlpha
        };
        return kMapping[ZyEnum::Cast(Value)];
    }

    /// \brief Converts \ref BlendFunction into the matching Direct3D 11 enumeration.
    constexpr D3D11_BLEND_OP Convert(BlendFunction Value)
    {
        static constexpr Array kMapping = {
            D3D11_BLEND_OP_ADD,                         // BlendFunction::Add
            D3D11_BLEND_OP_SUBTRACT,                    // BlendFunction::Subtract
            D3D11_BLEND_OP_REV_SUBTRACT,                // BlendFunction::ReverseSubtract
            D3D11_BLEND_OP_MIN,                         // BlendFunction::Min
            D3D11_BLEND_OP_MAX,                         // BlendFunction::Max
        };
        return kMapping[ZyEnum::Cast(Value)];
    }

    /// \brief Converts \ref Cull into the matching Direct3D 11 face enumeration.
    constexpr D3D11_CULL_MODE Convert(Cull Value)
    {
        static constexpr Array kMapping = {
            D3D11_CULL_NONE,                            // Cull::None
            D3D11_CULL_BACK,                            // Cull::Back
            D3D11_CULL_FRONT,                           // Cull::Front
        };
        return kMapping[ZyEnum::Cast(Value)];
    }

    /// \brief Converts \ref Fill into the matching Direct3D 11 fill-mode enumeration.
    constexpr D3D11_FILL_MODE Convert(Fill Value)
    {
        static constexpr Array kMapping = {
            D3D11_FILL_SOLID,                           // Fill::Solid
            D3D11_FILL_WIREFRAME,                       // Fill::Wireframe
        };
        return kMapping[ZyEnum::Cast(Value)];
    }

    /// \brief Converts \ref Primitive into the matching Direct3D 11 topology enumeration.
    constexpr D3D11_PRIMITIVE_TOPOLOGY Convert(Primitive Value)
    {
        static constexpr Array kMapping = {
            D3D11_PRIMITIVE_TOPOLOGY_POINTLIST,         // Primitive::PointList
            D3D11_PRIMITIVE_TOPOLOGY_LINELIST,          // Primitive::LineList
            D3D11_PRIMITIVE_TOPOLOGY_LINESTRIP,         // Primitive::LineStrip
            D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST,      // Primitive::TriangleList
            D3D11_PRIMITIVE_TOPOLOGY_TRIANGLESTRIP,     // Primitive::TriangleStrip
        };
        return kMapping[ZyEnum::Cast(Value)];
    }

    /// \brief Converts \ref Storage into the matching Direct3D 11 usage enumeration.
    constexpr D3D11_USAGE Convert(Storage Value)
    {
        static constexpr Array kMapping = {
            D3D11_USAGE_IMMUTABLE,                      // Storage::Immutable
            D3D11_USAGE_DYNAMIC,                        // Storage::Dynamic
            D3D11_USAGE_DEFAULT,                        // Storage::Stream
        };
        return kMapping[ZyEnum::Cast(Value)];
    }

    /// \brief Converts \ref TestAction into the matching Direct3D 11 stencil operation enumeration.
    constexpr D3D11_STENCIL_OP Convert(TestAction Value)
    {
        static constexpr Array kMapping = {
            D3D11_STENCIL_OP_KEEP,                      // TestAction::Keep
            D3D11_STENCIL_OP_REPLACE,                   // TestAction::Replace
            D3D11_STENCIL_OP_ZERO,                      // TestAction::Zero
            D3D11_STENCIL_OP_DECR,                      // TestAction::Decrement
            D3D11_STENCIL_OP_DECR_SAT,                  // TestAction::DecrementSaturate
            D3D11_STENCIL_OP_INVERT,                    // TestAction::Invert
            D3D11_STENCIL_OP_INCR,                      // TestAction::Increment
            D3D11_STENCIL_OP_INCR_SAT,                  // TestAction::IncrementSaturate
        };
        return kMapping[ZyEnum::Cast(Value)];
    }

    /// \brief Converts \ref TestCondition into the matching Direct3D 11 comparison enumeration.
    constexpr D3D11_COMPARISON_FUNC Convert(TestCondition Value)
    {
        static constexpr Array kMapping = {
            D3D11_COMPARISON_ALWAYS,                    // TestCondition::None
            D3D11_COMPARISON_ALWAYS,                    // TestCondition::Always
            D3D11_COMPARISON_NEVER,                     // TestCondition::Never
            D3D11_COMPARISON_GREATER,                   // TestCondition::Greater
            D3D11_COMPARISON_GREATER_EQUAL,             // TestCondition::GreaterEqual
            D3D11_COMPARISON_EQUAL,                     // TestCondition::Equal
            D3D11_COMPARISON_NOT_EQUAL,                 // TestCondition::NotEqual
            D3D11_COMPARISON_LESS,                      // TestCondition::Less
            D3D11_COMPARISON_LESS_EQUAL,                // TestCondition::LessEqual
        };
        return kMapping[ZyEnum::Cast(Value)];
    }

    /// \brief Converts \ref TextureAddress into the matching Direct3D 11 address enumeration.
    constexpr D3D11_TEXTURE_ADDRESS_MODE Convert(TextureAddress Value)
    {
        static constexpr Array kMapping = {
            D3D11_TEXTURE_ADDRESS_CLAMP,                // TextureAddress::Clamp
            D3D11_TEXTURE_ADDRESS_BORDER,               // TextureAddress::Border
            D3D11_TEXTURE_ADDRESS_WRAP,                 // TextureAddress::Repeat
            D3D11_TEXTURE_ADDRESS_MIRROR,               // TextureAddress::Mirror
        };
        return kMapping[ZyEnum::Cast(Value)];
    }

    /// \brief Resolves the border color (RGBA) associated with a \ref TextureBorder.
    constexpr ConstPtr<FLOAT> Convert(TextureBorder Value)
    {
        static constexpr FLOAT kMapping[][4] = {
            { 0.0f, 0.0f, 0.0f, 1.0f },                 // TextureBorder::OpaqueBlack
            { 1.0f, 1.0f, 1.0f, 1.0f },                 // TextureBorder::OpaqueWhite
            { 0.0f, 0.0f, 0.0f, 0.0f },                 // TextureBorder::TransparentBlack
        };
        return kMapping[ZyEnum::Cast(Value)];
    }

    /// \brief Converts \ref TextureFilter into the matching Direct3D 11 filter enumeration.
    constexpr D3D11_FILTER Convert(TextureFilter Value)
    {
        static constexpr Array kMapping = {
            D3D11_FILTER_MIN_MAG_MIP_POINT,             // TextureFilter::Point
            D3D11_FILTER_MIN_MAG_MIP_POINT,             // TextureFilter::PointMipPoint
            D3D11_FILTER_MIN_MAG_POINT_MIP_LINEAR,      // TextureFilter::PointMipLinear
            D3D11_FILTER_MIN_MAG_MIP_LINEAR,            // TextureFilter::Linear
            D3D11_FILTER_MIN_MAG_LINEAR_MIP_POINT,      // TextureFilter::LinearMipPoint
            D3D11_FILTER_MIN_MAG_MIP_LINEAR,            // TextureFilter::LinearMipLinear
            D3D11_FILTER_ANISOTROPIC,                   // TextureFilter::Anisotropic2x
            D3D11_FILTER_ANISOTROPIC,                   // TextureFilter::Anisotropic4x
            D3D11_FILTER_ANISOTROPIC,                   // TextureFilter::Anisotropic8x
            D3D11_FILTER_ANISOTROPIC,                   // TextureFilter::Anisotropic16x
        };
        return kMapping[ZyEnum::Cast(Value)];
    }

    /// \brief Converts \ref TextureFilter into the maximum anisotropy it samples with.
    constexpr UINT ConvertAnisotropy(TextureFilter Value)
    {
        switch (Value)
        {
        case TextureFilter::Anisotropic2x:
            return 2;
        case TextureFilter::Anisotropic4x:
            return 4;
        case TextureFilter::Anisotropic8x:
            return 8;
        case TextureFilter::Anisotropic16x:
            return 16;
        default:
            return 1;
        }
    }

    /// \brief Converts \ref TextureFormat into the matching Direct3D 11 (DXGI) format enumeration.
    constexpr DXGI_FORMAT Convert(TextureFormat Value)
    {
        static constexpr Array kMapping = {
            DXGI_FORMAT_UNKNOWN,                        // TextureFormat::Unspecified
            DXGI_FORMAT_BC1_UNORM,                      // TextureFormat::BC1UIntNorm
            DXGI_FORMAT_BC1_UNORM_SRGB,                 // TextureFormat::BC1UIntNorm_sRGB
            DXGI_FORMAT_BC2_UNORM,                      // TextureFormat::BC2UIntNorm
            DXGI_FORMAT_BC2_UNORM_SRGB,                 // TextureFormat::BC2UIntNorm_sRGB
            DXGI_FORMAT_BC3_UNORM,                      // TextureFormat::BC3UIntNorm
            DXGI_FORMAT_BC3_UNORM_SRGB,                 // TextureFormat::BC3UIntNorm_sRGB
            DXGI_FORMAT_BC4_UNORM,                      // TextureFormat::BC4UIntNorm
            DXGI_FORMAT_BC4_SNORM,                      // TextureFormat::BC4SIntNorm
            DXGI_FORMAT_BC5_UNORM,                      // TextureFormat::BC5UIntNorm
            DXGI_FORMAT_BC5_SNORM,                      // TextureFormat::BC5SIntNorm
            DXGI_FORMAT_BC6H_UF16,                      // TextureFormat::BC6UFloat
            DXGI_FORMAT_BC6H_SF16,                      // TextureFormat::BC6SFloat
            DXGI_FORMAT_BC7_UNORM,                      // TextureFormat::BC7UIntNorm
            DXGI_FORMAT_BC7_UNORM_SRGB,                 // TextureFormat::BC7UIntNorm_sRGB
            DXGI_FORMAT_UNKNOWN,                        // TextureFormat::ETC2RGBUIntNorm
            DXGI_FORMAT_UNKNOWN,                        // TextureFormat::ETC2RGBUIntNorm_sRGB
            DXGI_FORMAT_UNKNOWN,                        // TextureFormat::ETC2RGBA1UIntNorm
            DXGI_FORMAT_UNKNOWN,                        // TextureFormat::ETC2RGBA1UIntNorm_sRGB
            DXGI_FORMAT_UNKNOWN,                        // TextureFormat::ETC2RGBAUIntNorm
            DXGI_FORMAT_UNKNOWN,                        // TextureFormat::ETC2RGBAUIntNorm_sRGB
            DXGI_FORMAT_UNKNOWN,                        // TextureFormat::EACR11UIntNorm
            DXGI_FORMAT_UNKNOWN,                        // TextureFormat::EACR11SIntNorm
            DXGI_FORMAT_UNKNOWN,                        // TextureFormat::EACRG11UIntNorm
            DXGI_FORMAT_UNKNOWN,                        // TextureFormat::EACRG11SIntNorm
            DXGI_FORMAT_R8_SINT,                        // TextureFormat::R8SInt
            DXGI_FORMAT_R8_SNORM,                       // TextureFormat::R8SIntNorm
            DXGI_FORMAT_R8_UINT,                        // TextureFormat::R8UInt
            DXGI_FORMAT_R8_UNORM,                       // TextureFormat::R8UIntNorm
            DXGI_FORMAT_R16_SINT,                       // TextureFormat::R16SInt
            DXGI_FORMAT_R16_SNORM,                      // TextureFormat::R16SIntNorm
            DXGI_FORMAT_R16_UINT,                       // TextureFormat::R16UInt
            DXGI_FORMAT_R16_UNORM,                      // TextureFormat::R16UIntNorm
            DXGI_FORMAT_R16_FLOAT,                      // TextureFormat::R16Float
            DXGI_FORMAT_R32_SINT,                       // TextureFormat::R32SInt
            DXGI_FORMAT_R32_UINT,                       // TextureFormat::R32UInt
            DXGI_FORMAT_R32_FLOAT,                      // TextureFormat::R32Float
            DXGI_FORMAT_R8G8_SINT,                      // TextureFormat::RG8SInt
            DXGI_FORMAT_R8G8_SNORM,                     // TextureFormat::RG8SIntNorm
            DXGI_FORMAT_R8G8_UINT,                      // TextureFormat::RG8UInt
            DXGI_FORMAT_R8G8_UNORM,                     // TextureFormat::RG8UIntNorm
            DXGI_FORMAT_R16G16_SINT,                    // TextureFormat::RG16SInt
            DXGI_FORMAT_R16G16_SNORM,                   // TextureFormat::RG16SIntNorm
            DXGI_FORMAT_R16G16_UINT,                    // TextureFormat::RG16UInt
            DXGI_FORMAT_R16G16_UNORM,                   // TextureFormat::RG16UIntNorm
            DXGI_FORMAT_R16G16_FLOAT,                   // TextureFormat::RG16Float
            DXGI_FORMAT_R32G32_SINT,                    // TextureFormat::RG32SInt
            DXGI_FORMAT_R32G32_UINT,                    // TextureFormat::RG32UInt
            DXGI_FORMAT_R32G32_FLOAT,                   // TextureFormat::RG32Float
            DXGI_FORMAT_R32G32B32_SINT,                 // TextureFormat::RGB32SInt
            DXGI_FORMAT_R32G32B32_UINT,                 // TextureFormat::RGB32UInt
            DXGI_FORMAT_R32G32B32_FLOAT,                // TextureFormat::RGB32Float
            DXGI_FORMAT_R8G8B8A8_SINT,                  // TextureFormat::RGBA8SInt
            DXGI_FORMAT_R8G8B8A8_SNORM,                 // TextureFormat::RGBA8SIntNorm
            DXGI_FORMAT_R8G8B8A8_UINT,                  // TextureFormat::RGBA8UInt
            DXGI_FORMAT_R8G8B8A8_UNORM,                 // TextureFormat::RGBA8UIntNorm
            DXGI_FORMAT_R8G8B8A8_UNORM_SRGB,            // TextureFormat::RGBA8UIntNorm_sRGB
            DXGI_FORMAT_R16G16B16A16_SINT,              // TextureFormat::RGBA16SInt
            DXGI_FORMAT_R16G16B16A16_SNORM,             // TextureFormat::RGBA16SIntNorm
            DXGI_FORMAT_R16G16B16A16_UINT,              // TextureFormat::RGBA16UInt
            DXGI_FORMAT_R16G16B16A16_UNORM,             // TextureFormat::RGBA16UIntNorm
            DXGI_FORMAT_R16G16B16A16_FLOAT,             // TextureFormat::RGBA16Float
            DXGI_FORMAT_R32G32B32A32_SINT,              // TextureFormat::RGBA32SInt
            DXGI_FORMAT_R32G32B32A32_UINT,              // TextureFormat::RGBA32UInt
            DXGI_FORMAT_R32G32B32A32_FLOAT,             // TextureFormat::RGBA32Float
            DXGI_FORMAT_R10G10B10A2_UINT,               // TextureFormat::RGB10A2UInt
            DXGI_FORMAT_R10G10B10A2_UNORM,              // TextureFormat::RGB10A2UIntNorm
            DXGI_FORMAT_R11G11B10_FLOAT,                // TextureFormat::R11G11B10Float
            DXGI_FORMAT_R9G9B9E5_SHAREDEXP,             // TextureFormat::RGB9E5Float
            DXGI_FORMAT_R16_TYPELESS,                   // TextureFormat::D16UIntNorm
            DXGI_FORMAT_R32_TYPELESS,                   // TextureFormat::D32Float
            DXGI_FORMAT_R24G8_TYPELESS,                 // TextureFormat::D24S8UIntNorm
            DXGI_FORMAT_R32G8X24_TYPELESS,              // TextureFormat::D32S8UIntNorm
        };
        return kMapping[ZyEnum::Cast(Value)];
    }

    /// \brief Converts \ref Usage into the matching Direct3D 11 bind flags.
    constexpr D3D11_BIND_FLAG Convert(Usage Value)
    {
        UINT Flags = 0;

        if (HasBit(Value, Usage::Vertex))
        {
            Flags |= D3D11_BIND_VERTEX_BUFFER;
        }
        if (HasBit(Value, Usage::Index))
        {
            Flags |= D3D11_BIND_INDEX_BUFFER;
        }
        if (HasBit(Value, Usage::Uniform))
        {
            Flags |= D3D11_BIND_CONSTANT_BUFFER;
        }
        if (HasBit(Value, Usage::Sample))
        {
            Flags |= D3D11_BIND_SHADER_RESOURCE;
        }
        if (HasBit(Value, Usage::Target))
        {
            Flags |= D3D11_BIND_RENDER_TARGET;
        }
        return static_cast<D3D11_BIND_FLAG>(Flags);
    }

    /// \brief Converts \ref VertexFormat into the matching Direct3D 11 (DXGI) format enumeration.
    constexpr DXGI_FORMAT Convert(VertexFormat Value)
    {
        static constexpr Array kMapping = {
            DXGI_FORMAT_R16G16_FLOAT,                   // VertexFormat::Float16x2
            DXGI_FORMAT_R16G16B16A16_FLOAT,             // VertexFormat::Float16x4
            DXGI_FORMAT_R32_FLOAT,                      // VertexFormat::Float32x1
            DXGI_FORMAT_R32G32_FLOAT,                   // VertexFormat::Float32x2
            DXGI_FORMAT_R32G32B32_FLOAT,                // VertexFormat::Float32x3
            DXGI_FORMAT_R32G32B32A32_FLOAT,             // VertexFormat::Float32x4
            DXGI_FORMAT_R8G8B8A8_SINT,                  // VertexFormat::SInt8x4
            DXGI_FORMAT_R8G8B8A8_SNORM,                 // VertexFormat::SIntNorm8x4
            DXGI_FORMAT_R8G8B8A8_UINT,                  // VertexFormat::UInt8x4
            DXGI_FORMAT_R8G8B8A8_UNORM,                 // VertexFormat::UIntNorm8x4
            DXGI_FORMAT_R16G16_SINT,                    // VertexFormat::SInt16x2
            DXGI_FORMAT_R16G16_SNORM,                   // VertexFormat::SIntNorm16x2
            DXGI_FORMAT_R16G16_UINT,                    // VertexFormat::UInt16x2
            DXGI_FORMAT_R16G16_UNORM,                   // VertexFormat::UIntNorm16x2
            DXGI_FORMAT_R16G16B16A16_SINT,              // VertexFormat::SInt16x4
            DXGI_FORMAT_R16G16B16A16_SNORM,             // VertexFormat::SIntNorm16x4
            DXGI_FORMAT_R16G16B16A16_UINT,              // VertexFormat::UInt16x4
            DXGI_FORMAT_R16G16B16A16_UNORM,             // VertexFormat::UIntNorm16x4
            DXGI_FORMAT_R32_SINT,                       // VertexFormat::SInt32x1
            DXGI_FORMAT_R32_UINT,                       // VertexFormat::UInt32x1
            DXGI_FORMAT_R32G32_SINT,                    // VertexFormat::SInt32x2
            DXGI_FORMAT_R32G32_UINT,                    // VertexFormat::UInt32x2
            DXGI_FORMAT_R32G32B32_SINT,                 // VertexFormat::SInt32x3
            DXGI_FORMAT_R32G32B32_UINT,                 // VertexFormat::UInt32x3
            DXGI_FORMAT_R32G32B32A32_SINT,              // VertexFormat::SInt32x4
            DXGI_FORMAT_R32G32B32A32_UINT,              // VertexFormat::UInt32x4
            DXGI_FORMAT_R10G10B10A2_UINT,               // VertexFormat::UInt10_10_10_2
            DXGI_FORMAT_R10G10B10A2_UNORM,              // VertexFormat::UIntNorm10_10_10_2
        };
        return kMapping[ZyEnum::Cast(Value)];
    }

    /// \brief Converts a depth \ref TextureFormat into the format its depth-stencil view reads it as.
    constexpr DXGI_FORMAT ConvertDepth(TextureFormat Value)
    {
        switch (Value)
        {
        case TextureFormat::D16UIntNorm:
            return DXGI_FORMAT_D16_UNORM;
        case TextureFormat::D32Float:
            return DXGI_FORMAT_D32_FLOAT;
        case TextureFormat::D24S8UIntNorm:
            return DXGI_FORMAT_D24_UNORM_S8_UINT;
        case TextureFormat::D32S8UIntNorm:
            return DXGI_FORMAT_D32_FLOAT_S8X24_UINT;
        default:
            return DXGI_FORMAT_UNKNOWN;
        }
    }

    /// \brief Converts \ref TextureFormat into the format its shader resource and render target views read it as.
    constexpr DXGI_FORMAT ConvertView(TextureFormat Value)
    {
        switch (Value)
        {
        case TextureFormat::D16UIntNorm:
            return DXGI_FORMAT_R16_UNORM;
        case TextureFormat::D32Float:
            return DXGI_FORMAT_R32_FLOAT;
        case TextureFormat::D24S8UIntNorm:
            return DXGI_FORMAT_R24_UNORM_X8_TYPELESS;
        case TextureFormat::D32S8UIntNorm:
            return DXGI_FORMAT_R32_FLOAT_X8X24_TYPELESS;
        default:
            return Convert(Value);
        }
    }

    /// \brief Checks the result of a Direct3D call, logging the system's message for a failure.
    ///
    /// \param Result The result the call returned.
    /// \return `true` if the call succeeded, `false` otherwise.
    Bool Check(HRESULT Result);

    /// \brief Loads a library from the system folder alone, so no copy beside the executable is picked up instead.
    ///
    /// \param Name The file name of the library.
    /// \return The library's handle, or `nullptr` when it is not installed.
    HMODULE LoadSystemLibrary(ConstPtr<Wide> Name);
}