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

#include "Zyphryon.Base/Compression/LZ4.hpp"
#include "Zyphryon.Base/Lexical/Text.hpp"
#include "Zyphryon.Base/Memory/Blob.hpp"

// -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
// [   CODE   ]
// -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

inline namespace ZyBase
{
    /// \brief Represents a binary writer for serialization.
    class Writer final
    {
    public:

        /// \brief Constructs an empty writer with no allocated storage.
        ZY_INLINE Writer()
            : mData     { nullptr },
              mSize     { 0 },
              mCapacity { 0 }
        {
        }

        /// \brief Constructs a writer with a pre-allocated capacity.
        ///
        /// \param Capacity The initial capacity in bytes to reserve.
        ZY_INLINE explicit Writer(UInt32 Capacity)
            : Writer { }
        {
            Ensure(Capacity);
        }

        /// \brief Copy-constructing a writer is not allowed.
        Writer(ConstRef<Writer>) = delete;

        /// \brief Constructs a writer by transferring ownership from \p Other.
        ///
        /// \param Other The source writer, left empty after the transfer.
        ZY_INLINE Writer(AnyRef<Writer> Other)
            : mData     { Exchange(Other.mData, nullptr) },
              mSize     { Exchange(Other.mSize, 0u) },
              mCapacity { Exchange(Other.mCapacity, 0u) }
        {
        }

        /// \brief Destroys the writer and releases the underlying storage.
        ZY_INLINE ~Writer()
        {
            ::operator delete[](mData);
        }

        /// \brief Transfers ownership of the written data to a new blob.
        ///
        /// \return The blob containing the written data.
        ZY_INLINE Blob Detach()
        {
            Blob Memory(mData, mSize, [](Ptr<Byte> Data)
            {
                ::operator delete[](Data);
            });

            mData     = nullptr;
            mSize     = 0;
            mCapacity = 0;

            return Memory;
        }

        /// \brief Gets a pointer to the contiguous buffer storage.
        ///
        /// \return The pointer to the first byte, or `nullptr` when empty.
        ZY_INLINE Ptr<Byte> GetData()
        {
            return mData;
        }

        /// \brief Gets a read-only pointer to the contiguous buffer storage.
        ///
        /// \return The pointer to the first byte, or `nullptr` when empty.
        ZY_INLINE ConstPtr<Byte> GetData() const
        {
            return mData;
        }

        /// \brief Gets the number of bytes currently written to the buffer.
        ///
        /// \return The byte count.
        ZY_INLINE UInt32 GetSize() const
        {
            return mSize;
        }

        /// \brief Gets the number of bytes the buffer can hold without reallocating.
        ///
        /// \return The current capacity.
        ZY_INLINE UInt32 GetCapacity() const
        {
            return mCapacity;
        }

        /// \brief Ensures that the buffer can hold at least \p Length additional bytes without reallocating.
        ///
        /// \param Length The number of additional bytes to guarantee space for.
        ZY_INLINE void Ensure(UInt32 Length)
        {
            if (const UInt Required = mSize + Length; Required > mCapacity)
            {
                Grow(Required);
            }
        }

        /// \brief Counts as written the bytes put in place past the end, within the room \ref Ensure made.
        ///
        /// \param Length The number of bytes put in place past the end.
        ZY_INLINE void Advance(UInt32 Length)
        {
            ZY_ASSERT(mSize + Length <= mCapacity, "Bytes were put past the room ensured");
            mSize += Length;
        }

        /// \brief Destroys all written bytes without releasing the underlying storage.
        ZY_INLINE void Clear()
        {
            mSize = 0;
        }

        /// \brief Writes raw bytes to the buffer.
        ///
        /// \param Value The pointer to the bytes to write.
        /// \param Size  The number of bytes to write.
        template<typename Type>
        ZY_INLINE void Write(ConstPtr<Type> Value, UInt32 Size)
        {
            Ensure(Size);

            Blit(mData + mSize, Size, Value);
            mSize += Size;
        }

        /// \brief Writes a single value of \p Type into the buffer.
        ///
        /// \param Value The value to write.
        template<typename Type>
        ZY_INLINE void Write(Type Value)
        {
            Write(AddressOf(Value), sizeof(Type));
        }

        /// \brief Writes an unsigned integer using variable-length encoding.
        ///
        /// \param Value The unsigned integer value to encode and write.
        template<typename Type = UInt>
        ZY_INLINE void WriteUInt(Type Value)
        {
            // Room is ensured once for the longest encoding, so the octets need no check of their own.
            Ensure((sizeof(Type) * 8u + 6u) / 7u);

            const Ptr<Byte> Data   = mData;
            UInt            Offset = mSize;

            for (; Value > 0x7F; Value >>= 7u)
            {
                Data[Offset++] = static_cast<Byte>(Value | 0x80u);
            }
            Data[Offset++] = static_cast<Byte>(Value);

            mSize = Offset;
        }

        /// \brief Writes a signed integer using variable-length zigzag encoding.
        ///
        /// \param Value The signed integer value to encode and write.
        template<typename Type = SInt>
        ZY_INLINE void WriteInt(Type Value)
        {
            using Unsigned = Unsigned<Type>;

            WriteUInt((static_cast<Unsigned>(Value) << 1) ^ (Value >> (sizeof(Type) * 8 - 1)));
        }

        /// \brief Writes a text string prefixed with its character count.
        ///
        /// \param Value The text to write.
        ZY_INLINE void WriteText(Text Value)
        {
            WriteUInt(Value.GetSize());

            if (!Value.IsEmpty())
            {
                Write<Char>(Value.GetData(), Value.GetSize() * sizeof(Char));
            }
        }

        /// \brief Writes a contiguous block of trivially copyable elements into the buffer.
        ///
        /// \param Value The view of elements to write.
        template<typename Header, typename Type>
        ZY_INLINE void WriteBlock(ConstSpan<Type> Value)
            requires IsTriviallyCopyable<Type>
        {
            Write<Header>(Value.GetSize());

            if (!Value.IsEmpty())
            {
                Write<Type>(Value.GetData(), Value.GetSizeInBytes());
            }
        }

        /// \brief Writes bytes a function fills behind their count, which `ReadBlock<Header, Byte>` reads back.
        ///
        /// \param Trampoline The user-defined function that writes the block contents.
        template<typename Header, typename Function>
        ZY_INLINE void WriteBlock(AnyRef<Function> Trampoline)
        {
            const UInt Offset = mSize;
            Write<Header>(static_cast<Header>(0));
            Trampoline(* this);

            const Header Length = static_cast<Header>(mSize - (Offset + sizeof(Header)));
            Blit(mData + Offset, sizeof(Header), AddressOf(Length));
        }

        /// \brief Writes a block of bytes LZ4-packed, or raw when packing does not shrink them.
        ///
        /// \param Value The bytes to pack.
        /// \param Level The search depth for matches, or `0` to take the fast encoder.
        template<typename Header>
        ZY_INLINE void WriteBlockCompressed(ConstSpan<Byte> Value, UInt32 Level = 0)
        {
            Blob Packed = Blob::Allocate<Byte>(LZ4Bound(Value.GetSize()));

            const UInt32 Size = Level > 0
                ? LZ4Encode(Value, Packed.GetData<Byte>(), Packed.GetSize(), Level)
                : LZ4Encode(Value, Packed.GetData<Byte>(), Packed.GetSize());

            Write<Header>(Value.GetSize());
            WriteBlock<Header>(Size < Value.GetSize() ? ConstSpan<Byte>(Packed.GetData<Byte>(), Size) : Value);
        }

        /// \brief Copy-assigning a writer is not allowed.
        Ref<Writer> operator=(ConstRef<Writer>) = delete;

        /// \brief Move-assigns a writer by transferring ownership from \p Other.
        ///
        /// \param Other The source writer, left empty after the transfer.
        /// \return This writer.
        ZY_INLINE Ref<Writer> operator=(AnyRef<Writer> Other)
        {
            if (this != AddressOf(Other))
            {
                ::operator delete[](mData);

                mData     = Exchange(Other.mData, nullptr);
                mSize     = Exchange(Other.mSize, 0u);
                mCapacity = Exchange(Other.mCapacity, 0u);
            }
            return (* this);
        }

    private:

        /// \brief Reallocates the buffer to hold at least \p Required bytes, moving the ones written so far.
        ///
        /// \param Required The number of bytes the buffer must accommodate, raised to twice its capacity when lower.
        ZY_COLD void Grow(UInt Required)
        {
            const UInt      Capacity = Max(static_cast<UInt>(16), mCapacity * 2, Required);
            const Ptr<Byte> Data     = static_cast<Ptr<Byte>>(::operator new[](sizeof(Byte) * Capacity));
            Copy(Data, mSize, mData);

            if (mData)
            {
                ::operator delete[](mData);
            }

            mData     = Data;
            mCapacity = Capacity;
        }

    private:

        // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
        // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

        Ptr<Byte> mData;
        UInt      mSize;
        UInt      mCapacity;
    };
}