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

#include "Zyphryon.Math/Geometry/Rect.hpp"

// -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
// [   CODE   ]
// -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

namespace ZyPlatform
{
    /// \brief Represents a physical display monitor and its properties.
    class ZY_API Monitor final
    {
    public:

        /// \brief The handle the platform knows the monitor by.
        using Handle = Ptr<void>;

        /// \brief Specifies the characteristics of a monitor.
        enum class Attribute : UInt8
        {
            None    = 0,        ///< No special attributes.
            Primary = 1 << 0,   ///< The monitor is the primary display.
            HDR     = 1 << 1,   ///< The monitor supports HDR.
        };
        ZY_DEFINE_BITWISE_FRIEND_ENUM(Attribute)

    public:

        /// \brief Constructs a monitor with the specified platform handle.
        ///
        /// \param Handle The platform-specific handle to the monitor.
        ZY_INLINE Monitor(Handle Handle)
            : mHandle     { Handle },
              mScale      { 1.0f },
              mWhite      { 0.0f },
              mFrequency  { 0 },
              mAttributes { Attribute::None }
        {
        }

        /// \brief Gets the platform-specific handle.
        ///
        /// \return The platform-specific handle to the monitor.
        ZY_INLINE Handle GetHandle() const
        {
            return mHandle;
        }

        /// \brief Sets the monitor name.
        ///
        /// \param Name The human-readable name to assign to the monitor.
        ZY_INLINE void SetName(Text Name)
        {
            mName = Name;
        }

        /// \brief Gets the monitor name.
        ///
        /// \return The human-readable name of the monitor.
        ZY_INLINE Text GetName() const
        {
            return mName;
        }

        /// \brief Sets the whole monitor.
        ///
        /// \param Area The area to set, in virtual screen space.
        ZY_INLINE void SetArea(IntRect Area)
        {
            mArea = Area;
        }

        /// \brief Gets the whole monitor.
        ///
        /// \return The area in virtual screen space, in pixels.
        ZY_INLINE IntRect GetArea() const
        {
            return mArea;
        }

        /// \brief Sets the part of the monitor a window may cover, without the taskbar, docks or panels.
        ///
        /// \param Work The area to set, in virtual screen space.
        ZY_INLINE void SetWork(IntRect Work)
        {
            mWork = Work;
        }

        /// \brief Gets the part of the monitor a window may cover, without the taskbar, docks or panels.
        ///
        /// \return The area in virtual screen space, the whole monitor where the platform reports nothing smaller.
        ZY_INLINE IntRect GetWork() const
        {
            return mWork;
        }

        /// \brief Sets the refresh rate.
        ///
        /// \param Frequency The refresh rate in Hertz to assign to the monitor.
        ZY_INLINE void SetFrequency(UInt16 Frequency)
        {
            mFrequency = Frequency;
        }

        /// \brief Gets the refresh rate.
        ///
        /// \return The refresh rate in Hertz.
        ZY_INLINE UInt16 GetFrequency() const
        {
            return mFrequency;
        }

        /// \brief Sets the DPI scaling factor.
        ///
        /// \param Scale The scaling factor to assign to the monitor.
        ZY_INLINE void SetScale(Real32 Scale)
        {
            mScale = Scale;
        }

        /// \brief Gets the DPI scaling factor.
        ///
        /// \return The scaling factor applied to the monitor.
        ZY_INLINE Real32 GetScale() const
        {
            return mScale;
        }

        /// \brief Sets the brightness the desktop shows white at.
        ///
        /// \param White The brightness in nits, or zero when the monitor is not in HDR.
        ZY_INLINE void SetWhite(Real32 White)
        {
            mWhite = White;
        }

        /// \brief Gets the brightness the desktop shows white at, which an HDR image matches for its white.
        ///
        /// \return The brightness in nits, or zero when the monitor is not in HDR.
        ZY_INLINE Real32 GetWhite() const
        {
            return mWhite;
        }

        /// \brief Sets an attribute for the monitor.
        ///
        /// \param Attribute The attribute to add to those already set.
        ZY_INLINE void SetAttribute(Attribute Attribute)
        {
            mAttributes = SetBit(mAttributes, Attribute);
        }

        /// \brief Checks whether the monitor is the primary monitor.
        ///
        /// \return `true` if the monitor is primary, otherwise `false`.
        ZY_INLINE Bool IsPrimary() const
        {
            return HasBit(mAttributes, Attribute::Primary);
        }

        /// \brief Checks whether the monitor supports HDR.
        ///
        /// \return `true` if the monitor supports HDR, otherwise `false`.
        ZY_INLINE Bool IsHDR() const
        {
            return HasBit(mAttributes, Attribute::HDR);
        }

    private:

        // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
        // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

        Handle    mHandle;
        Str       mName;
        IntRect   mArea;
        IntRect   mWork;
        Real32    mScale;
        Real32    mWhite;
        UInt16    mFrequency;
        Attribute mAttributes;
    };
}