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

#include "OGLBuffer.hpp"
#include "OGLPass.hpp"
#include "OGLPipeline.hpp"
#include "OGLSampler.hpp"

// -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
// [   CODE   ]
// -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

namespace ZyGraphic::OGL
{
    /// \brief Represents what is bound to the context, so a draw only binds what differs from the last one.
    class Binder final
    {
    public:

        /// \brief Constructs a binder over the driver's tables.
        ///
        /// \param Device    The device of the context, read once it is current.
        /// \param Buffers   The buffer table the draws' streams index.
        /// \param Pipelines The pipeline table the draws index.
        /// \param Samplers  The sampler table the draws' samplers index.
        /// \param Textures  The texture table the draws' textures index.
        Binder(
            ConstRef<Device>    Device,
            ConstSpan<Buffer>   Buffers,
            ConstSpan<Pipeline> Pipelines,
            ConstSpan<Sampler>  Samplers,
            ConstSpan<Texture>  Textures);

        /// \brief Begins a pass, which the scissor rectangles of its draws are set against.
        ///
        /// \param Pass The pass being recorded, whose height the display's scissor is flipped against.
        void Prepare(ConstRef<Pass> Pass);

        /// \brief Puts the context in the state of an empty draw, which the next draw is then compared against.
        void Invalidate();

        /// \brief Binds what a draw needs and differs from the last draw bound.
        ///
        /// \param Draw The draw being bound, whose pipeline is ready.
        void Apply(ConstRef<Command> Draw);

    private:

        /// \brief Binds the program and the fixed-function state of a draw's pipeline, with its stencil reference.
        ///
        /// \param Draw The draw being bound.
        void ApplyPipeline(ConstRef<Command> Draw);

        /// \brief Binds the scissor rectangle.
        ///
        /// \param Scissor The scissor rectangle to bind, with its origin at the top-left corner.
        void ApplyScissor(ConstRef<Scissor> Scissor);

        /// \brief Binds the vertex streams and points the pipeline's attributes at them.
        ///
        /// \param Draw The draw being bound, whose base vertex moves the offsets without \ref Feature::BaseVertex.
        void ApplyVertices(ConstRef<Command> Draw);

        /// \brief Binds the index stream.
        ///
        /// \param Indices The index stream to bind.
        void ApplyIndices(ConstRef<Stream> Indices);

        /// \brief Binds the uniform buffer ranges.
        ///
        /// \param Uniforms The uniform range of each slot.
        void ApplyUniforms(ConstSpan<Stream> Uniforms);

        /// \brief Binds the samplers.
        ///
        /// \param Samplers The sampler of each texture unit.
        void ApplySamplers(ConstSpan<Object> Samplers);

        /// \brief Binds the textures.
        ///
        /// \param Textures The texture of each texture unit.
        void ApplyTextures(ConstSpan<Object> Textures);

        /// \brief Sets the scissor rectangle, flipped against the window's height in the display pass.
        ///
        /// \param Scissor The rectangle, with its origin at the top-left corner.
        void Clip(ConstRef<Scissor> Scissor) const;

        /// \brief Gets the base vertex a draw folds into its per-vertex streams when the context cannot apply it.
        ///
        /// \param Draw The draw whose base is folded.
        /// \return The base vertex of an indexed draw without \ref Feature::BaseVertex, otherwise `0`.
        SInt32 Fold(ConstRef<Command> Draw) const;

        /// \brief Sets the blend switch, write mask, factors and equations that differ from what is bound.
        ///
        /// \param Blend The blend state to bind.
        /// \param Valid `true` when what is bound may be trusted, `false` to set everything.
        void ApplyBlend(ConstRef<Blend> Blend, Bool Valid);

        /// \brief Sets the depth test, writes, comparison, clamping and bias.
        ///
        /// \param Depth The depth state to bind.
        void ApplyDepth(ConstRef<Depth> Depth) const;

        /// \brief Sets the stencil test, its functions, operations and write mask.
        ///
        /// \param Stencil   The stencil state to bind.
        /// \param Reference The reference value both faces compare against.
        void ApplyStencil(ConstRef<Stencil> Stencil, UInt8 Reference) const;

        /// \brief Sets face culling, the scissor test and the polygon mode.
        ///
        /// \param Raster The rasterizer state to bind.
        void ApplyRaster(ConstRef<Raster> Raster) const;

    private:

        // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
        // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

        ConstRef<Device>    mDevice;
        Command             mCommand;
        ConstSpan<Buffer>   mBuffers;
        ConstSpan<Pipeline> mPipelines;
        ConstSpan<Sampler>  mSamplers;
        ConstSpan<Texture>  mTextures;

        // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
        // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

        ConstPtr<Pass>      mPass;
        UInt32              mAttributes;
        UInt32              mUnit;
        Blend               mBlend;
    };
}