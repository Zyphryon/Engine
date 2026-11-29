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

#include "Field.hpp"

// -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
// [   CODE   ]
// -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

namespace ZyNavigation
{
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    void Field::Stamp(ConstRef<Relief> Solid, ConstRef<Matrix4x3> Placement, UInt8 Area, Real32 Climb, UInt16 Headroom)
    {
        const Vector2 AxisX  = Placement.GetBasisX().GetXZ();
        const Vector2 AxisZ  = Placement.GetBasisZ().GetXZ();
        const Vector2 Origin = Placement.GetTranslation().GetXZ();
        const Real32  SizeX  = Vector2::Dot(AxisX, AxisX);
        const Real32  SizeZ  = Vector2::Dot(AxisZ, AxisZ);

        if (Solid.GetCells().IsEmpty() || SizeX <= 0.0f || SizeZ <= 0.0f)
        {
            return;
        }

        // The cells looked at are those the box of the relief covers once it is set down.
        const Box   Bounds  = Solid.GetBounds();
        const Array Corners =
        {
            Vector2(Bounds.GetMinimumX(), Bounds.GetMinimumZ()),
            Vector2(Bounds.GetMaximumX(), Bounds.GetMinimumZ()),
            Vector2(Bounds.GetMinimumX(), Bounds.GetMaximumZ()),
            Vector2(Bounds.GetMaximumX(), Bounds.GetMaximumZ()),
        };

        Vector2 Low  = Origin + AxisX * Corners[0].GetX() + AxisZ * Corners[0].GetY();
        Vector2 High = Low;

        for (const Vector2 Corner : Corners)
        {
            const Vector2 Placed = Origin + AxisX * Corner.GetX() + AxisZ * Corner.GetY();

            Low  = Vector2::Min(Low, Placed);
            High = Vector2::Max(High, Placed);
        }

        const SInt32 Border = mBorder;
        const SInt32 FromX  = Max(-Border, static_cast<SInt32>(Floor(Low.GetX())));
        const SInt32 FromZ  = Max(-Border, static_cast<SInt32>(Floor(Low.GetY())));
        const SInt32 IntoX  = Min(mWidth - Border, static_cast<SInt32>(Ceil(High.GetX())));
        const SInt32 IntoZ  = Min(mDepth - Border, static_cast<SInt32>(Ceil(High.GetY())));

        // A cell wider than the relief's own is read at as many points as cells of the relief lie across it.
        const Real32 Fine  = Solid.GetSpacing() * Sqrt(Min(SizeX, SizeZ));
        const UInt32 Count = static_cast<UInt32>(Clamp(Ceil(1.0f / Fine), 1.0f, static_cast<Real32>(kPoints)));

        // A spot of the field is taken back to the relief's own space along the two axes it was set down by.
        const auto Locate = [&](Real32 X, Real32 Z)
        {
            const Vector2 Apart = Vector2(X, Z) - Origin;
            return Vector2(Vector2::Dot(Apart, AxisX) / SizeX, Vector2::Dot(Apart, AxisZ) / SizeZ);
        };

        // A height of the relief is taken to the field's steps where it stands.
        const auto Raise = [&](Vector2 Local, Real32 Height)
        {
            return Matrix4x3::Project(Placement, Vector3(Local.GetX(), Height, Local.GetY())).GetY();
        };

        for (SInt32 Z = FromZ; Z < IntoZ; ++Z)
        {
            for (SInt32 X = FromX; X < IntoX; ++X)
            {
                // The underside is the lowest any point of the cell finds, so a pillar under one corner still counts.
                Real32 Under = kMaximum<Real32>;

                for (UInt32 Row = 0; Row < Count; ++Row)
                {
                    for (UInt32 Column = 0; Column < Count; ++Column)
                    {
                        const Vector2 Local = Locate(X + (Column + 0.5f) / Count, Z + (Row + 0.5f) / Count);
                        Real32        Found = Relief::kNone;

                        Solid.GetHeight(Local, Climb, Found);

                        if (Found != Relief::kNone)
                        {
                            Under = Min(Under, Raise(Local, Found));
                        }
                    }
                }

                // The floor is read at the middle of the cell, eased between the relief's own cells about it.
                const Vector2 Middle = Locate(X + 0.5f, Z + 0.5f);
                Real32        Found  = Relief::kNone;
                const Real32  Height = Solid.GetHeight(Middle, Climb, Found);

                if (Height != Relief::kNone)
                {
                    const Real32 Top = Raise(Middle, Height);

                    AddSlab(X, Z, Area, ToStep(Min(Under, Top)), ToStep(Top));
                }
                else if (const UInt16 Ground = GetFloor(X, Z); Under < static_cast<Real32>(Ground + Headroom))
                {
                    // With no floor laid, the relief only takes away the ground it leaves a body no room on.
                    SetCell(X, Z, kBlocked, Ground);
                }
            }
        }
    }
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    void Field::Stamp(Rect Ground, UInt8 Area, UInt16 Bottom, UInt16 Top)
    {
        // The far side is the last cell the box reaches into, not the one its edge merely touches.
        const SInt32 Border = mBorder;
        const SInt32 FromX  = Max(-Border, static_cast<SInt32>(Floor(Ground.GetMinimumX())));
        const SInt32 FromZ  = Max(-Border, static_cast<SInt32>(Floor(Ground.GetMinimumY())));
        const SInt32 IntoX  = Min(mWidth - Border, static_cast<SInt32>(Ceil(Ground.GetMaximumX())));
        const SInt32 IntoZ  = Min(mDepth - Border, static_cast<SInt32>(Ceil(Ground.GetMaximumY())));

        for (SInt32 Z = FromZ; Z < IntoZ; ++Z)
        {
            for (SInt32 X = FromX; X < IntoX; ++X)
            {
                AddSlab(X, Z, Area, Bottom, Top);
            }
        }
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    void Field::Stamp(Circle Ground, UInt8 Area, UInt16 Bottom, UInt16 Top)
    {
        const Vector2 Middle = Ground.GetCenter();
        const Real32  Radius = Ground.GetRadius();

        const SInt32 Border = mBorder;
        const SInt32 FromX  = Max(-Border, static_cast<SInt32>(Floor(Middle.GetX() - Radius)));
        const SInt32 FromZ  = Max(-Border, static_cast<SInt32>(Floor(Middle.GetY() - Radius)));
        const SInt32 IntoX  = Min(mWidth - Border, static_cast<SInt32>(Ceil(Middle.GetX() + Radius)));
        const SInt32 IntoZ  = Min(mDepth - Border, static_cast<SInt32>(Ceil(Middle.GetY() + Radius)));

        for (SInt32 Z = FromZ; Z < IntoZ; ++Z)
        {
            for (SInt32 X = FromX; X < IntoX; ++X)
            {
                // A round thing takes the cells its circle touches, not the corners of the square that holds it.
                const Vector2 Low(static_cast<Real32>(X), static_cast<Real32>(Z));

                if (Ground.Test(Rect(Low, Low + Vector2(1.0f))))
                {
                    AddSlab(X, Z, Area, Bottom, Top);
                }
            }
        }
    }
}