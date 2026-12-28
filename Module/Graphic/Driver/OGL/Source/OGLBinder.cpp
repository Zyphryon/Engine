// -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
// Copyright (C) 2021-2026 by Agustin L. Alvarez. All rights reserved.
//
// This work is licensed under the terms of the MIT license.
//
// For a copy, see <https://opensource.org/licenses/MIT>.
// -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

// -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
// [  HEADER  ]
// -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

#include "OGLBinder.hpp"

// -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
// [   CODE   ]
// -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

namespace ZyGraphic::OGL
{
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    template<typename Type>
    static Bool Differ(
        Bool            Valid,
        ConstSpan<Type> Old,
        ConstSpan<Type> New,
        UInt32          Limit,
        Ref<UInt32>     First,
        Ref<UInt32>     Count)
    {
        // A slot past the end of a list counts as empty, so a shorter list clears what a longer one bound.
        UInt32 Last = 0;
        First = Limit;

        for (UInt32 Slot = 0; Slot < Limit; ++Slot)
        {
            const Type Before = (Slot < Old.GetSize() ? Old[Slot] : Type { });
            const Type After  = (Slot < New.GetSize() ? New[Slot] : Type { });

            if (!Valid || Before != After)
            {
                First = Min(First, Slot);
                Last  = Slot + 1;
            }
        }
        Count = (Last > First ? Last - First : 0);
        return Count > 0;
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    static UInt8 Divisor(ConstRef<Attributes> Layout, UInt32 Stream)
    {
        for (ConstRef<Attribute> Attribute : Layout)
        {
            if (Attribute.Stream == Stream)
            {
                return Attribute.Divisor;
            }
        }
        return 0;
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    static UInt Locate(ConstRef<Stream> Stream, UInt8 Divisor, SInt32 Base)
    {
        // A per-instance stream is indexed by instance, which the base vertex never moves.
        const SInt64 Shift = (Divisor ? 0 : static_cast<SInt64>(Base) * Stream.Stride);
        return static_cast<UInt>(static_cast<SInt64>(Stream.Offset) + Shift);
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    static void Point(ConstRef<Attribute> Attribute, ConstRef<Stream> Stream, SInt32 Base)
    {
        const AttributeFormat Description = Convert(Attribute.Format);
        const UInt            Offset      = Locate(Stream, Attribute.Divisor, Base) + Attribute.Offset;
        const ConstPtr<void>  Cursor      = reinterpret_cast<ConstPtr<void>>(Offset);

        if (Description.Integer)
        {
            glVertexAttribIPointer(Attribute.Location, Description.Size, Description.Type, Stream.Stride, Cursor);
        }
        else
        {
            glVertexAttribPointer(
                Attribute.Location, Description.Size, Description.Type, Description.Normalized, Stream.Stride, Cursor);
        }
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    static void Write(UInt8 Mask)
    {
        glColorMask(
            (Mask & 0x01) ? GL_TRUE : GL_FALSE,
            (Mask & 0x02) ? GL_TRUE : GL_FALSE,
            (Mask & 0x04) ? GL_TRUE : GL_FALSE,
            (Mask & 0x08) ? GL_TRUE : GL_FALSE);
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    static void Switch(GLenum Capability, Bool Enable)
    {
        if (Enable)
        {
            glEnable(Capability);
        }
        else
        {
            glDisable(Capability);
        }
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    static Bool Match(ConstRef<Attributes> Old, ConstRef<Attributes> New)
    {
        if (Old.GetSize() != New.GetSize())
        {
            return false;
        }

        for (UInt32 Index = 0; Index < New.GetSize(); ++Index)
        {
            ConstRef<Attribute> Before = Old[Index];
            ConstRef<Attribute> After  = New[Index];

            const Bool Same = Before.Location == After.Location && Before.Format == After.Format
                           && Before.Offset   == After.Offset   && Before.Stream == After.Stream
                           && Before.Divisor  == After.Divisor;

            if (!Same)
            {
                return false;
            }
        }
        return true;
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    static void Format(ConstRef<Attribute> Attribute, Bool Separate)
    {
        // Without separate formats each pointer carries its own format, so only the divisor is set apart.
        if (!Separate)
        {
            glVertexAttribDivisor(Attribute.Location, Attribute.Divisor);
            return;
        }

        const AttributeFormat Description = Convert(Attribute.Format);

        if (Description.Integer)
        {
            glVertexAttribIFormat(Attribute.Location, Description.Size, Description.Type, Attribute.Offset);
        }
        else
        {
            glVertexAttribFormat(
                Attribute.Location, Description.Size, Description.Type, Description.Normalized, Attribute.Offset);
        }
        glVertexAttribBinding(Attribute.Location, Attribute.Stream);
        glVertexBindingDivisor(Attribute.Stream, Attribute.Divisor);
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    static UInt32 Select(ConstRef<Attributes> Layout, UInt Streams)
    {
        // An attribute whose stream the draw leaves out stays disabled, and reads its constant value.
        UInt32 Wanted = 0;

        for (ConstRef<Attribute> Attribute : Layout)
        {
            if (Attribute.Stream < Streams)
            {
                Wanted |= (1u << Attribute.Location);
            }
        }
        return Wanted;
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    static void Toggle(UInt32 Changed, UInt32 Wanted)
    {
        for (UInt32 Location = 0; Changed; ++Location, Changed >>= 1, Wanted >>= 1)
        {
            if (Changed & 1u)
            {
                if (Wanted & 1u)
                {
                    glEnableVertexAttribArray(Location);
                }
                else
                {
                    glDisableVertexAttribArray(Location);
                }
            }
        }
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    Binder::Binder(
        ConstRef<Device>    Device,
        ConstSpan<Buffer>   Buffers,
        ConstSpan<Pipeline> Pipelines,
        ConstSpan<Sampler>  Samplers,
        ConstSpan<Texture>  Textures)
        : mDevice     { Device },
          mBuffers    { Buffers },
          mPipelines  { Pipelines },
          mSamplers   { Samplers },
          mTextures   { Textures },
          mPass       { nullptr },
          mOrigin     { 0 },
          mProgram    { 0 },
          mIndices    { 0 },
          mReference  { 0 },
          mAttributes { 0 },
          mUnit       { 0 }
    {
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    void Binder::Prepare(ConstRef<Pass> Pass)
    {
        mPass = AddressOf(Pass);

        // A framebuffer keeps its rows top-down as D3D does, so only the window is drawn from the lower-left.
        if (const GLenum Origin = Pass.IsDisplay() ? GL_LOWER_LEFT : GL_UPPER_LEFT; Origin != mOrigin)
        {
            glClipControl(Origin, GL_ZERO_TO_ONE);
            mOrigin = Origin;
        }

        // A clear honours the scissor test and the write masks, so they are opened and the next draw narrows them.
        if (mRaster.Scissor)
        {
            glDisable(GL_SCISSOR_TEST);
            mRaster.Scissor = false;
        }

        if (mBlend.Mask != 0x0F)
        {
            Write(0x0F);
            mBlend.Mask = 0x0F;
        }

        if (!mDepth.Write)
        {
            glDepthMask(GL_TRUE);
            mDepth.Write = true;
        }

        if (mStencil.Write != 0xFF)
        {
            glStencilMask(0xFF);
            mStencil.Write = 0xFF;
        }
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    void Binder::Invalidate()
    {
        ConstRef<Pipeline> Empty = mPipelines[0];

        // The context is put in the state of an empty draw, which is what the next draw is compared against.
        mCommand = Command();
        mProgram = 0;
        mIndices = 0;
        mScissor = IntRect();

        glUseProgram(0);
        glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, 0);
        glScissor(0, 0, 0, 0);

        ApplyBlend(Empty.GetBlend(), false);
        ApplyDepth(Empty.GetDepth(), false);
        ApplyStencil(Empty.GetStencil(), 0, false);
        ApplyRaster(Empty.GetRaster(), false);
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    void Binder::Apply(ConstRef<Command> Draw)
    {
        ConstRef<Pipeline> Pipeline = mPipelines[Draw.Pipeline];

        if (const GLuint Program = Pipeline.GetHandle(); Program != mProgram)
        {
            glUseProgram(Program);
            mProgram = Program;
        }

        ApplyBlend(Pipeline.GetBlend(), true);
        ApplyDepth(Pipeline.GetDepth(), true);
        ApplyStencil(Pipeline.GetStencil(), Draw.Stencil, true);
        ApplyRaster(Pipeline.GetRaster(), true);

        // A rectangle is only read with the scissor test on, so a draw without it leaves the last one bound.
        if (Pipeline.GetRaster().Scissor)
        {
            ApplyScissor(Draw.Scissor);
        }

        ApplyVertices(Draw);
        ApplyIndices(Draw.Indices);
        ApplyUniforms(Draw.Uniforms);
        ApplySamplers(Draw.Samplers);
        ApplyTextures(Draw.Textures);

        mCommand = Draw;
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    void Binder::ApplyBlend(ConstRef<Blend> Blend, Bool Valid)
    {
        if (Valid && mBlend == Blend)
        {
            return;
        }

        if (!Valid || mBlend.Enable != Blend.Enable)
        {
            Switch(GL_BLEND, Blend.Enable);
        }

        if (!Valid || mBlend.Mask != Blend.Mask)
        {
            Write(Blend.Mask);
        }

        mBlend.Enable = Blend.Enable;
        mBlend.Mask   = Blend.Mask;

        // A disabled blend never reads its factors or equations, so they keep what the last enabled one set.
        if (Valid && !Blend.Enable)
        {
            return;
        }

        const Bool Factors = mBlend.SrcColor != Blend.SrcColor || mBlend.DstColor != Blend.DstColor
                          || mBlend.SrcAlpha != Blend.SrcAlpha || mBlend.DstAlpha != Blend.DstAlpha;

        if (!Valid || Factors)
        {
            glBlendFuncSeparate(Blend.SrcColor, Blend.DstColor, Blend.SrcAlpha, Blend.DstAlpha);
        }

        if (!Valid || mBlend.EquationColor != Blend.EquationColor || mBlend.EquationAlpha != Blend.EquationAlpha)
        {
            glBlendEquationSeparate(Blend.EquationColor, Blend.EquationAlpha);
        }
        mBlend = Blend;
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    void Binder::ApplyDepth(ConstRef<Depth> Depth, Bool Valid)
    {
        if (Valid && mDepth == Depth)
        {
            return;
        }

        if (!Valid || mDepth.Enable != Depth.Enable)
        {
            Switch(GL_DEPTH_TEST, Depth.Enable);
        }

        if (!Valid || mDepth.Write != Depth.Write)
        {
            glDepthMask(Depth.Write ? GL_TRUE : GL_FALSE);
        }

        if (!Valid || mDepth.Test != Depth.Test)
        {
            glDepthFunc(Depth.Test);
        }

        // Without depth clamping every primitive is clipped, which is what most pipelines ask for anyway.
        if (mDevice.Has(Feature::DepthClamp) && (!Valid || mDepth.Clip != Depth.Clip))
        {
            Switch(GL_DEPTH_CLAMP, !Depth.Clip);
        }

        if (!Valid || mDepth.Bias != Depth.Bias || mDepth.Slope != Depth.Slope)
        {
            Switch(GL_POLYGON_OFFSET_FILL, Depth.Bias != 0.0f || Depth.Slope != 0.0f);
            glPolygonOffset(Depth.Slope, Depth.Bias);
        }
        mDepth = Depth;
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    void Binder::ApplyStencil(ConstRef<Stencil> Stencil, UInt8 Reference, Bool Valid)
    {
        if (Valid && mStencil == Stencil && (!Stencil.Enable || mReference == Reference))
        {
            return;
        }

        if (!Valid || mStencil.Enable != Stencil.Enable)
        {
            Switch(GL_STENCIL_TEST, Stencil.Enable);
        }

        // A clear honours the write mask with the test off too, so the mask is kept apart from the test.
        if (!Valid || mStencil.Write != Stencil.Write)
        {
            glStencilMask(Stencil.Write);
        }

        mStencil.Enable = Stencil.Enable;
        mStencil.Write  = Stencil.Write;

        // A disabled test never reads its functions or operations, so they keep what the last enabled one set.
        if (Valid && !Stencil.Enable)
        {
            return;
        }

        const Bool Compare = mReference != Reference || mStencil.Read != Stencil.Read
                          || mStencil.Front.Test != Stencil.Front.Test || mStencil.Back.Test != Stencil.Back.Test;

        if (!Valid || Compare)
        {
            if (Stencil.Front.Test == Stencil.Back.Test)
            {
                glStencilFunc(Stencil.Front.Test, Reference, Stencil.Read);
            }
            else
            {
                glStencilFuncSeparate(GL_FRONT, Stencil.Front.Test, Reference, Stencil.Read);
                glStencilFuncSeparate(GL_BACK,  Stencil.Back.Test,  Reference, Stencil.Read);
            }
        }

        if (!Valid || mStencil.Front != Stencil.Front || mStencil.Back != Stencil.Back)
        {
            ConstRef<Stencil::Face> Front = Stencil.Front;
            ConstRef<Stencil::Face> Back  = Stencil.Back;

            if (Front.Fail == Back.Fail && Front.DepthFail == Back.DepthFail && Front.DepthPass == Back.DepthPass)
            {
                glStencilOp(Front.Fail, Front.DepthFail, Front.DepthPass);
            }
            else
            {
                glStencilOpSeparate(GL_FRONT, Front.Fail, Front.DepthFail, Front.DepthPass);
                glStencilOpSeparate(GL_BACK,  Back.Fail,  Back.DepthFail,  Back.DepthPass);
            }
        }
        mStencil   = Stencil;
        mReference = Reference;
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    void Binder::ApplyRaster(ConstRef<Raster> Raster, Bool Valid)
    {
        if (Valid && mRaster == Raster)
        {
            return;
        }

        if (!Valid || mRaster.Cull != Raster.Cull)
        {
            Switch(GL_CULL_FACE, Raster.Cull);
        }

        if (!Valid || mRaster.Face != Raster.Face)
        {
            glCullFace(Raster.Face);
        }

        if (!Valid || mRaster.Scissor != Raster.Scissor)
        {
            Switch(GL_SCISSOR_TEST, Raster.Scissor);
        }

        // The web has no polygon mode, and draws every polygon filled.
        if (mDevice.Has(Feature::PolygonMode) && (!Valid || mRaster.Fill != Raster.Fill))
        {
            glPolygonMode(GL_FRONT_AND_BACK, Raster.Fill);
        }
        mRaster = Raster;
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    void Binder::ApplyScissor(ConstRef<Scissor> Scissor)
    {
        // The window counts its rows from the bottom, so only the display flips the rectangle.
        const SInt32  Y    = mPass->IsDisplay() ? mPass->GetHeight() - (Scissor.Y + Scissor.Height) : Scissor.Y;
        const IntRect Rect = IntRect(Scissor.X, Y, Scissor.X + Scissor.Width, Y + Scissor.Height);

        if (Rect != mScissor)
        {
            glScissor(Rect.GetMinimumX(), Rect.GetMinimumY(), Rect.GetWidth(), Rect.GetHeight());
            mScissor = Rect;
        }
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    void Binder::ApplyVertices(ConstRef<Command> Draw)
    {
        ConstRef<Attributes> Layout = mPipelines[Draw.Pipeline].GetLayout();

        // A pipeline reading the last one's layout keeps its formats, divisors and the streams pointed at them.
        const Bool Shaped = mCommand.Pipeline == Draw.Pipeline
            || Match(mPipelines[mCommand.Pipeline].GetLayout(), Layout);

        if (!Shaped)
        {
            for (ConstRef<Attribute> Attribute : Layout)
            {
                Format(Attribute, mDevice.Has(Feature::VertexBinding));
            }
        }

        UInt32 First;
        UInt32 Count;

        const SInt32 Base  = Fold(Draw);
        const UInt32 Limit = static_cast<UInt32>(Max(mCommand.Vertices.GetSize(), Draw.Vertices.GetSize()));

        // A new layout or folded base moves every stream, so only a draw keeping both binds just what differs.
        const Bool Kept = Shaped && Fold(mCommand) == Base;

        if (!Differ<Stream>(Kept, mCommand.Vertices, Draw.Vertices, Limit, First, Count))
        {
            return;
        }

        if (mDevice.Has(Feature::VertexBinding))
        {
            for (UInt32 Slot = First; Slot < First + Count; ++Slot)
            {
                const Stream New    = (Slot < Draw.Vertices.GetSize() ? Draw.Vertices[Slot] : Stream());
                const UInt   Offset = Locate(New, Divisor(Layout, Slot), Base);

                glBindVertexBuffer(Slot, mBuffers[New.Buffer].GetHandle(), Offset, New.Stride);
            }
        }
        else
        {
            GLuint Bound = 0;

            for (ConstRef<Attribute> Attribute : Layout)
            {
                // An attribute whose stream the draw leaves out or did not change keeps what it points at.
                const UInt32 Slot = Attribute.Stream;

                if (Slot >= Draw.Vertices.GetSize() || Slot < First || Slot >= First + Count)
                {
                    continue;
                }

                ConstRef<Stream> Stream = Draw.Vertices[Slot];

                // Pointing an attribute reads GL_ARRAY_BUFFER, so each stream's buffer is bound as attributes reach it.
                if (const GLuint Handle = mBuffers[Stream.Buffer].GetHandle(); Handle != Bound)
                {
                    glBindBuffer(GL_ARRAY_BUFFER, Handle);
                    Bound = Handle;
                }
                Point(Attribute, Stream, Base);
            }
        }

        // Only the binder enables attributes, so what it last enabled is what the context holds.
        const UInt32 Wanted = Select(Layout, Draw.Vertices.GetSize());

        Toggle(mAttributes ^ Wanted, Wanted);
        mAttributes = Wanted;
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    void Binder::ApplyIndices(ConstRef<Stream> Indices)
    {
        // The offset travels with the draw and a draw without indices reads none, so only a new buffer is bound.
        if (const GLuint Handle = mBuffers[Indices.Buffer].GetHandle(); Indices.Buffer && Handle != mIndices)
        {
            glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, Handle);
            mIndices = Handle;
        }
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    void Binder::ApplyUniforms(ConstSpan<Stream> Uniforms)
    {
        UInt32 First;
        UInt32 Count;

        const UInt32 Limit = static_cast<UInt32>(Max(mCommand.Uniforms.GetSize(), Uniforms.GetSize()));

        if (!Differ<Stream>(true, mCommand.Uniforms, Uniforms, Limit, First, Count))
        {
            return;
        }

        GLuint     Buffers[Command::kMaxUniforms];
        GLintptr   Offsets[Command::kMaxUniforms];
        GLsizeiptr Lengths[Command::kMaxUniforms];

        for (UInt32 Slot = First; Slot < First + Count; ++Slot)
        {
            const Stream New = (Slot < Uniforms.GetSize() ? Uniforms[Slot] : Stream { });

            Buffers[Slot] = mBuffers[New.Buffer].GetHandle();
            Offsets[Slot] = New.Offset;

            // An empty slot keeps a size the call accepts, and the size is ignored once the buffer is zero.
            Lengths[Slot] = New.Buffer ? New.Stride : 1;
        }

        if (mDevice.Has(Feature::MultiBind))
        {
            glBindBuffersRange(GL_UNIFORM_BUFFER, First, Count, Buffers + First, Offsets + First, Lengths + First);
            return;
        }

        for (UInt32 Slot = First; Slot < First + Count; ++Slot)
        {
            if (Buffers[Slot])
            {
                glBindBufferRange(GL_UNIFORM_BUFFER, Slot, Buffers[Slot], Offsets[Slot], Lengths[Slot]);
            }
            else
            {
                glBindBufferBase(GL_UNIFORM_BUFFER, Slot, 0);
            }
        }
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    void Binder::ApplySamplers(ConstSpan<Object> Samplers)
    {
        UInt32 First;
        UInt32 Count;

        // A unit the program does not sample is never read, so what an earlier draw left there stays bound.
        const UInt32 Limit = static_cast<UInt32>(Samplers.GetSize());

        if (!Differ<Object>(true, mCommand.Samplers, Samplers, Limit, First, Count))
        {
            return;
        }

        GLuint Handles[Command::kMaxSamplers];

        for (UInt32 Slot = First; Slot < First + Count; ++Slot)
        {
            Handles[Slot] = mSamplers[Slot < Samplers.GetSize() ? Samplers[Slot] : 0].GetHandle();
        }

        if (mDevice.Has(Feature::MultiBind))
        {
            glBindSamplers(First, Count, Handles + First);
            return;
        }

        for (UInt32 Slot = First; Slot < First + Count; ++Slot)
        {
            glBindSampler(Slot, Handles[Slot]);
        }
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    void Binder::ApplyTextures(ConstSpan<Object> Textures)
    {
        UInt32 First;
        UInt32 Count;

        // A unit the program does not sample is never read, so what an earlier draw left there stays bound.
        const UInt32 Limit = static_cast<UInt32>(Textures.GetSize());

        if (!Differ<Object>(true, mCommand.Textures, Textures, Limit, First, Count))
        {
            return;
        }

        GLuint Handles[Command::kMaxTextures];
        GLenum Targets[Command::kMaxTextures];

        for (UInt32 Slot = First; Slot < First + Count; ++Slot)
        {
            ConstRef<Texture> New = mTextures[Slot < Textures.GetSize() ? Textures[Slot] : 0];

            Handles[Slot] = New.GetHandle();
            Targets[Slot] = New.GetTarget();
        }

        // Each texture goes to the target it was created for, so one call covers 2D, array and cube alike.
        if (mDevice.Has(Feature::MultiBind))
        {
            glBindTextures(First, Count, Handles + First);
            return;
        }

        for (UInt32 Slot = First; Slot < First + Count; ++Slot)
        {
            // Only the binder switches units, so the one it left active is still the one the context has.
            if (mUnit != Slot)
            {
                glActiveTexture(GL_TEXTURE0 + Slot);
                mUnit = Slot;
            }
            glBindTexture(Targets[Slot], Handles[Slot]);
        }
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    SInt32 Binder::Fold(ConstRef<Command> Draw) const
    {
        // Without base vertex entry points an indexed draw's base moves its per-vertex streams instead.
        return (Draw.Indices.Buffer && !mDevice.Has(Feature::BaseVertex)) ? Draw.Parameters.Base : 0;
    }
}