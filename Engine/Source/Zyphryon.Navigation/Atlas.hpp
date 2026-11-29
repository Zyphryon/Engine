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

#include "Baker.hpp"
#include "Finder.hpp"

// -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
// [   CODE   ]
// -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

namespace ZyNavigation
{
    /// \brief Represents the floor of a world kept tile by tile, baked again where it changed and asked in world units.
    class ZY_API Atlas final
    {
    public:

        /// \brief Represents how a world's own units lie on the cells and height steps its floor is kept in.
        struct Scale final
        {
            /// The width of a tile along each axis, in cells.
            UInt32 Span = 64;

            /// The width of one cell, in world units.
            Real32 Cell = 1.0f;

            /// The height of one height step, in world units.
            Real32 Step = 1.0f;

            /// The height that height step zero stands at, in world units.
            Real32 Base = 0.0f;
        };

        /// \brief The function that writes the ground of a tile and what stands on it, `false` when no tile lies there.
        using Filler = Delegate<Bool(SInt32 X, SInt32 Z, Ref<Field> Ground, Ref<Baker::Recipe> Recipe)>;

    public:

        /// \brief Constructs an empty atlas.
        ZY_INLINE Atlas()
            : mBorder { 0 }
        {
        }

        /// \brief Empties the atlas and sets how its tiles are filled, baked and measured.
        ///
        /// \param Scale  The way world units lie on cells and height steps.
        /// \param Recipe The settings every tile is baked with, whose climb is also the most two tiles join across.
        /// \param Fill   The function asked for a tile's cells whenever the tile is baked.
        void Reset(ConstRef<Scale> Scale, ConstRef<Baker::Recipe> Recipe, AnyRef<Filler> Fill);

        /// \brief Sets the cost of crossing one cell of an area, which routes are weighed by.
        ///
        /// \param Area The area to set, as tagged on the cells of a field.
        /// \param Cost The cost of crossing one cell, above zero, where plain ground costs one.
        ZY_INLINE void SetCost(UInt8 Area, Real32 Cost)
        {
            mChart.SetCost(Area, Cost);
        }

        /// \brief Marks a tile to be baked again at the next update, as when its ground or something on it changed.
        ///
        /// \param X The column of the tile, in tiles.
        /// \param Z The row of the tile, in tiles.
        void Soil(SInt32 X, SInt32 Z);

        /// \brief Takes a tile off the atlas at once, and forgets that it was to be baked.
        ///
        /// \param X The column of the tile, in tiles.
        /// \param Z The row of the tile, in tiles.
        void Remove(SInt32 X, SInt32 Z);

        /// \brief Bakes the tiles marked, the ones marked first before the rest.
        ///
        /// \param Budget The most tiles to bake now, so a world that changed all over is spread over several calls.
        /// \return The number of tiles still waiting to be baked.
        UInt32 Update(UInt32 Budget);

        /// \brief Gets the chart the tiles are laid on.
        ///
        /// \return The chart, which works in cells and height steps.
        ZY_INLINE ConstRef<Chart> GetChart() const
        {
            return mChart;
        }

        /// \brief Checks whether a spot stands on the floor.
        ///
        /// \param Anchor The tile the spot is counted from, whose corner is the origin.
        /// \param Spot   The spot in world units from the anchor, at its own height or \ref Chart::kTopmost.
        /// \param Slack  The farthest the spot may lie off the floor and still count, in world units.
        /// \return `true` if the floor lies within the slack of the spot, `false` otherwise.
        Bool Contains(IntVector2 Anchor, Vector3 Spot, Real32 Slack) const;

        /// \brief Picks a spot of the floor within a circle, which is not checked to be reachable from its middle.
        ///
        /// \param Anchor The tile the middle is counted from, whose corner is the origin.
        /// \param Middle The middle of the circle in world units from the anchor, at its own height.
        /// \param Radius The radius of the circle, in world units.
        /// \param Roll   The two numbers from zero to one the spot is picked by, which the caller rolls.
        /// \param Spot   Receives the spot picked, on the floor and in world units from the anchor.
        /// \return `true` if the roll fell on the floor inside the circle, `false` when another roll has to be tried.
        Bool Scatter(IntVector2 Anchor, Vector3 Middle, Real32 Radius, Vector2 Roll, Ref<Vector3> Spot) const;

        /// \brief Checks whether a body may walk straight from one spot to another without leaving the floor.
        ///
        /// \param Work   The finder whose buffers the walk uses, one of the caller's own.
        /// \param Anchor The tile both spots are counted from, whose corner is the origin.
        /// \param From   The spot walked from in world units from the anchor, which picks the floor that is walked.
        /// \param Into   The spot walked to in world units from the anchor, whose height is not read.
        /// \return `true` if nothing stands in the straight way, `false` when a wall does or the start is off the floor.
        Bool IsClear(Ref<Finder> Work, IntVector2 Anchor, Vector3 From, Vector3 Into) const;

        /// \brief Finds a way between two spots, as the corners to walk straight between.
        ///
        /// \param Work   The finder whose buffers the search uses, one of the caller's own.
        /// \param Anchor The tile both spots and the corners found are counted from, best the one set out from.
        /// \param From   The spot to start from, in world units from the anchor.
        /// \param Into   The spot to reach, in world units from the anchor, at its own height or \ref Chart::kTopmost.
        /// \param Reach  The farthest either spot may lie off the floor and still be moved onto it, in world units.
        /// \param Limit  The most polygons to expand before settling for the one nearest the goal, or zero for none.
        /// \param Way    Receives the corners of the way in world units from the anchor, or nothing when none is.
        /// \return The part of the way found, from none through the spot nearest the goal to the goal itself.
        Finder::Outcome Find(
            Ref<Finder>      Work,
            IntVector2       Anchor,
            Vector3          From,
            Vector3          Into,
            Real32           Reach,
            UInt32           Limit,
            Ref<Finder::Way> Way) const;

    private:

        /// \brief Takes a spot from world units to the cells and height steps the chart works in.
        ///
        /// \param Spot The spot in world units, whose height may be \ref Chart::kTopmost and is then kept.
        /// \return The spot in cells, at its height in height steps.
        ZY_INLINE Vector3 ToChart(Vector3 Spot) const
        {
            const Bool   Top    = (Spot.GetY() == Chart::kTopmost);
            const Real32 Height = Top ? Spot.GetY() : (Spot.GetY() - mScale.Base) / mScale.Step;

            return Vector3(Spot.GetX() / mScale.Cell, Height, Spot.GetZ() / mScale.Cell);
        }

        /// \brief Takes a spot from the cells and height steps the chart works in to world units.
        ///
        /// \param Spot The spot in cells, at its height in height steps.
        /// \return The spot in world units.
        ZY_INLINE Vector3 ToWorld(Vector3 Spot) const
        {
            const Real32 Height = Spot.GetY() * mScale.Step + mScale.Base;

            return Vector3(Spot.GetX() * mScale.Cell, Height, Spot.GetZ() * mScale.Cell);
        }

        /// \brief Packs the coordinates of a tile into one value.
        ///
        /// \param X The column of the tile, in tiles.
        /// \param Z The row of the tile, in tiles.
        /// \return The value, the column in the high half and the row in the low half.
        ZY_INLINE static UInt64 GetKey(SInt32 X, SInt32 Z)
        {
            return (static_cast<UInt64>(static_cast<UInt32>(X)) << 32) | static_cast<UInt32>(Z);
        }

    private:

        // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
        // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

        Scale            mScale;
        Baker::Recipe    mRecipe;
        Filler           mFill;
        UInt16           mBorder;
        Field            mField;
        Baker            mBaker;
        Chart            mChart;
        Sequence<UInt64> mSoiled;
    };
}