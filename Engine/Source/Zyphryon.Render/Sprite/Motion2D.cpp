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

        for (Ref<Lane> Entry : mLanes)
        {
            const SInt32 Bone = Skeleton.Find(Entry.Bone);

            if (Bone >= 0 && Arranged[Bone].Bone == 0)
            {
                Arranged[Bone] = Move(Entry);
            }
            else if (!Entry.Keys.IsEmpty())
            {
                Arranged.Append(Move(Entry));
            }
        }

        mLanes = Move(Arranged);

        for (Ref<Lane> Entry : mLanes)
        {
            Entry.Keys.Sort([](ConstRef<Key> Left, ConstRef<Key> Right)
            {
                return Left.Row != Right.Row ? Left.Row < Right.Row : Left.Keyframe < Right.Keyframe;
            });
        }
        return mLanes.GetSize() == Skeleton.GetBones().GetSize();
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

        // Find the first key at or past the frame. Only a looping clip needs a second search at a row boundary.
        const auto Locate = [Keys](UInt32 Direction, UInt8 Frame)
        {
            UInt First = 0;
            UInt Last  = Keys.GetSize();

            while (First < Last)
            {
                const UInt    Middle = First + (Last - First) / 2;
                ConstRef<Key> Entry  = Keys[Middle];

                if (Entry.Row < Direction || (Entry.Row == Direction && Entry.Keyframe < Frame))
                {
                    First = Middle + 1;
                }
                else
                {
                    Last = Middle;
                }
            }
            return First;
        };

        const UInt Split = Locate(Row, Keyframe);

        ConstPtr<Key> After  = Split < Keys.GetSize() && Keys[Split].Row == Row ? AddressOf(Keys[Split]) : nullptr;
        ConstPtr<Key> Before = Split > 0 && Keys[Split - 1].Row == Row ? AddressOf(Keys[Split - 1]) : nullptr;

        if (!Before && !After)
        {
            return false;
        }

        if ((After && After->Keyframe == Keyframe) || (mCycle == 0 && (!Before || !After)))
        {
            Output = (After ? After : Before)->Place;
            return true;
        }

        SInt32 From = Before ? Before->Keyframe : 0;
        SInt32 Into = After  ? After->Keyframe  : 0;

        if (!Before)
        {
            Before = AddressOf(Keys[Locate(Row + 1, 0) - 1]);
            From   = static_cast<SInt32>(Before->Keyframe) - static_cast<SInt32>(mCycle);
        }
        else if (!After)
        {
            After = AddressOf(Keys[Locate(Row, 0)]);
            Into  = static_cast<SInt32>(After->Keyframe) + static_cast<SInt32>(mCycle);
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