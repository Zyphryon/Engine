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

#include "Span.hpp"
#include "Storage.hpp"
#include "Zyphryon.Base/Scalar.hpp"

// -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
// [   CODE   ]
// -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

inline namespace ZyBase
{
    /// \brief Represents a contiguous sequence of \p Type elements whose storage policy is controlled by \p Count.
    ///
    /// When \p Count is zero the sequence is heap-backed and grows dynamically.
    /// When \p Count is greater than zero all storage lives inside the object itself with a fixed capacity.
    template<typename Type, UInt Count = 0>
    class Sequence;

    /// \brief Represents a heap-backed, dynamically growing contiguous sequence of \p Type elements.
    template<typename Type>
    class Sequence<Type, 0> final
    {
    public:

        /// \brief The type of elements stored in the container.
        using Element = Type;

    public:

        /// \brief Constructs an empty sequence with no allocated storage.
        ZY_INLINE Sequence()
            : mData     { nullptr },
              mSize     { 0 },
              mCapacity { 0 }
        {
        }

        /// \brief Constructs a sequence with the specified initial capacity.
        ///
        /// \param Capacity The initial capacity of the sequence.
        ZY_INLINE Sequence(UInt Capacity)
            : mData     { nullptr },
              mSize     { 0 },
              mCapacity { 0 }
        {
            Reserve(Capacity);
        }

        /// \brief Constructs a sequence as a copy of \p Other, duplicating all elements.
        ///
        /// \param Other The sequence to copy from.
        ZY_INLINE Sequence(ConstRef<Sequence> Other)
            : mData     { nullptr },
              mSize     { 0 },
              mCapacity { 0 }
        {
            Append(Other);
        }

        /// \brief Constructs a sequence by taking ownership of \p Other's storage.
        ///
        /// \param Other The sequence to move from. Left empty after the operation.
        ZY_INLINE Sequence(AnyRef<Sequence> Other)
            : mData     { Exchange(Other.mData,     nullptr) },
              mSize     { Exchange(Other.mSize,     0u) },
              mCapacity { Exchange(Other.mCapacity, 0u) }
        {
        }

        /// \brief Constructs a sequence by copying all elements from \p Collection.
        ///
        /// \param Collection The collection of elements to copy into the sequence.
        template<typename Container>
        ZY_INLINE Sequence(ConstRef<Container> Collection)
            requires IsContiguousOf<Container, Type>
            : mData     { nullptr },
              mSize     { 0 },
              mCapacity { 0 }
        {
            Append(Collection);
        }

        /// \brief Destroys all elements and releases the underlying heap storage.
        ZY_INLINE ~Sequence()
        {
            Clear();

            if (mData)
            {
                Free(mData);
            }
        }

        /// \brief Gets a pointer to the contiguous element storage.
        ///
        /// \return The pointer to the first element, or `nullptr` when nothing is allocated.
        ZY_INLINE Ptr<Type> GetData()
        {
            return mData;
        }

        /// \brief Gets a read-only pointer to the contiguous element storage.
        ///
        /// \return The pointer to the first element, or `nullptr` when nothing is allocated.
        ZY_INLINE ConstPtr<Type> GetData() const
        {
            return mData;
        }

        /// \brief Gets the number of elements currently stored in the sequence.
        ///
        /// \return The element count.
        ZY_INLINE UInt GetSize() const
        {
            return mSize;
        }

        /// \brief Gets the number of elements the sequence can hold without reallocating.
        ///
        /// \return The current capacity.
        ZY_INLINE UInt GetCapacity() const
        {
            return mCapacity;
        }

        /// \brief Checks whether the sequence contains no elements.
        ///
        /// \return `true` if the sequence is empty, otherwise `false`.
        ZY_INLINE Bool IsEmpty() const
        {
            return mSize == 0;
        }

        /// \brief Gets the first element in the sequence.
        ///
        /// \return The reference to the first element.
        ZY_INLINE Ref<Type> GetFront()
        {
            ZY_ASSERT(mSize > 0, "Sequence is empty");

            return mData[0];
        }

        /// \brief Gets the first element in the sequence.
        ///
        /// \return The read-only reference to the first element.
        ZY_INLINE ConstRef<Type> GetFront() const
        {
            ZY_ASSERT(mSize > 0, "Sequence is empty");

            return mData[0];
        }

        /// \brief Gets the last element in the sequence.
        ///
        /// \return The reference to the last element.
        ZY_INLINE Ref<Type> GetBack()
        {
            ZY_ASSERT(mSize > 0, "Sequence is empty");

            return mData[mSize - 1];
        }

        /// \brief Gets the last element in the sequence.
        ///
        /// \return The read-only reference to the last element.
        ZY_INLINE ConstRef<Type> GetBack() const
        {
            ZY_ASSERT(mSize > 0, "Sequence is empty");

            return mData[mSize - 1];
        }

        /// \brief Constructs a new element at the end of the sequence.
        ///
        /// \param Parameters The arguments to forward to the element's constructor.
        /// \return The reference to the newly appended element.
        template<typename... Arguments>
        ZY_INLINE Ref<Type> Append(AnyRef<Arguments>... Parameters)
        {
            if (mSize == mCapacity)
            {
                Type Element(Forward<Arguments>(Parameters)...);

                Grow(mSize + 1);
                return Construct<Type>(mData + mSize++, Move(Element));
            }
            return Construct<Type>(mData + mSize++, Forward<Arguments>(Parameters)...);
        }

        /// \brief Appends multiple elements from a contiguous container to the end of the sequence.
        ///
        /// \param Elements The container of elements to append.
        template<typename Container>
        ZY_INLINE void Append(AnyRef<Container> Elements)
            requires IsContiguousOf<Container, Type>
        {
            const UInt Size = Elements.GetSize();

            Grow(mSize + Size);

            if constexpr (IsTriviallyCopyable<Type>)
            {
                Copy(mData + mSize, Size, Elements.GetData());
                mSize += Size;
            }
            else
            {
                const Ptr<Type> Room = mData + mSize;

                for (UInt Index = 0; Index < Size; ++Index)
                {
                    Construct<Type>(Room + Index, Elements[Index]);
                }
                mSize += Size;
            }
        }

        /// \brief Inserts a new element at the specified index, shifting subsequent elements right.
        ///
        /// \param Index      The zero-based index where the element should be inserted.
        /// \param Parameters The arguments to forward to the element's constructor.
        /// \return The reference to the inserted element.
        template<typename... Arguments>
        ZY_INLINE Ref<Type> Insert(UInt Index, AnyRef<Arguments>... Parameters)
        {
            ZY_ASSERT(Index <= mSize, "Sequence insertion index is out of bounds");

            return Construct<Type>(Open(Index, 1), Forward<Arguments>(Parameters)...);
        }

        /// \brief Inserts multiple elements at the specified index, shifting subsequent elements right.
        ///
        /// \param Index    The zero-based index where elements should be inserted.
        /// \param Elements The container of elements to insert.
        template<typename Container>
        ZY_INLINE void Insert(UInt Index, AnyRef<Container> Elements)
            requires IsContiguousOf<Container, Type>
        {
            ZY_ASSERT(Index <= mSize, "Sequence insertion index is out of bounds");

            if (const UInt Size = Elements.GetSize(); Size > 0)
            {
                const Ptr<Type> Room = Open(Index, Size);

                if constexpr (IsTriviallyCopyable<Type>)
                {
                    Copy(Room, Size, Elements.GetData());
                }
                else
                {
                    for (UInt Offset = 0; Offset < Size; ++Offset)
                    {
                        Construct<Type>(Room + Offset, Elements[Offset]);
                    }
                }
            }
        }

        /// \brief Removes the element at the given index, shifting subsequent elements left.
        ///
        /// \param Index The zero-based index of the element to remove.
        ZY_INLINE void Remove(UInt Index)
        {
            Remove(Index, 1);
        }

        /// \brief Removes a range of elements starting at the given index, shifting subsequent elements left.
        ///
        /// \param Index  The zero-based index of the first element to remove.
        /// \param Length The number of elements to remove.
        ZY_INLINE void Remove(UInt Index, UInt Length)
        {
            ZY_ASSERT(Index < mSize, "Sequence index is out of bounds");

            if (Length = Min(Length, mSize - Index); Length == 0)
            {
                return;
            }

            const Ptr<Type> Data  = mData + Index;
            const UInt      Count = mSize - Index - Length;

            if constexpr (IsTriviallyCopyable<Type>)
            {
                Copy(Data, Count, Data + Length);
            }
            else
            {
                for (UInt Offset = 0; Offset < Length; ++Offset)
                {
                    Destruct<Type>(Data[Offset]);
                }

                for (UInt Offset = 0; Offset < Count; ++Offset)
                {
                    Relocate<Type>(Data[Offset], Move(Data[Offset + Length]));
                }
            }

            mSize -= Length;
        }

        /// \brief Removes the first element for which \p Predicate returns `true`, shifting subsequent elements left.
        ///
        /// \param Predicate The unary predicate used to identify the element to remove.
        /// \return `true` if an element was found and removed, otherwise `false`.
        template<typename Callable>
        ZY_INLINE Bool RemoveIf(AnyRef<Callable> Predicate)
        {
            for (UInt Index = 0; Index < mSize; ++Index)
            {
                if (Predicate(mData[Index]))
                {
                    Remove(Index);
                    return true;
                }
            }
            return false;
        }

        /// \brief Removes every element for which \p Predicate returns `true`, shifting the survivors left.
        ///
        /// \param Predicate The unary predicate used to identify the elements to remove.
        /// \return The number of elements removed.
        template<typename Callable>
        ZY_INLINE UInt RemoveSomeIf(AnyRef<Callable> Predicate)
        {
            UInt Kept = 0;

            for (UInt Index = 0; Index < mSize; ++Index)
            {
                if (!Predicate(mData[Index]))
                {
                    if (Kept != Index)
                    {
                        mData[Kept] = Move(mData[Index]);
                    }
                    ++Kept;
                }
            }

            const UInt Removed = mSize - Kept;

            if (Removed)
            {
                Remove(Kept, Removed);
            }
            return Removed;
        }

        /// \brief Removes the first element equal to the given one, shifting subsequent elements left.
        ///
        /// \param Element The element to remove, compared with `==`.
        /// \return `true` if an element was found and removed, otherwise `false`.
        template<typename Value = Type>
        ZY_INLINE Bool Erase(ConstRef<Value> Element)
        {
            return RemoveIf([& Element](ConstRef<Type> Other)
            {
                return Other == Element;
            });
        }

        /// \brief Removes every element equal to the given one, keeping the order of the survivors.
        ///
        /// \param Element The element to remove, compared with `==`.
        /// \return The number of elements removed.
        template<typename Value = Type>
        ZY_INLINE UInt EraseAll(ConstRef<Value> Element)
        {
            return RemoveSomeIf([& Element](ConstRef<Type> Other)
            {
                return Other == Element;
            });
        }

        /// \brief Removes the element at the given index by swapping it with the last element.
        ///
        /// \param Index The zero-based index of the element to remove.
        ZY_INLINE void RemoveFast(UInt Index)
        {
            ZY_ASSERT(Index < mSize, "Sequence index is out of bounds");

            if (Index + 1 < mSize)
            {
                mData[Index] = Move(mData[mSize - 1]);
            }

            Destruct<Type>(mData[mSize - 1]);
            --mSize;
        }

        /// \brief Removes the first element for which \p Predicate returns `true` by swapping it with the last element.
        ///
        /// \param Predicate The unary predicate used to identify the element to remove.
        /// \return `true` if an element was found and removed, otherwise `false`.
        template<typename Callable>
        ZY_INLINE Bool RemoveFastIf(AnyRef<Callable> Predicate)
        {
            for (UInt Index = 0; Index < mSize; ++Index)
            {
                if (Predicate(mData[Index]))
                {
                    RemoveFast(Index);
                    return true;
                }
            }
            return false;
        }

        /// \brief Removes all elements for which \p Predicate returns `true` by swapping with the last element.
        ///
        /// \param Predicate The unary predicate used to identify elements to remove.
        /// \return The number of elements removed.
        template<typename Callable>
        ZY_INLINE UInt RemoveFastSomeIf(AnyRef<Callable> Predicate)
        {
            UInt Result = 0;

            for (UInt Index = 0, Limit = mSize; Index < Limit; )
            {
                if (Predicate(mData[Index]))
                {
                    RemoveFast(Index);

                    --Limit;
                    ++Result;
                }
                else
                {
                    ++Index;
                }
            }
            return Result;
        }

        /// \brief Removes the last element from the sequence.
        ZY_INLINE void RemoveLast()
        {
            ZY_ASSERT(mSize > 0, "Cannot remove from an empty sequence");

            Destruct<Type>(mData[--mSize]);
        }

        /// \brief Moves every element the predicate accepts into another container, keeping the rest.
        ///
        /// \param Output    Receives the elements the predicate accepted.
        /// \param Predicate The unary predicate used to identify the elements to move.
        /// \return The number of elements moved.
        template<typename Container, typename Callable>
        ZY_INLINE UInt DrainIf(Ref<Container> Output, AnyRef<Callable> Predicate)
        {
            UInt Kept = 0;

            for (UInt Index = 0; Index < mSize; ++Index)
            {
                if (Predicate(mData[Index]))
                {
                    Output.Append(Move(mData[Index]));
                }
                else
                {
                    if (Kept != Index)
                    {
                        mData[Kept] = Move(mData[Index]);
                    }
                    ++Kept;
                }
            }

            for (UInt Index = Kept; Index < mSize; ++Index)
            {
                Destruct<Type>(mData[Index]);
            }

            const UInt Result = mSize - Kept;
            mSize = Kept;
            return Result;
        }

        /// \brief Finds the first occurrence of the specified element.
        ///
        /// \param Element The element to search for.
        /// \return The index of the first occurrence, or -1 if not found.
        ZY_INLINE SInt Find(ConstRef<Type> Element) const
        {
            const ConstPtr<Type> Found = ZyBase::Find(GetData(), GetSize(), Element);
            return Found ? Found - GetData() : -1;
        }

        /// \brief Finds the first element matching the specified predicate.
        ///
        /// \param Predicate The unary predicate used to identify the element.
        /// \return The index of the first matching element, or -1 if not found.
        template<typename Callable>
        ZY_INLINE SInt Find(AnyRef<Callable> Predicate) const
            requires IsInvocable<Callable, ConstRef<Type>>
        {
            for (UInt Index = 0; Index < mSize; ++Index)
            {
                if (Predicate(mData[Index]))
                {
                    return Index;
                }
            }
            return -1;
        }

        /// \brief Finds the last element matching the specified predicate, searching back from \p Before.
        ///
        /// \param Predicate The unary predicate used to identify the element.
        /// \param Before    The index below which the search starts, clamped to the size, so the default searches all.
        /// \return The index of the last matching element below \p Before, or -1 if not found.
        template<typename Callable>
        ZY_INLINE SInt FindLast(AnyRef<Callable> Predicate, UInt Before = kMaximum<UInt>) const
            requires IsInvocable<Callable, ConstRef<Type>>
        {
            for (UInt Index = Min(Before, GetSize()); Index > 0; --Index)
            {
                if (Predicate(mData[Index - 1]))
                {
                    return Index - 1;
                }
            }
            return -1;
        }

        /// \brief Checks whether the sequence contains the specified element.
        ///
        /// \param Element The element to search for.
        /// \return `true` if the element is found, otherwise `false`.
        ZY_INLINE Bool Contains(ConstRef<Type> Element) const
        {
            return Find(Element) != -1;
        }

        /// \brief Checks whether the sequence contains an element matching the specified predicate.
        ///
        /// \param Predicate The unary predicate used to identify the element.
        /// \return `true` if a matching element is found, otherwise `false`.
        template<typename Callable>
        ZY_INLINE Bool Contains(AnyRef<Callable> Predicate) const
            requires IsInvocable<Callable, ConstRef<Type>>
        {
            return Find(Predicate) != -1;
        }

        /// \brief Orders the elements in place by ascending value.
        ZY_INLINE void Sort()
        {
            ZyBase::Sort(GetData(), GetSize());
        }

        /// \brief Orders the elements in place by a comparison of your own.
        ///
        /// \param Comparator The binary predicate returning `true` when its first argument sorts first.
        template<typename Callable>
        ZY_INLINE void Sort(AnyRef<Callable> Comparator)
        {
            ZyBase::Sort(GetData(), GetSize(), Forward<Callable>(Comparator));
        }

        /// \brief Destroys all elements without releasing the underlying heap storage.
        ZY_INLINE void Clear()
        {
            if constexpr (!IsTriviallyDestructible<Type>)
            {
                for (UInt Index = 0; Index < mSize; ++Index)
                {
                    Destruct<Type>(mData[Index]);
                }
            }
            mSize = 0;
        }

        /// \brief Increases the size of the sequence by constructing \p Size new elements.
        ///
        /// \param Size The number of elements to construct.
        ZY_INLINE void Advance(UInt Size)
        {
            Grow(mSize + Size);

            const Ptr<Type> Room = mData + mSize;

            if constexpr (IsTriviallyConstructible<Type>)
            {
                Zero(Room, Size);
            }
            else
            {
                for (UInt Index = 0; Index < Size; ++Index)
                {
                    Construct<Type>(Room + Index);
                }
            }
            mSize += Size;
        }

        /// \brief Fills \p Size elements with \p Element, advancing the size accordingly.
        ///
        /// \param Element The value to assign to each new slot.
        /// \param Size    The number of elements to fill.
        ZY_INLINE void Fill(ConstRef<Type> Element, UInt Size)
        {
            Grow(mSize + Size);

            const Ptr<Type> Room = mData + mSize;

            if constexpr (IsTriviallyCopyable<Type>)
            {
                ::Fill(Room, Size, Element);
            }
            else
            {
                for (UInt Index = 0; Index < Size; ++Index)
                {
                    Construct<Type>(Room + Index, Element);
                }
            }
            mSize += Size;
        }

        /// \brief Destroys every element, then constructs \p Size new ones, keeping the heap storage.
        ///
        /// \param Size The number of elements to hold afterwards.
        ZY_INLINE void Resize(UInt Size)
        {
            Clear();
            Advance(Size);
        }

        /// \brief Constructs new elements at the end until the sequence holds at least \p Size, keeping the contents.
        ///
        /// \param Size The number of elements to hold at least afterwards.
        ZY_INLINE void Expand(UInt Size)
        {
            if (Size > mSize)
            {
                Advance(Size - mSize);
            }
        }

        /// \brief Ensures that the sequence can hold at least \p Capacity elements without reallocating.
        ///
        /// \param Capacity The minimum number of elements to reserve space for.
        ZY_INLINE void Reserve(UInt Capacity)
        {
            if (Capacity > mCapacity)
            {
                Reallocate(Capacity);
            }
        }

        /// \brief Reduces the capacity to the current size, keeping the buffer when the sequence is empty.
        ZY_INLINE void Shrink()
        {
            if (mSize < mCapacity && mSize != 0)
            {
                Reallocate(mSize);
            }
        }

        /// \brief Replaces the contents with a copy of \p Other.
        ///
        /// \param Other The sequence to copy from.
        /// \return This sequence.
        ZY_INLINE Ref<Sequence> operator=(ConstRef<Sequence> Other)
        {
            if (this != AddressOf(Other))
            {
                Clear();

                Append(Other);
            }

            return (* this);
        }

        /// \brief Replaces the contents by taking ownership of \p Other's storage.
        ///
        /// \param Other The sequence to move from. Left empty after the operation.
        /// \return This sequence.
        ZY_INLINE Ref<Sequence> operator=(AnyRef<Sequence> Other)
        {
            if (this != AddressOf(Other))
            {
                Clear();

                if (mData)
                {
                    Free(mData);
                }

                mData     = Exchange(Other.mData,     nullptr);
                mSize     = Exchange(Other.mSize,     0u);
                mCapacity = Exchange(Other.mCapacity, 0u);
            }

            return (* this);
        }

        /// \brief Gets the element at the specified index.
        ///
        /// \param Index The zero-based index of the element to access.
        /// \return The reference to the requested element.
        ZY_INLINE Ref<Type> operator[](UInt Index)
        {
            ZY_ASSERT(Index < mSize, "Sequence index is out of bounds");

            return mData[Index];
        }

        /// \brief Gets the element at the specified index.
        ///
        /// \param Index The zero-based index of the element to access.
        /// \return The read-only reference to the requested element.
        ZY_INLINE ConstRef<Type> operator[](UInt Index) const
        {
            ZY_ASSERT(Index < mSize, "Sequence index is out of bounds");

            return mData[Index];
        }

    private:

        /// \brief Reallocates the heap buffer to hold at least \p Capacity elements, moving all existing elements.
        ///
        /// \param Capacity The new minimum number of elements the buffer must accommodate.
        ZY_COLD void Reallocate(UInt Capacity)
        {
            const UInt      Size = mSize;
            const Ptr<Type> Data = Allocate<Type>(Capacity);

            if constexpr (IsTriviallyCopyable<Type>)
            {
                Copy(Data, Size, mData);
            }
            else
            {
                for (UInt Index = 0; Index < Size; ++Index)
                {
                    Relocate(Data[Index], Move(mData[Index]));
                }
            }

            if (mData)
            {
                Free(mData);
            }

            mData     = Data;
            mCapacity = Capacity;
        }

        /// \brief Grows the buffer when it cannot hold the given number of elements, at least doubling it.
        ///
        /// \param Required The number of elements the buffer has to hold.
        ZY_INLINE void Grow(UInt Required)
        {
            if (Required > mCapacity)
            {
                Enlarge(Required);
            }
        }

        /// \brief Moves the elements to a buffer at least twice as large.
        ///
        /// \param Required The number of elements the buffer has to hold, above its capacity.
        ZY_COLD void Enlarge(UInt Required)
        {
            Reallocate(mCapacity > 0 ? Max<UInt>(mCapacity * 2, Required) : Max<UInt>(16, Required));
        }

        /// \brief Opens uninitialized room in the middle of the sequence, counted as held already.
        ///
        /// \param Index The zero-based index the room starts at.
        /// \param Size  The number of elements to make room for, above zero.
        /// \return The first slot of the room.
        ZY_INLINE Ptr<Type> Open(UInt Index, UInt Size)
        {
            Grow(mSize + Size);

            const Ptr<Type> Room  = mData + Index;
            const UInt      Count = mSize - Index;

            if constexpr (IsTriviallyCopyable<Type>)
            {
                Copy(Room + Size, Count, Room);
            }
            else
            {
                for (UInt Offset = Count; Offset > 0; --Offset)
                {
                    Relocate<Type>(Room[Offset - 1 + Size], Move(Room[Offset - 1]));
                }
            }
            mSize += Size;
            return Room;
        }

    private:

        // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
        // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

        Ptr<Type> mData;
        UInt32    mSize;
        UInt32    mCapacity;
    };

    /// \brief Represents a contiguous sequence of \p Type elements stored inline, with a fixed capacity of \p Count.
    template<typename Type, UInt Count>
        requires (Count > 0)
    class Sequence<Type, Count> final
    {
    public:

        /// \brief The type of elements stored in the container.
        using Element = Type;

    public:

        /// \brief Constructs an empty sequence.
        ZY_INLINE constexpr Sequence()
            : mSize { 0 }
        {
        }

        /// \brief Constructs a sequence as a copy of \p Other, duplicating all elements.
        ///
        /// \param Other The sequence to copy from.
        ZY_INLINE constexpr Sequence(ConstRef<Sequence> Other)
            : mSize { 0 }
        {
            Append(Other);
        }

        /// \brief Constructs a sequence by moving all elements from \p Other.
        ///
        /// \param Other The sequence to move from. Left empty after the operation.
        ZY_INLINE constexpr Sequence(AnyRef<Sequence> Other)
            : mSize { Exchange(Other.mSize, 0u) }
        {
            mStorage.Relocate(Other.mStorage, 0, 0, mSize);
        }

        /// \brief Constructs a sequence by copying all elements from \p Collection.
        ///
        /// \param Collection The collection of elements to copy into the sequence.
        template<typename Container>
        ZY_INLINE constexpr Sequence(ConstRef<Container> Collection)
            requires IsContiguousOf<Container, Type>
            : mSize { 0 }
        {
            Append(Collection);
        }

        /// \brief Destroys all elements in place.
        ZY_INLINE constexpr ~Sequence()
        {
            if !consteval
            {
                Clear();
            }
        }

        /// \brief Gets a pointer to the contiguous element storage.
        ///
        /// \return The pointer to the first element slot.
        ZY_INLINE constexpr Ptr<Type> GetData()
        {
            return mStorage.GetData();
        }

        /// \brief Gets a read-only pointer to the contiguous element storage.
        ///
        /// \return The pointer to the first element slot.
        ZY_INLINE constexpr ConstPtr<Type> GetData() const
        {
            return mStorage.GetData();
        }

        /// \brief Gets the number of elements currently stored in the sequence.
        ///
        /// \return The element count.
        ZY_INLINE constexpr UInt GetSize() const
        {
            return mSize;
        }

        /// \brief Gets the maximum number of elements the sequence can hold.
        ///
        /// \return The fixed capacity \p Count.
        ZY_INLINE constexpr UInt GetCapacity() const
        {
            return Count;
        }

        /// \brief Checks whether the sequence contains no elements.
        ///
        /// \return `true` if the sequence is empty, otherwise `false`.
        ZY_INLINE constexpr Bool IsEmpty() const
        {
            return mSize == 0;
        }

        /// \brief Checks whether the sequence has reached its fixed capacity.
        ///
        /// \return `true` if no more elements can be appended, otherwise `false`.
        ZY_INLINE constexpr Bool IsFull() const
        {
            return mSize == Count;
        }

        /// \brief Gets the first element in the sequence.
        ///
        /// \return The reference to the first element.
        ZY_INLINE constexpr Ref<Type> GetFront()
        {
            ZY_ASSERT(mSize > 0, "Sequence is empty");

            return mStorage.GetValue(0);
        }

        /// \brief Gets the first element in the sequence.
        ///
        /// \return The read-only reference to the first element.
        ZY_INLINE constexpr ConstRef<Type> GetFront() const
        {
            ZY_ASSERT(mSize > 0, "Sequence is empty");

            return mStorage.GetValue(0);
        }

        /// \brief Gets the last element in the sequence.
        ///
        /// \return The reference to the last element.
        ZY_INLINE constexpr Ref<Type> GetBack()
        {
            ZY_ASSERT(mSize > 0, "Sequence is empty");

            return mStorage.GetValue(mSize - 1);
        }

        /// \brief Gets the last element in the sequence.
        ///
        /// \return The read-only reference to the last element.
        ZY_INLINE constexpr ConstRef<Type> GetBack() const
        {
            ZY_ASSERT(mSize > 0, "Sequence is empty");

            return mStorage.GetValue(mSize - 1);
        }

        /// \brief Constructs a new element at the end of the sequence.
        ///
        /// \param Parameters The arguments to forward to the element's constructor.
        /// \return The reference to the newly appended element.
        template<typename... Arguments>
        ZY_INLINE constexpr Ref<Type> Append(AnyRef<Arguments>... Parameters)
        {
            ZY_ASSERT(mSize < Count, "Sequence capacity is full");

            return mStorage.Construct(mSize++, Forward<Arguments>(Parameters)...);
        }

        /// \brief Appends multiple elements from a contiguous container to the end of the sequence.
        ///
        /// \param Elements The container of elements to append.
        template<typename Container>
        ZY_INLINE constexpr void Append(AnyRef<Container> Elements)
            requires IsContiguousOf<Container, Type>
        {
            const UInt Size = Elements.GetSize();

            ZY_ASSERT(mSize + Size <= Count, "Sequence capacity is full");

            mStorage.Copy(mSize, Elements.GetData(), Size);
            mSize += Size;
        }

        /// \brief Inserts a new element at the specified index, shifting subsequent elements right.
        ///
        /// \param Index      The zero-based index where the element should be inserted.
        /// \param Parameters The arguments to forward to the element's constructor.
        template<typename... Arguments>
        ZY_INLINE constexpr void Insert(UInt Index, AnyRef<Arguments>... Parameters)
        {
            ZY_ASSERT(Index <= mSize && mSize < Count, "Insertion index is out of bounds or capacity is full");

            mStorage.Shift(Index, Index + 1, mSize - Index);
            mStorage.Construct(Index, Forward<Arguments>(Parameters)...);
            ++mSize;
        }

        /// \brief Inserts multiple elements at the specified index, shifting subsequent elements right.
        ///
        /// \param Index    The zero-based index where elements should be inserted.
        /// \param Elements The container of elements to insert.
        template<typename Container>
        ZY_INLINE constexpr void Insert(UInt Index, AnyRef<Container> Elements)
            requires IsContiguousOf<Container, Type>
        {
            const UInt Size = Elements.GetSize();

            ZY_ASSERT(Index <= mSize && mSize + Size <= Count, "Insertion index is out of bounds or capacity is full");

            if (Size == 0)
            {
                return;
            }

            mStorage.Shift(Index, Index + Size, mSize - Index);
            mStorage.Copy(Index, Elements.GetData(), Size);
            mSize += Size;
        }

        /// \brief Removes the element at the given index, shifting subsequent elements left.
        ///
        /// \param Index The zero-based index of the element to remove.
        ZY_INLINE constexpr void Remove(UInt Index)
        {
            Remove(Index, 1);
        }

        /// \brief Removes a range of elements starting at the given index, shifting subsequent elements left.
        ///
        /// \param Index  The zero-based index of the first element to remove.
        /// \param Length The number of elements to remove.
        ZY_INLINE constexpr void Remove(UInt Index, UInt Length)
        {
            ZY_ASSERT(Index < mSize, "Sequence index is out of bounds");

            Length = Min(Length, mSize - Index);

            mStorage.Swap(Index + Length, Index, mSize - Index - Length);
            mStorage.Destruct(mSize - Length, Length);

            mSize -= Length;
        }

        /// \brief Removes the first element for which \p Predicate returns `true`, shifting subsequent elements left.
        ///
        /// \param Predicate The unary predicate used to identify the element to remove.
        /// \return `true` if an element was found and removed, otherwise `false`.
        template<typename Callable>
        ZY_INLINE constexpr Bool RemoveIf(AnyRef<Callable> Predicate)
        {
            for (UInt Index = 0; Index < mSize; ++Index)
            {
                if (Predicate(mStorage[Index]))
                {
                    Remove(Index);
                    return true;
                }
            }
            return false;
        }

        /// \brief Removes every element for which \p Predicate returns `true`, shifting the survivors left.
        ///
        /// \param Predicate The unary predicate used to identify the elements to remove.
        /// \return The number of elements removed.
        template<typename Callable>
        ZY_INLINE constexpr UInt RemoveSomeIf(AnyRef<Callable> Predicate)
        {
            UInt Kept = 0;

            for (UInt Index = 0; Index < mSize; ++Index)
            {
                if (!Predicate(mStorage[Index]))
                {
                    if (Kept != Index)
                    {
                        mStorage[Kept] = Move(mStorage[Index]);
                    }
                    ++Kept;
                }
            }

            const UInt Removed = mSize - Kept;

            if (Removed)
            {
                Remove(Kept, Removed);
            }
            return Removed;
        }

        /// \brief Removes the first element equal to the given one, shifting subsequent elements left.
        ///
        /// \param Element The element to remove, compared with `==`.
        /// \return `true` if an element was found and removed, otherwise `false`.
        template<typename Value = Type>
        ZY_INLINE constexpr Bool Erase(ConstRef<Value> Element)
        {
            return RemoveIf([& Element](ConstRef<Type> Other)
            {
                return Other == Element;
            });
        }

        /// \brief Removes every element equal to the given one, keeping the order of the survivors.
        ///
        /// \param Element The element to remove, compared with `==`.
        /// \return The number of elements removed.
        template<typename Value = Type>
        ZY_INLINE constexpr UInt EraseAll(ConstRef<Value> Element)
        {
            return RemoveSomeIf([& Element](ConstRef<Type> Other)
            {
                return Other == Element;
            });
        }

        /// \brief Removes the element at the given index by swapping it with the last element.
        ///
        /// \param Index The zero-based index of the element to remove.
        ZY_INLINE constexpr void RemoveFast(UInt Index)
        {
            ZY_ASSERT(Index < mSize, "Sequence index is out of bounds");

            if (Index + 1 < mSize)
            {
                mStorage.Swap(mSize - 1, Index);
            }
            mStorage.Destruct(--mSize);
        }

        /// \brief Removes the first element for which \p Predicate returns `true` by swapping it with the last element.
        ///
        /// \param Predicate The unary predicate used to identify the element to remove.
        /// \return `true` if an element was found and removed, otherwise `false`.
        template<typename Callable>
        ZY_INLINE constexpr Bool RemoveFastIf(AnyRef<Callable> Predicate)
        {
            for (UInt Index = 0; Index < mSize; ++Index)
            {
                if (Predicate(mStorage[Index]))
                {
                    RemoveFast(Index);
                    return true;
                }
            }
            return false;
        }

        /// \brief Removes all elements for which \p Predicate returns `true` by swapping with the last element.
        ///
        /// \param Predicate The unary predicate used to identify elements to remove.
        /// \return The number of elements removed.
        template<typename Callable>
        ZY_INLINE constexpr UInt RemoveFastSomeIf(AnyRef<Callable> Predicate)
        {
            UInt Result = 0;

            for (UInt Index = 0, Limit = mSize; Index < Limit; )
            {
                if (Predicate(mStorage[Index]))
                {
                    RemoveFast(Index);

                    --Limit;
                    ++Result;
                }
                else
                {
                    ++Index;
                }
            }
            return Result;
        }

        /// \brief Removes the last element from the sequence.
        ZY_INLINE constexpr void RemoveLast()
        {
            ZY_ASSERT(mSize > 0, "Cannot remove from an empty sequence");

            mStorage.Destruct(--mSize);
        }

        /// \brief Finds the first occurrence of the specified element.
        ///
        /// \param Element The element to search for.
        /// \return The index of the first occurrence, or -1 if not found.
        ZY_INLINE constexpr SInt Find(ConstRef<Type> Element) const
        {
            const ConstPtr<Type> Found = ZyBase::Find(GetData(), GetSize(), Element);
            return Found ? Found - GetData() : -1;
        }

        /// \brief Finds the first element matching the specified predicate.
        ///
        /// \param Predicate The unary predicate used to identify the element.
        /// \return The index of the first matching element, or -1 if not found.
        template<typename Callable>
        ZY_INLINE constexpr SInt Find(AnyRef<Callable> Predicate) const
            requires IsInvocable<Callable, ConstRef<Type>>
        {
            for (UInt Index = 0; Index < mSize; ++Index)
            {
                if (Predicate(mStorage[Index]))
                {
                    return Index;
                }
            }
            return -1;
        }

        /// \brief Finds the last element matching the specified predicate, searching back from \p Before.
        ///
        /// \param Predicate The unary predicate used to identify the element.
        /// \param Before    The index below which the search starts, clamped to the size, so the default searches all.
        /// \return The index of the last matching element below \p Before, or -1 if not found.
        template<typename Callable>
        ZY_INLINE constexpr SInt FindLast(AnyRef<Callable> Predicate, UInt Before = kMaximum<UInt>) const
            requires IsInvocable<Callable, ConstRef<Type>>
        {
            for (UInt Index = Min(Before, GetSize()); Index > 0; --Index)
            {
                if (Predicate(mStorage[Index - 1]))
                {
                    return Index - 1;
                }
            }
            return -1;
        }

        /// \brief Checks whether the sequence contains the specified element.
        ///
        /// \param Element The element to search for.
        /// \return `true` if the element is found, otherwise `false`.
        ZY_INLINE constexpr Bool Contains(ConstRef<Type> Element) const
        {
            return Find(Element) != -1;
        }

        /// \brief Checks whether the sequence contains an element matching the specified predicate.
        ///
        /// \param Predicate The unary predicate used to identify the element.
        /// \return `true` if a matching element is found, otherwise `false`.
        template<typename Callable>
        ZY_INLINE constexpr Bool Contains(AnyRef<Callable> Predicate) const
            requires IsInvocable<Callable, ConstRef<Type>>
        {
            return Find(Predicate) != -1;
        }

        /// \brief Orders the elements in place by ascending value.
        ZY_INLINE constexpr void Sort()
        {
            ZyBase::Sort(GetData(), GetSize());
        }

        /// \brief Orders the elements in place by a comparison of your own.
        ///
        /// \param Comparator The binary predicate returning `true` when its first argument sorts first.
        template<typename Callable>
        ZY_INLINE constexpr void Sort(AnyRef<Callable> Comparator)
        {
            ZyBase::Sort(GetData(), GetSize(), Forward<Callable>(Comparator));
        }

        /// \brief Destroys all elements without affecting the fixed-size storage.
        ZY_INLINE constexpr void Clear()
        {
            mStorage.Destruct(0, mSize);
            mSize = 0;
        }

        /// \brief Increases the size of the sequence by constructing \p Size new elements.
        ///
        /// \param Size The number of elements to construct.
        ZY_INLINE constexpr void Advance(UInt Size)
        {
            ZY_ASSERT(mSize + Size <= Count, "Sequence capacity is full");

            if consteval
            {
                for (UInt Index = 0; Index < Size; ++Index)
                {
                    mStorage.Construct(Index + mSize);
                }
            }
            else
            {
                if constexpr (IsTriviallyConstructible<Type>)
                {
                    Zero(mStorage.GetAddress(mSize), Size);
                }
                else
                {
                    for (UInt Index = 0; Index < Size; ++Index)
                    {
                        mStorage.Construct(mSize + Index);
                    }
                }
            }

            mSize += Size;
        }

        /// \brief Fills \p Size elements with \p Element, advancing the size accordingly.
        ///
        /// \param Element The value to assign to each new slot.
        /// \param Size    The number of elements to fill.
        ZY_INLINE constexpr void Fill(ConstRef<Type> Element, UInt Size)
        {
            ZY_ASSERT(mSize + Size <= Count, "Sequence capacity is full");

            if consteval
            {
                for (UInt Index = 0; Index < Size; ++Index)
                {
                    mStorage.Construct(Index + mSize, Element);
                }
            }
            else
            {
                if constexpr (IsTriviallyCopyable<Type>)
                {
                    ::Fill(mStorage.GetAddress(mSize), Size, Element);
                }
                else
                {
                    for (UInt Index = 0; Index < Size; ++Index)
                    {
                        mStorage.Construct(mSize + Index, Element);
                    }
                }
            }
            mSize += Size;
        }

        /// \brief Destroys every element, then constructs \p Size new ones within the fixed-size storage.
        ///
        /// \param Size The number of elements to hold afterwards, which must fit the fixed capacity.
        ZY_INLINE constexpr void Resize(UInt Size)
        {
            Clear();
            Advance(Size);
        }

        /// \brief Constructs new elements at the end until the sequence holds at least \p Size, keeping the contents.
        ///
        /// \param Size The number of elements to hold at least afterwards, which must fit the fixed capacity.
        ZY_INLINE constexpr void Expand(UInt Size)
        {
            if (Size > mSize)
            {
                Advance(Size - mSize);
            }
        }

        /// \brief Replaces the contents with a copy of \p Other.
        ///
        /// \param Other The sequence to copy from.
        /// \return This sequence.
        ZY_INLINE constexpr Ref<Sequence> operator=(ConstRef<Sequence> Other)
        {
            if (this != AddressOf(Other))
            {
                Clear();

                Append(Other);
            }
            return (* this);
        }

        /// \brief Replaces the contents by moving all elements from \p Other.
        ///
        /// \param Other The sequence to move from. Left empty after the operation.
        /// \return This sequence.
        ZY_INLINE constexpr Ref<Sequence> operator=(AnyRef<Sequence> Other)
        {
            if (this != AddressOf(Other))
            {
                Clear();

                mStorage.Relocate(Other.mStorage, 0, 0, Other.mSize);

                mSize = Exchange(Other.mSize, 0u);
            }
            return (* this);
        }

        /// \brief Gets the element at the specified index.
        ///
        /// \param Index The zero-based index of the element to access.
        /// \return The reference to the requested element.
        ZY_INLINE constexpr Ref<Type> operator[](UInt Index)
        {
            ZY_ASSERT(Index < mSize, "Sequence index is out of bounds");

            return mStorage[Index];
        }

        /// \brief Gets the element at the specified index.
        ///
        /// \param Index The zero-based index of the element to access.
        /// \return The read-only reference to the requested element.
        ZY_INLINE constexpr ConstRef<Type> operator[](UInt Index) const
        {
            ZY_ASSERT(Index < mSize, "Sequence index is out of bounds");

            return mStorage[Index];
        }

    private:

        // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
        // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

        Integer<Count>       mSize;
        Storage<Type, Count> mStorage;
    };
}