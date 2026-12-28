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

#include "Zyphryon.Math/Geometry/Cylinder.hpp"

// -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
// [   CODE   ]
// -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

inline namespace ZyMath
{
    /// \brief Represents any one of the volumes a collision is asked about, an axis-aligned box or an upright cylinder.
    using Shape3D = Variant<Box, Cylinder>;

    /// \brief Represents any one of the flat shapes a collision is asked about, an axis-aligned rectangle or a circle.
    using Shape2D = Variant<Rect, Circle>;

    /// \brief Describes any shape as a box grown by a radius across the ground, which rounds its corners off.
    struct Hull final
    {
        /// The middle of the shape, which lies on the ground for a flat one.
        Vector3 Center;

        /// The half-size of the box, zero across the ground for a round shape and endless in height for a flat one.
        Vector3 Extents;

        /// The radius the box is grown by across the ground, or zero for square corners.
        Real32  Radius = 0.0f;

        /// \brief Describes a volume as a hull.
        ///
        /// \param Volume The box or the cylinder to describe.
        /// \return The hull that fills the same space as the volume.
        ZY_INLINE static Hull From(ConstRef<Shape3D> Volume)
        {
            if (const ConstPtr<Cylinder> Round = Volume.TryGet<Cylinder>())
            {
                return Hull(Round->GetCenter(), Vector3(0.0f, Round->GetExtent(), 0.0f), Round->GetRadius());
            }

            ConstRef<Box> Square = Volume.Get<Box>();
            return Hull(Square.GetCenter(), Square.GetExtents(), 0.0f);
        }

        /// \brief Describes a flat shape as a hull, whose height never ends and so decides nothing.
        ///
        /// \param Area The rectangle or the circle to describe.
        /// \return The hull that covers the same ground as the shape, the y of its plane laid along z.
        ZY_INLINE static Hull From(ConstRef<Shape2D> Area)
        {
            constexpr Real32 kHeight = kInfinity<Real32>;

            if (const ConstPtr<Circle> Round = Area.TryGet<Circle>())
            {
                return Hull(Vector3::FromXZ(Round->GetCenter()), Vector3(0.0f, kHeight, 0.0f), Round->GetRadius());
            }

            ConstRef<Rect> Square = Area.Get<Rect>();
            return Hull(Vector3::FromXZ(Square.GetCenter()), Vector3::FromXZ(Square.GetSize() * 0.5f, kHeight), 0.0f);
        }
    };
}