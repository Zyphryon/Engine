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

#include "Zyphryon.Content/Resource.hpp"
#include "Zyphryon.Math/Matrix4x3.hpp"

// -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
// [   CODE   ]
// -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

namespace ZyRender
{
    /// \brief Represents the bone hierarchy a model's geometry is skinned to.
    class ZY_API Skeleton3D final : public ZyContent::AbstractResource<Skeleton3D>
    {
    public:

        /// \brief The value a bone uses to say it hangs from nothing.
        static constexpr SInt16 kRoot    = -1;

        /// \brief The value returned for a bone the skeleton does not carry.
        static constexpr SInt32 kMissing = -1;

        /// \brief Represents a single bone, carrying its parent link, rest-pose transform, and inverse bind matrix.
        struct Bone final
        {
            /// The hash of the bone's name.
            UInt64     Name     = 0;

            /// The index of the bone this one hangs from, or \ref kRoot for a bone that hangs from nothing.
            SInt16     Parent   = kRoot;

            /// The bone's resting position, relative to its parent.
            Vector3    Position;

            /// The bone's resting scale, relative to its parent.
            Vector3    Scale    = Vector3(1.0f, 1.0f, 1.0f);

            /// The bone's resting rotation, relative to its parent.
            Quaternion Rotation;

            /// The matrix that takes a vertex from the bind pose into this bone's space.
            Matrix4x3  Inverse  = Matrix4x3::Identity();
        };

        /// \brief Represents a view over the local transform of every bone, split by channel.
        struct Pose final
        {
            /// The local position of every bone, relative to its parent.
            Span<Vector3>    Position;

            /// The local scale of every bone, relative to its parent.
            Span<Vector3>    Scale;

            /// The local rotation of every bone, relative to its parent.
            Span<Quaternion> Rotation;

            /// \brief Gets the number of bones the pose has room for.
            ///
            /// \return The number of bones every channel covers.
            ZY_INLINE UInt GetSize() const
            {
                ZY_ASSERT(Position.GetSize() == Scale.GetSize() && Scale.GetSize() == Rotation.GetSize(),
                    "Pose channels must cover the same bones");

                return Position.GetSize();
            }
        };

    public:

        /// \brief Constructs a skeleton resource with the given content key.
        ///
        /// \param Key The unique content key identifying this skeleton.
        explicit Skeleton3D(AnyRef<ZyContent::Uri> Key);

        /// \brief Replaces the bone hierarchy.
        ///
        /// \param Bones The bones, ordered so that every bone follows the parent it names.
        void SetBones(AnyRef<Sequence<Bone>> Bones);

        /// \brief Gets the bone hierarchy.
        ///
        /// \return The bones, in an order where a parent always precedes its children.
        ZY_INLINE ConstSpan<Bone> GetBones() const
        {
            return mBones;
        }

        /// \brief Checks whether the skeleton carries any bone at all.
        ///
        /// \return `true` when the skeleton is empty, otherwise `false`.
        ZY_INLINE Bool IsEmpty() const
        {
            return mBones.IsEmpty();
        }

        /// \brief Finds the bone a name belongs to.
        ///
        /// \param Name The hash of the bone's name.
        /// \return The index of the bone, or \ref kMissing when the skeleton has no such bone.
        ZY_INLINE SInt32 Find(UInt64 Name) const
        {
            const ConstPtr<UInt16> Entry = mRegistry.Find(Name);

            return Entry ? static_cast<SInt32>(* Entry) : kMissing;
        }

        /// \brief Writes every bone's resting local transform into a pose, which a bone no lane drives then keeps.
        ///
        /// \param Output Receives each bone's resting position, scale and rotation.
        void Rest(ConstRef<Pose> Output) const;

        /// \brief Composes local bone transforms into skeleton space.
        ///
        /// \param Local  The local transform of every bone.
        /// \param Output Receives each bone's transform in skeleton space.
        void Compose(ConstRef<Pose> Local, Span<Matrix4x3> Output) const;

        /// \brief Folds the bind pose out of the rest pose, producing the matrices a model wears undriven.
        ///
        /// \param Palette Receives the matrix each bone deforms its vertices by while at rest.
        void Skin(Span<Matrix4x3> Palette) const;

        /// \brief Folds the bind pose out of a composed pose to produce the matrices vertices are skinned by.
        ///
        /// \param Composed The bone transforms in skeleton space, as produced by \ref Compose.
        /// \param Palette  Receives the matrix each bone deforms its vertices by, which may alias \p Composed.
        void Skin(ConstSpan<Matrix4x3> Composed, Span<Matrix4x3> Palette) const;

    public:

        /// \brief Interpolates a pose toward another, bone by bone, in local space.
        ///
        /// \param Destination The pose to blend, receiving the result.
        /// \param Source      The pose to blend toward.
        /// \param Weight      The interpolation factor in the `[0, 1]` range.
        static void Blend(Ref<Pose> Destination, ConstRef<Pose> Source, Real32 Weight);

        /// \brief Interpolates the listed bones of a pose toward another, in local space, leaving the rest as they are.
        ///
        /// \param Destination The pose to blend, receiving the result.
        /// \param Source      The pose to blend toward.
        /// \param Weight      The interpolation factor in the `[0, 1]` range, which every bone's own share scales.
        /// \param Bones       The index of every bone to blend.
        /// \param Shares      The share of the weight each bone of \p Bones takes, in the `[0, 1]` range.
        static void Blend(
            Ref<Pose>         Destination,
            ConstRef<Pose>    Source,
            Real32            Weight,
            ConstSpan<UInt16> Bones,
            ConstSpan<Real32> Shares);

    private:

        /// \brief Interpolates a number of bones of a pose toward another, in local space.
        ///
        /// \param Destination The pose to blend, receiving the result.
        /// \param Source      The pose to blend toward.
        /// \param Count       The number of bones to blend.
        /// \param Bone        The callback giving the index of the bone at an entry, a different one for each.
        /// \param Taken       The callback giving the interpolation factor of the bone at an entry.
        template<typename Pick, typename Share>
        static void Mix(ConstRef<Pose> Destination, ConstRef<Pose> Source, UInt Count, Pick Bone, Share Taken);

    private:

        // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
        // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

        Sequence<Bone>        mBones;
        Table<UInt64, UInt16> mRegistry;
        Sequence<Matrix4x3>   mRest;
    };
}