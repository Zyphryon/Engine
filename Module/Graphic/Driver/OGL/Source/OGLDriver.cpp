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

#include "OGLDriver.hpp"

// -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
// [   CODE   ]
// -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

namespace ZyGraphic::OGL
{
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    Driver::Driver()
        : mCompiler { mDevice },
          mBinder   { mDevice, mBuffers, mPipelines, mSamplers, mTextures }
    {
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    Driver::~Driver()
    {
        // The service destroys the driver on the drawing thread, and a context that never came up holds nothing.
        if (!mContext.Acquire())
        {
            return;
        }

        for (Ref<Buffer> Buffer : mBuffers)
        {
            if (Buffer.GetHandle())
            {
                Buffer.Delete();
            }
        }

        for (Ref<Texture> Texture : mTextures)
        {
            if (Texture.GetHandle())
            {
                Texture.Delete();
            }
        }

        for (Ref<Pipeline> Pipeline : mPipelines)
        {
            Pipeline.Delete(mCompiler);
        }

        for (Ref<Pass> Pass : mPasses)
        {
            Pass.Delete();
        }

        for (Ref<Sampler> Sampler : mSamplers)
        {
            if (Sampler.GetHandle())
            {
                Sampler.Delete();
            }
        }
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    Bool Driver::Initialize(Ptr<void> Output, ConstRef<Configuration> Config)
    {
        if (!mLoader.Open())
        {
            LOG_E("Graphics: Failed to load the system's OpenGL library (is a GPU driver installed?)");
            return false;
        }

        if (!mContext.Initialize(Output, Config, mLoader, mDevice))
        {
            return false;
        }

        // The baseline comes first, since the version and the extensions are read through it.
        if (!mLoader.Load())
        {
            LOG_E("Graphics: The context lacks entry points every OpenGL 3.3 and OpenGL ES 3.0 context has");
            return false;
        }

        if (!mDevice.Initialize())
        {
            return false;
        }

        mLoader.Load(mDevice);
        mDevice.Describe();

        if (!mContext.Prepare(mDevice))
        {
            return false;
        }

        mCompiler.Initialize();

        // The context starts with the defaults of OpenGL, which the binder replaces with those of an empty draw.
        mBinder.Invalidate();

        // Made once the context is current and its functions are loaded, on the thread every command is run on.
        mProfiler.Initialize(mDevice);

        mPasses[kDisplay].Create(mContext.GetConfig());
        return true;
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    void Driver::Reset(ConstRef<Configuration> Config)
    {
        const UInt16 Width  = static_cast<UInt16>(Config.Width);
        const UInt16 Height = static_cast<UInt16>(Config.Height);

        // The context keeps the format the window was made with, and shows every display as one without HDR.
        mContext.SetTearless(Config.Tearless);

        if (!mContext.Matches(Width, Height))
        {
            mContext.Resize(Width, Height);

            mPasses[kDisplay].Delete();
            mPasses[kDisplay].Create(mContext.GetConfig());
        }
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    void Driver::Probe(Ref<Description> Output) const
    {
        Output = mDevice.GetDescription();
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    void Driver::CreateBuffer(Object ID, Storage Storage, Usage Usage, UInt32 Capacity, ConstSpan<Byte> Data)
    {
        mBuffers[ID].Create(mDevice, Storage, Usage, Capacity, Data);

        // A created object may reuse an id the binder still holds, and uploads bind what they write.
        mBinder.Invalidate();
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    void Driver::UpdateBuffer(Object ID, UInt32 Offset, ConstSpan<Byte> Data)
    {
        mBuffers[ID].Update(Offset, Data);

        // Only an index upload binds where draws read, since it goes through the vertex array's index buffer.
        if (mBuffers[ID].GetTarget() == GL_ELEMENT_ARRAY_BUFFER)
        {
            mBinder.Invalidate();
        }
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    void Driver::DeleteBuffer(Object ID)
    {
        mBuffers[ID].Delete();
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    Ptr<Byte> Driver::MapBuffer(Object ID, UInt32 Offset, UInt32 Size)
    {
        return mBuffers[ID].Map(Offset, Size);
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    void Driver::UnmapBuffer(Object ID, UInt32 Size)
    {
        mBuffers[ID].Unmap(Size);
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    void Driver::CreatePass(Object ID, ConstSpan<ColorAttachment> Colors, DepthAttachment Depth)
    {
        if (!mPasses[ID].Create(Colors, Depth, mTextures))
        {
            LOG_E("Graphics: Failed to create pass {0}", ID);
        }
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    void Driver::DeletePass(Object ID)
    {
        mPasses[ID].Delete();
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    void Driver::CreatePipeline(
        Object              ID,
        ConstRef<Program>   Program,
        ConstRef<Signature> Signature,
        ConstRef<States>    States)
    {
        if (!mPipelines[ID].Create(mDevice, mCompiler, Program, Signature, States))
        {
            LOG_E("Graphics: Failed to create pipeline {0}, its draws are skipped", ID);

            mPipelines[ID].Delete(mCompiler);
        }
        mBinder.Invalidate();
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    void Driver::DeletePipeline(Object ID)
    {
        mPipelines[ID].Delete(mCompiler);
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    void Driver::CreateSampler(Object ID, ZyGraphic::Sampler Descriptor)
    {
        mSamplers[ID].Create(mDevice, Descriptor);
        mBinder.Invalidate();
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    void Driver::DeleteSampler(Object ID)
    {
        mSamplers[ID].Delete();
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    void Driver::CreateTexture(
        Object          ID,
        TextureLayout   Layout,
        TextureFormat   Format,
        Storage,
        Usage,
        UInt16          Width,
        UInt16          Height,
        UInt16          Layers,
        UInt8           Levels,
        ConstSpan<Byte> Data)
    {
        mTextures[ID].Create(mDevice, Layout, Format, Width, Height, Layers, Levels, Data);
        mBinder.Invalidate();
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    void Driver::UpdateTexture(
        Object          ID,
        UInt8           Level,
        UInt16          Layer,
        UInt16          X,
        UInt16          Y,
        UInt16          Width,
        UInt16          Height,
        UInt32          Pitch,
        ConstSpan<Byte> Data)
    {
        mTextures[ID].Update(Level, Layer, X, Y, Width, Height, Pitch, Data);
        mBinder.Invalidate();
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    void Driver::DeleteTexture(Object ID)
    {
        mTextures[ID].Delete();
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    void Driver::ReadTexture(Object ID)
    {
        if (ID == kDisplay)
        {
            mReadback.Copy(mContext.GetConfig());
        }
        else
        {
            mReadback.Copy(mTextures[ID]);
        }
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    void Driver::Prepare(
        Object             ID,
        Text               Name,
        ConstRef<Viewport> Viewport,
        ConstSpan<Color>   Colors,
        Real32             Depth,
        UInt8              Stencil)
    {
        mProfiler.Open(Name);

        // The binder opens what the clear honours first, so the pass clears whatever its draws had narrowed.
        mBinder.Prepare(mPasses[ID]);
        mPasses[ID].Prepare(mDevice, Viewport, Colors, Depth, Stencil);
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    void Driver::Submit(ConstSpan<Command> Commands)
    {
        for (ConstRef<Command> Draw : Commands)
        {
            Ref<Pipeline> Pipeline = mPipelines[Draw.Pipeline];

            // A program still linking is skipped rather than waited for, so a load never stalls the frame.
            if (!Pipeline.IsReady())
            {
                if (!Pipeline.Settle(mCompiler))
                {
                    continue;
                }

                // Settling may put the program in use to set its sampler units, behind the binder's back.
                mBinder.Invalidate();
            }

            mBinder.Apply(Draw);

            const UInt32 Count     = Draw.Parameters.Count;
            const SInt32 Base      = Draw.Parameters.Base;
            const UInt32 Offset    = Draw.Parameters.Offset;
            const UInt32 Instances = Draw.Parameters.Instances;

            if (Draw.Indices.Buffer)
            {
                const GLenum         Type   = ConvertIndex(Draw.Indices.Stride);
                const ConstPtr<void> Cursor = reinterpret_cast<ConstPtr<void>>(
                    static_cast<UInt>(Draw.Indices.Offset) + static_cast<UInt>(Offset) * Draw.Indices.Stride);

                // Without base vertex entry points the binder has already moved the per-vertex streams by the base.
                const Bool Based = mDevice.Has(Feature::BaseVertex);

                if (Instances > 1)
                {
                    if (Based)
                    {
                        glDrawElementsInstancedBaseVertex(Pipeline.GetTopology(), Count, Type, Cursor, Instances, Base);
                    }
                    else
                    {
                        glDrawElementsInstanced(Pipeline.GetTopology(), Count, Type, Cursor, Instances);
                    }
                }
                else
                {
                    if (Based)
                    {
                        glDrawElementsBaseVertex(Pipeline.GetTopology(), Count, Type, Cursor, Base);
                    }
                    else
                    {
                        glDrawElements(Pipeline.GetTopology(), Count, Type, Cursor);
                    }
                }
            }
            else
            {
                const GLint First = static_cast<GLint>(Offset) + Base;

                if (Instances > 1)
                {
                    glDrawArraysInstanced(Pipeline.GetTopology(), First, Count, Instances);
                }
                else
                {
                    glDrawArrays(Pipeline.GetTopology(), First, Count);
                }
            }

            mProfiler.Record(Pipeline.GetTopology(), Count, Max<UInt32>(1, Instances));
        }
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    void Driver::Commit(Object ID)
    {
        mPasses[ID].Commit(mDevice);

        // Closed once the pass has resolved, so what it timed is the pass and not the wait for the display.
        mProfiler.Close();
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    void Driver::Present()
    {
        mContext.Present();
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    void Driver::Measure(Ref<Statistics> Output)
    {
        // The frame is over, so whatever the queries have answered is gathered before the next one opens.
        Output = mProfiler.Collect();
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    void Driver::Retrieve(Ref<Sequence<Capture>> Output)
    {
        mReadback.Collect(Output);
    }
}