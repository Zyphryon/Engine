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

#include "Spatializer.hpp"

// -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
// [   CODE   ]
// -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

namespace ZyAudio
{
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    static Real32 Attenuate(Attenuation Model, Real32 Distance, Real32 Inner, Real32 Outer)
    {
        if (Distance <= Inner)
        {
            return 1.0f;
        }

        if (Distance >= Outer)
        {
            return 0.0f;
        }
        if (Model == Attenuation::Linear)
        {
            return InverseLerp(Outer, Inner, Distance);
        }

        Real32 Value = Inner / Distance;
        Real32 Floor = Inner / Outer;

        if (Model == Attenuation::Exponential)
        {
            Value *= Value;
            Floor *= Floor;
        }
        return InverseLerp(Floor, 1.0f, Value);
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    static Real32 Cone(Vector3 Forward, Vector3 Direction, Angle Inner, Angle Outer, Real32 Gain)
    {
        if (Inner.GetRadians() >= kTwoPI<Real32> || Gain == 1.0f)
        {
            return 1.0f;
        }

        const Real32 Cosine    = Clamp(Vector3::Dot(Forward, Direction), -1.0f, 1.0f);
        const Real32 Radians   = Angle::FromCosine(Cosine).GetRadians();
        const Real32 HalfInner = Inner.GetRadians() * 0.5f;
        const Real32 HalfOuter = Outer.GetRadians() * 0.5f;

        if (Radians <= HalfInner)
        {
            return 1.0f;
        }
        if (Radians >= HalfOuter)
        {
            return Gain;
        }

        return Lerp(1.0f, Gain, InverseLerp(HalfInner, HalfOuter, Radians));
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    Vector2 Spatializer::Compute(Vector3 Position, Vector3 Forward, ConstRef<Emitter> Emitter) const
    {
        const Vector3 Delta    = Position - mPosition;
        const Real32  Distance = Delta.GetLength();

        // A source on top of the listener has no direction, so it plays centered.
        if (Distance < kEpsilon<Real32>)
        {
            return Vector2(0.70710678f);
        }

        Real32 Gain = Attenuate(Emitter.GetAttenuation(), Distance, Emitter.GetInnerRadius(), Emitter.GetOuterRadius());

        if (Gain == 0.0f)
        {
            return Vector2();
        }

        const Vector3 Normal = Delta / Distance;
        Gain *= Cone(Forward, -Normal, Emitter.GetInnerAngle(), Emitter.GetOuterAngle(), Emitter.GetOuterGain());
        Gain *= Cone(mForward, Normal, mInnerAngle, mOuterAngle, mOuterGain);

        // Pan left or right, keeping the same loudness across the sweep.
        const Real32 Pan = Clamp((Vector3::Dot(Normal, mRight) + 1.0f) * 0.5f, 0.0f, 1.0f);
        return Vector2(Sqrt(1.0f - Pan) * Gain, Sqrt(Pan) * Gain);
    }
}