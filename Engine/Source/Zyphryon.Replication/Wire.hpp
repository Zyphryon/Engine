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

#include "Common.hpp"

// -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
// [   CODE   ]
// -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

namespace ZyReplication
{
    /// \brief Specifies what a record of a frame is about, a frame being nothing but records one after another.
    enum class Kind : UInt8
    {
        Change, ///< Writes components over a replica, behind their length.
        Place,  ///< Names the archetype, owner and parent of a replica too, which makes one that is not held yet.
        Gone,   ///< Takes a replica away with everything beneath it.
        Note,   ///< Tells what concerns no replica, which a \ref Note names.
    };

    /// \brief Specifies what a record tells that concerns no replica.
    enum class Note : UInt8
    {
        Message,  ///< Carries a message of the game, behind its length.
        Clock,    ///< Carries the time of the serving side and how fast it runs.
        Hello,    ///< Opens the first frame with the hash of the component table and the key of the peer.
        Farewell, ///< Carries the reason the peer is let go.
    };

    /// \brief Specifies what a following side sends, in the first byte of each message after its ticket.
    enum class Ask : UInt8
    {
        Message, ///< Carries a message of the game.
        Renew,   ///< Asks for all this side sees once more.
    };

    /// \brief Represents the opening of a record, its kind and what it is about in one number.
    struct Head final
    {
        /// The kind of the record.
        Kind   Type;

        /// The identifier of the replica, or the \ref Note.
        UInt64 Value;

        /// \brief Writes the opening of a record.
        ///
        /// \param Output The writer to append to.
        /// \param Type   The kind of the record.
        /// \param Value  The identifier of the replica, or the \ref Note.
        ZY_INLINE static void Write(Ref<Writer> Output, Kind Type, UInt64 Value)
        {
            const UInt64 Code = ZyEnum::Cast(Type);

            // A persistent identifier takes all 64 bits, so it follows behind a bit that tells it does.
            if (Value & kPersistent)
            {
                Output.WriteUInt<UInt64>(Code | 4);
                Output.WriteUInt<UInt64>(Value & ~kPersistent);
            }
            else
            {
                Output.WriteUInt<UInt64>(Value << 3 | Code);
            }
        }

        /// \brief Reads the opening of a record.
        ///
        /// \param Input The reader, at the record, left behind its opening.
        /// \return The opening, whatever the bytes hold.
        ZY_INLINE static Head Read(Ref<Reader> Input)
        {
            const UInt64 Code = Input.ReadUInt<UInt64>();

            return Head(static_cast<Kind>(Code & 3), Code & 4 ? kPersistent | Input.ReadUInt<UInt64>() : Code >> 3);
        }

        /// \brief Turns an identifier into a number that is small when the identifier counts little.
        ///
        /// \param Identifier The identifier of the replica.
        /// \return The number, with the bit that marks a persistent identifier last.
        ZY_INLINE static UInt64 Fold(UInt64 Identifier)
        {
            return Identifier << 1 | Identifier >> 63;
        }

        /// \brief Turns a number back into the identifier \ref Fold made it from.
        ///
        /// \param Code The number.
        /// \return The identifier of the replica.
        ZY_INLINE static UInt64 Unfold(UInt64 Code)
        {
            return Code >> 1 | Code << 63;
        }
    };

    /// \brief Represents the last bytes sent to a peer, which both sides keep and each frame is packed against.
    class History final
    {
    public:

        /// \brief Constructs a history that holds nothing.
        History();

        /// \brief Starts a frame behind the bytes kept.
        ///
        /// \param Stream The writer that receives the bytes kept, and the records of the frame after them.
        void Open(Ref<Writer> Stream) const;

        /// \brief Checks whether anything was written behind the bytes kept.
        ///
        /// \param Stream The writer \ref Open started a frame in.
        /// \return `true` if the frame holds a record, `false` if it is empty.
        ZY_INLINE Bool IsOpen(ConstRef<Writer> Stream) const
        {
            return Stream.GetSize() > mSize;
        }

        /// \brief Packs the frame and keeps its last bytes.
        ///
        /// \param Stream The writer that holds the frame, whose spare room receives the packed bytes.
        /// \return The packed frame, which holds until the writer is used again.
        ConstSpan<Byte> Pack(Ref<Writer> Stream);

        /// \brief Unpacks a frame and keeps its last bytes.
        ///
        /// \param Stream The writer that receives the frame.
        /// \param Frame  The packed frame.
        /// \return The records of the frame, or nothing when it is malformed.
        ConstSpan<Byte> Unpack(Ref<Writer> Stream, ConstSpan<Byte> Frame);

    private:

        /// The number of bytes kept, which bounds how far back a frame reaches.
        static constexpr UInt32 kReach = 4096;

        /// The room a frame is first unpacked into, which grows until the frame fits.
        static constexpr UInt32 kRoom  = 1u << 16;

        /// The most bytes a frame may unpack to.
        static constexpr UInt32 kMost  = 1u << 24;

        /// \brief Keeps the last bytes of a stream.
        ///
        /// \param Stream The writer that holds the bytes kept before and the frame after them.
        void Keep(ConstRef<Writer> Stream);

    private:

        // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
        // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

        Array<Byte, kReach> mBytes;
        UInt32              mSize;
        LZ4Index            mIndex;
    };
}