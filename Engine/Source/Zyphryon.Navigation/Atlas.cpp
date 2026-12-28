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

#include "Atlas.hpp"

// -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
// [   CODE   ]
// -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

namespace ZyNavigation
{
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    void Atlas::Reset(ConstRef<Scale> Scale, ConstRef<Baker::Recipe> Recipe, AnyRef<Filler> Fill)
    {
        mScale  = Scale;
        mRecipe = Recipe;
        mFill   = Move(Fill);

        // A tile is filled a ring wider than it is meshed, by what its erosion and its slopes read past its edge.
        mBorder = static_cast<UInt16>(Recipe.Radius + (Recipe.Slope > 0.0f ? 2 : 1));

        mChart.Reset(Scale.Span, Scale.Step / Scale.Cell);
        mSoiled.Clear();
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    void Atlas::Soil(SInt32 X, SInt32 Z)
    {
        if (const UInt64 Key = Chart::GetKey(X, Z); !mSoiled.Contains(Key))
        {
            mSoiled.Append(Key);
        }
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    void Atlas::Remove(SInt32 X, SInt32 Z)
    {
        mSoiled.Erase(Chart::GetKey(X, Z));
        mChart.Remove(X, Z);
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    UInt32 Atlas::Update(UInt32 Budget)
    {
        const UInt Count = Min(static_cast<UInt>(Budget), mSoiled.GetSize());

        for (UInt Index = 0; Index < Count; ++Index)
        {
            const SInt32 X = static_cast<SInt32>(mSoiled[Index] >> 32);
            const SInt32 Z = static_cast<SInt32>(mSoiled[Index] & 0xFFFFFFFF);

            // Each tile starts from the settings all share, which its filler may change for that tile alone.
            Baker::Recipe Recipe = mRecipe;

            mField.Reset(static_cast<UInt16>(mScale.Span), static_cast<UInt16>(mScale.Span), mBorder);

            if (mFill(X, Z, mField, Recipe))
            {
                Mesh Floor;
                mBaker.Bake(mField, Recipe, Floor);

                mChart.Add(X, Z, Move(Floor), Recipe.Climb);
            }
            else
            {
                mChart.Remove(X, Z);
            }
        }

        if (Count > 0)
        {
            mSoiled.Remove(0, Count);
        }
        return static_cast<UInt32>(mSoiled.GetSize());
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    Bool Atlas::Contains(IntVector2 Anchor, Vector3 Spot, Real32 Slack) const
    {
        Vector3 Moved = ToChart(Spot);

        return mChart.Snap(Anchor, Moved, Slack / mScale.Cell) != Chart::kNowhere;
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    Bool Atlas::Scatter(IntVector2 Anchor, Vector3 Middle, Real32 Radius, Vector2 Roll, Ref<Vector3> Spot) const
    {
        // The root of the first roll spreads the spots evenly over the circle, where the roll alone crowds the middle.
        const Vector2 Turn  = Vector2::FromAngle(Angle::FromDegrees(Roll.GetY() * 360.0f));
        Vector3       Moved = ToChart(Middle + Vector3::FromXZ(Turn * (Radius * Sqrt(Roll.GetX()))));

        if (mChart.Snap(Anchor, Moved, 1.0f) == Chart::kNowhere)
        {
            return false;
        }

        Spot = ToWorld(Moved);
        return Spot.GetXZ().GetDistance(Middle.GetXZ()) <= Radius;
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    Bool Atlas::IsClear(IntVector2 Anchor, Vector3 From, Vector3 Into) const
    {
        Vector3       Start   = ToChart(From);
        const Vector3 Goal    = ToChart(Into);
        UInt32        Polygon = mChart.Snap(Anchor, Start, 1.0f);

        if (Polygon == Chart::kNowhere)
        {
            return false;
        }

        mChart.Walk(Anchor, Polygon, Start.GetXZ(), Goal.GetXZ());

        // The goal lies on the last polygon reached, or at most a hair past its edge, when nothing was in the way.
        const Vector3 Nearest = mChart.GetNearest(Anchor, Polygon, Goal);
        return Nearest.GetXZ().GetDistanceSquared(Goal.GetXZ()) <= 0.0001f;
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    Finder::Outcome Atlas::Find(
        Ref<Finder>      Work,
        IntVector2       Anchor,
        Vector3          From,
        Vector3          Into,
        Real32           Reach,
        UInt32           Limit,
        Ref<Finder::Way> Way) const
    {
        const Finder::Outcome Outcome
            = Work.Find(mChart, Anchor, ToChart(From), ToChart(Into), Reach / mScale.Cell, Limit, Way);

        for (Ref<Vector3> Corner : Way)
        {
            Corner = ToWorld(Corner);
        }
        return Outcome;
    }
}