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

#include "OGLReadback.hpp"

// -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
// [   CODE   ]
// -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

namespace ZyGraphic::OGL
{
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    void Readback::Copy(ConstRef<Configuration> Config)
    {
        const UInt16 Width  = static_cast<UInt16>(Config.Width);
        const UInt16 Height = static_cast<UInt16>(Config.Height);

        glBindFramebuffer(GL_READ_FRAMEBUFFER, 0);
        Record(Width, Height, Config.ColorFormat, true);
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    void Readback::Copy(ConstRef<Texture> Source)
    {
        if (!Source.GetHandle())
        {
            mRequests.Append();
            return;
        }

        GLuint Framebuffer = 0;
        glGenFramebuffers(1, AddressOf(Framebuffer));
        glBindFramebuffer(GL_READ_FRAMEBUFFER, Framebuffer);
        Source.Attach(GL_READ_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, 0, 0);

        Record(Source.GetWidth(), Source.GetHeight(), Source.GetFormat(), false);

        glDeleteFramebuffers(1, AddressOf(Framebuffer));
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    void Readback::Collect(Ref<Sequence<Capture>> Output)
    {
        // Pixels a receiver only looked at come back with the frame, for a later read to fill.
        for (Ref<Capture> Capture : Output)
        {
            if (Capture.Data && mPixels.GetSize() < kMaxSpares)
            {
                mPixels.Append(Move(Capture.Data));
            }
        }
        Output.Clear();

        while (!mRequests.IsEmpty() && Resolve(mRequests[0]))
        {
            Output.Append(Move(mRequests[0].Result));
            mRequests.Remove(0);
        }
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    void Readback::Record(UInt16 Width, UInt16 Height, TextureFormat Format, Bool Flipped)
    {
        ConstRef<OGL::Format> Description = Convert(Format);

        ZY_ASSERT(GetTextureMetadata(Format).IsSampler(), "Only a color texture is read back");
        ZY_ASSERT(!Description.Compressed, "A compressed texture is not read back");

        Ref<Request> Request = mRequests.Append();
        Request.Flipped       = Flipped;
        Request.Result.Width  = Width;
        Request.Result.Height = Height;
        Request.Result.Format = Format;

        glGenBuffers(1, AddressOf(Request.Buffer));
        glBindBuffer(GL_PIXEL_PACK_BUFFER, Request.Buffer);
        glBufferData(GL_PIXEL_PACK_BUFFER, GetLevelSize(Format, Width, Height, 0), nullptr, GL_STREAM_READ);
        glReadPixels(0, 0, Width, Height, Description.External, Description.Type, nullptr);
        glBindBuffer(GL_PIXEL_PACK_BUFFER, 0);

        Request.Fence = glFenceSync(GL_SYNC_GPU_COMMANDS_COMPLETE, 0);

        // A frame that presents nothing would leave the fence queued on the CPU, and never be answered.
        glFlush();
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    Blob Readback::Allocate(UInt32 Size)
    {
        while (!mPixels.IsEmpty())
        {
            Blob Pixels = Move(mPixels.GetBack());
            mPixels.RemoveLast();

            if (Pixels.GetSize() == Size)
            {
                return Pixels;
            }
        }
        return Blob::Allocate<Byte>(Size);
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    Bool Readback::Resolve(Ref<Request> Request)
    {
        if (!Request.Buffer)
        {
            return true;
        }

        if (glClientWaitSync(Request.Fence, 0, 0) == GL_TIMEOUT_EXPIRED)
        {
            return false;
        }

        Ref<Capture> Capture = Request.Result;
        const UInt32 Size    = GetLevelSize(Capture.Format, Capture.Width, Capture.Height, 0);

        glBindBuffer(GL_PIXEL_PACK_BUFFER, Request.Buffer);

#if defined(ZY_PLATFORM_WEB)
        Blob Storage = Blob::Allocate<Byte>(Size);
        glGetBufferSubData(GL_PIXEL_PACK_BUFFER, 0, Size, Storage.GetData());

        const ConstPtr<Byte> Memory = Storage.GetData();
#else
        const ConstPtr<void> Mapping = glMapBufferRange(GL_PIXEL_PACK_BUFFER, 0, Size, GL_MAP_READ_BIT);
        const ConstPtr<Byte> Memory  = static_cast<ConstPtr<Byte>>(Mapping);
#endif

        // A lost context maps nothing, and the capture is handed over without pixels.
        if (Memory)
        {
            const UInt32 Pitch = GetLevelPitch(Capture.Format, Capture.Width, 0);

            Capture.Data = Allocate(Size);

            for (UInt32 Row = 0; Row < Capture.Height; ++Row)
            {
                const UInt32 Source = (Request.Flipped ? Capture.Height - 1 - Row : Row);
                Blit(Capture.Data.GetData() + Row * Pitch, Pitch, Memory + Source * Pitch);
            }

#if !defined(ZY_PLATFORM_WEB)
            glUnmapBuffer(GL_PIXEL_PACK_BUFFER);
#endif
        }

        glBindBuffer(GL_PIXEL_PACK_BUFFER, 0);
        glDeleteBuffers(1, AddressOf(Request.Buffer));
        glDeleteSync(Request.Fence);
        return true;
    }
}