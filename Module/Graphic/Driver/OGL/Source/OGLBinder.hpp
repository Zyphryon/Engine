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
#include "Zyphryon.Math/Geometry/Rect.hpp"

// -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
// [   CODE   ]
// -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

namespace ZyGraphic::OGL
{
    /// \brief Mirrors what is bound to the context, so a draw only sends the calls that change it.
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

        /// \brief Begins a pass, opening the scissor test and write masks its clear honours.
        ///
        /// \param Pass The pass about to be cleared, whose height the display's scissor is flipped against.
        void Prepare(ConstRef<Pass> Pass);

        /// \brief Puts the context in the state of an empty draw, after the driver bound objects itself or reused an id.
        void Invalidate();

        /// \brief Binds what a draw needs and differs from what the context holds.
        ///
        /// \param Draw The draw being bound, whose pipeline is ready.
        void Apply(ConstRef<Command> Draw);

    private:

        /// \brief Sets the blend switch, write mask, factors and equations that differ from the mirror.
        ///
        /// \param Blend The blend state to bind.
        /// \param Valid `true` when the mirror may be trusted, `false` to send everything.
        void ApplyBlend(ConstRef<Blend> Blend, Bool Valid);

        /// \brief Sets the depth test, write mask, comparison, clamping and bias that differ from the mirror.
        ///
        /// \param Depth The depth state to bind.
        /// \param Valid `true` when the mirror may be trusted, `false` to send everything.
        void ApplyDepth(ConstRef<Depth> Depth, Bool Valid);

        /// \brief Sets the stencil test, write mask, functions and operations that differ from the mirror.
        ///
        /// \param Stencil   The stencil state to bind.
        /// \param Reference The reference value both faces compare against.
        /// \param Valid     `true` when the mirror may be trusted, `false` to send everything.
        void ApplyStencil(ConstRef<Stencil> Stencil, UInt8 Reference, Bool Valid);

        /// \brief Sets face culling, the scissor test and the polygon mode that differ from the mirror.
        ///
        /// \param Raster The rasterizer state to bind.
        /// \param Valid  `true` when the mirror may be trusted, `false` to send everything.
        void ApplyRaster(ConstRef<Raster> Raster, Bool Valid);

        /// \brief Sets the scissor rectangle, flipped against the window's height in the display pass.
        ///
        /// \param Scissor The rectangle to bind, with its origin at the top-left corner.
        void ApplyScissor(ConstRef<Scissor> Scissor);

        /// \brief Binds the vertex streams and points the pipeline's attributes at them.
        ///
        /// \param Draw The draw being bound, whose base vertex moves the offsets without \ref Feature::BaseVertex.
        void ApplyVertices(ConstRef<Command> Draw);

        /// \brief Binds the index buffer.
        ///
        /// \param Indices The index stream to bind, whose offset the draw applies.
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

        /// \brief Gets the base vertex a draw folds into its per-vertex streams when the context cannot apply it.
        ///
        /// \param Draw The draw whose base is folded.
        /// \return The base vertex of an indexed draw without \ref Feature::BaseVertex, otherwise `0`.
        SInt32 Fold(ConstRef<Command> Draw) const;

    private:

        // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
        // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

        ConstRef<Device>    mDevice;
        ConstSpan<Buffer>   mBuffers;
        ConstSpan<Pipeline> mPipelines;
        ConstSpan<Sampler>  mSamplers;
        ConstSpan<Texture>  mTextures;

        // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
        // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

        ConstPtr<Pass>      mPass;
        Command             mCommand;
        GLenum              mOrigin;
        GLuint              mProgram;
        GLuint              mIndices;
        Blend               mBlend;
        Depth               mDepth;
        Stencil             mStencil;
        UInt8               mReference;
        Raster              mRaster;
        IntRect             mScissor;
        UInt32              mAttributes;
        UInt32              mUnit;
    };
}