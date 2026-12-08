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

namespace ZyPlatform
{
    /// \brief Represents the picture the pointer wears, kept as a cursor file with the image it is drawn from.
    class ZY_API Cursor final
    {
    public:

        /// \brief Constructs an empty cursor.
        ZY_INLINE Cursor()
            : mOffset { 0 },
              mLength { 0 },
              mSide   { 0 }
        {
        }

        /// \brief Keeps a cursor file, choosing the image closest to the size it is drawn at.
        ///
        /// \param File  The bytes of a `.cur` file.
        /// \param Scale The scale to draw the cursor at, `1.0` drawing its first image at its own size.
        /// \return `true` if the file lists an image that lies within it, otherwise `false`.
        Bool Load(ConstSpan<Byte> File, Real32 Scale);

        /// \brief Gets the bytes of the cursor file.
        ///
        /// \return The bytes of the `.cur` file, empty while nothing is loaded.
        ZY_INLINE ConstSpan<Byte> GetFile() const
        {
            return mFile;
        }

        /// \brief Gets the bytes of the image the cursor is drawn from.
        ///
        /// \return The image as the file stores it, a bitmap without its file header or a `.png` file.
        ZY_INLINE ConstSpan<Byte> GetImage() const
        {
            return ConstSpan<Byte>(mFile).Slice(mOffset, mLength);
        }

        /// \brief Gets the side of the cursor drawn.
        ///
        /// \return The width and height of the cursor on the screen in pixels, `0` while nothing is loaded.
        ZY_INLINE UInt32 GetSide() const
        {
            return mSide;
        }

        /// \brief Gets the point of the cursor that stands at the pointer's position.
        ///
        /// \return The hotspot, in pixels from the top-left corner of the cursor drawn.
        ZY_INLINE IntVector2 GetSpot() const
        {
            return mSpot;
        }

    private:

        // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
        // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

        Sequence<Byte> mFile;
        UInt32         mOffset;
        UInt32         mLength;
        UInt32         mSide;
        IntVector2     mSpot;
    };
}