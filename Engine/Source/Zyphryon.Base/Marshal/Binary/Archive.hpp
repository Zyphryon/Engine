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

#include "Reader.hpp"
#include "Writer.hpp"

// -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
// [   CODE   ]
// -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

inline namespace ZyBase
{
    /// \brief Concept that is satisfied when \p Type has a Serialize method taking \p Serializer.
    template<typename Type, typename Serializer>
    concept IsSerializable = requires(Ref<Type> Object, Ref<Serializer> Archive)
    {
        Object.Serialize(Archive);
    };

    /// \brief Concept that is satisfied when \p Type is contiguous and names its Element type.
    template<typename Type>
    concept IsContainer = IsContiguous<Type> && requires
    {
        typename Type::Element;
    };

    /// \brief Concept that is satisfied when \p Type is a key-value table that can reserve and reindex.
    template<typename Type>
    concept IsAssociative = requires(Ref<Type> Object, UInt Size)
    {
        typename Type::Pair;
        Object.Reserve(Size);
        Object.Reindex(Size);
        Object.GetData();
        Object.GetSize();
    };

    /// \brief Concept that is satisfied when \p Type can grow with Advance.
    template<typename Type>
    concept IsResizable = requires(Ref<Type> Object, UInt Size)
    {
        Object.Advance(Size);
    };

    /// \brief Represents a unified reader/writer for serializing values to and from a binary archive.
    ///
    /// \tparam Object The underlying archive type, either `Reader` or `Writer`.
    template<typename Object>
    class Archive
    {
    public:

        /// `true` if this archive reads values from a buffer, `false` otherwise.
        static constexpr Bool IsReader = IsAnyOf<Object, Reader>;

        /// `true` if this archive writes values to a buffer, `false` otherwise.
        static constexpr Bool IsWriter = IsAnyOf<Object, Writer>;

    public:

        /// \brief Constructs an archive wrapping the given reader or writer.
        ///
        /// \param Archive The underlying reader or writer to delegate to.
        ZY_INLINE Archive(Ref<Object> Archive)
            : mArchive { Archive }
        {
        }

        /// \brief Gets how many bytes are still left to read.
        ///
        /// \return The bytes remaining when reading, and zero when writing.
        ZY_INLINE UInt32 GetAvailable() const
        {
            if constexpr (IsReader)
            {
                return mArchive.GetAvailable();
            }
            else
            {
                return 0;
            }
        }

        /// \brief Serializes a value of any supported type.
        ///
        /// \param Value The value to read into or write from.
        template<typename Type>
        ZY_INLINE void Serialize(Ref<Type> Value)
            requires (!IsContainer<Type> && !IsAssociative<Type>)
        {
            if constexpr (IsEnum<Type>)
            {
                using Underlying = Underlying<Type>;

                Underlying Number = static_cast<Underlying>(Value);
                Serialize(Number);

                if constexpr (IsReader)
                {
                    Value = static_cast<Type>(Number);
                }
            }
            else if constexpr (IsNumeric<Type>)
            {
                if constexpr (IsReader)
                {
                    Value = mArchive.template Read<Type>();
                }
                else
                {
                    mArchive.template Write<Type>(Value);
                }
            }
            else if constexpr (IsSerializable<Type, Archive>)
            {
                Value.Serialize(* this);
            }
            else if constexpr (IsContiguousOf<Type, Char>)
            {
                if constexpr (IsReader)
                {
                    Value = mArchive.ReadText();
                }
                else
                {
                    mArchive.WriteText(Value);
                }
            }
            else if constexpr (IsTriviallyCopyable<Type>)
            {
                SerializeBlock(AddressOf(Value), 1);
            }
            else
            {
                static_assert(!IsAnyOf<Type, Type>,
                    "Type must implement Serializable interface or be trivially copyable");
            }
        }

        /// \brief Serializes a contiguous container, preceded by its size when it can be resized.
        ///
        /// \param Value The container to read into or write from.
        template<typename Type>
        ZY_INLINE void Serialize(Ref<Type> Value)
            requires IsContiguousOf<Type, typename Type::Element>
        {
            using Element = Type::Element;

            if constexpr (IsResizable<Type>)
            {
                if constexpr (IsReader)
                {
                    Value.Clear();
                    Value.Advance(SerializeCount(IsTriviallyCopyable<Element> ? sizeof(Element) : 1));
                }
                else
                {
                    mArchive.template WriteUInt<UInt32>(Value.GetSize());
                }
            }

            if constexpr (IsTriviallyCopyable<Element>)
            {
                SerializeBlock(Value.GetData(), Value.GetSize());
            }
            else
            {
                for (Ref<Element> Item : Value)
                {
                    Serialize(Item);
                }
            }
        }

        /// \brief Serializes an associative container by writing its size followed by its key-value pairs.
        ///
        /// \param Value The associative container to read into or write from.
        template<typename Type>
        ZY_INLINE void Serialize(Ref<Type> Value)
            requires IsAssociative<Type>
        {
            using Pair = Type::Pair;

            if constexpr (IsReader)
            {
                Value.Clear();

                const UInt32 Size = SerializeCount(IsTriviallyCopyable<Pair> ? sizeof(Pair) : 1);
                Value.Reserve(Size);

                if constexpr (IsTriviallyCopyable<Pair>)
                {
                    SerializeBlock(Value.GetData(), Size);
                    Value.Reindex(Size);
                }
                else
                {
                    for (UInt32 Index = 0u; Index < Size; ++Index)
                    {
                        Pair Entry { };
                        Serialize(Entry.First);
                        Serialize(Entry.Second);

                        Value.Assign(Move(Entry.First), Move(Entry.Second));
                    }
                }
            }
            else
            {
                const UInt32 Size = static_cast<UInt32>(Value.GetSize());
                mArchive.template WriteUInt<UInt32>(Size);

                if constexpr (IsTriviallyCopyable<Pair>)
                {
                    SerializeBlock(Value.GetData(), Size);
                }
                else
                {
                    for (UInt32 Index = 0u; Index < Size; ++Index)
                    {
                        Ref<Pair> Entry = Value.GetData()[Index];
                        Serialize(Entry.First);
                        Serialize(Entry.Second);
                    }
                }
            }
        }

        /// \brief Serializes an unsigned integer with variable-length encoding, so a small one takes a single byte.
        ///
        /// \param Value The integer to read into or write from.
        template<typename Type>
        ZY_INLINE void SerializeUInt(Ref<Type> Value)
        {
            if constexpr (IsReader)
            {
                Value = mArchive.template ReadUInt<Type>();
            }
            else
            {
                mArchive.template WriteUInt<Type>(Value);
            }
        }

    private:

        /// \brief Reads an element count the bytes left could actually hold.
        ///
        /// \param Stride The fewest bytes one element can occupy.
        /// \return The count read, or zero when the buffer is too small to hold that many elements.
        ZY_INLINE UInt SerializeCount(UInt Stride)
        {
            const UInt Count = mArchive.template ReadUInt<UInt32>();

            return (Count <= mArchive.GetAvailable() / Stride) ? Count : 0;
        }

        /// \brief Serializes a contiguous block of trivially copyable elements as raw bytes.
        ///
        /// \param Data  The pointer to the first element.
        /// \param Count The number of elements to serialize.
        template<typename Type>
        ZY_INLINE void SerializeBlock(Ptr<Type> Data, UInt Count)
        {
            const UInt Size = Count * sizeof(Type);

            if constexpr (IsReader)
            {
                // A block running past the end reads as zeroes.
                if (const ConstPtr<Byte> Source = mArchive.template Read<ConstPtr<Byte>>(Size))
                {
                    Blit(Data, Size, Source);
                }
                else
                {
                    Zero(Data, Count);
                }
            }
            else
            {
                mArchive.Write(Data, Size);
            }
        }

    private:

        // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
        // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

        Ref<Object> mArchive;
    };
}