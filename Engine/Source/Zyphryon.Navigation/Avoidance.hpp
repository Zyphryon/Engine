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

#include "Zyphryon.Math/Vector2.hpp"

// -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
// [   CODE   ]
// -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

namespace ZyNavigation
{
    /// \brief Represents the lean that carries a walking body round the bodies it is about to meet.
    class Avoidance final
    {
    public:

        /// \brief Represents how readily a body leans out of another's way.
        struct Recipe final
        {
            /// The room a body wants between its own edge and another's before it stops leaning, in world units.
            Real32 Room  = 0.75f;

            /// The time ahead a body watches for one it would meet, in seconds.
            Real32 Ahead = 0.90f;

            /// The most a body leans off another, against a way of one, so a lean bends a road and never picks one.
            Real32 Lean  = 0.90f;

            /// The least a lean lies across a way to count as having a side to it, under which a body bears right.
            Real32 Tie   = 0.05f;
        };

    public:

        /// \brief Constructs the lean of a body that has met nobody yet.
        ///
        /// \param Position The place the body stands at, in any frame the others are given in too.
        /// \param Heading  The way the body walks, of length one.
        /// \param Pace     The speed the body walks at, in world units a second.
        /// \param Girth    The reach of the body from its middle, in world units.
        /// \param Recipe   The settings the body leans by.
        ZY_INLINE Avoidance(Vector2 Position, Vector2 Heading, Real32 Pace, Real32 Girth, ConstRef<Recipe> Recipe)
            : mRecipe   { Recipe },
              mPosition { Position },
              mHeading  { Heading },
              mPace     { Pace },
              mGirth    { Girth }
        {
        }

        /// \brief Gets how far round the body another has to be looked for.
        ///
        /// \return The reach, as far as two bodies at this one's pace close in the time it watches ahead.
        ZY_INLINE Real32 GetReach() const
        {
            return mGirth + mRecipe.Room + mRecipe.Ahead * mPace * 2.0f;
        }

        /// \brief Leans the body off another it would meet, by how soon and how closely the two would pass.
        ///
        /// \param Position The place the other stands at.
        /// \param Velocity The way the other moves, in world units a second.
        /// \param Girth    The reach of the other from its middle, in world units.
        ZY_INLINE void Add(Vector2 Position, Vector2 Velocity, Real32 Girth)
        {
            const Vector2 Apart = Position - mPosition;

            // How the gap is changing is all that decides whether they meet.
            const Vector2 Closing = Velocity - mHeading * mPace;
            const Real32  Nearing = Vector2::Dot(Apart, Closing);
            const Real32  Rate    = Vector2::Dot(Closing, Closing);

            // Drawing apart or keeping their distance, nothing is coming.
            if (Nearing >= 0.0f || Rate <= 0.0f)
            {
                return;
            }

            // A pair that passes clear is left alone however close, and one that does not is leaned on by how soon.
            const Real32  When   = -Nearing / Rate;
            const Vector2 Meet   = Apart + Closing * When;
            const Real32  Miss   = Meet.GetLength();
            const Real32  Wanted = mGirth + Girth + mRecipe.Room;

            if (When > mRecipe.Ahead || Miss >= Wanted)
            {
                return;
            }

            const Real32 Press = (1.0f - When / mRecipe.Ahead) * ((Wanted - Miss) / Wanted);

            // Leaned off where the two would meet, and off the other itself when they would meet square on.
            mLean = mLean - (Miss > mRecipe.Tie
                ?  Meet * (Press / Miss)
                : Apart * (Press / Max(Apart.GetLength(), mRecipe.Tie)));
        }

        /// \brief Gets the lean gathered so far, which is added to the body's heading before it is walked.
        ///
        /// \return The lean, across the heading alone and never longer than the recipe lets a body lean.
        ZY_INLINE Vector2 GetLean() const
        {
            // Only the part across the way carries a body round, since the part along it would just slow it down.
            const Vector2 Side   = Vector2::Perpendicular(mHeading);
            const Real32  Across = Vector2::Dot(mLean, Side);

            // Met square on there is no side to it, so every body bears to its own right and head-on pairs pass.
            const Real32 Bear = (Abs(Across) > mRecipe.Tie)
                ? Across
                : (Vector2::Dot(mLean, mHeading) < 0.0f) ? mLean.GetLength() : 0.0f;

            return Side * Clamp(Bear, -mRecipe.Lean, mRecipe.Lean);
        }

    private:

        // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
        // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

        Recipe  mRecipe;
        Vector2 mPosition;
        Vector2 mHeading;
        Real32  mPace;
        Real32  mGirth;
        Vector2 mLean;
    };
}