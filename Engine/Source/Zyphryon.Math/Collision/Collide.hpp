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

#include "Manifold.hpp"
#include "Shape.hpp"

// -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
// [   CODE   ]
// -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

inline namespace ZyMath
{
    /// \brief Provides the tests for whether two shapes standing where they are meet, and the shortest way out.
    class ZY_API Collide final
    {
    public:

        /// \brief Checks whether two hulls overlap, and the shortest way one leaves the other by.
        ///
        /// \param First   The hull to be pushed clear.
        /// \param Second  The hull it is stuck in.
        /// \param Contact Receives the way out and the depth with no time, untouched when the two are clear.
        /// \return `true` if the two overlap, `false` when they are apart or only touch.
        static Bool Test(ConstRef<Hull> First, ConstRef<Hull> Second, Ref<Manifold3D> Contact);

        /// \brief Checks whether two volumes of any kind overlap, and the shortest way one leaves the other by.
        ///
        /// \param First   The volume to be pushed clear.
        /// \param Second  The volume it is stuck in.
        /// \param Contact Receives the way out and the depth with no time, untouched when the two are clear.
        /// \return `true` if the two overlap, `false` when they are apart or only touch.
        static Bool Test(ConstRef<Shape3D> First, ConstRef<Shape3D> Second, Ref<Manifold3D> Contact);

        /// \brief Checks whether two flat shapes of any kind overlap, and the shortest way one leaves the other by.
        ///
        /// \param First   The shape to be pushed clear.
        /// \param Second  The shape it is stuck in.
        /// \param Contact Receives the way out and the depth with no time, untouched when the two are clear.
        /// \return `true` if the two overlap, `false` when they are apart or only touch.
        static Bool Test(ConstRef<Shape2D> First, ConstRef<Shape2D> Second, Ref<Manifold2D> Contact);
    };
}