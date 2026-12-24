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

#include "Driver.hpp"
#include "Transient.hpp"
#include "Zyphryon.Engine/Subsystem.hpp"

// -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
// [   CODE   ]
// -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

namespace ZyGraphic
{
    /// \brief Represents the graphics service, managing all GPU resources and rendering operations.
    ///
    /// \note Commands reach the driver through a double-buffered \ref Journal, run on the GPU thread except on the web.
    class ZY_API Service final : public ZyEngine::Subsystem, public Switchable<Driver>
    {
    public:

        /// \brief Represents the callable handed the pixels of a texture once they are read back.
        using Receiver = Delegate<void(AnyRef<Capture>)>;

    public:

        /// \brief Constructs the graphic service and starts the background GPU worker thread.
        ///
        /// \param Host The system context that owns and manages this service.
        explicit Service(Ref<Host> Host);

        /// \brief Advances the service by one tick, flushing the current frame's commands to the GPU thread.
        ///
        /// \param Delta The elapsed time in seconds since the last tick.
        void OnTick(Real64 Delta) override;

        /// \brief Tears down the service, handing the GPU worker thread its last frame and then stopping it.
        void OnTeardown() override;

        /// \brief Initializes the service with the named driver and display parameters.
        ///
        /// \param Name   The name of the driver to start, or empty for the highest-priority one.
        /// \param Output The native window handle to present into.
        /// \param Config The surface size, formats and presentation mode to start with.
        /// \return `true` if initialization succeeded, `false` otherwise.
        Bool Initialize(Text Name, Ptr<void> Output, ConstRef<Configuration> Config);

        /// \brief Resizes the rendering surface.
        ///
        /// \param Width  The width of the rendering surface in pixels.
        /// \param Height The height of the rendering surface in pixels.
        void Resize(UInt32 Width, UInt32 Height);

        /// \brief Sets whether presentation waits for the vertical blank.
        ///
        /// \param Tearless `true` to wait for the vertical blank, `false` to present as soon as a frame is ready.
        void SetTearless(Bool Tearless);

        /// \brief Checks whether presentation waits for the vertical blank.
        ///
        /// \return `true` if a finished frame waits for the vertical blank, `false` otherwise.
        ZY_INLINE Bool IsTearless() const
        {
            return mConfiguration.Tearless;
        }

        /// \brief Sets the color format the display pass renders into.
        ///
        /// \param Format The color format to set.
        void SetFormat(TextureFormat Format);

        /// \brief Gets the color format the display pass renders into.
        ///
        /// \return The color format of the rendering surface.
        ZY_INLINE TextureFormat GetFormat() const
        {
            return mConfiguration.ColorFormat;
        }

        /// \brief Gets the current description of the graphics service, including backend, adapter, and capabilities.
        ///
        /// \return The current graphics service description.
        ZY_INLINE ConstRef<Description> GetDescription() const
        {
            return mDescription;
        }

        /// \brief Gets what a recent frame drew and cost, a few frames late since the GPU is never waited for.
        ///
        /// \return The statistics, valid until the next tick and empty before the first frame is answered.
        ZY_INLINE ConstRef<Statistics> GetStatistics() const
        {
            return mFrames[mProducer].Statistics;
        }

        /// \brief Allocates transient vertex data for the current producer frame.
        ///
        /// \note Fill the transient before the next allocation from the same stream, which may move its memory.
        ///
        /// \param Count The number of vertices to allocate.
        /// \return A transient mapping the CPU memory and the corresponding GPU stream for the allocated vertices.
        template<typename Format>
        ZY_INLINE Transient<Format> AllocateInFlightVertices(UInt32 Count)
        {
            return RequestInFlightArena<Format>(mFrames[mProducer].Vertices, sizeof(Format), sizeof(Format), Count);
        }

        /// \brief Allocates transient vertex data for the current producer frame and fills it with the given data.
        ///
        /// \note The allocation is written whole here, so the stream is handed back rather than the mapping.
        ///
        /// \param Data The vertices to copy into the allocation, which is sized to hold exactly them.
        /// \return The GPU stream for the allocated vertices.
        template<typename Format>
        ZY_INLINE Stream AllocateInFlightVertices(ConstSpan<Format> Data)
        {
            Transient<Format> Slice = AllocateInFlightVertices<Format>(Data.GetSize());
            Slice.Copy(Data);

            return Slice.GetStream();
        }

        /// \brief Allocates transient index data for the current producer frame.
        ///
        /// \note Fill the transient before the next allocation from the same stream, which may move its memory.
        ///
        /// \param Count The number of indices to allocate.
        /// \return A transient mapping the CPU memory and the corresponding GPU stream for the allocated indices.
        template<typename Format>
        ZY_INLINE Transient<Format> AllocateInFlightIndices(UInt32 Count)
        {
            return RequestInFlightArena<Format>(mFrames[mProducer].Indices, sizeof(Format), sizeof(Format), Count);
        }

        /// \brief Allocates transient index data for the current producer frame and fills it with the given data.
        ///
        /// \note The allocation is written whole here, so the stream is handed back rather than the mapping.
        ///
        /// \param Data The indices to copy into the allocation, which is sized to hold exactly them.
        /// \return The GPU stream for the allocated indices.
        template<typename Format>
        ZY_INLINE Stream AllocateInFlightIndices(ConstSpan<Format> Data)
        {
            Transient<Format> Slice = AllocateInFlightIndices<Format>(Data.GetSize());
            Slice.Copy(Data);

            return Slice.GetStream();
        }

        /// \brief Allocates transient uniform data for the current producer frame.
        ///
        /// \note Fill the transient before the next allocation from the same stream, which may move its memory.
        ///
        /// \param Count The number of uniform blocks to allocate.
        /// \return A transient mapping the CPU memory and the corresponding GPU stream for the allocated uniforms.
        template<typename Format>
        ZY_INLINE Transient<Format> AllocateInFlightUniforms(UInt32 Count)
        {
            const UInt16 Alignment = mDescription.Capabilities.UniformBlockAlignment;

            Count = AlignPowTwo<UInt32>(Count * sizeof(Format), Alignment) / Alignment;
            return RequestInFlightArena<Format>(mFrames[mProducer].Uniforms, Alignment, Alignment * Count, 1);
        }

        /// \brief Allocates transient uniform data for the current producer frame and fills it with the given data.
        ///
        /// \note The allocation is written whole here, so the stream is handed back rather than the mapping.
        ///
        /// \param Data The uniform blocks to copy into the allocation, which is sized to hold exactly them.
        /// \return The GPU stream for the allocated uniforms.
        template<typename Format>
        ZY_INLINE Stream AllocateInFlightUniforms(ConstSpan<Format> Data)
        {
            Transient<Format> Slice = AllocateInFlightUniforms<Format>(Data.GetSize());
            Slice.Copy(Data);

            return Slice.GetStream();
        }

        /// \brief Appends an empty command to the current producer frame's journal.
        ///
        /// \return The appended command, valid until the next command is appended.
        ZY_INLINE Ref<Command> AllocateInFlightCommand()
        {
            Ref<Sequence<Command>> Collection = mFrames[mProducer].Commands;
            return Collection.Append();
        }

        /// \brief Creates a buffer resource with the specified parameters and optional initial data.
        ///
        /// \note A uniform buffer's capacity is a multiple of the uniform block alignment its blocks are bound in.
        ///
        /// \param Storage  The CPU access pattern of the buffer.
        /// \param Usage    The ways the buffer is bound, such as vertex or uniform.
        /// \param Capacity The capacity of the buffer in bytes.
        /// \param Data     The optional initial data, either empty or exactly \p Capacity bytes long.
        /// \return The identifier of the created buffer resource, or zero if creation failed.
        Object CreateBuffer(Storage Storage, Usage Usage, UInt32 Capacity, AnyRef<Blob> Data);

        /// \brief Creates an empty buffer resource with the specified capacity.
        ///
        /// \param Storage  The CPU access pattern of the buffer.
        /// \param Usage    The ways the buffer is bound, such as vertex or uniform.
        /// \param Capacity The capacity of the buffer in bytes.
        /// \return The identifier of the created buffer resource, or zero if creation failed.
        ZY_INLINE Object CreateBuffer(Storage Storage, Usage Usage, UInt32 Capacity)
        {
            return CreateBuffer(Storage, Usage, Capacity, Blob());
        }

        /// \brief Creates a buffer resource sized and populated from the provided data.
        ///
        /// \param Storage The CPU access pattern of the buffer.
        /// \param Usage   The ways the buffer is bound, such as vertex or uniform.
        /// \param Data    The initial data, whose size becomes the buffer's capacity.
        /// \return The identifier of the created buffer resource, or zero if creation failed.
        ZY_INLINE Object CreateBuffer(Storage Storage, Usage Usage, AnyRef<Blob> Data)
        {
            return CreateBuffer(Storage, Usage, Data.GetSize(), Move(Data));
        }

        /// \brief Updates a region of an existing buffer resource with new data.
        ///
        /// \param ID     The identifier of the buffer resource to update.
        /// \param Offset The byte offset within the buffer to start updating.
        /// \param Data   The new data to write into the buffer.
        void UpdateBuffer(Object ID, UInt32 Offset, AnyRef<Blob> Data);

        /// \brief Deletes a buffer resource, freeing associated GPU memory.
        ///
        /// \param ID The identifier of the buffer resource to delete.
        void DeleteBuffer(Object ID);

        /// \brief Creates a material slot and returns its identifier.
        ///
        /// \return The identifier of the created material slot, or zero if creation failed.
        Object CreateMaterial();

        /// \brief Deletes a material slot, freeing its identifier for reuse.
        ///
        /// \param ID The identifier of the material slot to delete.
        void DeleteMaterial(Object ID);

        /// \brief Creates a render pass resource with the specified color and depth attachments.
        ///
        /// \param Colors The color attachments for the render pass.
        /// \param Depth  The depth/stencil attachment for the render pass.
        /// \return The identifier of the created render pass resource, or zero if creation failed.
        Object CreatePass(ConstSpan<ColorAttachment> Colors, DepthAttachment Depth);

        /// \brief Creates a render pass resource with a single color attachment and a depth attachment.
        ///
        /// \param Color The single color attachment for the render pass.
        /// \param Depth The depth/stencil attachment for the render pass.
        /// \return The identifier of the created render pass resource, or zero if creation failed.
        ZY_INLINE Object CreatePass(ColorAttachment Color, DepthAttachment Depth)
        {
            return CreatePass(ConstSpan(Color), Depth);
        }

        /// \brief Deletes a render pass resource, freeing associated GPU memory.
        ///
        /// \param ID The identifier of the render pass resource to delete.
        void DeletePass(Object ID);

        /// \brief Creates a pipeline resource with the specified shader program, resource interface, and states.
        ///
        /// \param Program   The shader program to use for the pipeline.
        /// \param Signature The vertex attributes the program's input stage consumes.
        /// \param States    The fixed-function pipeline states to configure.
        /// \return The identifier of the created pipeline resource, or zero if creation failed.
        Object CreatePipeline(AnyRef<Program> Program, ConstRef<Signature> Signature, ConstRef<States> States);

        /// \brief Deletes a pipeline resource, freeing associated GPU memory.
        ///
        /// \param ID The identifier of the pipeline resource to delete.
        void DeletePipeline(Object ID);

        /// \brief Resolves a sampler descriptor into the handle that backs it, creating one if needed.
        ///
        /// \param Descriptor The filtering, addressing, and comparison state to resolve.
        /// \return The identifier of the sampler resource, or zero if the pool is exhausted.
        Object ObtainSampler(Sampler Descriptor);

        /// \brief Creates a texture resource with the specified parameters and optional initial data.
        ///
        /// \param Layout  The shape of the texture, as 2D, array or cube.
        /// \param Format  The pixel format of the texture.
        /// \param Storage The CPU access pattern of the texture.
        /// \param Usage   The ways the texture is bound, such as sample or target.
        /// \param Width   The width of the texture in pixels.
        /// \param Height  The height of the texture in pixels.
        /// \param Layers  The number of array slices.
        /// \param Levels  The number of mipmap levels.
        /// \param Data    The optional initial image data to populate the texture with, ordered slice-major.
        /// \return The identifier of the created texture resource, or zero if creation failed.
        Object CreateTexture(TextureLayout Layout, TextureFormat Format, Storage Storage, Usage Usage, UInt16 Width, UInt16 Height, UInt16 Layers, UInt8 Levels, AnyRef<Blob> Data);

        /// \brief Creates a texture resource for sampling.
        ///
        /// \param Layout The shape of the texture, as 2D, array or cube.
        /// \param Format The pixel format of the texture.
        /// \param Width  The width of the texture in pixels.
        /// \param Height The height of the texture in pixels.
        /// \param Layers The number of array slices.
        /// \param Levels The number of mipmap levels.
        /// \param Data   The optional initial image data to populate the texture with.
        /// \return The identifier of the created texture resource, or zero if creation failed.
        ZY_INLINE Object CreateTexture(TextureLayout Layout, TextureFormat Format, UInt16 Width, UInt16 Height, UInt16 Layers, UInt8 Levels, AnyRef<Blob> Data)
        {
            constexpr Usage Usage = Usage::Sample;
            return CreateTexture(Layout, Format, Storage::Immutable, Usage, Width, Height, Layers, Levels, Move(Data));
        }

        /// \brief Creates a 2D texture resource for sampling and rendering.
        ///
        /// \param Format The pixel format of the texture.
        /// \param Width  The width of the texture in pixels.
        /// \param Height The height of the texture in pixels.
        /// \param Levels The number of mipmap levels (defaults to 1).
        /// \return The identifier of the created texture resource, or zero if creation failed.
        ZY_INLINE Object CreateTexture(TextureFormat Format, UInt16 Width, UInt16 Height, UInt8 Levels = 1)
        {
            constexpr Usage Usage = Usage::Target | Usage::Sample;
            return CreateTexture(TextureLayout::Texture2D, Format, Storage::Stream, Usage, Width, Height, 1, Levels, {});
        }

        /// \brief Updates a region of an existing texture resource with new data.
        ///
        /// \param ID     The identifier of the texture resource to update.
        /// \param Level  The mipmap level to update.
        /// \param Layer  The array slice to update, the face index for a cube map or zero for a plain 2D texture.
        /// \param X      The X offset within the texture to start updating.
        /// \param Y      The Y offset within the texture to start updating.
        /// \param Width  The width of the region to update in pixels.
        /// \param Height The height of the region to update in pixels.
        /// \param Pitch  The number of bytes per row of the source data, including any padding.
        /// \param Data   The new texture data to write into the specified region.
        void UpdateTexture(Object ID, UInt8 Level, UInt16 Layer, UInt16 X, UInt16 Y, UInt16 Width, UInt16 Height, UInt32 Pitch, AnyRef<Blob> Data);

        /// \brief Deletes a texture resource, freeing associated GPU memory.
        ///
        /// \param ID The identifier of the texture resource to delete.
        void DeleteTexture(Object ID);

        /// \brief Reads the top level of a texture back without waiting for the GPU, a frame or more after it is asked for.
        ///
        /// \param ID       The identifier of the color texture to read, or \ref kDisplay for the next display presented.
        /// \param Receiver The callable handed the pixels, on the thread that ticks the service.
        void ReadTexture(Object ID, AnyRef<Receiver> Receiver);

        /// \brief Prepares the specified render pass for rendering by setting the viewport and clearing attachments.
        ///
        /// \param Pass     The render pass to prepare.
        /// \param Name     The name a profiler and a frame capture show the pass under.
        /// \param Viewport The viewport defining the rendering area.
        /// \param Colors   The clear colors for each color attachment, where one given none keeps what it holds.
        /// \param Depth    The depth clear value.
        /// \param Stencil  The stencil clear value.
        void Prepare(Object Pass, Text Name, ConstRef<Viewport> Viewport, ConstSpan<Color> Colors, Real32 Depth, UInt8 Stencil);

        /// \brief Prepares the specified render pass with a single clear color for rendering.
        ///
        /// \param Pass     The render pass to prepare.
        /// \param Name     The name a profiler and a frame capture show the pass under.
        /// \param Viewport The viewport defining the rendering area.
        /// \param Color    The clear color for the single color attachment.
        /// \param Depth    The depth clear value.
        /// \param Stencil  The stencil clear value.
        ZY_INLINE void Prepare(Object Pass, Text Name, ConstRef<Viewport> Viewport, Color Color, Real32 Depth, UInt8 Stencil)
        {
            Prepare(Pass, Name, Viewport, ConstSpan(Color), Depth, Stencil);
        }

        /// \brief Commits all pending rendering commands for the currently prepared render pass.
        void Commit();

    private:

        /// \brief Holds a mirror of the driver state the producer side must answer for without reaching the GPU thread.
        struct Snapshot final
        {
            /// The sampler resource interned for each distinct descriptor, keyed by its hash.
            Table<UInt64, Object> Samplers;
        };

        /// \brief Represents an in-flight render pass.
        struct InFlightPass final
        {
            /// The handle to the in-flight render pass.
            Object Handle = 0;

            /// The index of the pass's first command in the frame's command list.
            UInt32 Cursor = 0;
        };

        /// \brief Holds the GPU buffer for one transient stream and the memory the frame writes it through.
        struct InFlightArena final
        {
            /// The CPU-side writer, used while the buffer is not mapped and once a frame outgrows the mapping.
            Sequence<Byte> Memory;

            /// The buffer's mapped memory, kept until the GPU thread unmaps it even if the frame spills.
            Ptr<Byte>      Mapping  = nullptr;

            /// The byte offset after the last allocation, including alignment padding.
            UInt32         Cursor   = 0;

            /// The GPU buffer handle that receives the uploaded data each frame.
            Object         Buffer   = 0;

            /// The current capacity of the GPU buffer in bytes.
            UInt32         Capacity = 0;
        };

        /// \brief Holds all per-frame resources required to record and execute one GPU frame.
        struct InFlightFrame final
        {
            /// The command journal for this frame.
            Journal                Journal;

            /// The transient vertex buffer arena for this frame.
            InFlightArena          Vertices;

            /// The transient index buffer arena for this frame.
            InFlightArena          Indices;

            /// The transient uniform buffer arena for this frame.
            InFlightArena          Uniforms;

            /// The submission arena for this frame, which accumulates draw commands to submit.
            Sequence<Command>      Commands;

            /// The in-flight render pass for this frame.
            InFlightPass           Pass;

            /// The statistics the driver held once this frame was last consumed.
            Statistics             Statistics;

            /// The captures the driver had finished once this frame was last consumed.
            Sequence<Capture>      Captures;
        };

        /// \brief Initializes the driver, then creates the in-flight resources.
        ///
        /// \param Output The native window handle to present into.
        /// \param Config The surface size, formats and presentation mode to start with.
        void Setup(Ptr<void> Output, ConstRef<Configuration> Config);

        /// \brief Waits for the GPU thread, swaps the producer and consumer frames and hands it the one just recorded.
        void Flush();

        /// \brief Records the present of the display, when a pass committed since the last one drew into it.
        void Present();

        /// \brief Hands the captures the last frame brought back to the receivers waiting for them.
        void Deliver();

        /// \brief Consumes and executes all pending commands in the current consumer journal.
        void Consume();

        /// \brief Runs the background GPU worker thread, consuming frames until a stop is requested.
        ///
        /// \param Token The stop token used to request termination of the GPU worker thread.
        void OnWorkerThread(ConstRef<Thread::Token> Token);

        /// \brief Gets a reference to the consumer journal currently being processed by the GPU thread.
        ///
        /// \return The consumer \ref Journal for the current frame.
        ZY_INLINE Ref<Journal> GetConsumer()
        {
            return mFrames[mConsumer].Journal;
        }

        /// \brief Gets a reference to the producer journal being written by the CPU thread.
        ///
        /// \return The producer \ref Journal for the current frame.
        ZY_INLINE Ref<Journal> GetProducer()
        {
            return mFrames[mProducer].Journal;
        }

        /// \brief Records a deferred driver method call into the producer journal for asynchronous GPU execution.
        ///
        /// \param Parameters The arguments to forward to the driver method when the command is executed.
        template<auto Method, typename... Arguments>
        ZY_INLINE void Enqueue(AnyRef<Arguments>... Parameters)
        {
            GetProducer().Record<Method>(mDriver.Grab(), Forward<Arguments>(Parameters)...);
        }

        /// \brief Gets a reference to the in-flight render pass for the current frame.
        ///
        /// \return The in-flight \ref InFlightPass for the current frame.
        ZY_INLINE Ref<InFlightPass> GetInFlightPass()
        {
            return mFrames[mProducer].Pass;
        }

        /// \brief Submits a run of the consumer frame's accumulated draw commands to the driver.
        ///
        /// \note Recorded into the journal, so it runs on the GPU thread once the frame is consumed.
        ///
        /// \param Offset The index of the first command in the consumer frame's submission arena.
        /// \param Count  The number of commands to submit.
        void SubmitInFlightPass(UInt32 Offset, UInt32 Count);

        /// \brief Initializes one in-flight arena by creating its GPU buffer, reserving its CPU writer on the web.
        ///
        /// \param Arena    The in-flight arena to initialize.
        /// \param Usage    The intended GPU usage of the buffer backing this arena.
        /// \param Capacity The initial capacity of the GPU buffer in bytes.
        void CreateInFlightArena(Ref<InFlightArena> Arena, Usage Usage, UInt32 Capacity);

        /// \brief Unmaps a single \ref InFlightArena and uploads whatever its CPU writer holds, then resets both.
        ///
        /// \param Arena The in-flight arena to upload and reset.
        /// \param Usage The intended GPU usage of the buffer backing this arena.
        void UpdateInFlightArena(Ref<InFlightArena> Arena, Usage Usage);

        /// \brief Grows the CPU writer, preserving earlier allocations if the frame outgrew its mapping.
        ///
        /// \param Arena The in-flight arena to grow.
        /// \param Size  The total number of bytes required by the frame so far.
        /// \return The base address of the CPU writer.
        Ptr<Byte> GrowInFlightArena(Ref<InFlightArena> Arena, UInt32 Size);

        /// \brief Maps a single \ref InFlightArena, so the CPU writes straight into its buffer.
        ///
        /// \param Arena The in-flight arena to map.
        void MapInFlightArena(Ref<InFlightArena> Arena);

        /// \brief Allocates a region of transient memory from the given arena.
        ///
        /// \param Arena     The in-flight arena from which to allocate the transient data.
        /// \param Alignment The byte boundary the allocation starts on, which need not be a power of two.
        /// \param Stride    The byte stride of each element.
        /// \param Count     The number of elements to allocate.
        /// \return The write-combined mapping or CPU fallback and its corresponding GPU stream.
        template<typename Type>
        ZY_INLINE Transient<Type> RequestInFlightArena(Ref<InFlightArena> Arena, UInt32 Alignment, UInt32 Stride, UInt32 Count)
        {
            const UInt32 Offset = Align(Arena.Cursor, Alignment);
            const UInt32 End    = Offset + Count * Stride;

            Ptr<Byte> Memory = Arena.Mapping;
            if (!Memory || End > Arena.Capacity)
            {
                Memory = GrowInFlightArena(Arena, End);
            }
            Arena.Cursor = End;

            const Ptr<Type> Address = reinterpret_cast<Ptr<Type>>(Memory + Offset);
            return Transient<Type>(Address, Stream(Arena.Buffer, Stride, Offset));
        }

        /// \brief Initializes every in-flight arena of one frame.
        ///
        /// \param Frame The in-flight frame to initialize.
        void CreateInFlightFrame(Ref<InFlightFrame> Frame);

        /// \brief Uploads all transient data of the given in-flight frame to the GPU.
        ///
        /// \param Frame The in-flight frame to update.
        void UploadInFlightFrame(Ref<InFlightFrame> Frame);

        /// \brief Maps every arena of a frame, so the frame's next round of writes lands in the buffers themselves.
        ///
        /// \param Frame The in-flight frame the CPU is about to write.
        void MapInFlightFrame(Ref<InFlightFrame> Frame);

        /// \brief Registers built-in resource loaders for graphic resources.
        void RegisterBuiltinLoaders();

    private:

        // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
        // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

        Unique<Driver>                   mDriver;
        Description                      mDescription;
        Thread                           mWorker;
        Atomic<Bool>                     mSignal;
        UInt8                            mProducer;
        UInt8                            mConsumer;
        Bool                             mPresent;
        Array<InFlightFrame, kMaxFrames> mFrames;
        Configuration                    mConfiguration;
        Snapshot                         mSnapshot;
        Sequence<Receiver>               mReceivers;
        Sequence<Receiver>               mWatchers;

        // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
        // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

        Freelist<kMaxBuffers,   0>       mBuffers;
        Freelist<kMaxMaterials, 0>       mMaterials;
        Freelist<kMaxPasses,    0>       mPasses;
        Freelist<kMaxPipelines, 0>       mPipelines;
        Freelist<kMaxSamplers,  0>       mSamplers;
        Freelist<kMaxTextures,  0>       mTextures;
    };
}