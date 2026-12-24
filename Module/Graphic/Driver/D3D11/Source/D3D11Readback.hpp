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

#include "D3D11Device.hpp"

// -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
// [   CODE   ]
// -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

namespace ZyGraphic::D3D11
{
    /// \brief Represents the textures being copied back to the CPU, answered once the GPU has finished each.
    class Readback final
    {
    public:

        /// \brief Copies the top level of a texture into memory the CPU reads, without waiting for the copy.
        ///
        /// \param Device The device whose context records the copy.
        /// \param Source The texture to copy, or `nullptr` to answer with no pixels.
        /// \param Format The format the pixels are handed over in.
        void Copy(ConstRef<Device> Device, Ptr<ID3D11Resource> Source, TextureFormat Format);

        /// \brief Gathers the copies the GPU has finished, in the order they were made.
        ///
        /// \param Device The device whose context the copies were recorded on.
        /// \param Output Receives the finished captures, in place of the old ones, whose pixels are used again.
        void Collect(ConstRef<Device> Device, Ref<Sequence<Capture>> Output);

    private:

        /// \brief Holds a copy the GPU may not have finished yet.
        struct Request final
        {
            /// The memory the texture is copied into, or empty when there was nothing to copy.
            ComPtr<ID3D11Texture2D> Memory;

            /// The capture handed over, whose pixels are filled once the copy is finished.
            Capture                 Result;
        };

        /// \brief The number of pixel blocks kept for later reads, enough for one read on every frame.
        static constexpr UInt32 kMaxSpares = 4;

        /// \brief Takes memory for the pixels of a capture, left from an earlier one when it fits.
        ///
        /// \param Size The size the memory must have, in bytes.
        /// \return The memory, whose contents are undefined.
        Blob Allocate(UInt32 Size);

        /// \brief Fills the pixels of a request once its copy is finished.
        ///
        /// \param Device  The device whose context the copy was recorded on.
        /// \param Request The request to fill.
        /// \return `true` if the request is answered, `false` while the GPU is still copying.
        Bool Resolve(ConstRef<Device> Device, Ref<Request> Request);

    private:

        // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
        // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

        Sequence<Request> mRequests;
        Sequence<Blob>    mPixels;
    };
}