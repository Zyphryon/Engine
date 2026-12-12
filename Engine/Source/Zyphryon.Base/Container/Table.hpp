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
#include "Zyphryon.Base/Bit.hpp"
#include "Zyphryon.Base/Hash.hpp"

// -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
// [   CODE   ]
// -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

inline namespace ZyBase
{
    /// \brief Represents a Robin Hood hash map with backward-shift deletion and dense value storage.
    template<typename Key, typename Value>
    class Table final
    {
    public:

        /// \brief Represents a key-value pair stored in the dense value array.
        struct Pair
        {
            /// The key the pair is found by.
            Key                 First;

            /// The value stored under the key.
            ZY_COMPRESSED Value Second;
        };

    public:

        /// \brief Constructs an empty hash table with no allocated storage.
        ZY_INLINE Table()
            : mControl   { nullptr },
              mIndices   { nullptr },
              mEntries   { nullptr },
              mSize      { 0u },
              mMask      { 0u },
              mThreshold { 0u }
        {
        }

        /// \brief Constructs a hash table with initial data.
        ///
        /// \param List The key-value pairs to populate the table with.
        ZY_INLINE Table(ConstSpan<Pair> List)
            : Table { }
        {
            Reserve(List.GetSize());

            for (ConstRef<Pair> Entry : List)
            {
                Assign(Entry.First, Entry.Second);
            }
        }

        /// \brief Constructs a hash table by copying all key-value pairs from another table.
        ///
        /// \param Other The table to copy from.
        ZY_INLINE Table(ConstRef<Table> Other)
            : Table { }
        {
            Reserve(Other.mSize);

            for (UInt32 Index = 0u; Index < Other.mSize; ++Index)
            {
                Construct<Pair>(AddressOf(mEntries[Index]), Other.mEntries[Index]);
            }

            Reindex(Other.mSize);
        }

        /// \brief Constructs a hash table by transferring ownership from another table.
        ///
        /// \param Other The table to move from. Left empty after the operation.
        ZY_INLINE Table(AnyRef<Table> Other)
            : mControl   { Exchange(Other.mControl,   nullptr) },
              mIndices   { Exchange(Other.mIndices,   nullptr) },
              mEntries   { Exchange(Other.mEntries,   nullptr) },
              mSize      { Exchange(Other.mSize,      0u) },
              mMask      { Exchange(Other.mMask,      0u) },
              mThreshold { Exchange(Other.mThreshold, 0u) }
        {
        }

        /// \brief Destroys the hash table, releasing all stored key-value pairs and allocated memory.
        ZY_INLINE ~Table()
        {
            Free();
        }

        /// \brief Gets a pointer to the dense array of key-value pairs.
        ///
        /// \return A pointer to the internal storage array containing all pairs.
        ZY_INLINE Ptr<Pair> GetData()
        {
            return mEntries;
        }

        /// \brief Gets a read-only pointer to the dense array of key-value pairs.
        ///
        /// \return A const pointer to the internal storage array containing all pairs.
        ZY_INLINE ConstPtr<Pair> GetData() const
        {
            return mEntries;
        }

        /// \brief Gets the number of key-value pairs currently stored in the table.
        ///
        /// \return The count of elements in the table.
        ZY_INLINE UInt GetSize() const
        {
            return mSize;
        }

        /// \brief Gets the number of slots the table has allocated.
        ///
        /// \return The slot count, which the table fills to seven eighths before it grows.
        ZY_INLINE UInt GetCapacity() const
        {
            return mControl ? (mMask + 1u) : 0u;
        }

        /// \brief Checks whether the table contains any key-value pairs.
        ///
        /// \return `true` if the table is empty, `false` otherwise.
        ZY_INLINE Bool IsEmpty() const
        {
            return mSize == 0u;
        }

        /// \brief Reserves storage to accommodate at least the specified number of elements.
        ///
        /// \param Count The minimum number of elements to allocate space for.
        ZY_INLINE void Reserve(UInt Count)
        {
            if (const UInt Required = (Count * 8u + 6u) / 7u; Required > (mMask + 1u))
            {
                Rehash(CeilBit(Required));
            }
        }

        /// \brief Rebuilds the hash index for pairs written directly into the dense array.
        ///
        /// \param Count The number of pairs present in the dense array.
        ZY_INLINE void Reindex(UInt Count)
        {
            ZY_ASSERT(mSize == 0u, "Reindex requires an empty index");
            ZY_ASSERT(Count <= GetCapacity(), "Bulk load exceeds reserved capacity");

            mSize = static_cast<UInt32>(Count);

            for (UInt32 Index = 0u; Index < mSize; ++Index)
            {
                const UInt64 Digest = Hash(mEntries[Index].First);
                Insert(Compute(Digest), Index, Digest & mMask);
            }
        }

        /// \brief Removes all key-value pairs from the table without releasing allocated memory.
        ZY_INLINE void Clear()
        {
            if (mSize == 0u)
            {
                return;
            }

            Destroy();
            Fill(mControl, (mMask + 1u), 0u);
            mSize = 0u;
        }

        /// \brief Inserts or updates a key-value pair in the table.
        ///
        /// \param Needle The key to insert or update.
        /// \param Data   The value to associate with the key.
        /// \return `true` if a new key was inserted, `false` if an existing key was updated.
        template<typename KeyType = Key, typename ValueType>
        ZY_INLINE Bool Assign(AnyRef<KeyType> Needle, AnyRef<ValueType> Data)
        {
            UInt32 Metadata;
            UInt32 Slot;

            if (const UInt32 Match = Prepare(Needle, Metadata, Slot); Match != kInvalid)
            {
                mEntries[mIndices[Match]].Second = Forward<ValueType>(Data);
                return false;
            }

            Construct<Pair>(AddressOf(mEntries[mSize]), Forward<KeyType>(Needle), Forward<ValueType>(Data));
            Insert(Metadata, mSize++, Slot);
            return true;
        }

        /// \brief Removes a key-value pair from the table.
        ///
        /// \param Needle The key to remove from the table.
        /// \return `true` if the key was found and removed, `false` otherwise.
        template<typename KeyType = Key>
        ZY_INLINE Bool Erase(AnyRef<KeyType> Needle)
        {
            return EraseIf(Needle, [](ConstRef<Value>) { return true; });
        }

        /// \brief Removes a key-value pair from the table if the key still maps to the given value.
        ///
        /// \param Needle   The key to remove from the table.
        /// \param Expected The value the key must map to for the entry to be removed.
        /// \return `true` if the key was found mapping to the value and removed, `false` otherwise.
        template<typename KeyType = Key>
        ZY_INLINE Bool Erase(AnyRef<KeyType> Needle, ConstRef<Value> Expected)
        {
            return EraseIf(Needle, [& Expected](ConstRef<Value> Current)
            {
                return Current == Expected;
            });
        }

        /// \brief Removes a key-value pair from the table if it exists and satisfies the given predicate.
        ///
        /// \param Needle    The key to search for in the table.
        /// \param Predicate The callable invoked with the matching value, which removes the entry by returning `true`.
        /// \return `true` if the key was found and the predicate caused its removal, `false` otherwise.
        template<typename KeyType = Key, typename Callable>
        ZY_INLINE Bool EraseIf(AnyRef<KeyType> Needle, AnyRef<Callable> Predicate)
        {
            const UInt32 Match = Search(Needle);

            if (Match == kInvalid || !Predicate(mEntries[mIndices[Match]].Second))
            {
                return false;
            }
            Remove(mIndices[Match], Match);
            return true;
        }

        /// \brief Removes all entries satisfying the given predicate.
        ///
        /// \param Predicate The callable invoked with each key-value pair, which removes the entry by returning `true`.
        template<typename Callable>
        ZY_INLINE void EraseIf(AnyRef<Callable> Predicate)
        {
            for (SInt Index = static_cast<SInt>(mSize) - 1; Index >= 0; --Index)
            {
                if (Predicate(mEntries[Index].First, mEntries[Index].Second))
                {
                    const UInt32 Entry = static_cast<UInt32>(Index);
                    Remove(Entry, SlotOf(Entry));
                }
            }
        }

        /// \brief Extracts a key-value pair from the table, removing it if found.
        ///
        /// \param Needle The key to search for and remove from the table.
        /// \param Output Receives the value the key mapped to, left untouched when it is absent.
        /// \return `true` if the key was found and removed, `false` otherwise.
        template<typename KeyType = Key>
        ZY_INLINE Bool Extract(AnyRef<KeyType> Needle, Ref<Value> Output)
        {
            if (const UInt32 Match = Search(Needle); Match != kInvalid)
            {
                Output = Move(mEntries[mIndices[Match]].Second);
                Remove(mIndices[Match], Match);
                return true;
            }
            return false;
        }

        /// \brief Searches for a value associated with the given key.
        ///
        /// \param Needle The key to search for in the table.
        /// \return A pointer to the value if found, `nullptr` otherwise.
        template<typename KeyType>
        ZY_INLINE Ptr<Value> Find(AnyRef<KeyType> Needle)
        {
            const UInt32 Index = Locate(Needle);
            return Index == kInvalid ? nullptr : AddressOf(mEntries[Index].Second);
        }

        /// \brief Searches for a value associated with the given key.
        ///
        /// \param Needle The key to search for in the table.
        /// \return A const pointer to the value if found, `nullptr` otherwise.
        template<typename KeyType>
        ZY_INLINE ConstPtr<Value> Find(AnyRef<KeyType> Needle) const
        {
            const UInt32 Index = Locate(Needle);
            return Index == kInvalid ? nullptr : AddressOf(mEntries[Index].Second);
        }

        /// \brief Searches for the place of the pair holding the given key in the dense array.
        ///
        /// \param Needle The key to search for in the table.
        /// \return The index of the pair, which holds until a pair is erased, or `~0u` if the key is absent.
        template<typename KeyType>
        ZY_INLINE UInt32 Locate(AnyRef<KeyType> Needle) const
        {
            const UInt32 Match = Search(Needle);
            return Match != kInvalid ? mIndices[Match] : kInvalid;
        }

        /// \brief Returns a copy of the value or a default value for an absent key.
        ///
        /// \param Needle The key to search for in the table.
        /// \return The matching value or a default-constructed value.
        template<typename KeyType>
        ZY_INLINE Value FindOrDefault(AnyRef<KeyType> Needle) const
        {
            const ConstPtr<Value> Found = Find(Needle);
            return Found ? (* Found) : Value { };
        }

        /// \brief Finds the value for a key, or inserts a default-constructed value if the key is absent.
        ///
        /// \param Needle The key to search for or insert.
        /// \return A reference to the value associated with the key.
        template<typename KeyType = Key>
        ZY_INLINE Ref<Value> FindOrInsert(AnyRef<KeyType> Needle)
        {
            UInt32 Metadata;
            UInt32 Slot;

            if (const UInt32 Match = Prepare(Needle, Metadata, Slot); Match != kInvalid)
            {
                return mEntries[mIndices[Match]].Second;
            }

            Ref<Pair> Added = Construct<Pair>(AddressOf(mEntries[mSize]), Forward<KeyType>(Needle), Value { });
            Insert(Metadata, mSize++, Slot);
            return Added.Second;
        }

        /// \brief Checks whether the table contains the specified key.
        ///
        /// \param Needle The key to search for in the table.
        /// \return `true` if the key exists in the table, `false` otherwise.
        template<typename KeyType = Key>
        ZY_INLINE Bool Contains(AnyRef<KeyType> Needle) const
        {
            return Search(Needle) != kInvalid;
        }

        /// \brief Replaces the contents by copying all key-value pairs from \p Other.
        ///
        /// \param Other The table to copy from.
        /// \return A reference to this table.
        ZY_INLINE Ref<Table> operator=(ConstRef<Table> Other)
        {
            if (this != AddressOf(Other))
            {
                (* this) = Table(Other);
            }
            return (* this);
        }

        /// \brief Replaces the contents by taking ownership of \p Other's storage.
        ///
        /// \param Other The table to move from. Left empty after the operation.
        /// \return A reference to this table.
        ZY_INLINE Ref<Table> operator=(AnyRef<Table> Other)
        {
            if (this != AddressOf(Other))
            {
                Free();

                mControl   = Exchange(Other.mControl,   nullptr);
                mIndices   = Exchange(Other.mIndices,   nullptr);
                mEntries   = Exchange(Other.mEntries,   nullptr);
                mSize      = Exchange(Other.mSize,      0u);
                mMask      = Exchange(Other.mMask,      0u);
                mThreshold = Exchange(Other.mThreshold, 0u);
            }
            return (* this);
        }

        /// \brief Visits every pair in the table, in storage order.
        ///
        /// \param Callback The callback invoked with each key and a reference to its value.
        template<typename Callable>
        ZY_INLINE void ForEach(AnyRef<Callable> Callback)
        {
            for (UInt Index = 0; Index < mSize; ++Index)
            {
                Callback(mEntries[Index].First, mEntries[Index].Second);
            }
        }

        /// \brief Visits every pair in the table, in storage order.
        ///
        /// \param Callback The callback invoked with each key and its value.
        template<typename Callable>
        ZY_INLINE void ForEach(AnyRef<Callable> Callback) const
        {
            for (UInt Index = 0; Index < mSize; ++Index)
            {
                Callback(mEntries[Index].First, mEntries[Index].Second);
            }
        }

    private:

        /// \brief The slot index Probe returns when the key is absent.
        static constexpr UInt32 kInvalid   = ~0u;

        /// \brief The distance one probe step adds to a slot's metadata word.
        static constexpr UInt32 kIncrement = 1u << 8u;

        /// \brief Allocates storage for the hash table with the given capacity.
        ///
        /// \param Capacity The number of slots to allocate (must be a power of two).
        ZY_INLINE void Allocate(UInt Capacity)
        {
            const UInt Offset = Align<UInt>(2u * Capacity * sizeof(UInt32), alignof(Pair));
            const UInt Size   = Offset + Capacity * sizeof(Pair);

            Ptr<Byte> Memory;

            if constexpr (alignof(Pair) > __STDCPP_DEFAULT_NEW_ALIGNMENT__)
            {
                Memory = ZyBase::Allocate(Size, alignof(Pair));
            }
            else
            {
                Memory = ZyBase::Allocate(Size);
            }

            mControl   = reinterpret_cast<Ptr<UInt32>>(Memory);
            mIndices   = reinterpret_cast<Ptr<UInt32>>(Memory + Capacity * sizeof(UInt32));
            mEntries   = reinterpret_cast<Ptr<Pair>>(Memory + Offset);
            mMask      = Capacity - 1u;
            mThreshold = Capacity - Capacity / 8u;

            Fill(mControl, Capacity, 0u);
        }

        /// \brief Destroys the live pairs without touching the index.
        ZY_INLINE void Destroy()
        {
            if constexpr (!IsTriviallyDestructible<Pair>)
            {
                for (UInt32 Index = 0; Index < mSize; ++Index)
                {
                    Destruct(mEntries[Index]);
                }
            }
        }

        /// \brief Releases the pairs and their index before destruction or replacement.
        ZY_INLINE void Free()
        {
            if (mControl)
            {
                Destroy();
                Release(mControl);
            }
        }

        /// \brief Releases a block \ref Allocate handed out, on the boundary it was allocated on.
        ///
        /// \param Memory The block to release, which opens with the control words.
        ZY_INLINE static void Release(Ptr<UInt32> Memory)
        {
            if constexpr (alignof(Pair) > __STDCPP_DEFAULT_NEW_ALIGNMENT__)
            {
                ZyBase::Free(Memory, alignof(Pair));
            }
            else
            {
                ZyBase::Free(Memory);
            }
        }

        /// \brief Computes the initial dist-and-fingerprint word for a given hash.
        ///
        /// \param Digest The full 64-bit hash value.
        /// \return A 32-bit value with distance=1 in the upper bits and hash fingerprint in the lower 8 bits.
        ZY_INLINE static UInt32 Compute(UInt64 Digest)
        {
            return kIncrement | (static_cast<UInt32>(Digest >> 32u) & 0xFFu);
        }

        /// \brief Probes the slot array for an entry matching the given key.
        ///
        /// \param Needle   The key to search for.
        /// \param Metadata Receives the metadata value at the probe stopping position.
        /// \param Slot     Receives the slot index at the probe stopping position.
        /// \return The slot index of the matching entry, or `kInvalid` if the key is absent.
        template<typename KeyType>
        ZY_INLINE UInt32 Probe(AnyRef<KeyType> Needle, Ref<UInt32> Metadata, Ref<UInt32> Slot) const
        {
            const UInt64 Digest = Hash(Needle);
            Metadata = Compute(Digest);
            Slot     = Digest & mMask;

            while (Metadata <= mControl[Slot])
            {
                if (Metadata == mControl[Slot] && mEntries[mIndices[Slot]].First == Needle)
                {
                    return Slot;
                }

                Metadata += kIncrement;
                Slot      = (Slot + 1u) & mMask;
            }
            return kInvalid;
        }

        /// \brief Inserts a slot entry using Robin Hood hashing, displacing lower-priority entries as needed.
        ///
        /// \param Metadata The initial dist-and-fingerprint word for the entry.
        /// \param Entry    The index in the dense entry array.
        /// \param Slot     The starting slot index derived from the hash.
        ZY_INLINE void Insert(UInt32 Metadata, UInt32 Entry, UInt32 Slot)
        {
            while (mControl[Slot] != 0u)
            {
                if (Metadata > mControl[Slot])
                {
                    Swap(Metadata, mControl[Slot]);
                    Swap(Entry,    mIndices[Slot]);
                }
                Slot     = (Slot + 1u) & mMask;
                Metadata += kIncrement;
            }
            mControl[Slot] = Metadata;
            mIndices[Slot] = Entry;
        }

        /// \brief Finds a key before growing the table for a new entry.
        ///
        /// \param Needle   The key to look up.
        /// \param Metadata Receives the probe word for the insertion.
        /// \param Slot     Receives the slot at which to start the insertion.
        /// \return The matching slot or `kInvalid` for a new entry.
        template<typename KeyType>
        ZY_INLINE UInt32 Prepare(ConstRef<KeyType> Needle, Ref<UInt32> Metadata, Ref<UInt32> Slot)
        {
            if (mControl)
            {
                const UInt32 Match = Probe(Needle, Metadata, Slot);

                if (Match != kInvalid || mSize < mThreshold)
                {
                    return Match;
                }
            }
            Rehash(Max(16u, (mMask + 1u) * 2u));

            const UInt64 Digest = Hash(Needle);
            Metadata = Compute(Digest);
            Slot     = Digest & mMask;
            return kInvalid;
        }

        /// \brief Finds the slot of a key without inserting it.
        ///
        /// \param Needle The key to look up.
        /// \return The matching slot or `kInvalid` for an absent key.
        template<typename KeyType>
        ZY_INLINE UInt32 Search(ConstRef<KeyType> Needle) const
        {
            UInt32 Metadata;
            UInt32 Slot;
            return mSize ? Probe(Needle, Metadata, Slot) : kInvalid;
        }

        /// \brief Finds the slot pointing to a known entry.
        ///
        /// \param Entry The index in the dense array.
        /// \return The slot holding the index.
        ZY_INLINE UInt32 SlotOf(UInt32 Entry) const
        {
            UInt32 Slot = static_cast<UInt32>(Hash(mEntries[Entry].First) & mMask);

            while (mIndices[Slot] != Entry)
            {
                Slot = (Slot + 1u) & mMask;
            }
            return Slot;
        }

        /// \brief Removes a key-value pair from the table by its dense array index and known slot.
        ///
        /// \param Entry The dense array index of the entry to remove.
        /// \param Match The slot index in the control array that points to the entry.
        ZY_INLINE void Remove(UInt32 Entry, UInt32 Match)
        {
            const UInt32 EntryLast = mSize - 1u;

            if (Entry != EntryLast)
            {
                mIndices[SlotOf(EntryLast)] = Entry;
                mEntries[Entry] = Move(mEntries[EntryLast]);
            }
            Destruct(mEntries[EntryLast]);

            UInt32 ShiftSlot = Match;
            UInt32 NextSlot  = (ShiftSlot + 1u) & mMask;

            while (mControl[NextSlot] >= kIncrement * 2u)
            {
                mControl[ShiftSlot] = mControl[NextSlot] - kIncrement;
                mIndices[ShiftSlot] = mIndices[NextSlot];

                ShiftSlot = NextSlot;
                NextSlot  = (ShiftSlot + 1u) & mMask;
            }
            mControl[ShiftSlot] = 0u;

            --mSize;
        }

        /// \brief Reallocates the table with a new capacity and rehashes all existing elements.
        ///
        /// \param Capacity The new capacity for the table (must be a power of two).
        void Rehash(UInt Capacity)
        {
            const Ptr<UInt32> OldControl = mControl;
            const Ptr<Pair>   OldEntries = mEntries;

            Allocate(Capacity);

            if (OldControl)
            {
                for (UInt32 Index = 0u; Index < mSize; ++Index)
                {
                    Relocate(mEntries[Index], Move(OldEntries[Index]));

                    const UInt64 Digest = Hash(mEntries[Index].First);
                    Insert(Compute(Digest), Index, Digest & mMask);
                }

                Release(OldControl);
            }
        }

    private:

        // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
        // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

        Ptr<UInt32> mControl;
        Ptr<UInt32> mIndices;
        Ptr<Pair>   mEntries;
        UInt32      mSize;
        UInt32      mMask;
        UInt32      mThreshold;
    };
}