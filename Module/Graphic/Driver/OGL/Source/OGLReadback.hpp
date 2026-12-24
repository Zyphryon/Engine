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

#include "OGLTexture.hpp"

// -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
// [   CODE   ]
// -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

namespace ZyGraphic::OGL
{
    /// \brief Represents the textures being copied back to the CPU, answered once the GPU has finished each.
    class Readback final
    {
    public:

        /// \brief Copies the window's back buffer into memory the CPU reads, without waiting for the copy.
        ///
        /// \param Config The configuration the window was granted, which gives the copy its size and format.
        void Copy(ConstRef<Configuration> Config);

        /// \brief Copies the top level of a texture into memory the CPU reads, without waiting for the copy.
        ///
        /// \param Source The texture to copy, answered with no pixels when it owns no object.
        void Copy(ConstRef<Texture> Source);

        /// \brief Gathers the copies the GPU has finished, in the order they were made.
        ///
        /// \param Output Receives the finished captures, in place of the old ones, whose pixels are used again.
        void Collect(Ref<Sequence<Capture>> Output);

    private:

        /// \brief Holds a copy the GPU may not have finished yet.
        struct Request final
        {
            /// The buffer the pixels are copied into, or `0` when there was nothing to copy.
            GLuint  Buffer  = 0;

            /// The fence signaled once the copy is finished.
            GLsync  Fence   = nullptr;

            /// `true` when the rows run from the bottom up, as the window's do, `false` when they run from the top.
            Bool    Flipped = false;

            /// The capture handed over, whose pixels are filled once the copy is finished.
            Capture Result;
        };

        /// \brief The number of pixel blocks kept for later reads, enough for one read on every frame.
        static constexpr UInt32 kMaxSpares = 4;

        /// \brief Copies the framebuffer bound for reading into the buffer of a new request.
        ///
        /// \param Width   The width of the framebuffer, in pixels.
        /// \param Height  The height of the framebuffer, in pixels.
        /// \param Format  The format of the framebuffer's pixels.
        /// \param Flipped `true` when the rows run from the bottom up, `false` when they run from the top.
        void Record(UInt16 Width, UInt16 Height, TextureFormat Format, Bool Flipped);

        /// \brief Takes memory for the pixels of a capture, left from an earlier one when it fits.
        ///
        /// \param Size The size the memory must have, in bytes.
        /// \return The memory, whose contents are undefined.
        Blob Allocate(UInt32 Size);

        /// \brief Fills the pixels of a request once its copy is finished.
        ///
        /// \param Request The request to fill, whose buffer and fence are deleted once it is answered.
        /// \return `true` if the request is answered, `false` while the GPU is still copying.
        Bool Resolve(Ref<Request> Request);

    private:

        // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
        // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

        Sequence<Request> mRequests;
        Sequence<Blob>    mPixels;
    };
}