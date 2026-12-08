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
    /// \brief Represents the picture the pointer wears, as pixels with the point that stands at the pointer's position.
    class ZY_API Cursor final
    {
    public:

        /// \brief Constructs an empty cursor.
        ZY_INLINE Cursor()
            : mWidth  { 0 },
              mHeight { 0 }
        {
        }

        /// \brief Constructs a cursor from its pixels.
        ///
        /// \param Data   The pixels row by row from the top, each red, green, blue and alpha bytes, alpha not premultiplied.
        /// \param Width  The width of the picture in pixels.
        /// \param Height The height of the picture in pixels.
        /// \param Spot   The point that stands at the pointer's position, in pixels from the top-left corner.
        ZY_INLINE Cursor(ConstSpan<Byte> Data, UInt32 Width, UInt32 Height, IntVector2 Spot)
            : mData   { Data },
              mWidth  { Width },
              mHeight { Height },
              mSpot   { Spot }
        {
            ZY_ASSERT(Data.GetSize() == Width * Height * 4, "Cursor: The pixels do not fill the picture");
        }

        /// \brief Gets the pixels of the cursor.
        ///
        /// \return The pixels row by row from the top, each red, green, blue and alpha bytes, alpha not premultiplied.
        ZY_INLINE ConstSpan<Byte> GetData() const
        {
            return mData;
        }

        /// \brief Gets the width of the cursor.
        ///
        /// \return The width of the picture in pixels, `0` while the cursor is empty.
        ZY_INLINE UInt32 GetWidth() const
        {
            return mWidth;
        }

        /// \brief Gets the height of the cursor.
        ///
        /// \return The height of the picture in pixels, `0` while the cursor is empty.
        ZY_INLINE UInt32 GetHeight() const
        {
            return mHeight;
        }

        /// \brief Gets the point of the cursor that stands at the pointer's position.
        ///
        /// \return The hotspot, in pixels from the top-left corner.
        ZY_INLINE IntVector2 GetSpot() const
        {
            return mSpot;
        }

    private:

        // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
        // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

        Sequence<Byte> mData;
        UInt32         mWidth;
        UInt32         mHeight;
        IntVector2     mSpot;
    };
}