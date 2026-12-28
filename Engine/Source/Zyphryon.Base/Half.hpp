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

#include "Bit.hpp"

// -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
// [   CODE   ]
// -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

inline namespace ZyBase
{
    /// \brief Represents an IEEE 754 binary16 value, used wherever half the storage matters more than the precision.
    class Half final
    {
    public:

        /// \brief Constructs a half holding positive zero.
        ZY_INLINE constexpr Half()
            : mBits { 0 }
        {
        }

        /// \brief Constructs a half from a single-precision value, rounding to nearest with ties to even.
        ///
        /// \param Value The value to narrow.
        ZY_INLINE constexpr explicit Half(Real32 Value)
            : mBits { Encode(Value) }
        {
        }

        /// \brief Gets the raw binary16 bit pattern.
        ///
        /// \return The encoded bits, suitable for writing straight into a buffer.
        ZY_INLINE constexpr UInt16 GetBits() const
        {
            return mBits;
        }

        /// \brief Widens this value to single precision.
        ///
        /// \return The exact single-precision equivalent.
        ZY_INLINE constexpr operator Real32() const
        {
            return Decode(mBits);
        }

    public:

        /// \brief Builds a half directly from a binary16 bit pattern.
        ///
        /// \param Bits The encoded bits, as read from a buffer.
        /// \return The half holding \p Bits.
        ZY_INLINE static constexpr Half FromBits(UInt16 Bits)
        {
            Half Result;
            Result.mBits = Bits;
            return Result;
        }

        /// \brief Gets the largest finite value a half can hold.
        ///
        /// \return The largest representable magnitude, which is 65504.
        ZY_INLINE static constexpr Half Largest()
        {
            return FromBits(0x7BFF);
        }

        /// \brief Gets the smallest positive normalized value a half can hold.
        ///
        /// \return The smallest normal, 2^-14.
        ZY_INLINE static constexpr Half Smallest()
        {
            return FromBits(0x0400);
        }

    private:

        /// \brief Narrows a single-precision value into a binary16 bit pattern.
        ///
        /// \param Value The value to encode.
        /// \return The binary16 bit pattern nearest to \p Value.
        ZY_INLINE static constexpr UInt16 Encode(Real32 Value)
        {
            const UInt32 Bits      = CastBit<UInt32>(Value);
            const UInt32 Sign      = (Bits >> 16) & 0x8000u;
            const UInt32 Magnitude = Bits & 0x7FFFFFFFu;

            if (Magnitude > 0x7F800000u)
            {
                return static_cast<UInt16>(Sign | 0x7E00u);
            }

            // From 65520 on a value would round up into infinity, so it is held at the largest finite value.
            if (Magnitude >= 0x477FF000u)
            {
                return static_cast<UInt16>(Sign | (Magnitude == 0x7F800000u ? 0x7C00u : 0x7BFFu));
            }

            // Added to 0.5, a subnormal lands in the low bits of the sum, rounded by the addition itself.
            if (Magnitude < 0x38800000u)
            {
                return static_cast<UInt16>(Sign | (CastBit<UInt32>(CastBit<Real32>(Magnitude) + 0.5f) - 0x3F000000u));
            }
            return static_cast<UInt16>(Sign | ((Magnitude - 0x38000000u + 0x0FFFu + ((Magnitude >> 13) & 1u)) >> 13));
        }

        /// \brief Widens a binary16 bit pattern into a single-precision value.
        ///
        /// \param Bits The binary16 bit pattern to widen.
        /// \return The exact single-precision equivalent.
        ZY_INLINE static constexpr Real32 Decode(UInt16 Bits)
        {
            const UInt32 Sign      = (Bits & 0x8000u) << 16;
            const UInt32 Magnitude = Bits & 0x7FFFu;

            const UInt32 Scaled = CastBit<UInt32>(CastBit<Real32>(Magnitude << 13) * 0x1p112f);
            const UInt32 Beyond = (Magnitude >= 0x7C00u ? 0x7F800000u : 0u);

            return CastBit<Real32>(Sign | Scaled | Beyond);
        }

    private:

        // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
        // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

        UInt16 mBits;
    };
}