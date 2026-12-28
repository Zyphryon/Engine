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

#include "Chart.hpp"

// -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
// [   CODE   ]
// -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

namespace ZyNavigation
{
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    void Chart::Reset(UInt32 Span, Real32 Rise)
    {
        mSpan     = static_cast<Real32>(Span);
        mRise     = Rise;
        mCheapest = kMaximum<Real32>;
        mCount    = 0;

        mCosts.Fill(1.0f);
        mTiles.Clear();
        mSpare.Clear();
        mSlots.Clear();
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    void Chart::Add(SInt32 X, SInt32 Z, AnyRef<Mesh> Floor, UInt16 Climb)
    {
        UInt32 Slot = static_cast<UInt32>(mTiles.GetSize());

        // A tile already there gives its slot to the new one.
        if (const ConstPtr<UInt32> Found = mSlots.Find(GetKey(X, Z)))
        {
            Slot = (* Found);
        }
        else if (!mSpare.IsEmpty())
        {
            Slot = mSpare.GetBack();
            mSpare.RemoveLast();
        }
        else
        {
            ZY_ASSERT(mTiles.GetSize() <= 0xFFFF, "A chart holds at most 65536 tiles, each named in half a word");

            mTiles.Append();
        }

        Ref<Tile> Held = mTiles[Slot];
        Held.X     = X;
        Held.Z     = Z;
        Held.Floor = Move(Floor);
        Held.Climb = Climb;

        Lay(Held);

        mSlots.Assign(GetKey(X, Z), Slot);

        Mend(Slot);
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    void Chart::Remove(SInt32 X, SInt32 Z)
    {
        UInt32 Slot = 0;

        if (!mSlots.Extract(GetKey(X, Z), Slot))
        {
            return;
        }

        // The removed tile keeps its column and row so Mend can still find the tiles beside it.
        mTiles[Slot].Floor.Clear();
        mTiles[Slot].Gates.Clear();

        mSpare.Append(Slot);

        Mend(Slot);
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    void Chart::SetCost(UInt8 Area, Real32 Cost)
    {
        ZY_ASSERT(Cost > 0.0f, "An area costs something to cross");

        mCosts[Area] = Cost;
        mCheapest    = kMaximum<Real32>;

        // Only the areas laid count, since a cheap cost no ground carries would leave the estimate too weak to aim by.
        for (ConstRef<Tile> Held : mTiles)
        {
            for (ConstRef<Mesh::Polygon> Each : Held.Floor.GetPolygons())
            {
                mCheapest = Min(mCheapest, mCosts[Each.Area]);
            }
        }
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    ConstPtr<Mesh> Chart::GetMesh(SInt32 X, SInt32 Z) const
    {
        const ConstPtr<UInt32> Found = mSlots.Find(GetKey(X, Z));

        return Found ? AddressOf(mTiles[* Found].Floor) : nullptr;
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    UInt32 Chart::Snap(IntVector2 Anchor, Ref<Vector3> Spot, Real32 Reach) const
    {
        const Vector2 Flat = Spot.GetXZ();
        const Bool    Top  = (Spot.GetY() == kTopmost);

        UInt32  Found     = kNowhere;
        Real32  Closest   = kMaximum<Real32>;
        UInt32  Narrowest = 0;
        Vector2 Landed    = Flat;
        Vector2 Local     = Flat;

        const SInt32 LowX  = Anchor.GetX() + static_cast<SInt32>(Floor((Flat.GetX() - Reach) / mSpan));
        const SInt32 LowZ  = Anchor.GetY() + static_cast<SInt32>(Floor((Flat.GetY() - Reach) / mSpan));
        const SInt32 HighX = Anchor.GetX() + static_cast<SInt32>(Floor((Flat.GetX() + Reach) / mSpan));
        const SInt32 HighZ = Anchor.GetY() + static_cast<SInt32>(Floor((Flat.GetY() + Reach) / mSpan));

        for (SInt32 Z = LowZ; Z <= HighZ; ++Z)
        {
            for (SInt32 X = LowX; X <= HighX; ++X)
            {
                const ConstPtr<UInt32> Slot = mSlots.Find(GetKey(X, Z));

                if (Slot == nullptr)
                {
                    continue;
                }

                ConstRef<Tile> Held = mTiles[* Slot];

                const Vector2 Origin = GetOrigin(Held, Anchor);

                // Only the buckets within reach are searched.
                const Real32 LocalX = Flat.GetX() - Origin.GetX();
                const Real32 LocalZ = Flat.GetY() - Origin.GetY();
                const Real32 LastX  = static_cast<Real32>(Held.Columns * kBucket) - 1.0f;
                const Real32 LastZ  = static_cast<Real32>(Held.Rows * kBucket) - 1.0f;

                const UInt32 FromX = static_cast<UInt32>(Clamp(LocalX - Reach, 0.0f, LastX)) / kBucket;
                const UInt32 FromZ = static_cast<UInt32>(Clamp(LocalZ - Reach, 0.0f, LastZ)) / kBucket;
                const UInt32 IntoX = static_cast<UInt32>(Clamp(LocalX + Reach, 0.0f, LastX)) / kBucket;
                const UInt32 IntoZ = static_cast<UInt32>(Clamp(LocalZ + Reach, 0.0f, LastZ)) / kBucket;

                for (UInt32 Row = FromZ; Row <= IntoZ; ++Row)
                {
                    for (UInt32 Column = FromX; Column <= IntoX; ++Column)
                    {
                        const UInt32 Bucket = Row * Held.Columns + Column;

                        for (UInt32 At = Held.Starts[Bucket]; At < Held.Starts[Bucket + 1]; ++At)
                        {
                            const AnyRect<UInt16> Box = Held.Boxes[Held.Items[At]];

                            // A polygon in several searched buckets is weighed only in the first.
                            const UInt32 FirstX = Max(Box.GetMinimumX() / kBucket, FromX);
                            const UInt32 FirstZ = Max(Box.GetMinimumY() / kBucket, FromZ);

                            if (FirstX != Column || FirstZ != Row)
                            {
                                continue;
                            }

                            // A polygon whose box is beyond reach, or farther than the best so far, cannot be nearer.
                            const Vector2 Beside = (Rect(Box) + Origin).GetNearest(Flat);

                            if (Flat.GetDistanceSquared(Beside) > Min(Reach * Reach, Closest))
                            {
                                continue;
                            }

                            // The nearest polygon wins, counting how far the height lies outside its floor heights.
                            ConstRef<Mesh::Polygon> Each   = Held.Floor.GetPolygon(Held.Items[At]);
                            const Real32            Height = Top ? Each.High : Spot.GetY();
                            const Real32            Above  = Max(0.0f, Each.Low - Height, Height - Each.High) * mRise;

                            Vector2 Nearest;

                            const Real32 Distance = Measure(Held, Held.Items[At], Flat - Origin, Nearest);

                            if (Distance > Reach * Reach)
                            {
                                continue;
                            }

                            // On a tie, the polygon with the narrower floor heights is the surer match, or the higher.
                            const UInt32 Width = Top ? Mesh::kNone - Each.High : Each.High - Each.Low;
                            const Real32 Apart = Distance + Above * Above;

                            if (Apart < Closest || (Apart == Closest && Width < Narrowest))
                            {
                                Closest   = Apart;
                                Narrowest = Width;
                                Found     = ((* Slot) << 16) | Held.Items[At];
                                Local     = Nearest;
                                Landed    = Nearest + Origin;
                            }
                        }
                    }
                }
            }
        }

        if (Found != kNowhere)
        {
            Spot = Vector3(Landed.GetX(), Sample(mTiles[Found >> 16], Found & 0xFFFF, Local), Landed.GetY());
        }
        return Found;
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    Vector3 Chart::GetNearest(IntVector2 Anchor, UInt32 Polygon, Vector3 Spot) const
    {
        ConstRef<Tile> Held   = mTiles[Polygon >> 16];
        const Vector2  Origin = GetOrigin(Held, Anchor);

        Vector2 Nearest;

        Measure(Held, Polygon & 0xFFFF, Spot.GetXZ() - Origin, Nearest);

        const Vector2 Landed = Nearest + Origin;
        return Vector3(Landed.GetX(), Sample(Held, Polygon & 0xFFFF, Nearest), Landed.GetY());
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    Real32 Chart::GetHeight(IntVector2 Anchor, UInt32 Polygon, Vector2 Spot) const
    {
        ConstRef<Tile> Held = mTiles[Polygon >> 16];
        return Sample(Held, Polygon & 0xFFFF, Spot - GetOrigin(Held, Anchor));
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    Bool Chart::Walk(IntVector2 Anchor, Ref<UInt32> Polygon, Vector2 From, Vector2 Into) const
    {
        for (UInt32 Before = kNowhere, Step = 0; Step < kStride; ++Step)
        {
            Bool   Inside = true;
            UInt32 Onto   = kNowhere;

            Visit(Anchor, Polygon, [&](UInt32 Next, Vector2 Left, Vector2 Right)
            {
                if (Vector2::Cross(Left, Right, Into) > 0.0f)
                {
                    Inside = false;

                    // The line leaves through an open side whose ends lie on either side of it.
                    if (Next != Before && Next != kNowhere)
                    {
                        if (Vector2::Cross(From, Into, Left) >= 0.0f && Vector2::Cross(From, Into, Right) <= 0.0f)
                        {
                            Onto = Next;
                        }
                    }
                }
            });

            if (Inside || Onto == kNowhere)
            {
                return Inside;
            }

            Before  = Polygon;
            Polygon = Onto;
        }
        return false;
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    void Chart::Mend(UInt32 Slot)
    {
        ConstRef<Tile> Held = mTiles[Slot];

        // Only the tiles from the changed slot on get new polygon indices.
        mCount = (Slot > 0) ? mTiles[Slot - 1].First + mTiles[Slot - 1].Floor.GetCount() : 0;

        for (UInt32 Index = Slot; Index < mTiles.GetSize(); ++Index)
        {
            mTiles[Index].First = mCount;

            mCount += mTiles[Index].Floor.GetCount();
        }

        // Only the edges shared with the four tiles beside it change, and a removed tile links nothing.
        for (UInt32 Edge = 0; Edge < 4; ++Edge)
        {
            const IntVector2       Step   = kAround[Edge];
            const ConstPtr<UInt32> Beside = mSlots.Find(GetKey(Held.X + Step.GetX(), Held.Z + Step.GetY()));

            Join(Slot, Edge, Beside ? (* Beside) : kNowhere);

            if (Beside != nullptr)
            {
                Join(* Beside, Edge ^ 2, Slot);
            }
        }
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    void Chart::Lay(Ref<Tile> Held)
    {
        const ConstSpan<Mesh::Vertex> Vertices = Held.Floor.GetVertices();
        const UInt32                  Count    = Held.Floor.GetCount();

        Held.Boxes.Clear();
        Held.Gates.Clear();

        // The buckets cover the tile from its origin to the farthest corner of any polygon.
        UInt16 FarX = 0;
        UInt16 FarZ = 0;

        for (UInt32 Index = 0; Index < Count; ++Index)
        {
            ConstRef<Mesh::Polygon> Each = Held.Floor.GetPolygon(Index);

            mCheapest = Min(mCheapest, mCosts[Each.Area]);

            UInt16 LowX  = Mesh::kNone;
            UInt16 LowZ  = Mesh::kNone;
            UInt16 HighX = 0;
            UInt16 HighZ = 0;

            for (UInt32 Side = 0; Side < Mesh::kSides && Each.Corners[Side] != Mesh::kNone; ++Side)
            {
                const UInt16 X = Vertices[Each.Corners[Side]].X;
                const UInt16 Z = Vertices[Each.Corners[Side]].Z;

                LowX  = Min(LowX, X);
                LowZ  = Min(LowZ, Z);
                HighX = Max(HighX, X);
                HighZ = Max(HighZ, Z);

                // A side on the tile edge now stores its gate index in place of the edge.
                if (const UInt16 Past = Each.Sides[Side]; Past != Mesh::kNone && Past >= Mesh::kPortal)
                {
                    // An edge at either end of x runs along z, and the other two along x.
                    const Bool   Along = (Past & 1) != 0;
                    const Bool   Ended = (Side + 1 == Mesh::kSides || Each.Corners[Side + 1] == Mesh::kNone);
                    const UInt16 After = Each.Corners[Ended ? 0 : Side + 1];
                    const UInt16 Mine  = Along ? X : Z;
                    const UInt16 Other = Along ? Vertices[After].X : Vertices[After].Z;
                    const UInt16 Name  = static_cast<UInt16>(Mesh::kPortal | Held.Gates.GetSize());

                    Ref<Gate> Door = Held.Gates.Append();
                    Door.Polygon = static_cast<UInt16>(Index);
                    Door.Side    = static_cast<UInt8>(Side);
                    Door.Edge    = static_cast<UInt8>(Past & 3);
                    Door.Lower   = Min(Mine, Other);
                    Door.Upper   = Max(Mine, Other);

                    Held.Floor.SetSide(Index, Side, Each.Corners[Side], Name);
                }
            }

            Held.Boxes.Append(LowX, LowZ, HighX, HighZ);

            FarX = Max(FarX, HighX);
            FarZ = Max(FarZ, HighZ);
        }

        Held.Columns = FarX / kBucket + 1;
        Held.Rows    = FarZ / kBucket + 1;

        Held.Starts.Resize(static_cast<UInt>(Held.Columns) * Held.Rows + 1);

        // Each polygon is counted into every bucket its box overlaps, then filed into the room those counts make.
        for (UInt32 Index = 0; Index < Count; ++Index)
        {
            const AnyRect<UInt16> Box = Held.Boxes[Index];

            for (UInt32 Z = Box.GetMinimumY() / kBucket; Z <= Box.GetMaximumY() / kBucket; ++Z)
            {
                for (UInt32 X = Box.GetMinimumX() / kBucket; X <= Box.GetMaximumX() / kBucket; ++X)
                {
                    ++Held.Starts[Z * Held.Columns + X];
                }
            }
        }

        for (UInt32 Index = 1; Index < Held.Starts.GetSize(); ++Index)
        {
            Held.Starts[Index] += Held.Starts[Index - 1];
        }

        Held.Items.Resize(Held.Starts[Held.Starts.GetSize() - 1]);

        // Filling from the last polygon back keeps each bucket in ascending order and leaves its start in place.
        for (UInt32 Index = Count; Index > 0; --Index)
        {
            const AnyRect<UInt16> Box = Held.Boxes[Index - 1];

            for (UInt32 Z = Box.GetMinimumY() / kBucket; Z <= Box.GetMaximumY() / kBucket; ++Z)
            {
                for (UInt32 X = Box.GetMinimumX() / kBucket; X <= Box.GetMaximumX() / kBucket; ++X)
                {
                    Held.Items[--Held.Starts[Z * Held.Columns + X]] = static_cast<UInt16>(Index - 1);
                }
            }
        }
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    void Chart::Join(UInt32 Slot, UInt32 Edge, UInt32 Beside)
    {
        Ref<Tile>           Held  = mTiles[Slot];
        Ref<Sequence<Link>> Links = Held.Links[Edge];

        // Only the links across this edge are made again, since each edge keeps its own.
        Links.Clear();

        for (UInt32 Index = 0; Index < Held.Gates.GetSize(); ++Index)
        {
            Ref<Gate> Door = Held.Gates[Index];

            if (Door.Edge != Edge)
            {
                continue;
            }

            Door.First = static_cast<UInt32>(Links.GetSize());
            Door.Count = 0;

            if (Beside == kNowhere)
            {
                continue;
            }

            // A side links to every facing side it overlaps by more than a sliver.
            ConstRef<Tile>          Other = mTiles[Beside];
            ConstRef<Mesh::Polygon> Mine  = Held.Floor.GetPolygon(Door.Polygon);
            const SInt32            Climb = Min(Held.Climb, Other.Climb);

            for (UInt32 At = 0; At < Other.Gates.GetSize(); ++At)
            {
                ConstRef<Gate> Facing = Other.Gates[At];

                if (Facing.Edge != (Edge ^ 2))
                {
                    continue;
                }

                // The two floors must lie within the climb, or a floor would link to the one stacked over it.
                ConstRef<Mesh::Polygon> Theirs = Other.Floor.GetPolygon(Facing.Polygon);
                const SInt32            Apart  = Max(0, Mine.Low - Theirs.High, Theirs.Low - Mine.High);
                const Real32            From   = Max(Door.Lower, Facing.Lower);
                const Real32            Into   = Min(Door.Upper, Facing.Upper);

                if (Into - From > 0.01f && Apart <= Climb)
                {
                    Links.Append((Beside << 16) | Facing.Polygon, From, Into);

                    ++Door.Count;
                }
            }
        }
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    Real32 Chart::Sample(ConstRef<Tile> Held, UInt32 Polygon, Vector2 Spot) const
    {
        ConstRef<Mesh::Polygon>       Each     = Held.Floor.GetPolygon(Polygon);
        const ConstSpan<Mesh::Vertex> Vertices = Held.Floor.GetVertices();

        // A polygon over one flat floor has that height everywhere.
        if (Each.Low == Each.High)
        {
            return Each.Low;
        }

        // The polygon is a fan of triangles from its first corner, and the one holding the position gives the height.
        const Vector2 Base   = GetSpot(Vertices, Each.Corners[0]);
        const Vector2 Offset = Spot - Base;
        const Real32  BaseY  = Vertices[Each.Corners[0]].Y;

        // A polygon whose corners share one height needs no fan.
        UInt32 Even = 1;

        while (Even < Mesh::kSides && Each.Corners[Even] != Mesh::kNone && Vertices[Each.Corners[Even]].Y == BaseY)
        {
            ++Even;
        }

        Real32 Height = BaseY;
        Real32 Least  = (Even == Mesh::kSides || Each.Corners[Even] == Mesh::kNone) ? 0.0f : kMaximum<Real32>;

        // The fan stops at the triangle the position lies inside.
        for (UInt32 Side = 1; Least > 0.0f && Side + 1 < Mesh::kSides && Each.Corners[Side + 1] != Mesh::kNone; ++Side)
        {
            const Vector2 Along = GetSpot(Vertices, Each.Corners[Side]) - Base;
            const Vector2 Other = GetSpot(Vertices, Each.Corners[Side + 1]) - Base;
            const Real32  Twice = Vector2::Cross(Along, Other);

            if (Twice == 0.0f)
            {
                continue;
            }

            const Real32 First  = Vector2::Cross(Offset, Other) / Twice;
            const Real32 Second = Vector2::Cross(Along, Offset) / Twice;
            const Real32 AlongY = Vertices[Each.Corners[Side]].Y - BaseY;
            const Real32 OtherY = Vertices[Each.Corners[Side + 1]].Y - BaseY;
            const Real32 High   = BaseY + AlongY * First + OtherY * Second;

            // A position just outside every triangle takes the height of the closest one.
            const Real32 Outside = Max(0.0f, -First) + Max(0.0f, -Second) + Max(0.0f, First + Second - 1.0f);

            if (Outside < Least)
            {
                Least  = Outside;
                Height = High;
            }
        }
        return Clamp(Height, static_cast<Real32>(Each.Low), static_cast<Real32>(Each.High));
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    Real32 Chart::Measure(ConstRef<Tile> Held, UInt32 Polygon, Vector2 Spot, Ref<Vector2> Nearest) const
    {
        ConstRef<Mesh::Polygon>       Each     = Held.Floor.GetPolygon(Polygon);
        const ConstSpan<Mesh::Vertex> Vertices = Held.Floor.GetVertices();

        Array<Vector2, Mesh::kSides> Corner;
        UInt32                       Count  = 0;
        Bool                         Inside = true;

        for (; Count < Mesh::kSides && Each.Corners[Count] != Mesh::kNone; ++Count)
        {
            Corner[Count] = GetSpot(Vertices, Each.Corners[Count]);
        }

        // Polygons are wound so their inside lies right of every side.
        for (UInt32 Side = 0; Side < Count; ++Side)
        {
            Inside = Inside && !(Vector2::Cross(Corner[Side], Corner[Side + 1 < Count ? Side + 1 : 0], Spot) > 0.0f);
        }

        if (Inside)
        {
            Nearest = Spot;
            return 0.0f;
        }

        Real32 Closest = kMaximum<Real32>;

        for (UInt32 Side = 0; Side < Count; ++Side)
        {
            const Vector2 Candidate = Line(Corner[Side], Corner[Side + 1 < Count ? Side + 1 : 0]).GetNearest(Spot);
            const Real32  Apart     = Spot.GetDistanceSquared(Candidate);

            if (Apart < Closest)
            {
                Closest = Apart;
                Nearest = Candidate;
            }
        }
        return Closest;
    }
}