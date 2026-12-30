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

#include "Manifest.hpp"

// -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
// [   CODE   ]
// -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

namespace ZyReplication
{
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    Manifest::Manifest()
        : mCount  { 0 },
          mSealed { false }
    {
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    void Manifest::Register(UInt32 Identifier, Audience Audience, UInt8 Rate, ConstRef<Adapter> Adapter)
    {
        ZY_ASSERT(!mSealed, "A component cannot be replicated once a session opened");

        for (UInt8 Index = 0; Index < mCount; ++Index)
        {
            if (mEntries[Index].Identifier == Identifier)
            {
                return;
            }
        }

        ConstRef<ZyScene::Metatype> Info = ZyScene::Registry::Get().GetMetatype(Identifier);

        ZY_ASSERT(mCount < kMaxComponents, "Too many replicated components for one mask");
        ZY_ASSERT(Rate > 0, "A replicated component needs a rate of at least one");
        ZY_ASSERT(Info.IsTag() || (Info.Save && Info.Load), "A replicated component must write and read itself");

        mEntries[mCount++] = Entry(Identifier, AddressOf(Info), Audience, Rate, Adapter);
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    void Manifest::Forget(UInt32 Identifier)
    {
        if (mSealed)
        {
            return;
        }

        for (UInt8 Index = 0; Index < mCount; ++Index)
        {
            if (mEntries[Index].Identifier == Identifier)
            {
                mEntries[Index] = mEntries[--mCount];
                return;
            }
        }
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    void Manifest::Seal()
    {
        if (Exchange(mSealed, true))
        {
            return;
        }

        // By name, which both sides share, so the order they declared in never reaches the wire.
        for (UInt8 Index = 1; Index < mCount; ++Index)
        {
            for (UInt8 Slot = Index; Slot > 0; --Slot)
            {
                if (StrCompare(mEntries[Slot].Info->Name, mEntries[Slot - 1].Info->Name) >= 0)
                {
                    break;
                }
                mEntries[Slot - 1] = Exchange(mEntries[Slot], mEntries[Slot - 1]);
            }
        }

        for (UInt8 Index = 0; Index < mCount; ++Index)
        {
            const Audience Policy = mEntries[Index].Policy;

            if (Policy == Audience::Owner)
            {
                mOwner.Set(Index);
            }
            else
            {
                mShared.Set(Index);
            }

            if (Policy == Audience::Others)
            {
                mOthers.Set(Index);
            }
        }
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    UInt64 Manifest::GetHash() const
    {
        UInt64 Result = kFormat;

        // The name rather than the identifier, since only the other side's declarations have to agree.
        for (UInt8 Index = 0; Index < mCount; ++Index)
        {
            ConstRef<Entry> Item = mEntries[Index];

            Result = HashCombine(
                Result,
                Item.Info->Name,
                static_cast<UInt64>(Item.Info->GetSize()),
                static_cast<UInt64>(Item.Policy));
        }
        return Result;
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    Mask Manifest::Compare(ZyScene::Entity Actor, ZyScene::Entity Base) const
    {
        thread_local Writer Scratch;

        Mask Result;

        for (UInt8 Index = 0; Index < mCount; ++Index)
        {
            ConstRef<Entry>          Item = mEntries[Index];
            const ZyScene::Component Type(Item.Identifier);

            const Bool Held  = Actor.Owns(Type);
            const Bool Given = Base.IsAlive() && !Type.IsLocal() && Base.Has(Type);

            if (Held != Given)
            {
                // An instance that holds none of its own reads the one it inherits, which every side has alike.
                if (Held || !Type.IsInheritable())
                {
                    Result.Set(Index);
                }
            }
            else if (Held && Item.Info->Save)
            {
                Scratch.Clear();
                Item.Info->Save(Scratch, Actor.Get(Type));

                const UInt32 Size = Scratch.GetSize();
                Item.Info->Save(Scratch, Base.Get(Type));

                if (Scratch.GetSize() != 2 * Size || !::Compare(Scratch.GetData(), Scratch.GetData() + Size, Size))
                {
                    Result.Set(Index);
                }
            }
        }
        return Result;
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    void Manifest::Write(Ref<Writer> Output, ZyScene::Entity Actor, Mask Wanted, Ref<Mask> Held) const
    {
        const auto OnWrite = [&](UInt Index)
        {
            ConstRef<Entry>          Item  = mEntries[Index];
            const UInt8              Place = static_cast<UInt8>(Index);
            const ZyScene::Component Type(Item.Identifier);

            if (!Actor.Owns(Type))
            {
                Output.Write<UInt8>(kLost);
                Output.Write<UInt8>(Place);
            }
            else if (Item.Adapter.Emit && Held.Test(Index))
            {
                Output.Write<UInt8>(Place | kDelta);
                Item.Adapter.Emit(Output, Actor.Get(Type));
            }
            else
            {
                Output.Write<UInt8>(Place);

                if (!Item.Info->IsTag())
                {
                    Item.Info->Save(Output, Actor.Get(Type));
                }
                Held.Set(Index);
            }
        };
        (Wanted & ~mOthers).ForEach(OnWrite);
        (Wanted &  mOthers).ForEach(OnWrite);
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    Bool Manifest::Read(Ref<Reader> Input, ZyScene::Entity Actor, Bool Owned) const
    {
        while (Input.GetAvailable() > 0)
        {
            const UInt8 Code  = Input.Read<UInt8>();
            const Bool  Lost  = Code == kLost;
            const Bool  Delta = !Lost && (Code & kDelta);
            const UInt8 Index = Lost ? Input.Read<UInt8>() : static_cast<UInt8>(Code & ~kDelta);

            if (Index >= mCount || (Delta && !mEntries[Index].Adapter.Apply))
            {
                return false;
            }

            // Those an owner decides itself come last, so the rest is passed over whole.
            if (Owned && mOthers.Test(Index))
            {
                break;
            }

            const ZyScene::Component Type(mEntries[Index].Identifier);

            if (Lost)
            {
                Actor.Remove(Type);
            }
            else if (Delta)
            {
                mEntries[Index].Adapter.Apply(Input, Actor.Ensure(Type));
                Actor.Notify(Type);
            }
            else
            {
                Actor.Read(Type, Input);
            }
        }
        return true;
    }
}