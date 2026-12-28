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

#include "Skeleton3D.hpp"

// -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
// [   CODE   ]
// -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

namespace ZyRender
{
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    Skeleton3D::Skeleton3D(AnyRef<ZyContent::Uri> Key)
        : AbstractResource { Move(Key) }
    {
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    void Skeleton3D::SetBones(AnyRef<Sequence<Bone>> Bones)
    {
        mBones = Move(Bones);

        mRegistry.Clear();
        mRegistry.Reserve(mBones.GetSize());

        for (UInt Index = 0; Index < mBones.GetSize(); ++Index)
        {
            ZY_ASSERT(mBones[Index].Parent < static_cast<SInt16>(Index),
                "Skeleton bones must be ordered so that a parent precedes every child naming it");

            mRegistry.Assign(mBones[Index].Name, static_cast<UInt16>(Index));
        }

        mRest.Resize(mBones.GetSize());

        // Bones are sorted parents-first, so each world transform can compose in place from one already written.
        for (UInt Index = 0; Index < mBones.GetSize(); ++Index)
        {
            ConstRef<Bone> Entry = mBones[Index];

            const Matrix4x3 Local = Matrix4x3::FromTransform(Entry.Position, Entry.Scale, Entry.Rotation);

            if (Entry.Parent == kRoot)
            {
                mRest[Index] = Local;
            }
            else
            {
                mRest[Index] = mRest[Entry.Parent] * Local;
            }
        }

        // Folding in each bone's inverse bind pose turns the world transforms into skinning matrices.
        for (UInt Index = 0; Index < mBones.GetSize(); ++Index)
        {
            mRest[Index] *= mBones[Index].Inverse;
        }
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    void Skeleton3D::Rest(ConstRef<Pose> Output) const
    {
        ZY_ASSERT(Output.GetSize() >= mBones.GetSize(), "Rest pose output must have room for every bone");

        for (UInt Index = 0; Index < mBones.GetSize(); ++Index)
        {
            ConstRef<Bone> Entry = mBones[Index];

            Output.Position[Index] = Entry.Position;
            Output.Scale[Index]    = Entry.Scale;
            Output.Rotation[Index] = Entry.Rotation;
        }
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    void Skeleton3D::Compose(ConstRef<Pose> Local, Span<Matrix4x3> Output) const
    {
        ZY_ASSERT(Local.GetSize()  >= mBones.GetSize() && Output.GetSize() >= mBones.GetSize(),
            "Pose composition needs a local transform and an output slot for every bone");

        for (UInt Index = 0; Index < mBones.GetSize(); ++Index)
        {
            const Matrix4x3 Transform
                = Matrix4x3::FromTransform(Local.Position[Index], Local.Scale[Index], Local.Rotation[Index]);

            // The parent was reached first, so one multiply takes the bone into skeleton space.
            if (const SInt16 Owner = mBones[Index].Parent; Owner == kRoot)
            {
                Output[Index] = Transform;
            }
            else
            {
                Output[Index] = Output[Owner] * Transform;
            }
        }
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    void Skeleton3D::Skin(Span<Matrix4x3> Palette) const
    {
        ZY_ASSERT(Palette.GetSize() >= mBones.GetSize(), "Bind palette needs an output slot for every bone");

        // The rest pose never changes once the bones are set, so its palette was worked out with them.
        for (UInt Index = 0; Index < mRest.GetSize(); ++Index)
        {
            Palette[Index] = mRest[Index];
        }
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    void Skeleton3D::Skin(ConstSpan<Matrix4x3> Composed, Span<Matrix4x3> Palette) const
    {
        ZY_ASSERT(Composed.GetSize() >= mBones.GetSize() && Palette.GetSize() >= mBones.GetSize(),
            "Skinning needs a composed transform and an output slot for every bone");

        // Each slot reads only its own composed transform, so the palette may alias the pose it folds.
        for (UInt Index = 0; Index < mBones.GetSize(); ++Index)
        {
            Palette[Index] = Composed[Index] * mBones[Index].Inverse;
        }
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    void Skeleton3D::Blend(Ref<Pose> Destination, ConstRef<Pose> Source, Real32 Weight)
    {
        ZY_ASSERT(Destination.GetSize() == Source.GetSize(), "Blending needs both poses to cover the same bones");

        for (UInt Index = 0; Index < Destination.GetSize(); ++Index)
        {
            Ref<Quaternion> Rotation = Destination.Rotation[Index];

            Destination.Position[Index] = Lerp(Destination.Position[Index], Source.Position[Index], Weight);
            Destination.Scale[Index]    = Lerp(Destination.Scale[Index], Source.Scale[Index], Weight);
            Rotation                    = Quaternion::Slerp(Rotation, Source.Rotation[Index], Weight);
        }
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    void Skeleton3D::Blend(
        Ref<Pose>         Destination,
        ConstRef<Pose>    Source,
        Real32            Weight,
        ConstSpan<UInt16> Bones,
        ConstSpan<Real32> Shares)
    {
        ZY_ASSERT(Destination.GetSize() == Source.GetSize(), "Blending needs both poses to cover the same bones");
        ZY_ASSERT(Bones.GetSize() == Shares.GetSize(), "Blending a branch needs a share for every bone of it");

        for (UInt Entry = 0; Entry < Bones.GetSize(); ++Entry)
        {
            const UInt16 Index = Bones[Entry];
            const Real32 Taken = Weight * Shares[Entry];

            Destination.Position[Index] = Lerp(Destination.Position[Index], Source.Position[Index], Taken);
            Destination.Scale[Index]    = Lerp(Destination.Scale[Index], Source.Scale[Index], Taken);
            Destination.Rotation[Index] = Quaternion::Slerp(Destination.Rotation[Index], Source.Rotation[Index], Taken);
        }
    }
}