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

#include "Sweep.hpp"
#include "Collide.hpp"

// -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
// [   CODE   ]
// -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

inline namespace ZyMath
{
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    Bool Sweep::Test(ConstRef<Hull> First, ConstRef<Hull> Second, Vector3 Motion, Ref<Manifold3D> Contact)
    {
        const Vector3 Apart   = First.Center - Second.Center;
        const Vector3 Extents = First.Extents + Second.Extents;
        const Real32  Reach   = First.Radius + Second.Radius;

        Interval Result;

        const Bool Met = NarrowSlab(Apart.GetY(), Extents.GetY(), Motion.GetY(), Vector3::UnitY(), Result)
                      && NarrowGrown(Apart.GetXZ(), Extents.GetXZ(), Reach, Motion.GetXZ(), Result);

        // A pair that already shares a spot has no face to have come in through, which is Collide's business.
        if (!Met || Result.Normal.IsAlmostZero())
        {
            return false;
        }

        Contact.SetNormal(Result.Normal);
        Contact.SetTime(Max(Result.Entry, 0.0f));

        return true;
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    Real32 Sweep::Cast(
        ConstRef<Hull>  First,
        ConstRef<Hull>  Second,
        Vector3         Motion,
        Real32          Skin,
        Ref<Manifold3D> Contact)
    {
        // A pair that already shares a spot is only kept from going deeper, its contact carrying the way out.
        if (Collide::Test(First, Second, Contact))
        {
            return Vector3::Dot(Motion, Contact.GetNormal()) >= 0.0f ? 1.0f : 0.0f;
        }

        if (Test(First, Second, Motion, Contact))
        {
            // The motion stops a skin short, so a shape resting against a face can still be asked to slide along it.
            const Real32 Closing = -Vector3::Dot(Motion, Contact.GetNormal());
            const Real32 Backoff = (Closing > kMinimumReach ? Skin / Closing : 0.0f);

            return Clamp(Contact.GetTime() - Backoff, 0.0f, 1.0f);
        }
        return 1.0f;
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    Bool Sweep::Test(ConstRef<Shape3D> First, ConstRef<Shape3D> Second, Vector3 Motion, Ref<Manifold3D> Contact)
    {
        return Test(Hull::From(First), Hull::From(Second), Motion, Contact);
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    Real32 Sweep::Cast(
        ConstRef<Shape3D> First,
        ConstRef<Shape3D> Second,
        Vector3           Motion,
        Real32            Skin,
        Ref<Manifold3D>   Contact)
    {
        return Cast(Hull::From(First), Hull::From(Second), Motion, Skin, Contact);
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    Bool Sweep::Test(ConstRef<Shape2D> First, ConstRef<Shape2D> Second, Vector2 Motion, Ref<Manifold2D> Contact)
    {
        Manifold3D Meeting;

        if (Test(Hull::From(First), Hull::From(Second), Vector3::FromXZ(Motion), Meeting))
        {
            Contact.SetNormal(Meeting.GetNormal().GetXZ());
            Contact.SetTime(Meeting.GetTime());
            return true;
        }
        return false;
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    Real32 Sweep::Cast(
        ConstRef<Shape2D> First,
        ConstRef<Shape2D> Second,
        Vector2           Motion,
        Real32            Skin,
        Ref<Manifold2D>   Contact)
    {
        Manifold3D Meeting;

        const Real32 Share = Cast(Hull::From(First), Hull::From(Second), Vector3::FromXZ(Motion), Skin, Meeting);

        if (Meeting.IsValid())
        {
            Contact = Manifold2D(Meeting.GetNormal().GetXZ(), Meeting.GetTime(), Meeting.GetDepth());
        }
        return Share;
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    Bool Sweep::NarrowSlab(Real32 Apart, Real32 Reach, Real32 Motion, Vector3 Facing, Ref<Interval> Result)
    {
        // A motion that never travels along the axis lies strictly between the faces the whole way or never does.
        if (Abs(Motion) < kMinimumReach)
        {
            return Abs(Apart) < Reach;
        }

        const Real32 First = (-Reach - Apart) / Motion;
        const Real32 Last  = ( Reach - Apart) / Motion;
        const Real32 Enter = Min(First, Last);
        const Real32 Exit  = Max(First, Last);

        if (Exit < Result.Entry || Enter > Result.Leave)
        {
            return false;
        }

        // Only the last face reached decides the contact, and a face met at the start counts for one resting on it.
        if (Enter >= Result.Entry)
        {
            Result.Entry  = Enter;
            Result.Normal = (Motion > 0.0f ? -Facing : Facing);
        }
        Result.Leave = Min(Result.Leave, Exit);

        return Result.Entry <= Result.Leave;
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    Bool Sweep::NarrowRound(Vector2 Apart, Real32 Reach, Vector2 Motion, Ref<Interval> Result)
    {
        const Real32 Square = Vector2::Dot(Motion, Motion);
        const Real32 Along  = Vector2::Dot(Apart, Motion);
        const Real32 Beyond = Vector2::Dot(Apart, Apart) - Reach * Reach;

        // A motion that never travels on the ground either lies inside the circle the whole way or never does.
        if (Square < kMinimumReach * kMinimumReach)
        {
            return Beyond < 0.0f;
        }

        const Real32 Root = Along * Along - Square * Beyond;

        // A motion that only grazes the circle never enters it, so a shape touching another still slides past.
        if (Root <= 0.0f)
        {
            return false;
        }

        const Real32 Reached = Sqrt(Root);
        const Real32 Enter   = (-Along - Reached) / Square;
        const Real32 Exit    = (-Along + Reached) / Square;

        if (Exit < Result.Entry || Enter > Result.Leave)
        {
            return false;
        }

        if (Enter >= Result.Entry)
        {
            Result.Entry  = Enter;
            Result.Normal = Vector3::FromXZ(Vector2::Normalize(Apart + Motion * Enter));
        }
        Result.Leave = Min(Result.Leave, Exit);

        return Result.Entry <= Result.Leave;
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    Bool Sweep::NarrowGrown(Vector2 Apart, Vector2 Extent, Real32 Reach, Vector2 Motion, Ref<Interval> Result)
    {
        // A rectangle of no size grows into a circle, which needs none of its sides.
        if (Extent.IsAlmostZero())
        {
            return NarrowRound(Apart, Reach, Motion, Result);
        }

        // The rectangle that holds the grown one differs from it only past two of its sides at once.
        const Bool Met = NarrowSlab(Apart.GetX(), Extent.GetX() + Reach, Motion.GetX(), Vector3::UnitX(), Result)
                      && NarrowSlab(Apart.GetY(), Extent.GetY() + Reach, Motion.GetY(), Vector3::UnitZ(), Result);

        if (!Met)
        {
            return false;
        }

        const Vector2 Spot = Apart + Motion * Result.Entry;

        if (Reach <= 0.0f || Abs(Spot.GetX()) <= Extent.GetX() || Abs(Spot.GetY()) <= Extent.GetY())
        {
            return true;
        }

        // A motion that comes in past two sides meets the round corner between them, or nothing at all.
        const Vector2 Corner(Spot.GetX() < 0.0f ? -Extent.GetX() : Extent.GetX(),
                             Spot.GetY() < 0.0f ? -Extent.GetY() : Extent.GetY());
        return NarrowRound(Apart - Corner, Reach, Motion, Result);
    }
}