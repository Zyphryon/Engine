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

    Walk::Pool::Pool(
        Ref<Storage>     Owner,
        Ref<Selection>   State,
        ConstRef<Errand> Work,
        UInt32           Begin,
        UInt32           End,
        UInt32           Shares,
        ConstPtr<UInt64> Sorted)
        : Owner  { AddressOf(Owner) },
          State  { AddressOf(State) },
          Work   { Work },
          Next   { 0 },
          Grain  { (End - Begin + Shares - 1) / Shares },
          Shares { (End - Begin + Grain - 1) / Grain },
          First  { Begin },
          End    { End },
          Sorted { Sorted }
    {
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    Bool Walk::Pool::Take(Ref<UInt32> Begin, Ref<UInt32> Until)
    {
        const UInt32 Share = Next.fetch_add(1, std::memory_order_relaxed);

        if (Share >= Shares)
        {
            return false;
        }
        Owner->mDeferral.Bind(Share);

        Begin = First + Share * Grain;
        Until = Min(Begin + Grain, End);
        return true;
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    void Walk::Pool::Drain()
    {
        UInt32 Begin;
        UInt32 Until;

        while (Take(Begin, Until))
        {
            Work.Body(* Owner, * State, Sorted, Begin, Until, Work.Callback);
        }
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    void Walk::Spread(Ref<Storage> Owner, Ref<Selection> State, ConstRef<Errand> Work)
    {
        ZY_ASSERT(!Owner.mDeferral.IsSpreading(), "A spread walk cannot start inside another");

        if (!HasGlobals(Owner, State))
        {
            return;
        }

        if (State.Ordered)
        {
            Cascade(Owner, State, Work);
            return;
        }

        // Every match's rows laid end to end, so shares cut across chunks.
        UInt32 Total = 0;
        State.Offsets.Clear();

        for (const Ptr<Chunk> Target : State.Chunks)
        {
            State.Offsets.Append(Total);
            Total += Target->GetSize();
        }
        State.Offsets.Append(Total);

        if (Total == 0)
        {
            return;
        }

        Owner.Enter();
        Dispatch(Owner, State, 0, Total, Work);
        Record(Owner, State);
        Owner.Leave();
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    Ptr<Byte> Walk::Locate(Ref<Storage> Owner, ConstRef<Chunk> Target, UInt32 Identifier, UInt16 Source)
    {
        switch (Source)
        {
        case Selection::kLent:
            return const_cast<Ptr<Byte>>(Owner.mDirectory.FindLent(Target.GetBase(), Identifier));
        case Selection::kGlobal:
            return GetSingleton(Owner, Identifier);
        default:
            return nullptr;
        }
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    Bool Walk::HasGlobals(Ref<Storage> Owner, ConstRef<Selection> State)
    {
        for (const UInt32 Identifier : State.Globals)
        {
            if (!GetSingleton(Owner, Identifier))
            {
                return false;
            }
        }
        return true;
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    void Walk::Record(Ref<Storage> Owner, ConstRef<Selection> State)
    {
        if (!State.Writes.IsEmpty() && Owner.mLedger.IsActive())
        {
            Owner.Mark(State);
        }
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    Ptr<Byte> Walk::GetSingleton(Ref<Storage> Owner, UInt32 Identifier)
    {
        ConstRef<Directory::Slot> World = Owner.mDirectory[Storage::kWorld.GetIndex()];
        return const_cast<Ptr<Byte>>(Owner.mDirectory.FindValue(* World.Holder, World.Row, Identifier));
    }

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

    Real64 Walk::Measure(
        Ref<Storage>        Owner,
        ConstRef<Selection> State,
        UInt32              Begin,
        UInt32              End,
        ConstRef<Errand>    Work,
        ConstPtr<UInt64>    Sorted)
    {
        const Real64 Start = GetTime();
        Work.Body(Owner, State, Sorted, Begin, End, Work.Callback);
        return Max(GetTime() - Start, 1e-9) / (End - Begin);
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    Real64 Walk::Distribute(
        Ref<Storage>     Owner,
        Ref<Selection>   State,
        UInt32           Begin,
        UInt32           End,
        ConstRef<Errand> Work,
        ConstPtr<UInt64> Sorted)
    {
        Ref<ZyJob::Service> Jobs    = Owner.GetService<ZyJob::Service>();
        const UInt32        Threads = Jobs.GetConcurrency(ZyJob::Lane::Compute) + 1;
        const UInt32        Shares  = GetShares(State, End - Begin, Threads);

        Pool Queue(Owner, State, Work, Begin, End, Shares, Sorted);

        const UInt32 Helpers = Min(Min(Threads - 1, Queue.Shares - 1), kMaxHelpers);

        Array<ZyJob::Handle, kMaxHelpers> Tasks;

        // Each share holds its changes apart, and they are appended in share order once every worker is done.
        Owner.mDeferral.Spread(Queue.Shares, Owner.mDirectory.GetSize());

        for (UInt32 Helper = 0; Helper < Helpers; ++Helper)
        {
            Tasks[Helper] = Jobs.Submit(ZyJob::Lane::Compute, [Where = AddressOf(Queue)]
            {
                Where->Drain();
            });
        }

        // The caller times one share, then drains like any worker, so one slow to wake costs only its share.
        Real64 Cost = State.Cost;
        UInt32 First;
        UInt32 Until;

        if (Queue.Take(First, Until))
        {
            Cost = Measure(Owner, State, First, Until, Work, Sorted);
        }
        Queue.Drain();

        for (UInt32 Helper = 0; Helper < Helpers; ++Helper)
        {
            Jobs.Wait(Tasks[Helper]);
        }

        Owner.mDeferral.Gather();
        return Cost;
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

    void Walk::Dispatch(
        Ref<Storage>     Owner,
        Ref<Selection>   State,
        UInt32           Begin,
        UInt32           End,
        ConstRef<Errand> Work,
        ConstPtr<UInt64> Sorted)
    {
        // The first walk runs here to time a row, which later walks decide by and spread walks only lower.
        if (State.Cost * (End - Begin) > kSpreadSeconds)
        {
            State.Pace = Distribute(Owner, State, Begin, End, Work, Sorted);
            State.Cost = Min(State.Cost, State.Pace);
        }
        else
        {
            const Real64 Row = Measure(Owner, State, Begin, End, Work, Sorted);

            // A walk shorter than a share is timed too coarsely to say what a row costs.
            if (Row * (End - Begin) >= kShareSeconds)
            {
                State.Cost = State.Cost > 0 ? Min(Row, State.Cost * 1.25) : Row;
            }
        }
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    void Walk::Cascade(Ref<Storage> Owner, Ref<Selection> State, ConstRef<Errand> Work)
    {
        // A walk with no row to visit holds nothing, which is what most idle systems cost.
        if (State.Count() == 0)
        {
            return;
        }

        Owner.Enter();

        Sort(Owner, State);
        const ConstPtr<UInt64> Rows = State.Gathered.GetData();

        // A depth reads only what the depths above it wrote, so each one is a walk of its own, timed alike.
        for (UInt32 Level = 0, Begin = 0; Level < State.Offsets.GetSize(); ++Level)
        {
            const UInt32 End = State.Offsets[Level];

            if (End != Begin)
            {
                Dispatch(Owner, State, Begin, End, Work, Rows);
            }
            Begin = End;
        }

        Record(Owner, State);
        Owner.Leave();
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