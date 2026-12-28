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

#include "Concept.hpp"
#include "Primitive.hpp"
#include <bit>

#if   defined(ZY_COMPILER_MSVC)
#include <intrin.h>
#endif

// -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
// [   CODE   ]
// -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

inline namespace ZyBase
{
    /// \brief Sets one or more bits in a field.
    ///
    /// \param Field The original field value to modify.
    /// \param Mask  The bitmask indicating which bits to set.
    /// \return The field with the specified bits set.
    template<typename Type, typename Value>
    constexpr Type SetBit(Type Field, Value Mask)
    {
        return Field | static_cast<Type>(Mask);
    }

    /// \brief Clears one or more bits in a field.
    ///
    /// \param Field The original field value to modify.
    /// \param Mask  The bitmask indicating which bits to clear.
    /// \return The field with the specified bits cleared.
    template<typename Type, typename Value>
    constexpr Type ClearBit(Type Field, Value Mask)
    {
        return Field & ~static_cast<Type>(Mask);
    }

    /// \brief Conditionally sets or clears bits in a field based on a boolean flag.
    ///
    /// \param Field  The original field value to modify.
    /// \param Mask   The bitmask indicating which bits to set or clear.
    /// \param Enable `true` to set the bits the mask specifies, `false` to clear them.
    /// \return The field with the specified bits set or cleared as \p Enable says.
    template<typename Type, typename Value>
    constexpr Type SetOrClearBit(Type Field, Value Mask, Bool Enable)
    {
        return (Enable ? SetBit(Field, Mask) : ClearBit(Field, Mask));
    }

    /// \brief Checks whether all bits in the given mask are set in the field.
    ///
    /// \param Field The bits to test.
    /// \param Mask  The bitmask indicating which bits to compare.
    /// \return `true` if all bits in the mask are set in the field, `false` otherwise.
    template<typename Type, typename Value>
    constexpr Bool HasBit(Type Field, Value Mask)
    {
        return (Field & static_cast<Type>(Mask)) == static_cast<Type>(Mask);
    }

    /// \brief Checks whether any bit in the given mask is set in the field.
    ///
    /// \param Field The bits to test.
    /// \param Mask  The bitmask indicating which bits to compare.
    /// \return `true` if at least one bit in the mask is set in the field, `false` otherwise.
    template<typename Type, typename Value>
    constexpr Bool HasAnyBit(Type Field, Value Mask)
    {
        return (Field & static_cast<Type>(Mask)) != static_cast<Type>(0);
    }

    /// \brief Returns the number of set bits in \p Word.
    ///
    /// \param Word The value to inspect.
    /// \return The count of bits set to `1` in \p Word.
    template<typename Type>
    constexpr Type CountBits(Type Word)
    {
        const Unsigned<Type> Bits = static_cast<Unsigned<Type>>(Word);

        if consteval
        {
            return static_cast<Type>(std::popcount(Bits));
        }
#if   defined(ZY_COMPILER_MSVC)
        return static_cast<Type>(__popcnt64(Bits));
#else
        return static_cast<Type>(__builtin_popcountll(Bits));
#endif
    }

    /// \brief Returns the number of trailing zero bits in a non-zero \p Word.
    ///
    /// \param Word The non-zero value to inspect.
    /// \return The count of trailing zero bits in \p Word, which is the index of its lowest set bit.
    template<typename Type>
    constexpr Type CountTrailingZeros(Type Word)
    {
        ZY_ASSERT(Word != 0, "CountTrailingZeros requires a non-zero value");

        const Unsigned<Type> Bits = static_cast<Unsigned<Type>>(Word);

        if consteval
        {
            return static_cast<Type>(std::countr_zero(Bits));
        }
#if   defined(ZY_COMPILER_MSVC) && defined(ZY_ARCH_X86_64)
        return static_cast<Type>(_tzcnt_u64(Bits));
#elif defined(ZY_COMPILER_MSVC) && defined(ZY_ARCH_ARM64)
        return static_cast<Type>(_CountTrailingZeros64(Bits));
#else
        return static_cast<Type>(__builtin_ctzll(Bits));
#endif
    }

    /// \brief Returns the number of leading zero bits in a non-zero \p Word.
    ///
    /// \param Word The non-zero value to inspect.
    /// \return The count of leading zero bits in \p Word.
    template<typename Type>
    constexpr Type CountLeadingZeros(Type Word)
    {
        ZY_ASSERT(Word != 0, "CountLeadingZeros requires a non-zero value");

        const Unsigned<Type> Bits = static_cast<Unsigned<Type>>(Word);

        if consteval
        {
            return static_cast<Type>(std::countl_zero(Bits));
        }
#if   defined(ZY_COMPILER_MSVC)
        unsigned long Highest;
        _BitScanReverse64(&Highest, Bits);
        return static_cast<Type>(sizeof(Type) * 8u - 1u - Highest);
#else
        return static_cast<Type>(__builtin_clzll(Bits) - (64u - sizeof(Type) * 8u));
#endif
    }

    /// \brief Returns the smallest power of two greater than or equal to \p Value.
    ///
    /// \param Value The value to round up to the next power of two.
    /// \return The smallest power of two that is greater than or equal to \p Value.
    template<typename Type>
    constexpr Type CeilBit(Type Value)
    {
        return static_cast<Type>(std::bit_ceil(static_cast<Unsigned<Type>>(Value)));
    }

    /// \brief Returns how many bits it takes to hold every value up to \p Limit.
    ///
    /// \param Limit The largest value that must fit.
    /// \return The number of bits needed, or zero when \p Limit is zero.
    template<typename Type>
    constexpr Type CountSignificantBits(Type Limit)
    {
        return static_cast<Type>(std::bit_width(static_cast<Unsigned<Type>>(Limit)));
    }

    /// \brief Reinterprets the bits of a value as another type.
    ///
    /// \param Value The value to cast.
    /// \return The value reinterpreted as the target type.
    template<typename Type, typename Source>
    constexpr Type CastBit(ConstRef<Source> Value)
    {
        return std::bit_cast<Type>(Value);
    }
}