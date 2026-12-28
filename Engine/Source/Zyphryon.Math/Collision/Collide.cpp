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

#include "Collide.hpp"

// -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
// [   CODE   ]
// -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

inline namespace ZyMath
{
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    Bool Collide::Test(ConstRef<Hull> First, ConstRef<Hull> Second, Ref<Manifold3D> Contact)
    {
        const Vector3 Apart   = First.Center - Second.Center;
        const Vector3 Away    = Vector3::Abs(Apart);
        const Vector3 Extents = First.Extents + Second.Extents;
        const Vector3 Room    = Extents - Away;
        const Real32  Reach   = First.Radius + Second.Radius;

        // The radius is added to the box before the distance leaves it, as Sweep does, so both agree on a touch.
        const Real32 Least = Min(Extents.GetX() + Reach - Away.GetX(), Extents.GetZ() + Reach - Away.GetZ());

        if (Least <= 0.0f || Room.GetY() <= 0.0f)
        {
            return false;
        }

        // Past two sides at once the gap runs to the corner between them, judged squared as Sweep does so both agree.
        const Bool   Corner = Room.GetX() < -kEpsilon<Real32> && Room.GetZ() < -kEpsilon<Real32>;
        const Real32 Square = Room.GetXZ().GetLengthSquared();

        if (Corner && Square >= Reach * Reach)
        {
            return false;
        }

        const Real32 Span  = Sqrt(Square);
        const Real32 Depth = Corner ? Reach - Span : Least;

        // The way out is the one it is least deeply into, so the push is the shortest one that frees it.
        if (Room.GetY() < Depth)
        {
            Contact = Manifold3D(Vector3(0.0f, Apart.GetY() < 0.0f ? -1.0f : 1.0f, 0.0f), 0.0f, Room.GetY());
        }
        else if (Corner)
        {
            const Real32 FacingX = Apart.GetX() < 0.0f ? Room.GetX() : -Room.GetX();
            const Real32 FacingZ = Apart.GetZ() < 0.0f ? Room.GetZ() : -Room.GetZ();

            Contact = Manifold3D(Vector3(FacingX, 0.0f, FacingZ) * (1.0f / Span), 0.0f, Depth);
        }
        else if (Room.GetX() <= Room.GetZ())
        {
            Contact = Manifold3D(Vector3(Apart.GetX() < 0.0f ? -1.0f : 1.0f, 0.0f, 0.0f), 0.0f, Depth);
        }
        else
        {
            Contact = Manifold3D(Vector3(0.0f, 0.0f, Apart.GetZ() < 0.0f ? -1.0f : 1.0f), 0.0f, Depth);
        }
        return true;
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    Bool Collide::Test(ConstRef<Shape3D> First, ConstRef<Shape3D> Second, Ref<Manifold3D> Contact)
    {
        return Test(Hull::From(First), Hull::From(Second), Contact);
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    Bool Collide::Test(ConstRef<Shape2D> First, ConstRef<Shape2D> Second, Ref<Manifold2D> Contact)
    {
        Manifold3D Meeting;

        if (Test(Hull::From(First), Hull::From(Second), Meeting))
        {
            Contact = Manifold2D(Meeting.GetNormal().GetXZ(), 0.0f, Meeting.GetDepth());
            return true;
        }
        return false;
    }
}