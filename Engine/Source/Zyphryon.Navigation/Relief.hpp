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

#include "Zyphryon.Math/Geometry/Box.hpp"

// -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
// [   CODE   ]
// -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

namespace ZyNavigation
{
    /// \brief Represents the floors a solid lays to be walked on, as a grid of cells in the solid's own space.
    class Relief final
    {
    public:

        /// \brief The floor a cell holds where the solid lays nothing to stand on.
        static constexpr Real32 kNone = -kMaximum<Real32>;

        /// \brief Represents what the solid holds over one cell of the grid.
        struct Cell final
        {
            /// The height of the floor in the solid's own space, or \ref kNone where the cell lays none.
            Real32 Floor     = kNone;

            /// The height of the lowest face over the cell, or \ref kNone where the solid has none.
            Real32 Underside = kNone;
        };

        /// \brief Represents how the floors are worked out of the faces of a solid.
        struct Recipe final
        {
            /// The width of one cell, in the units the faces are given in.
            Real32 Spacing  = 0.25f;

            /// The steepest face a body stands on, as its rise across one unit of ground, or zero for any.
            Real32 Slope    = 1.0f;

            /// The headroom a body needs over a floor, in the units the faces are given in.
            Real32 Headroom = 2.0f;
        };

    public:

        /// \brief Constructs an empty relief.
        ZY_INLINE Relief()
            : mSpacing { 0.0f },
              mWidth   { 0 },
              mDepth   { 0 }
        {
        }

        /// \brief Bakes the faces of a solid into floors, each cell taking the lowest face with headroom over it.
        ///
        /// \param Faces  The corners of every face in the solid's own space, three a face, clockwise from its front.
        /// \param Recipe The settings the faces are baked with.
        void Bake(ConstSpan<Vector3> Faces, ConstRef<Recipe> Recipe);

        /// \brief Gets the corner the cells are counted from.
        ///
        /// \return The corner of cell zero, in the solid's own space, across its x and z axes.
        ZY_INLINE Vector2 GetCorner() const
        {
            return mCorner;
        }

        /// \brief Gets the width of one cell.
        ///
        /// \return The width, in the units the faces were given in, zero before the first bake.
        ZY_INLINE Real32 GetSpacing() const
        {
            return mSpacing;
        }

        /// \brief Gets the number of cells along x.
        ///
        /// \return The width of the relief, in cells.
        ZY_INLINE UInt16 GetWidth() const
        {
            return mWidth;
        }

        /// \brief Gets the number of cells along z.
        ///
        /// \return The depth of the relief, in cells.
        ZY_INLINE UInt16 GetDepth() const
        {
            return mDepth;
        }

        /// \brief Gets what the solid holds over one cell.
        ///
        /// \param X The column of the cell, below the width.
        /// \param Z The row of the cell, below the depth.
        /// \return The floor and the underside of the cell.
        ZY_INLINE Cell GetCell(UInt32 X, UInt32 Z) const
        {
            return mCells[Z * mWidth + X];
        }

        /// \brief Gets what the solid holds at a position.
        ///
        /// \param Spot The horizontal position, in the solid's own space.
        /// \return The floor and the underside of the cell under it, both \ref kNone off the grid.
        ZY_INLINE Cell GetCell(Vector2 Spot) const
        {
            if (mCells.IsEmpty())
            {
                return Cell();
            }

            const Vector2 Cells = (Spot - mCorner) / mSpacing;
            const SInt32  X     = static_cast<SInt32>(Floor(Cells.GetX()));
            const SInt32  Z     = static_cast<SInt32>(Floor(Cells.GetY()));

            return (X >= 0 && Z >= 0 && X < mWidth && Z < mDepth) ? mCells[Z * mWidth + X] : Cell();
        }

        /// \brief Gets what the solid holds over every cell, in row-major order.
        ///
        /// \return The floor and the underside of each cell.
        ZY_INLINE ConstSpan<Cell> GetCells() const
        {
            return mCells;
        }

        /// \brief Gets the box round every face the relief was baked from.
        ///
        /// \return The box in the solid's own space, empty before the first bake.
        ZY_INLINE Box GetBounds() const
        {
            return mBounds;
        }

        /// \brief Gets the floor height under a position, eased between the floors of the cells about it.
        ///
        /// \param Spot      The horizontal position, in the solid's own space.
        /// \param Climb     The highest step between two neighbouring floors that is eased, so a wall stays a wall.
        /// \param Underside Receives the height of the lowest face over the position, or \ref kNone with no face there.
        /// \return The floor height in the solid's own space, or \ref kNone where the solid lays none.
        Real32 GetHeight(Vector2 Spot, Real32 Climb, Ref<Real32> Underside) const;

        /// \brief Serializes the state of the object to or from the specified archive.
        ///
        /// \param Archive The archive to serialize the object with.
        template<typename Serializer>
        ZY_INLINE void Serialize(Serializer Archive)
        {
            Archive.Serialize(mBounds);
            Archive.Serialize(mCorner);
            Archive.Serialize(mSpacing);
            Archive.Serialize(mWidth);
            Archive.Serialize(mDepth);
            Archive.Serialize(mCells);
        }

    private:

        /// \brief The points a cell is read at along each of its sides, so a floor narrower than a cell is found.
        static constexpr UInt32 kPoints = 3;

        /// \brief The height two faces lie within to count as one, as both sides of a thin board do.
        static constexpr Real32 kSkin   = 0.05f;

        /// \brief Represents a face found over a point of the grid.
        struct Hit final
        {
            /// The point of the grid the face lies over, in row-major order.
            UInt32 Point;

            /// The height the face lies at over the point, in the solid's own space.
            Real32 Height;

            /// `true` when the face is turned up and level enough to stand on, `false` otherwise.
            Bool   Flat;
        };

    private:

        // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
        // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

        Box            mBounds;
        Vector2        mCorner;
        Real32         mSpacing;
        UInt16         mWidth;
        UInt16         mDepth;
        Sequence<Cell> mCells;
    };
}