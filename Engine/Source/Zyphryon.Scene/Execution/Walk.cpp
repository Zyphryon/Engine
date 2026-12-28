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

#include "Walk.hpp"
#include "Zyphryon.Platform/Timer.hpp"

// -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
// [   CODE   ]
// -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

namespace ZyScene
{
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    Real64 Walk::GetTime()
    {
        static const ZyPlatform::Timer kClock;
        return kClock.GetSeconds();
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    UInt32 Walk::FindMatch(ConstRef<Selection> State, UInt32 Row)
    {
        UInt32 Low  = 0;
        UInt32 High = static_cast<UInt32>(State.Offsets.GetSize()) - 1;

        while (Low + 1 < High)
        {
            if (const UInt32 Middle = (Low + High) / 2; State.Offsets[Middle] <= Row)
            {
                Low = Middle;
            }
            else
            {
                High = Middle;
            }
        }
        return Low;
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    UInt32 Walk::GetShares(ConstRef<Selection> State, UInt32 Rows, UInt32 Threads)
    {
        // Shares of a few microseconds each, but never so many that taking one costs more than walking it.
        const Real64 Portions = Max(State.Cost, State.Pace) * Rows / kShareSeconds;
        const Real64 Limit    = Threads * kSharesPerThread;
        return static_cast<UInt32>(Clamp(Portions, 1.0, Limit));
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    void Walk::Sort(Ref<Storage> Owner, Ref<Selection> State)
    {
        // The last order holds while no row was put in or taken out and nothing was linked or unlinked anywhere.
        if (IsSorted(Owner, State))
        {
            return;
        }

        Ref<Sequence<UInt32>> Starts = State.Offsets;

        Starts.Clear();
        State.Depths.Clear();
        State.Gathered.Clear();
        State.Versions.Clear();

        // Siblings sit side by side, so a run of them climbs once for its depth.
        UInt32 Above = ~0u;
        UInt32 Depth = 0;

        for (const Ptr<Chunk> Target : State.Chunks)
        {
            State.Versions.Append(Target->GetVersion());

            for (UInt32 Row = 0; Row < Target->GetSize(); ++Row)
            {
                const UInt32 Parent = Owner.mDirectory.GetParent(Target->GetHandle(Row).GetIndex());

                if (Parent != Above)
                {
                    Above = Parent;
                    Depth = 0;

                    for (UInt32 Next = Parent; Next; Next = Owner.mDirectory.GetParent(Next))
                    {
                        ++Depth;
                    }
                    Starts.Expand(Depth + 1);
                }
                ++Starts[Depth];
                State.Depths.Append(Depth);
            }
        }

        // A counting sort, which keeps storage order within a depth and leaves where each depth ends.
        for (UInt32 Level = 0, Total = 0; Level < Starts.GetSize(); ++Level)
        {
            Total += Exchange(Starts[Level], Total);
        }

        State.Gathered.Advance(State.Depths.GetSize());

        for (UInt32 Match = 0, Index = 0; Match < State.Chunks.GetSize(); ++Match)
        {
            for (UInt32 Row = 0; Row < State.Chunks[Match]->GetSize(); ++Row, ++Index)
            {
                // The match in the high half and the row in the low one, as following the rows reads them.
                State.Gathered[Starts[State.Depths[Index]]++] = static_cast<UInt64>(Match) << 32 | Row;
            }
        }
        State.Links = Owner.mDirectory.GetLinks();
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    Bool Walk::IsSorted(Ref<Storage> Owner, ConstRef<Selection> State)
    {
        if (State.Links != Owner.mDirectory.GetLinks() || State.Versions.GetSize() != State.Chunks.GetSize())
        {
            return false;
        }

        for (UInt32 Match = 0; Match < State.Chunks.GetSize(); ++Match)
        {
            if (State.Chunks[Match]->GetVersion() != State.Versions[Match])
            {
                return false;
            }
        }
        return true;
    }
}