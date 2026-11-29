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

#include "Relief.hpp"
#include "Zyphryon.Math/Geometry/Circle.hpp"

// -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
// [   CODE   ]
// -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

namespace ZyNavigation
{
    /// \brief Represents one tile and its border as a grid of cells, each with a ground and the slabs over it.
    class ZY_API Field final
    {
    public:

        /// \brief The area of a ground or slab top that nothing may stand on.
        static constexpr UInt8 kBlocked = 0;

        /// \brief Represents a solid block over the ground of a cell, whose top is a floor of its own.
        struct Slab final
        {
            /// The row-major index of the cell the slab stands over.
            UInt32 Cell   = 0;

            /// The height of the underside in height steps, which caps the headroom of the floor below.
            UInt16 Bottom = 0;

            /// The height of the top in height steps, at or above the underside.
            UInt16 Top    = 0;

            /// The area of the top, or \ref kBlocked when the slab is only an obstacle.
            UInt8  Area   = kBlocked;
        };

    public:

        /// \brief Constructs an empty field.
        ZY_INLINE Field()
            : mWidth  { 0 },
              mDepth  { 0 },
              mBorder { 0 }
        {
        }

        /// \brief Resizes the field and clears it, leaving every cell blocked with its ground at zero and no slab.
        ///
        /// \param Width  The number of cells of the tile along x, the border not counted.
        /// \param Depth  The number of cells of the tile along z, the border not counted.
        /// \param Border The cells kept round the tile, the radius plus one where tiles meet, or plus two with a slope.
        ZY_INLINE void Reset(UInt16 Width, UInt16 Depth, UInt16 Border)
        {
            mWidth  = static_cast<UInt16>(Width + 2 * Border);
            mDepth  = static_cast<UInt16>(Depth + 2 * Border);
            mBorder = Border;

            mAreas.Resize(static_cast<UInt>(mWidth) * mDepth);
            mFloors.Resize(static_cast<UInt>(mWidth) * mDepth);
            mSlabs.Clear();
        }

        /// \brief Gets the number of cells along x.
        ///
        /// \return The number of cells along x, border included.
        ZY_INLINE UInt16 GetWidth() const
        {
            return mWidth;
        }

        /// \brief Gets the number of cells along z.
        ///
        /// \return The number of cells along z, border included.
        ZY_INLINE UInt16 GetDepth() const
        {
            return mDepth;
        }

        /// \brief Gets the number of cells kept round the tile.
        ///
        /// \return The width of the border, in cells.
        ZY_INLINE UInt16 GetBorder() const
        {
            return mBorder;
        }

        /// \brief Sets the area and height of the ground of one cell.
        ///
        /// \param X     The column of the cell from the tile's first, the border running below zero and past the last.
        /// \param Z     The row of the cell from the tile's first, the border running below zero and past the last.
        /// \param Area  The area of the ground, or \ref kBlocked when nothing may stand on it.
        /// \param Floor The height of the ground, in height steps.
        ZY_INLINE void SetCell(SInt32 X, SInt32 Z, UInt8 Area, UInt16 Floor)
        {
            const UInt32 Index = GetIndex(X, Z);

            mAreas[Index]  = Area;
            mFloors[Index] = Floor;
        }

        /// \brief Gets the height of the ground of one cell.
        ///
        /// \param X The column of the cell from the tile's first, the border running below zero and past the last.
        /// \param Z The row of the cell from the tile's first, the border running below zero and past the last.
        /// \return The height of the ground, in height steps.
        ZY_INLINE UInt16 GetFloor(SInt32 X, SInt32 Z) const
        {
            return mFloors[GetIndex(X, Z)];
        }

        /// \brief Adds a solid block over the ground of one cell, such as a piece of bridge or a stair step.
        ///
        /// \param X      The column of the cell from the tile's first, the border running below zero and past the last.
        /// \param Z      The row of the cell from the tile's first, the border running below zero and past the last.
        /// \param Area   The area of the top, or \ref kBlocked when the slab is only an obstacle.
        /// \param Bottom The height of the underside in height steps, which caps the headroom of the floor below.
        /// \param Top    The height of the top in height steps, at or above the underside.
        ZY_INLINE void AddSlab(SInt32 X, SInt32 Z, UInt8 Area, UInt16 Bottom, UInt16 Top)
        {
            mSlabs.Append(GetIndex(X, Z), Bottom, Top, Area);
        }

        /// \brief Stamps a relief set down over the field, as a slab from underside to floor on each cell it lays one.
        ///
        /// \param Solid     The relief to stamp, set down upright, which is turned about its height and nothing else.
        /// \param Placement The matrix from the relief's own space to cells from the tile's first and height steps.
        /// \param Area      The area of the floors the relief lays.
        /// \param Climb     The highest step between two of its floors eased into one height, in the relief's own units.
        /// \param Headroom  The room a body needs, in height steps, under which ground it lays no floor over is blocked.
        void Stamp(ConstRef<Relief> Solid, ConstRef<Matrix4x3> Placement, UInt8 Area, Real32 Climb, UInt16 Headroom);

        /// \brief Stamps a box as a slab over every cell its ground reaches into.
        ///
        /// \param Ground The ground the box covers, in cells from the tile's first.
        /// \param Area   The area of the top, or \ref kBlocked when the box is only an obstacle.
        /// \param Bottom The height of the underside in height steps, which caps the headroom of the floor below.
        /// \param Top    The height of the top in height steps, at or above the underside.
        void Stamp(Rect Ground, UInt8 Area, UInt16 Bottom, UInt16 Top);

        /// \brief Stamps a cylinder as a slab over every cell its circle touches.
        ///
        /// \param Ground The circle the cylinder covers, in cells from the tile's first.
        /// \param Area   The area of the top, or \ref kBlocked when the cylinder is only an obstacle.
        /// \param Bottom The height of the underside in height steps, which caps the headroom of the floor below.
        /// \param Top    The height of the top in height steps, at or above the underside.
        void Stamp(Circle Ground, UInt8 Area, UInt16 Bottom, UInt16 Top);

        /// \brief Gets the area of the ground of every cell, in row-major order.
        ///
        /// \return The areas, one per cell.
        ZY_INLINE ConstSpan<UInt8> GetAreas() const
        {
            return mAreas;
        }

        /// \brief Gets the height of the ground of every cell, in row-major order.
        ///
        /// \return The heights in height steps, one per cell.
        ZY_INLINE ConstSpan<UInt16> GetFloors() const
        {
            return mFloors;
        }

        /// \brief Gets every slab, in the order they were added.
        ///
        /// \return The slabs, empty when the field holds only ground.
        ZY_INLINE ConstSpan<Slab> GetSlabs() const
        {
            return mSlabs;
        }

    private:

        /// \brief The most points a cell is read at along each of its sides, however fine the relief stamped on it.
        static constexpr UInt32 kPoints = 4;

        /// \brief Puts a height into the step a cell stores it as, the nearest one within what a cell holds.
        ///
        /// \param Height The height, in height steps.
        /// \return The step, kept within what a cell holds.
        ZY_INLINE static UInt16 ToStep(Real32 Height)
        {
            return static_cast<UInt16>(Clamp(Round(Height), 0.0f, static_cast<Real32>(kMaximum<UInt16>)));
        }

        /// \brief Gets where a cell stands among the cells, the border included.
        ///
        /// \param X The column of the cell from the tile's first.
        /// \param Z The row of the cell from the tile's first.
        /// \return The row-major index of the cell.
        ZY_INLINE UInt32 GetIndex(SInt32 X, SInt32 Z) const
        {
            return static_cast<UInt32>(Z + mBorder) * mWidth + static_cast<UInt32>(X + mBorder);
        }

    private:

        // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
        // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

        UInt16           mWidth;
        UInt16           mDepth;
        UInt16           mBorder;
        Sequence<UInt8>  mAreas;
        Sequence<UInt16> mFloors;
        Sequence<Slab>   mSlabs;
    };
}