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

#include "Zyphryon.Content/Service.hpp"
#include "Zyphryon.Math/Matrix4x4.hpp"
#include "Zyphryon.Render/Graph.hpp"

// -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
// [   CODE   ]
// -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

namespace ZyRender
{
    /// \brief Represents the search for what each surface mirrors, found along its reach in the last image drawn.
    class ZY_API Mirror final : public Pass
    {
    public:

        /// \brief Constructs the search, declaring its target into the blueprint and the inputs it reads.
        ///
        /// \param Host      The service host the technique is loaded through.
        /// \param Blueprint The blueprint the search declares its target into.
        /// \param Reach     The slot of the half-size depth past the near plane per texel, 1e6 or more for none.
        /// \param Normal    The slot of the full-size normals, encoded as a normal map is.
        Mirror(Ref<ZyEngine::Subsystem::Host> Host, Ref<Blueprint> Blueprint, UInt32 Reach, UInt32 Normal);

        /// \brief Sets the view used to measure depth.
        ///
        /// \param Camera  The matrix from world space to clip space.
        /// \param Inverse The matrix from clip space to world space.
        void SetView(ConstRef<Matrix4x4> Camera, ConstRef<Matrix4x4> Inverse);

        /// \brief Sets where a point standing still was on the screen in the image before.
        ///
        /// \param Shift The move from this image back to the last, in clip space.
        /// \param Scale The size the last image stood at against this one along each axis, one when the zoom held.
        ZY_INLINE void SetShift(Vector2 Shift, Vector2 Scale)
        {
            mLayout.Shift = Vector4(Shift.GetX(), Shift.GetY(), Scale.GetX(), Scale.GetY());
        }

        /// \brief Sets the last image the mirrored surfaces are read from, which switches the search on or off.
        ///
        /// \param Image The slot of the last lit image, or \ref Pass::kNone to search nothing.
        void SetGlow(UInt32 Image);

        /// \brief Gets the slot the search writes into.
        ///
        /// \return The slot, holding the light found times its share in `RGB` and the share in alpha, at half size.
        ZY_INLINE UInt32 GetOutput() const
        {
            return mOutput;
        }

        /// \copydoc Pass::Run
        void Run(Ref<Encoder> Encoder, ConstRef<Graph> Graph) override;

    private:

        /// \brief The technique the search draws with.
        static constexpr Text   kTechnique   = "Embedded://Technique/Mirror/Mirror.vfx";

        /// \brief The name of the variant compiled for a view whose lines of sight leave from one point.
        static constexpr Text   kPerspective = "Perspective";

        /// \brief The place of the input that reads the last image, in declaration order.
        static constexpr UInt32 kGlow        = 2;

        /// \brief Represents the per-pass data the search technique consumes.
        struct GpuMirrorLayout final
        {
            /// The matrix that carries the space the surfaces are searched in into clip space.
            Matrix4x4 Camera  = Matrix4x4::Identity();

            /// The matrix that carries clip space back into the space the surfaces are searched in.
            Matrix4x4 Inverse = Matrix4x4::Identity();

            /// The unit view direction and the world length of one orthographic depth interval.
            Vector4   Toward  = Vector4::Zero();

            /// The point every line of sight leaves from, unused for an orthographic view.
            Vector4   Eye     = Vector4::Zero();

            /// The move from this image back to the last in clip space, then the size the last stood at against it.
            Vector4   Shift   = Vector4(0.0f, 0.0f, 1.0f, 1.0f);
        };

    private:

        // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
        // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

        Retainer<ZyGraphic::Technique> mTechnique;
        UInt32                         mOutput;
        GpuMirrorLayout                mLayout;
        Bool                           mPerspective;
    };
}