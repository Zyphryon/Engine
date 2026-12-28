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

#include "Ledger.hpp"
#include "Chunk.hpp"

// -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
// [   CODE   ]
// -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

namespace ZyScene
{
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    Ledger::Ledger()
        : mCount { 0 }
    {
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    Ledger::~Ledger()
    {
        for (UInt32 Index = 0; Index < mLists.GetSize(); ++Index)
        {
            if (mLists[Index])
            {
                Drop(Index, mLists[Index]->Actors.GetSize());
            }
        }
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    UInt32 Ledger::Subscribe(UInt32 Identifier, Pull Kind)
    {
        const UInt32 Index = GetListIndex(Identifier, Kind);

        mLists.Expand(Index + 1);

        if (!mLists[Index])
        {
            mLists[Index] = Unique<List>::Create(AddressOf(Registry::Get().GetMetatype(Identifier)));
        }
        Ref<List> Target = * mLists[Index];

        mWatched.Expand(Identifier + 1);
        mWatched[Identifier] |= static_cast<UInt8>(Kind);

        ++Target.Subscribers;
        ++mCount;

        // A destroyed reader's slot is taken first, so handles stay few.
        const Subscription Made(Index, Target.First + Target.Actors.GetSize());
        const SInt         Vacant = mSubscriptions.Find([](ConstRef<Subscription> Other)
        {
            return Other.List == kVacant;
        });

        if (Vacant < 0)
        {
            mSubscriptions.Append(Made);
            return static_cast<UInt32>(mSubscriptions.GetSize());
        }
        mSubscriptions[Vacant] = Made;
        return static_cast<UInt32>(Vacant) + 1;
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    void Ledger::Unsubscribe(UInt32 Subscription)
    {
        const Bool Known = Subscription > 0 && Subscription <= mSubscriptions.GetSize();

        if (!Known || mSubscriptions[Subscription - 1].List == kVacant)
        {
            return;
        }

        const UInt32 Index  = mSubscriptions[Subscription - 1].List;
        Ref<List>    Target = * mLists[Index];

        mSubscriptions[Subscription - 1].List = kVacant;
        --mCount;

        if (--Target.Subscribers == 0)
        {
            mWatched[Index / 3] &= static_cast<UInt8>(~(1u << (Index % 3)));
        }
        Trim(Index);
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    void Ledger::SetPosition(UInt32 Subscription, UInt64 Position)
    {
        Ref<Ledger::Subscription> Reader = mSubscriptions[Subscription - 1];

        if (Reader.Position == Position)
        {
            return;
        }
        Reader.Position = Position;

        // A sole reader at the end can drop its list without visiting the readers of other components.
        ConstRef<List> Target = * mLists[Reader.List];

        if (Target.Subscribers == 1 && Position == Target.First + Target.Actors.GetSize())
        {
            Drop(Reader.List, Target.Actors.GetSize());
        }
        else
        {
            Trim(Reader.List);
        }
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    void Ledger::Retire(UInt32 Identifier)
    {
        const UInt32 Index = GetListIndex(Identifier, Pull::Removed);

        if (Index >= mLists.GetSize() || !mLists[Index])
        {
            return;
        }

        ConstRef<Metatype> Info = * mLists[Index]->Info;

        for (Ref<Ptr<Byte>> Value : mLists[Index]->Values)
        {
            if (Value)
            {
                Chunk::Destruct(Info, Value, 1);
                Free(Exchange(Value, nullptr), Info.GetAlignment());
            }
        }
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    void Ledger::RecordRemoval(Ref<List> Target, ConstPtr<Byte> Value, UInt32 Source)
    {
        // Kept for every removal, since a reader with terms can only match what the entity was as it left.
        Target.Sources.Append(Source);

        if (!Value)
        {
            return;
        }

        ConstRef<Metatype> Info = * Target.Info;

        if (Info.Has(Trait::Keeps) && !Info.IsTag())
        {
            // Entries recorded since the last value kept none, so they are padded before this one is added.
            Target.Values.Expand(Target.Actors.GetSize() - 1);
            Target.Values.Append(Allocate<Byte>(Info.GetSize(), Info.GetAlignment()));
            Chunk::Copy(Info, Target.Values.GetBack(), Value, 1);
        }
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    void Ledger::Trim(UInt32 Index)
    {
        ConstRef<List> Target = * mLists[Index];
        UInt64         Oldest = Target.First + Target.Actors.GetSize();

        for (ConstRef<Subscription> Other : mSubscriptions)
        {
            if (Other.List == Index)
            {
                if (Other.Position == Target.First)
                {
                    return;
                }
                Oldest = Min(Oldest, Other.Position);
            }
        }

        const UInt Passed = Oldest - Target.First;

        // Erasing from the front moves what is left, so it waits until that is at most as much as what goes.
        if (Passed > 0 && Passed * 2 >= Target.Actors.GetSize())
        {
            Drop(Index, Passed);
        }
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    void Ledger::Drop(UInt32 Index, UInt Count)
    {
        Ref<List> Target = * mLists[Index];

        Shift(Target.Actors, Count);
        Target.First += Count;

        if (!Target.Sources.IsEmpty())
        {
            Shift(Target.Sources, Count);
        }

        // Only a list keeping values holds any, and never for more entries than it has.
        if (const UInt Kept = Min(Count, Target.Values.GetSize()))
        {
            ConstRef<Metatype> Info = * Target.Info;

            for (UInt Item = 0; Item < Kept; ++Item)
            {
                if (const Ptr<Byte> Value = Target.Values[Item])
                {
                    Chunk::Destruct(Info, Value, 1);
                    Free(Value, Info.GetAlignment());
                }
            }
            Shift(Target.Values, Kept);
        }
    }
}