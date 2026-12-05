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

#include "Motion2D.hpp"

// -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
// [   CODE   ]
// -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

namespace ZyRender
{
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    ConstPtr<Motion2D::Lane> Motion2D::Find(UInt64 Bone) const
    {
        const SInt Index = mLanes.Find([Bone](ConstRef<Lane> Entry)
        {
            return Entry.Bone == Bone;
        });
        return Index < 0 ? nullptr : AddressOf(mLanes[Index]);
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    Bool Motion2D::Arrange(ConstRef<Skeleton2D> Skeleton)
    {
        Sequence<Lane> Arranged;
        Arranged.Advance(Skeleton.GetBones().GetSize());

        Sequence<Lane> Unplaced;

        for (UInt Index = 0; Index < mLanes.GetSize(); ++Index)
        {
            const SInt32 Bone = Skeleton.Find(mLanes[Index].Bone);

            if (Bone >= 0 && Arranged[Bone].Bone == 0)
            {
                Arranged[Bone] = Move(mLanes[Index]);
            }
            else if (!mLanes[Index].Keys.IsEmpty())
            {
                Unplaced.Append(Move(mLanes[Index]));
            }
        }

        const Bool Complete = Unplaced.IsEmpty();

        for (Ref<Lane> Entry : Unplaced)
        {
            Arranged.Append(Move(Entry));
        }

        mLanes = Move(Arranged);

        // A row's keys sit side by side in frame order, which is how sampling walks them.
        for (Ref<Lane> Entry : mLanes)
        {
            Entry.Keys.Sort([](ConstRef<Key> Left, ConstRef<Key> Right)
            {
                return Left.Row != Right.Row ? Left.Row < Right.Row : Left.Keyframe < Right.Keyframe;
            });
        }
        return Complete;
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    Bool Motion2D::Sample(UInt32 Bone, UInt8 Row, UInt8 Keyframe, Ref<Placement> Output) const
    {
        if (Bone >= mLanes.GetSize())
        {
            return false;
        }

        const ConstSpan<Key> Keys = mLanes[Bone].Keys;

        // Keys go by row and then by frame, so the row is one run of them and the frame splits it in two.
        UInt Start = 0;

        while (Start < Keys.GetSize() && Keys[Start].Row < Row)
        {
            ++Start;
        }

        UInt Split = Start;

        while (Split < Keys.GetSize() && Keys[Split].Row == Row && Keys[Split].Keyframe < Keyframe)
        {
            ++Split;
        }

        UInt End = Split;

        while (End < Keys.GetSize() && Keys[End].Row == Row)
        {
            ++End;
        }

        if (Start == End)
        {
            return false;
        }

        const ConstPtr<Key> First = AddressOf(Keys[Start]);
        const ConstPtr<Key> Last  = AddressOf(Keys[End - 1]);

        ConstPtr<Key> After  = (Split < End ? AddressOf(Keys[Split]) : nullptr);
        ConstPtr<Key> Before = (Split > Start ? AddressOf(Keys[Split - 1]) : nullptr);

        // A key on the frame itself stands on both sides of it.
        if (After != nullptr && After->Keyframe == Keyframe)
        {
            Before = After;
        }

        // Keyframes are counted on one line, so a key wrapped in from the other end of a lap sits a cycle away.
        const Bool Wraps = mCycle > 0;

        SInt32 From = Before ? Before->Keyframe : 0;
        SInt32 Into = After  ? After->Keyframe  : 0;

        if (Before == nullptr)
        {
            Before = Wraps ? Last : After;
            From   = Wraps ? static_cast<SInt32>(Last->Keyframe) - static_cast<SInt32>(mCycle) : Into;
        }
        else if (After == nullptr)
        {
            After = Wraps ? First : Before;
            Into  = Wraps ? static_cast<SInt32>(First->Keyframe) + static_cast<SInt32>(mCycle) : From;
        }

        const Real32 Gap   = static_cast<Real32>(Into - From);
        const Real32 Share = Gap > 0.0f ? static_cast<Real32>(Keyframe - From) / Gap : 0.0f;

        Output.Offset = Before->Place.Offset + (After->Place.Offset - Before->Place.Offset) * Share;
        Output.Roll   = Before->Place.Roll + Angle::Between(Before->Place.Roll, After->Place.Roll) * Share;
        Output.Turn   = Before->Place.Turn + (After->Place.Turn - Before->Place.Turn) * Share;
        Output.Scale  = Lerp(Before->Place.Scale, After->Place.Scale, Share);
        Output.Layer  = Share < 0.5f ? Before->Place.Layer : After->Place.Layer;
        return true;
    }
}