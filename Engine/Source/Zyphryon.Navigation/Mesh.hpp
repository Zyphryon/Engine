// -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
// Copyright (C) 2021-2026 by Agustin L. Alvarez. All rights reserved.
//
// This work is licensed under the terms of the MIT license.
//
// For a copy, see <https://opensource.org/licenses/MIT>.
// -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

#pragma once

// -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
// [   CODE   ]
// -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

namespace ZyNavigation
{
    /// \brief Represents the walkable floor of one tile as convex polygons over shared vertices.
    class Mesh final
    {
    public:

        /// \brief The most sides a polygon has, which is also the most corners.
        static constexpr UInt32 kSides  = 6;

        /// \brief The value of an unused corner, and of a side that is a wall.
        static constexpr UInt16 kNone   = 0xFFFF;

        /// \brief The bit set on a side that lies on the tile edge, with the index of that edge in the bits below.
        static constexpr UInt16 kPortal = 0x8000;

        /// \brief Represents a corner that polygons may share.
        struct Vertex final
        {
            /// The column of the vertex, in cells from the tile origin.
            UInt16 X = 0;

            /// The height of the vertex, in height steps.
            UInt16 Y = 0;

            /// The row of the vertex, in cells from the tile origin.
            UInt16 Z = 0;
        };

        /// \brief Represents one convex polygon, with all a search reads of it kept side by side.
        struct Polygon final
        {
            /// The index of the vertex at each corner, or \ref kNone past the last.
            Array<UInt16, kSides> Corners = Array(kNone, kNone, kNone, kNone, kNone, kNone);

            /// The polygon past the side starting at each corner, \ref kPortal with an edge, or \ref kNone for a wall.
            Array<UInt16, kSides> Sides   = Array(kNone, kNone, kNone, kNone, kNone, kNone);

            /// The lowest floor height under the polygon, in height steps.
            UInt16                Low     = 0;

            /// The highest floor height under the polygon, in height steps.
            UInt16                High    = 0;

            /// The area of the polygon, as tagged on the cells it was baked from.
            UInt8                 Area    = 0;
        };

    public:

        /// \brief Empties the mesh, keeping its memory for the next tile.
        ZY_INLINE void Clear()
        {
            mVertices.Clear();
            mPolygons.Clear();
        }

        /// \brief Adds a vertex that polygons may share.
        ///
        /// \param X The column of the vertex, in cells from the tile origin.
        /// \param Y The height of the vertex, in height steps.
        /// \param Z The row of the vertex, in cells from the tile origin.
        /// \return The index of the vertex, below \ref kNone.
        ZY_INLINE UInt16 AddVertex(UInt16 X, UInt16 Y, UInt16 Z)
        {
            ZY_ASSERT(mVertices.GetSize() < kNone, "A tile holds at most 65535 corners, so bake it smaller");

            mVertices.Append(X, Y, Z);
            return static_cast<UInt16>(mVertices.GetSize() - 1);
        }

        /// \brief Appends polygons with every corner unused, every side a wall, and every area and height zero.
        ///
        /// \param Count The number of polygons, at most \ref kPortal so no polygon index carries the portal bit.
        ZY_INLINE void Lay(UInt32 Count)
        {
            ZY_ASSERT(Count <= kPortal, "A tile holds at most 32768 polygons, so bake it smaller");

            mPolygons.Fill(Polygon(), Count);
        }

        /// \brief Sets one corner of a polygon and what lies past the side starting at it, after \ref Lay.
        ///
        /// \param Index  The polygon to write, below \ref GetCount.
        /// \param Side   The corner to write, below \ref kSides.
        /// \param Corner The index of the vertex at the corner.
        /// \param Past   The polygon past the side, \ref kPortal with an edge on a tile edge, or \ref kNone for a wall.
        ZY_INLINE void SetSide(UInt32 Index, UInt32 Side, UInt16 Corner, UInt16 Past)
        {
            Ref<Polygon> Each = mPolygons[Index];

            Each.Corners[Side] = Corner;
            Each.Sides[Side]   = Past;
        }

        /// \brief Sets the area of a polygon, after \ref Lay.
        ///
        /// \param Index The polygon to write, below \ref GetCount.
        /// \param Area  The area to set.
        ZY_INLINE void SetArea(UInt32 Index, UInt8 Area)
        {
            mPolygons[Index].Area = Area;
        }

        /// \brief Sets the lowest and highest floor height under a polygon, after \ref Lay.
        ///
        /// \param Index The polygon to write, below \ref GetCount.
        /// \param Low   The lowest floor height under the polygon, in height steps.
        /// \param High  The highest floor height under the polygon, in height steps.
        ZY_INLINE void SetLevel(UInt32 Index, UInt16 Low, UInt16 High)
        {
            Ref<Polygon> Each = mPolygons[Index];

            Each.Low  = Low;
            Each.High = High;
        }

        /// \brief Gets every vertex.
        ///
        /// \return The vertices, in the order they were added.
        ZY_INLINE ConstSpan<Vertex> GetVertices() const
        {
            return mVertices;
        }

        /// \brief Gets every polygon.
        ///
        /// \return The polygons, in the order they were laid.
        ZY_INLINE ConstSpan<Polygon> GetPolygons() const
        {
            return mPolygons;
        }

        /// \brief Gets one polygon.
        ///
        /// \param Index The polygon to read, below \ref GetCount.
        /// \return The polygon, valid until the mesh is cleared or laid again.
        ZY_INLINE ConstRef<Polygon> GetPolygon(UInt32 Index) const
        {
            return mPolygons[Index];
        }

        /// \brief Gets the number of vertices.
        ///
        /// \return The number of vertices.
        ZY_INLINE UInt32 GetCorners() const
        {
            return static_cast<UInt32>(mVertices.GetSize());
        }

        /// \brief Gets the number of polygons.
        ///
        /// \return The number of polygons.
        ZY_INLINE UInt32 GetCount() const
        {
            return static_cast<UInt32>(mPolygons.GetSize());
        }

    private:

        // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
        // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

        Sequence<Vertex>  mVertices;
        Sequence<Polygon> mPolygons;
    };
}