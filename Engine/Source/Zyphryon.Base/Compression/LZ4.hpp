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

#include "Zyphryon.Base/Container/Array.hpp"
#include "Zyphryon.Base/Container/Span.hpp"
#include "Zyphryon.Base/Memory/Blob.hpp"

// -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
// [   CODE   ]
// -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

inline namespace ZyBase
{
    /// \brief The lowest search effort \ref LZ4Encode accepts.
    inline constexpr UInt32 kLZ4LevelMin = 1;

    /// \brief The highest search effort \ref LZ4Encode accepts, past which the ratio stops moving.
    inline constexpr UInt32 kLZ4LevelMax = 12;

    /// \brief Represents the places an encoder remembers in a stream, so a block reaches back into the ones before it.
    struct LZ4Index final
    {
        /// The last place each hash was met at in the lower half, under a tag taken from the hash.
        Array<UInt32, 1024> Places;

        /// The number of bytes the stream dropped from its front so far.
        UInt32              Dropped = 0;
    };

    /// \brief Computes the worst-case compressed size for an input of the given length.
    ///
    /// \param Size The uncompressed input size, in bytes.
    /// \return The maximum number of bytes \ref LZ4Encode may produce.
    ZY_INLINE constexpr UInt32 LZ4Bound(UInt32 Size)
    {
        return Size + (Size / 255) + 16;
    }

    /// \brief Encodes a buffer into a single LZ4 block.
    ///
    /// \param Source      The uncompressed input bytes.
    /// \param Destination Receives the compressed bytes, with room for at least `LZ4Bound` of them.
    /// \param Capacity    The capacity of the output buffer, in bytes.
    /// \return The number of compressed bytes written.
    ZY_API UInt32 LZ4Encode(ConstSpan<Byte> Source, Ptr<Byte> Destination, UInt32 Capacity);

    /// \brief Encodes a buffer into a single LZ4 block, searching much harder for matches.
    ///
    /// \param Source      The uncompressed input bytes.
    /// \param Destination Receives the compressed bytes, with room for at least `LZ4Bound` of them.
    /// \param Capacity    The capacity of the output buffer, in bytes.
    /// \param Level       The search depth along each chain, clamped to [`kLZ4LevelMin`, `kLZ4LevelMax`].
    /// \return The number of compressed bytes written.
    ZY_API UInt32 LZ4Encode(ConstSpan<Byte> Source, Ptr<Byte> Destination, UInt32 Capacity, UInt32 Level);

    /// \brief Encodes the end of a stream into a single LZ4 block, which reaches back into what stands before it.
    ///
    /// \param Index       The places met in the stream so far, which the block adds its own to.
    /// \param Stream      The bytes the stream still holds, the ones to encode last.
    /// \param Start       The place in the stream of the first byte to encode.
    /// \param Destination Receives the compressed bytes, with room for at least `LZ4Bound` of them.
    /// \param Capacity    The capacity of the output buffer, in bytes.
    /// \return The number of compressed bytes written.
    ZY_API UInt32 LZ4Encode(
        Ref<LZ4Index>   Index,
        ConstSpan<Byte> Stream,
        UInt32          Start,
        Ptr<Byte>       Destination,
        UInt32          Capacity);

    /// \brief Decodes a single LZ4 block into the destination buffer.
    ///
    /// \param Source      The compressed input bytes.
    /// \param Destination Receives the decompressed bytes.
    /// \param Capacity    The capacity of the output buffer, in bytes.
    /// \param Prefix      The number of bytes standing before the output that a block of a stream may reach back into.
    /// \return The number of bytes written, or `0` on malformed input or overflow.
    ZY_API UInt32 LZ4Decode(ConstSpan<Byte> Source, Ptr<Byte> Destination, UInt32 Capacity, UInt32 Prefix = 0);

    /// \brief Expands a payload into a buffer of its own, copying it when it was stored uncompressed.
    ///
    /// \param Source The payload to expand.
    /// \param Size   The uncompressed byte count the payload expands to.
    /// \return The expanded bytes, or an empty blob when the payload is malformed.
    ZY_API Blob LZ4Expand(ConstSpan<Byte> Source, UInt32 Size);
}