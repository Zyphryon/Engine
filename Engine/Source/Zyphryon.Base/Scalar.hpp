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
#include <cmath>
#include <limits>

#if   defined(ZY_ARCH_X86_64)
#include <emmintrin.h>
#endif

// -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
// [   CODE   ]
// -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

inline namespace ZyBase
{
    /// \brief Mathematical constant representing the value of pi.
    template<typename Type>
    inline constexpr Type kPI        = Type(3.141592653589793238462643383279502884e+00);

    /// \brief Mathematical constant representing two pi, the radians in one whole turn.
    template<typename Type>
    inline constexpr Type kTwoPI     = Type(6.283185307179586476925286766559005768e+00);

    /// \brief Mathematical constant representing positive infinity.
    template<typename Type>
    inline constexpr Type kInfinity  = std::numeric_limits<Type>::infinity();

    /// \brief Mathematical constant representing a quiet not-a-number.
    template<typename Type>
    inline constexpr Type kNaN       = std::numeric_limits<Type>::quiet_NaN();

    /// \brief Mathematical constant representing the minimum of an integral type, or the smallest positive normal real.
    template<typename Type>
    inline constexpr Type kMinimum   = std::numeric_limits<Type>::min();

    /// \brief Mathematical constant representing the maximum finite value for the given type.
    template<typename Type>
    inline constexpr Type kMaximum   = std::numeric_limits<Type>::max();

    /// \brief Mathematical constant representing the machine epsilon (smallest difference from 1.0).
    template<typename Type>
    inline constexpr Type kEpsilon   = std::numeric_limits<Type>::epsilon();

    /// \brief The margin a computed value may drift from an exact constant and still be treated as equal to it.
    template<typename Type>
    inline constexpr Type kTolerance = kEpsilon<Type> * Type(8);

    /// \brief Computes the absolute value of the given number.
    ///
    /// \param Value The value to compute the absolute for.
    /// \return The magnitude of \p Value.
    template<IsSigned Type>
    constexpr Type Abs(Type Value)
    {
        return Value < Type(0) ? -Value : Value;
    }

    /// \brief Computes the sign of the given number.
    ///
    /// \param Value The value to compute the sign of.
    /// \return The sign, `1` when \p Value is above zero, `-1` when it is below and `0` when it is zero.
    template<IsSigned Type>
    constexpr Type Sign(Type Value)
    {
        return Type(Value > Type(0)) - Type(Value < Type(0));
    }

    /// \brief Computes the largest integer less than or equal to the given value.
    ///
    /// \param Value The value to floor.
    /// \return The largest integer less than or equal to \a Value.
    template<IsReal Type>
    ZY_INLINE Type Floor(Type Value)
    {
        return std::floor(Value);
    }

    /// \brief Computes the smallest integer greater than or equal to the given value.
    ///
    /// \param Value The value to ceil.
    /// \return The smallest integer greater than or equal to \a Value.
    template<IsReal Type>
    ZY_INLINE Type Ceil(Type Value)
    {
        return std::ceil(Value);
    }

    /// \brief Rounds the given value to the nearest integer.
    ///
    /// \param Value The value to round.
    /// \return The nearest integer to \a Value.
    template<IsReal Type>
    ZY_INLINE Type Round(Type Value)
    {
        return std::round(Value);
    }

    /// \brief Computes the remainder of the division of two real numbers.
    ///
    /// \param Dividend The number to divide.
    /// \param Divisor  The non-zero number to divide by.
    /// \return The remainder of the division of \a Dividend by \a Divisor.
    template<IsReal Type>
    ZY_INLINE Type Mod(Type Dividend, Type Divisor)
    {
        ZY_ASSERT(Divisor != 0, "Divisor cannot be zero");

        return std::fmod(Dividend, Divisor);
    }

    /// \brief Brings an integer into the range from zero up to a size, counting down from the top for a negative one.
    ///
    /// \param Value The integer to bring into range, of any sign.
    /// \param Size  The length of the range, above zero.
    /// \return The value in `[0, Size)`, the same remainder `Value` leaves by `Size` on the positive side.
    template<IsIntegral Type>
    constexpr Type Wrap(Type Value, Type Size)
    {
        ZY_ASSERT(Size > Type(0), "Size must be above zero");

        const Type Rest = Value % Size;

        if constexpr (IsSigned<Type>)
        {
            return (Rest < Type(0) ? Rest + Size : Rest);
        }
        return Rest;
    }

    /// \brief Brings a real into the range from zero up to a size, counting down from the top for a negative one.
    ///
    /// \param Value The number to bring into range, of any sign.
    /// \param Size  The length of the range, above zero.
    /// \return The value in `[0, Size)`, the same remainder `Value` leaves by `Size` on the positive side.
    template<IsReal Type>
    ZY_INLINE Type Wrap(Type Value, Type Size)
    {
        ZY_ASSERT(Size > Type(0), "Size must be above zero");

        const Type Rest = Value - Size * Floor(Value / Size);

        return (Rest >= Type(0) && Rest < Size ? Rest : Type(0));
    }

    /// \brief Computes the power of a base raised to an exponent for real numbers.
    ///
    /// \param Base     The number to raise.
    /// \param Exponent The power to raise it to.
    /// \return The result of raising \p Base to the power of \p Exponent.
    template<IsReal Type>
    ZY_INLINE Type Pow(Type Base, Type Exponent)
    {
        return std::pow(Base, Exponent);
    }

    /// \brief Computes Euler's number raised to the power of the given exponent.
    ///
    /// \param Exponent The power to raise Euler's number to.
    /// \return The result of raising Euler's number to the power of \p Exponent.
    template<IsReal Type>
    ZY_INLINE Type Exp(Type Exponent)
    {
        return std::exp(Exponent);
    }

    /// \brief Computes the power of a base raised to an exponent for integer numbers.
    ///
    /// \param Base     The number to raise.
    /// \param Exponent The power to raise it to.
    /// \return The result of raising \p Base to the power of \p Exponent.
    template<typename Type, typename Power>
    constexpr UInt Pow(Type Base, Power Exponent)
        requires (IsIntegral<Type> && IsUnsigned<Power>)
    {
        return Exponent == 0 ? Type(1) : (Exponent & 1 ? Base : 1) * Pow(Base * Base, Exponent >> 1);
    }

    /// \brief Computes 2 raised to the power of the given exponent.
    ///
    /// \param Exponent The power to raise two to.
    /// \return The result of 2 ^ \p Exponent.
    template<IsIntegral Type>
    constexpr UInt Pow2(Type Exponent)
    {
        return Type(1) << Exponent;
    }

    /// \brief Computes 10 raised to the power of the given exponent.
    ///
    /// \param Exponent The power to raise ten to, from 0 to 19.
    /// \return The result of 10 ^ \p Exponent.
    template<IsIntegral Type>
    constexpr UInt64 Pow10(Type Exponent)
    {
        static constexpr UInt64 kPow10Table[20] =
        {
            1ull,                   10ull,                  100ull,
            1000ull,                10000ull,               100000ull,
            1000000ull,             10000000ull,            100000000ull,
            1000000000ull,          10000000000ull,         100000000000ull,
            1000000000000ull,       10000000000000ull,      100000000000000ull,
            1000000000000000ull,    10000000000000000ull,   100000000000000000ull,
            1000000000000000000ull, 10000000000000000000ull
        };

        ZY_ASSERT(static_cast<UInt64>(Exponent) < 20, "Exponent out of range [0,19]");

        return kPow10Table[Exponent];
    }

    /// \brief Computes 10 raised to the power of the given exponent as a real number.
    ///
    /// \param Exponent The power to raise ten to.
    /// \return The result of 10 ^ \p Exponent.
    template<IsReal Type>
    ZY_INLINE Type Pow10(SInt32 Exponent)
    {
        static constexpr Real64 kPow10Table[23] =
        {
            1e0,  1e1,  1e2,  1e3,  1e4,  1e5,  1e6,  1e7,  1e8,  1e9,  1e10, 1e11,
            1e12, 1e13, 1e14, 1e15, 1e16, 1e17, 1e18, 1e19, 1e20, 1e21, 1e22
        };

        const SInt32 Magnitude = Exponent < 0 ? -Exponent : Exponent;
        const Real64 Power     = Magnitude < 23 ? kPow10Table[Magnitude] : Pow(10.0, static_cast<Real64>(Magnitude));

        return static_cast<Type>(Exponent < 0 ? 1.0 / Power : Power);
    }

    /// \brief Computes the square root of the given number.
    ///
    /// \param Value The number to compute the square root for.
    /// \return The square root of \a Value.
    template<typename Type>
    ZY_INLINE Type Sqrt(Type Value)
    {
#if   defined(ZY_ARCH_X86_64)
        if constexpr (IsAnyOf<Type, Real32>)
        {
            return _mm_cvtss_f32(_mm_sqrt_ss(_mm_set_ss(Value)));
        }
        else if constexpr (IsAnyOf<Type, Real64>)
        {
            return _mm_cvtsd_f64(_mm_sqrt_sd(_mm_setzero_pd(), _mm_set_sd(Value)));
        }
        else
        {
            return static_cast<Type>(std::sqrt(Value));
        }
#else
        return std::sqrt(Value);
#endif
    }

    /// \brief Computes the cube root of the given number.
    ///
    /// \param Value The number to compute the cube root for.
    /// \return The cube root of \a Value.
    template<typename Type>
    ZY_INLINE Type Cbrt(Type Value)
    {
        return std::cbrt(Value);
    }

    /// \brief Computes the inverse square root of the given number.
    ///
    /// \param Value The number to compute the inverse square root for.
    /// \return The inverse square root of \a Value.
    template<typename Type>
    ZY_INLINE Type ReciprocalSqrt(Type Value)
    {
        ZY_ASSERT(Value > 0, "Value must be positive");

        return static_cast<Type>(1) / Sqrt(Value);
    }

    /// \brief Computes the logarithm of a number with a given base.
    ///
    /// \param Number The number to compute the logarithm for.
    /// \param Base   The base of the logarithm (default is 2).
    /// \return The logarithm of \a Number to the base \a Base.
    template<typename Type, typename Other = UInt32>
    ZY_INLINE Type Log(Type Number, Other Base = Other(2))
        requires (IsReal<Type> && IsIntegral<Other>)
    {
        return std::log(Number) / std::log(static_cast<Type>(Base));
    }

    /// \brief Computes the integer logarithm of a number with a given base.
    ///
    /// \param Number The number to compute the integer logarithm for.
    /// \param Base   The base of the logarithm (default is 2).
    /// \return The integer logarithm of \a Number to the base \a Base.
    template<typename Type, typename Other = Type>
    constexpr Type Log(Type Number, Other Base = Other(2))
        requires (IsIntegral<Type> && IsIntegral<Other>)
    {
        Type Result = Type(0);

        while (Number >= Base)
        {
            Number /= Base;
            ++Result;
        }
        return Result;
    }

    /// \brief Computes the integer base-10 logarithm of a real number, the power of ten of its leading digit.
    ///
    /// \param Number The number to compute the logarithm for, which must be positive and normal.
    /// \return The largest exponent whose Pow10 is not above \p Number.
    template<IsReal Type>
    ZY_INLINE SInt32 Log10(Type Number)
    {
        ZY_ASSERT(Number > Type(0), "Log10 requires a positive number");

        SInt32 Binary;

        if constexpr (sizeof(Type) == sizeof(Real32))
        {
            Binary = static_cast<SInt32>(CastBit<UInt32>(Number) >> 23) - 127;
        }
        else
        {
            Binary = static_cast<SInt32>(CastBit<UInt64>(Number) >> 52) - 1023;
        }

        const SInt32 Estimate = static_cast<SInt32>(Floor(Binary * 0.30102999566398120));
        return Number >= Pow10<Type>(Estimate + 1) ? Estimate + 1 : Estimate;
    }

    /// \brief Computes the sine of the given angle.
    ///
    /// \param Radians The angle, in radians, to compute the sine for.
    /// \return The sine of \a Radians.
    template<IsReal Type>
    ZY_INLINE Type Sine(Type Radians)
    {
        return std::sin(Radians);
    }

    /// \brief Computes the cosine of the given angle.
    ///
    /// \param Radians The angle, in radians, to compute the cosine for.
    /// \return The cosine of \a Radians.
    template<IsReal Type>
    ZY_INLINE Type Cosine(Type Radians)
    {
        return std::cos(Radians);
    }

    /// \brief Computes the tangent of the given angle.
    ///
    /// \param Radians The angle, in radians, to compute the tangent for.
    /// \return The tangent of \a Radians.
    template<IsReal Type>
    ZY_INLINE Type Tangent(Type Radians)
    {
        return std::tan(Radians);
    }

    /// \brief Computes the angle whose sine is the given ratio.
    ///
    /// \param Ratio The sine ratio, which must lie within the unit range.
    /// \return The angle, in radians, within [-π/2, π/2].
    template<IsReal Type>
    ZY_INLINE Type InvSine(Type Ratio)
    {
        ZY_ASSERT(Ratio >= Type(-1) && Ratio <= Type(1), "Ratio out of range [-1,1]");

        return std::asin(Ratio);
    }

    /// \brief Computes the angle whose cosine is the given ratio.
    ///
    /// \param Ratio The cosine ratio, which must lie within the unit range.
    /// \return The angle, in radians, within [0, π].
    template<IsReal Type>
    ZY_INLINE Type InvCosine(Type Ratio)
    {
        ZY_ASSERT(Ratio >= Type(-1) && Ratio <= Type(1), "Ratio out of range [-1,1]");

        return std::acos(Ratio);
    }

    /// \brief Computes the angle whose tangent is the given ratio.
    ///
    /// \param Ratio The tangent ratio.
    /// \return The angle, in radians, within [-π/2, π/2].
    template<IsReal Type>
    ZY_INLINE Type InvTangent(Type Ratio)
    {
        return std::atan(Ratio);
    }

    /// \brief Computes the angle of the vector running from the origin to the given coordinates.
    ///
    /// \param X The X coordinate.
    /// \param Y The Y coordinate.
    /// \return The angle, in radians, within [-π, π].
    template<IsReal Type>
    ZY_INLINE Type InvTangent(Type X, Type Y)
    {
        return std::atan2(Y, X);
    }

    /// \brief Returns the smallest of the provided values.
    ///
    /// \param Left       The first value to compare.
    /// \param Right      The second value to compare.
    /// \param Additional The remaining values to compare.
    /// \return The smallest value among all arguments.
    template<typename T0, typename T1, typename... Tail>
    constexpr auto Min(T0 Left, T1 Right, Tail... Additional)
    {
        if constexpr (sizeof...(Tail) == 0)
        {
            return Left < Right ? Left : Right;
        }
        else
        {
            return Min(Min(Left, Right), Additional...);
        }
    }

    /// \brief Returns the largest of the provided values.
    ///
    /// \param Left       The first value to compare.
    /// \param Right      The second value to compare.
    /// \param Additional The remaining values to compare.
    /// \return The largest value among all arguments.
    template<typename T0, typename T1, typename... Tail>
    constexpr auto Max(T0 Left, T1 Right, Tail... Additional)
    {
        if constexpr (sizeof...(Tail) == 0)
        {
            return Left > Right ? Left : Right;
        }
        else
        {
            return Max(Max(Left, Right), Additional...);
        }
    }

    /// \brief Restricts a value to be within a specified range.
    ///
    /// \param Value   The value to clamp.
    /// \param Minimum The lower bound of the range.
    /// \param Maximum The upper bound of the range.
    /// \return The value clamped to the range [\p Minimum, \p Maximum].
    template<typename T0, typename T1, typename T2>
    constexpr auto Clamp(T0 Value, T1 Minimum, T2 Maximum)
    {
        ZY_ASSERT(Minimum <= Maximum, "Minimum must be less than or equal to Maximum");

        return Min(Max(Value, Minimum), Maximum);
    }

    /// \brief Works out how much of the way to something one step closes, at a rate no step count changes.
    ///
    /// \param Delta The time since the last step.
    /// \param Time  The time the gap is crossed in, or zero to cross the whole of it at once.
    /// \return The share of the gap to close this step, from nothing at all to the whole of it.
    template<IsReal Type>
    ZY_INLINE Type Settle(Type Delta, Type Time)
    {
        constexpr Type kRemainder = Type(0.001);
        return Time > Type(0) ? Type(1) - Pow(kRemainder, Delta / Time) : Type(1);
    }

    /// \brief Linearly interpolates between two scalar values.
    ///
    /// \param Start      The starting scalar value.
    /// \param End        The ending scalar value.
    /// \param Percentage The interpolation factor, in the range [0, 1].
    /// \return The scalar value interpolated between \a Start and \a End.
    template<typename Value, IsReal Delta>
    constexpr Value Lerp(Value Start, Value End, Delta Percentage)
    {
        return static_cast<Value>(Start + (End - Start) * Percentage);
    }

    /// \brief Finds where a scalar value falls between two others.
    ///
    /// \param Start    The scalar value the range begins at.
    /// \param End      The scalar value the range ends at.
    /// \param Position The scalar value to place within the range.
    /// \return The fraction of the range the value falls at, or `0` when the range is empty.
    template<IsReal Value>
    constexpr Value InverseLerp(Value Start, Value End, Value Position)
    {
        const Value Range = End - Start;

        return Abs(Range) < kEpsilon<Value> ? Value(0) : (Position - Start) / Range;
    }

    /// \brief Maps a scalar value from one range onto another, clamped to the target range.
    ///
    /// \param Position The scalar value to map.
    /// \param Start    The scalar value the source range begins at.
    /// \param End      The scalar value the source range ends at.
    /// \param From     The scalar value the target range begins at.
    /// \param To       The scalar value the target range ends at.
    /// \return The mapped value, `From` at or before `Start` and `To` at or past `End`, or `From` for an empty range.
    template<IsReal Value>
    constexpr Value Remap(Value Position, Value Start, Value End, Value From, Value To)
    {
        return Lerp(From, To, Clamp(InverseLerp(Start, End, Position), Value(0), Value(1)));
    }

    /// \brief Checks whether a floating-point number is approximately zero within a specified tolerance.
    ///
    /// \param Value     The floating-point number to check.
    /// \param Tolerance The distance from zero still treated as zero.
    /// \return `true` if \p Value lies within \p Tolerance of zero, `false` otherwise.
    template<typename Type>
    constexpr Bool IsAlmostZero(Type Value, Type Tolerance = kEpsilon<Type>)
    {
        if constexpr (IsReal<Type>)
        {
            return Abs(Value) <= Tolerance;
        }
        else
        {
            return (Value == Type(0));
        }
    }

    /// \brief Checks whether two floating-point numbers are approximately equal within a specified tolerance.
    ///
    /// \param Left      The first floating-point number to compare.
    /// \param Right     The second floating-point number to compare.
    /// \param Tolerance The relative difference still treated as equal.
    /// \return `true` if the numbers are approximately equal, `false` otherwise.
    template<typename Type>
    constexpr Bool IsAlmostEqual(Type Left, Type Right, Type Tolerance = kEpsilon<Type>)
    {
        if constexpr (IsReal<Type>)
        {
            const Type Difference = Abs(Left - Right);
            const Type Scale      = Max(Abs(Left), Abs(Right), Type(1));
            return Difference <= Tolerance * Scale;
        }
        else
        {
            return (Left == Right);
        }
    }

    /// \brief Checks whether a value is within a specified range, inclusive, considering floating-point precision.
    ///
    /// \param Value   The value to check.
    /// \param Minimum The minimum bound of the range.
    /// \param Maximum The maximum bound of the range.
    /// \return `true` if the value is within the range, `false` otherwise.
    template<typename Type>
    constexpr Bool IsBetween(Type Value, Type Minimum, Type Maximum)
    {
        if constexpr (IsReal<Type>)
        {
            const Type ToleranceMin = kEpsilon<Type> * Max(Abs(Value), Abs(Minimum), Type(1));
            const Type ToleranceMax = kEpsilon<Type> * Max(Abs(Value), Abs(Maximum), Type(1));
            return (Value >= Minimum - ToleranceMin && Value <= Maximum + ToleranceMax);
        }
        else
        {
            return (Value >= Minimum && Value <= Maximum);
        }
    }

    /// \brief Checks whether \p Value is a Not-a-Number (NaN) via its IEEE 754 bit pattern.
    ///
    /// \param Value The value to inspect.
    /// \return `true` if \p Value is NaN, `false` otherwise.
    template<IsReal Type>
    constexpr Bool IsNaN(Type Value)
    {
        if constexpr (sizeof(Type) == sizeof(Real32))
        {
            return (CastBit<UInt32>(Value) & 0x7FFFFFFFu) > 0x7F800000u;
        }
        else
        {
            return (CastBit<UInt64>(Value) & 0x7FFFFFFFFFFFFFFFull) > 0x7FF0000000000000ull;
        }
    }

    /// \brief Checks whether \p Value is positive or negative infinity via its IEEE 754 bit pattern.
    ///
    /// \param Value The value to inspect.
    /// \return `true` if \p Value is infinite, `false` otherwise.
    template<IsReal Type>
    constexpr Bool IsInf(Type Value)
    {
        if constexpr (sizeof(Type) == sizeof(Real32))
        {
            return (CastBit<UInt32>(Value) & 0x7FFFFFFFu) == 0x7F800000u;
        }
        else
        {
            return (CastBit<UInt64>(Value) & 0x7FFFFFFFFFFFFFFFull) == 0x7FF0000000000000ull;
        }
    }

    /// \brief Returns the number of decimal digits required to represent \p Value.
    ///
    /// \param Value The non-zero integral value to inspect.
    /// \return The number of decimal digits in the base-10 representation of \p Value.
    template<IsIntegral Type>
    constexpr UInt CountDigitsDecimal(Type Value)
    {
        using Bits = Unsigned<Type>;

        static constexpr UInt8 kTable[64] =
        {
            20, 19, 19, 19, 19, 18, 18, 18, 17, 17, 17, 16, 16, 16, 16, 15,
            15, 15, 14, 14, 14, 13, 13, 13, 13, 12, 12, 12, 11, 11, 11, 10,
            10, 10, 10,  9,  9,  9,  8,  8,  8,  7,  7,  7,  7,  6,  6,  6,
             5,  5,  5,  4,  4,  4,  4,  3,  3,  3,  2,  2,  2,  1,  1,  1
        };

        const UInt64 Number = static_cast<UInt64>(static_cast<Bits>(Value));
        const UInt64 Digits = kTable[CountLeadingZeros(Number)];
        return Digits - (Number < Pow10(Digits - 1));
    }

    /// \brief Returns the number of binary digits required to represent \p Value.
    ///
    /// \param Value The non-zero integral value to inspect.
    /// \return The number of bits in the binary representation of \p Value.
    template<IsIntegral Type>
    constexpr Type CountDigitsBinary(Type Value)
    {
        return (sizeof(Type) * 8) - CountLeadingZeros(Value);
    }

    /// \brief Returns the number of hexadecimal digits required to represent \p Value.
    ///
    /// \param Value The non-zero integral value to inspect.
    /// \return The number of hex digits in the base-16 representation of \p Value.
    template<IsIntegral Type>
    constexpr UInt CountDigitsHexadecimal(Type Value)
    {
        return (CountDigitsBinary(Value) + 3) >> 2;
    }

    /// \brief Returns the number of digits required to represent \p Value in the given \p Base.
    ///
    /// \param Value The integral value to inspect.
    /// \return The number of digits needed to represent \p Value in base \p Base.
    template<UInt Base, IsIntegral Type>
    constexpr UInt CountDigits(Type Value)
    {
        if (Value == Type(0))
        {
            return 1;
        }

        if constexpr (Base == 2)
        {
            return ::CountDigitsBinary(Value);
        }
        else if constexpr (Base == 10)
        {
            return ::CountDigitsDecimal(Value);
        }
        else if constexpr (Base == 16)
        {
            return ::CountDigitsHexadecimal(Value);
        }
        else
        {
            static_assert(false, "Unsupported base. Only bases 2, 10, and 16 are supported.");

            return 0u;
        }
    }

    /// \brief Returns the number of digits required to represent \p Value with \p Precision precision.
    ///
    /// \param Value     The floating-point value to inspect.
    /// \param Precision The number of digits after the decimal point.
    /// \return The number of digits needed to represent \p Value with \p Precision precision.
    template<IsReal Type>
    constexpr UInt CountDigits(Type Value, UInt Precision = 6)
    {
        if (IsNaN(Value))
        {
            return 3; // "NaN"
        }

        if (IsInf(Value))
        {
            return 3; // "Inf"
        }

        if (Precision > 0)
        {
            const UInt64 Scale  = Pow10(Precision);
            const UInt64 Scaled = Abs(Value) * Scale + 0.5;
            return CountDigits<10>(Scaled / Scale) + 1 + Precision;
        }
        return CountDigits<10>(static_cast<UInt>(::Round(Value)));
    }

    /// \brief Converts 2D coordinates to a 1D index based on the width of the 2D structure.
    ///
    /// \param X     The x-coordinate (column index).
    /// \param Y     The y-coordinate (row index).
    /// \param Width The width of the 2D structure (number of columns).
    /// \return The corresponding 1D index for the given 2D coordinates.
    template<typename Type>
    constexpr auto ConvertTo1D(Type X, Type Y, Type Width)
    {
        return Y * Width + X;
    }

    /// \brief Converts 3D coordinates to a 1D index based on the width and height of the 3D structure.
    ///
    /// \param X      The x-coordinate (column index).
    /// \param Y      The y-coordinate (row index).
    /// \param Z      The z-coordinate (depth index).
    /// \param Width  The width of the 3D structure (number of columns).
    /// \param Height The height of the 3D structure (number of rows).
    /// \return The corresponding 1D index for the given 3D coordinates.
    template<typename Type>
    constexpr auto ConvertTo1D(Type X, Type Y, Type Z, Type Width, Type Height)
    {
        return Z * (Width * Height) + Y * Width + X;
    }

    /// \brief Encodes a value into the whole range of an integer, the way a normalized vertex attribute reads it back.
    ///
    /// \param Value The value to encode, which is held to the range the type spans.
    /// \return The value spread over the integer's range, rounded to the nearest step.
    template<IsIntegral Type>
    constexpr Type EncodeNormalized(Real32 Value)
    {
        if constexpr (IsSigned<Type>)
        {
            return static_cast<Type>(Round(Clamp(Value, -1.0f, 1.0f) * static_cast<Real32>(kMaximum<Type>)));
        }
        else
        {
            return static_cast<Type>(Clamp(Value, 0.0f, 1.0f) * static_cast<Real32>(kMaximum<Type>) + 0.5f);
        }
    }

    /// \brief Decodes a value \ref EncodeNormalized spread over an integer's range.
    ///
    /// \param Value The integer to decode.
    /// \return The value it stands for, over zero through one or negative one through one.
    template<IsIntegral Type>
    constexpr Real32 DecodeNormalized(Type Value)
    {
        const Real32 Result = static_cast<Real32>(Value) / static_cast<Real32>(kMaximum<Type>);

        if constexpr (IsSigned<Type>)
        {
            return Max(Result, -1.0f);
        }
        else
        {
            return Result;
        }
    }

    /// \brief Encodes a value as a fixed-point integer, at a given count of steps per unit.
    ///
    /// \param Value The value to encode.
    /// \param Scale The count of steps one unit is cut into.
    /// \return The value in steps, rounded to the nearest one and held to what the type can carry.
    template<IsIntegral Type>
    ZY_INLINE Type EncodeFixed(Real32 Value, Real32 Scale)
        requires (sizeof(Type) <= sizeof(UInt32))
    {
        constexpr Real64 Bottom = static_cast<Real64>(kMinimum<Type>);
        constexpr Real64 Top    = static_cast<Real64>(kMaximum<Type>);

        return static_cast<Type>(Clamp(Round(static_cast<Real64>(Value) * Scale), Bottom, Top));
    }

    /// \brief Decodes a value \ref EncodeFixed cut into steps.
    ///
    /// \param Value The value in steps.
    /// \param Scale The count of steps one unit was cut into.
    /// \return The value the steps stand for.
    template<IsIntegral Type>
    ZY_INLINE Real32 DecodeFixed(Type Value, Real32 Scale)
    {
        return static_cast<Real32>(Value) / Scale;
    }
}