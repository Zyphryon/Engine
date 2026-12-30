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

#include "Zyphryon.Network/Common.hpp"

// -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
// [   CODE   ]
// -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

namespace ZyNetwork
{
    /// \brief Represents a queue of bytes written at the back and taken from the front.
    class Pipe final
    {
    public:

        /// \brief Maximum number of bytes a length prefix takes at the front of each frame.
        static constexpr UInt kHeader = 4;

        /// \brief Specifies what the front of a pipe holds.
        enum class Front : UInt8
        {
            Bare,    ///< Not even a whole length has arrived yet.
            Partial, ///< A length arrived, with the frame it counts still short.
            Whole,   ///< A frame has entirely arrived, ready to be taken.
            Broken,  ///< A length arrived beyond what any frame may be, so nothing after it can be trusted.
        };

    public:

        /// \brief Constructs an empty pipe.
        ZY_INLINE Pipe()
            : mReader { 0 },
              mWriter { 0 },
              mMarker { 0 }
        {
        }

        /// \brief Checks whether nothing is waiting to be taken.
        ///
        /// \return `true` if nothing is waiting, `false` otherwise.
        ZY_INLINE Bool IsEmpty() const
        {
            return mReader == mWriter;
        }

        /// \brief Checks whether a whole frame is waiting at the front.
        ///
        /// \return `true` if the frame at the front is entirely here and no larger than one may be, `false` otherwise.
        ZY_INLINE Bool IsWhole() const
        {
            return Inspect() == Front::Whole;
        }

        /// \brief Checks whether the front of the pipe announced a frame larger than one may be.
        ///
        /// \return `true` if the writer announced a frame that can never arrive, `false` otherwise.
        ZY_INLINE Bool IsBroken() const
        {
            return Inspect() == Front::Broken;
        }

        /// \brief Gets the bytes waiting to be taken.
        ///
        /// \return The first byte not yet taken.
        ZY_INLINE ConstPtr<Byte> GetData() const
        {
            return mData.GetData() + mReader;
        }

        /// \brief Gets how much is waiting to be taken.
        ///
        /// \return The number of bytes not yet taken.
        ZY_INLINE UInt GetSize() const
        {
            return mWriter - mReader;
        }

        /// \brief Gets how much room the pipe is holding, taken or not.
        ///
        /// \return The number of bytes the pipe has room for.
        ZY_INLINE UInt GetCapacity() const
        {
            return mData.GetSize();
        }

        /// \brief Makes room at the back and hands it out to be written into.
        ///
        /// \param Count The number of bytes to make room for.
        /// \return The room that was made, of which \ref Commit says how much was written.
        ZY_INLINE Span<Byte> Stage(UInt Count)
        {
            Reserve(Count);

            return Span(mData.GetData() + mWriter, Count);
        }

        /// \brief Takes as written the front of the room \ref Stage handed out, releasing the rest of it.
        ///
        /// \param Count The number of bytes written, which may not exceed the room asked for.
        ZY_INLINE void Commit(UInt Count)
        {
            mWriter += Count;
            mMarker  = Max(mMarker, GetSize());
        }

        /// \brief Appends bytes to the back.
        ///
        /// \param Data The bytes to append.
        ZY_INLINE void Append(ConstSpan<Byte> Data)
        {
            const Span<Byte> Room = Stage(Data.GetSize());

            Blit(Room.GetData(), Data.GetSize(), Data.GetData());
            Commit(Data.GetSize());
        }

        /// \brief Writes the length that opens a frame, leaving the bytes it counts to be appended after it.
        ///
        /// \param Length The number of bytes the frame holds behind its length.
        ZY_INLINE void Frame(UInt32 Length)
        {
            const Span<Byte> Room = Stage(kHeader);
            UInt             Size = 0;

            for (; Length > 0x7F; Length >>= 7)
            {
                Room[Size++] = static_cast<Byte>(Length | 0x80);
            }
            Room[Size++] = static_cast<Byte>(Length);

            Commit(Size);
        }

        /// \brief Reads the length prefix waiting at the front, without taking anything.
        ///
        /// \param Length Receives the number of bytes the frame at the front says it holds behind its length.
        /// \return The number of bytes the length takes, or zero when no whole length is waiting.
        ZY_INLINE UInt Peek(Ref<UInt32> Length) const
        {
            const ConstPtr<Byte> Data  = GetData();
            const UInt           Limit = Min(GetSize(), kHeader);

            Length = 0;

            for (UInt Index = 0; Index < Limit; ++Index)
            {
                const UInt32 Octet = static_cast<UInt32>(Data[Index]);
                Length |= (Octet & 0x7F) << (Index * 7);

                if (Octet < 0x80)
                {
                    return Index + 1;
                }
            }
            return 0;
        }

        /// \brief Takes the whole frame waiting at the front, stepping past it.
        ///
        /// \return The payload of the frame taken, without its length.
        ZY_INLINE ConstSpan<Byte> Take()
        {
            ZY_ASSERT(IsWhole(), "No whole frame is waiting at the front");

            UInt32          Length  = 0;
            const UInt      Header  = Peek(Length);
            const ConstSpan Payload(GetData() + Header, Length);

            Consume(Header + Length);
            return Payload;
        }

        /// \brief Drops bytes from the front.
        ///
        /// \param Count The number of bytes to drop, left undisturbed until something further is written.
        ZY_INLINE void Consume(UInt Count)
        {
            ZY_ASSERT(Count <= GetSize(), "More was taken than was waiting");

            mReader += Count;

            if (mReader == mWriter)
            {
                mReader = 0;
                mWriter = 0;
            }
        }

        /// \brief Trades contents with another pipe.
        ///
        /// \param Other The pipe to trade with.
        ZY_INLINE void Swap(Ref<Pipe> Other)
        {
            ZyBase::Swap(mData,   Other.mData);
            ZyBase::Swap(mReader, Other.mReader);
            ZyBase::Swap(mWriter, Other.mWriter);
            ZyBase::Swap(mMarker, Other.mMarker);
        }

        /// \brief Drops everything waiting, keeping the room it was written into.
        ZY_INLINE void Clear()
        {
            mReader = 0;
            mWriter = 0;
            mMarker = 0;
        }

        /// \brief Gives back room the pipe has stopped needing.
        ZY_INLINE void Compact()
        {
            const UInt Left = GetSize();

            Rewind();

            if (const UInt Room = Max(mMarker, Left, static_cast<UInt>(kMaxRead)); mData.GetSize() > Room)
            {
                mData.Remove(Room, mData.GetSize() - Room);
                mData.Shrink();
            }
            mMarker = Left;
        }

    private:

        /// \brief Gets how far along the frame at the front of the pipe is.
        ///
        /// \return The share of the front frame that arrived, or \ref Front::Broken when its length says it never will.
        ZY_INLINE Front Inspect() const
        {
            UInt32     Length = 0;
            const UInt Header = Peek(Length);

            // A length that does not end within its most bytes names more than any frame may be.
            if (Header == 0)
            {
                return (GetSize() < kHeader) ? Front::Bare : Front::Broken;
            }

            if (Length > kMaxFrame)
            {
                return Front::Broken;
            }
            return (GetSize() >= Header + Length) ? Front::Whole : Front::Partial;
        }

        /// \brief Ensures the back has room for the given number of bytes.
        ///
        /// \param Count The number of bytes the back must have room for.
        ZY_INLINE void Reserve(UInt Count)
        {
            if (mWriter + Count <= mData.GetSize())
            {
                return;
            }

            Rewind();

            if (const UInt Required = mWriter + Count; Required > mData.GetSize())
            {
                mData.Advance(Required - mData.GetSize());
            }
        }

        /// \brief Slides whatever is waiting down to the front, so the room already taken is written over next.
        ZY_INLINE void Rewind()
        {
            if (const UInt Left = GetSize(); mReader > 0)
            {
                if (Left > 0)
                {
                    Copy(mData.GetData(), Left, mData.GetData() + mReader);
                }
                mReader = 0;
                mWriter = Left;
            }
        }

    private:

        // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
        // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

        Sequence<Byte> mData;
        UInt           mReader;
        UInt           mWriter;
        UInt           mMarker;
    };
}