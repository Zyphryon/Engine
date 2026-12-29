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

#include "Vector3.hpp"

#if   defined(ZY_ARCH_X86_64)
#include <immintrin.h>
#elif defined(ZY_ARCH_ARM64)
#include <arm_neon.h>
#elif defined(ZY_ARCH_WASM32) || defined(ZY_ARCH_WASM64)
#include <wasm_simd128.h>
#endif

// -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
// [   CODE   ]
// -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

inline namespace ZyMath
{
    /// \brief Represents a SIMD vector with (x, y, z, w) floating-point components.
    class ZY_API ZY_ALIGN(16) Vector4 final
    {
    public:

        /// \brief Constructs a vector with all components zero.
        ZY_INLINE Vector4();

        /// \brief Constructs a vector with every component set to the same value.
        ///
        /// \param Scalar The scalar value used to initialize all components.
        ZY_INLINE Vector4(Real32 Scalar);

        /// \brief Constructs a vector from its x, y, z and w components.
        ///
        /// \param X The x-component of the vector.
        /// \param Y The y-component of the vector.
        /// \param Z The z-component of the vector.
        /// \param W The w-component of the vector (default is 0.0f).
        ZY_INLINE Vector4(Real32 X, Real32 Y, Real32 Z, Real32 W = 0.0f);

        /// \brief Constructs a vector from a 3D vector and a w-component.
        ///
        /// \param XYZ The vector supplying the x, y and z components.
        /// \param W   The w-component of the vector (default is 0.0f).
        ZY_INLINE explicit Vector4(ConstRef<Vector3> XYZ, Real32 W = 0.0f)
            : Vector4(XYZ.GetX(), XYZ.GetY(), XYZ.GetZ(), W)
        {
        }

        /// \brief Constructs a vector from four contiguous 32-bit floats.
        ///
        /// \param Values The four contiguous 32-bit floats to read, at an address that must be 16-byte aligned.
        ZY_INLINE Vector4(ConstPtr<Real32> Values);

        /// \brief Stores the vector components into a float array.
        ///
        /// \param Output Receives the four components, at an address that must be 16-byte aligned.
        ZY_INLINE void Store(Ptr<Real32> Output) const;

        /// \brief Checks if every lane of a comparison mask is set.
        ///
        /// \return `true` if every lane has its sign bit set, `false` otherwise.
        ZY_INLINE Bool IsAllTrue() const;

        /// \brief Checks if any lane of a comparison mask is set.
        ///
        /// \return `true` if any lane has its sign bit set, `false` otherwise.
        ZY_INLINE Bool IsAnyTrue() const;

        /// \brief Checks if the vector is approximately a zero vector.
        ///
        /// \tparam Tolerance The largest length still counted as zero.
        /// \return `true` if the length is within the tolerance, `false` otherwise.
        template<Real32 Tolerance = kEpsilon<Real32>>
        ZY_INLINE Bool IsAlmostZero() const
        {
            return GetLengthSquared() <= (Tolerance * Tolerance);
        }

        /// \brief Checks if this vector is approximately equal to another vector.
        ///
        /// \tparam Tolerance The largest difference per component still counted as equal.
        /// \param Other The vector to compare to.
        /// \return `true` if all components are within the tolerance, `false` otherwise.
        template<Real32 Tolerance = kEpsilon<Real32>>
        ZY_INLINE Bool IsAlmostEqual(Vector4 Other) const
        {
            return (Abs((* this) - Other) <= Vector4(Tolerance)).IsAllTrue();
        }

        /// \brief Checks if the vector is normalized.
        ///
        /// \tparam Tolerance The largest gap between the squared length and one.
        /// \return `true` if the squared length is approximately 1.0f, `false` otherwise.
        template<Real32 Tolerance = kTolerance<Real32>>
        ZY_INLINE Bool IsNormalized() const
        {
            return ZyBase::Abs(GetLengthSquared() - 1.0f) <= Tolerance;
        }

        /// \brief Checks if this vector is parallel to another vector (based on the XYZ components).
        ///
        /// \param Other The vector to compare against.
        /// \return `true` if their XYZ parts lie along one line, either way round, `false` otherwise.
        ZY_INLINE Bool IsParallel(Vector4 Other) const
        {
            return Cross3(* this, Other).IsAlmostZero();
        }

        /// \brief Checks if all components are finite values.
        ///
        /// \return `true` if all components are finite (not infinity or NaN), `false` otherwise.
        ZY_INLINE Bool IsFinite() const
        {
            return (Abs(* this) < Vector4(kInfinity<Real32>)).IsAllTrue();
        }

        /// \brief Gets the x-component of the vector.
        ///
        /// \return The x-component.
        ZY_INLINE Real32 GetX() const;

        /// \brief Gets the y-component of the vector.
        ///
        /// \return The y-component.
        ZY_INLINE Real32 GetY() const;

        /// \brief Gets the z-component of the vector.
        ///
        /// \return The z-component.
        ZY_INLINE Real32 GetZ() const;

        /// \brief Gets the w-component of the vector.
        ///
        /// \return The w-component.
        ZY_INLINE Real32 GetW() const;

        /// \brief Gets the (x, y) components as a 2D vector.
        ///
        /// \return The 2D vector holding the (x, y) components.
        ZY_INLINE Vector2 GetXY() const
        {
            return Vector2(GetX(), GetY());
        }

        /// \brief Gets the (x, y, z) components as a 3D vector.
        ///
        /// \return The 3D vector holding the (x, y, z) components.
        ZY_INLINE Vector3 GetXYZ() const
        {
            return Vector3(GetX(), GetY(), GetZ());
        }

        /// \brief Calculates the length (magnitude) of the vector.
        ///
        /// \return The length of the vector.
        ZY_INLINE Real32 GetLength() const;

        /// \brief Calculates the squared length of the vector.
        ///
        /// \return The squared length of the vector (no square root).
        ZY_INLINE Real32 GetLengthSquared() const
        {
            return Dot(* this, * this);
        }

        /// \brief Calculates the Euclidean distance between this vector and another vector.
        ///
        /// \param Target The vector to calculate the distance to.
        /// \return The distance between the two vectors.
        ZY_INLINE Real32 GetDistance(Vector4 Target) const
        {
            return (* this - Target).GetLength();
        }

        /// \brief Calculates the squared distance between this vector and another vector.
        ///
        /// \param Target The vector to calculate the squared distance to.
        /// \return The squared distance between the two vectors.
        ZY_INLINE Real32 GetDistanceSquared(Vector4 Target) const
        {
            return (* this - Target).GetLengthSquared();
        }

        /// \brief Gets the angle in radians between this vector and another.
        ///
        /// \param Other The other vector to compare with.
        /// \return The angle in radians between the two vectors (range [0, π]).
        ZY_INLINE Angle GetAngle(Vector4 Other) const
        {
            const Real32 Length = GetLength() * Other.GetLength();
            ZY_ASSERT(!::IsAlmostZero(Length), "Cannot compute angle with zero-length vector");

            return Angle::FromCosine(::Clamp(Dot(* this, Other) / Length, -1.0f, 1.0f));
        }

        /// \brief Reduces the vector by summing all components.
        ///
        /// \return The sum of all four components (X + Y + Z + W).
        ZY_INLINE Real32 ReduceSum() const;

        /// \brief Reduces the vector by subtracting its components in pairs.
        ///
        /// \return The result of (X - Y) - (Z - W).
        ZY_INLINE Real32 ReduceSubtract() const;

        /// \brief Reduces the vector by finding the minimum component.
        ///
        /// \return The minimum value among all four components.
        ZY_INLINE Real32 ReduceMin() const
        {
            const Vector4 Pair = Min(* this, Swizzle<1, 0, 3, 2>(* this));
            return Min(Pair, Swizzle<2, 3, 0, 1>(Pair)).GetX();
        }

        /// \brief Reduces the vector by finding the maximum component.
        ///
        /// \return The maximum value among all four components.
        ZY_INLINE Real32 ReduceMax() const
        {
            const Vector4 Pair = Max(* this, Swizzle<1, 0, 3, 2>(* this));
            return Max(Pair, Swizzle<2, 3, 0, 1>(Pair)).GetX();
        }

        /// \brief Adds another vector to this vector.
        ///
        /// \param Other The vector to add.
        /// \return The sum of this vector and the input vector.
        ZY_INLINE Vector4 operator+(Vector4 Other) const;

        /// \brief Adds a scalar to all components of this vector.
        ///
        /// \param Scalar The scalar to add.
        /// \return The vector with the scalar added to all components.
        ZY_INLINE Vector4 operator+(Real32 Scalar) const
        {
            return (* this) + Vector4(Scalar);
        }

        /// \brief Negates the vector.
        ///
        /// \return The negation of this vector.
        ZY_INLINE Vector4 operator-() const;

        /// \brief Subtracts another vector from this vector.
        ///
        /// \param Other The vector to subtract.
        /// \return The difference of the two vectors.
        ZY_INLINE Vector4 operator-(Vector4 Other) const;

        /// \brief Subtracts a scalar from all components of this vector.
        ///
        /// \param Scalar The scalar to subtract.
        /// \return The vector with the scalar subtracted from all components.
        ZY_INLINE Vector4 operator-(Real32 Scalar) const
        {
            return (* this) - Vector4(Scalar);
        }

        /// \brief Multiplies all components of this vector by another vector.
        ///
        /// \param Other The vector to multiply by.
        /// \return The product of the two vectors.
        ZY_INLINE Vector4 operator*(Vector4 Other) const;

        /// \brief Multiplies all components of this vector by a scalar.
        ///
        /// \param Scalar The scalar to multiply by.
        /// \return The vector with the scalar multiplied by all components.
        ZY_INLINE Vector4 operator*(Real32 Scalar) const
        {
            return (* this) * Vector4(Scalar);
        }

        /// \brief Divides all components of this vector by another vector.
        ///
        /// \param Other The vector to divide by.
        /// \return The quotient of the two vectors.
        ZY_INLINE Vector4 operator/(Vector4 Other) const;

        /// \brief Divides all components of this vector by a scalar.
        ///
        /// \param Scalar The scalar to divide by.
        /// \return The vector with all components divided by the scalar.
        ZY_INLINE Vector4 operator/(Real32 Scalar) const
        {
            return (* this) / Vector4(Scalar);
        }

        /// \brief Computes the bitwise NOT of this vector.
        ///
        /// \return The vector with all bits inverted.
        ZY_INLINE Vector4 operator~() const;

        /// \brief Computes the bitwise AND of this vector with another vector.
        ///
        /// \param Other The vector to AND with.
        /// \return The vector with component-wise bitwise AND.
        ZY_INLINE Vector4 operator&(Vector4 Other) const;

        /// \brief Computes the bitwise OR of this vector with another vector.
        ///
        /// \param Other The vector to OR with.
        /// \return The vector with component-wise bitwise OR.
        ZY_INLINE Vector4 operator|(Vector4 Other) const;

        /// \brief Computes the bitwise XOR of this vector with another vector.
        ///
        /// \param Other The vector to XOR with.
        /// \return The vector with component-wise bitwise XOR.
        ZY_INLINE Vector4 operator^(Vector4 Other) const;

        /// \brief Adds another vector to this vector in-place.
        ///
        /// \param Other The vector to add.
        /// \return This vector.
        ZY_INLINE Ref<Vector4> operator+=(Vector4 Other)
        {
            return (* this) = (* this) + Other;
        }

        /// \brief Adds a scalar value to all components of this vector in-place.
        ///
        /// \param Scalar The scalar value to add.
        /// \return This vector.
        ZY_INLINE Ref<Vector4> operator+=(Real32 Scalar)
        {
            return (* this) = (* this) + Scalar;
        }

        /// \brief Subtracts another vector from this vector in-place.
        ///
        /// \param Other The vector to subtract.
        /// \return This vector.
        ZY_INLINE Ref<Vector4> operator-=(Vector4 Other)
        {
            return (* this) = (* this) - Other;
        }

        /// \brief Subtracts a scalar value from all components of this vector in-place.
        ///
        /// \param Scalar The scalar value to subtract.
        /// \return This vector.
        ZY_INLINE Ref<Vector4> operator-=(Real32 Scalar)
        {
            return (* this) = (* this) - Scalar;
        }

        /// \brief Multiplies this vector by another vector in-place.
        ///
        /// \param Other The vector to multiply by.
        /// \return This vector.
        ZY_INLINE Ref<Vector4> operator*=(Vector4 Other)
        {
            return (* this) = (* this) * Other;
        }

        /// \brief Multiplies all components of this vector by a scalar value in-place.
        ///
        /// \param Scalar The scalar value to multiply.
        /// \return This vector.
        ZY_INLINE Ref<Vector4> operator*=(Real32 Scalar)
        {
            return (* this) = (* this) * Scalar;
        }

        /// \brief Divides this vector by another vector in-place.
        ///
        /// \param Other The vector to divide by.
        /// \return This vector.
        ZY_INLINE Ref<Vector4> operator/=(Vector4 Other)
        {
            return (* this) = (* this) / Other;
        }

        /// \brief Divides all components of this vector by a scalar value in-place.
        ///
        /// \param Scalar The scalar value to divide by.
        /// \return This vector.
        ZY_INLINE Ref<Vector4> operator/=(Real32 Scalar)
        {
            return (* this) = (* this) / Scalar;
        }

        /// \brief Computes the bitwise AND of this vector with another vector in-place.
        ///
        /// \param Other The vector to AND with.
        /// \return This vector.
        ZY_INLINE Ref<Vector4> operator&=(Vector4 Other)
        {
            return (* this) = (* this) & Other;
        }

        /// \brief Computes the bitwise OR of this vector with another vector in-place.
        ///
        /// \param Other The vector to OR with.
        /// \return This vector.
        ZY_INLINE Ref<Vector4> operator|=(Vector4 Other)
        {
            return (* this) = (* this) | Other;
        }

        /// \brief Computes the bitwise XOR of this vector with another vector in-place.
        ///
        /// \param Other The vector to XOR with.
        /// \return This vector.
        ZY_INLINE Ref<Vector4> operator^=(Vector4 Other)
        {
            return (* this) = (* this) ^ Other;
        }

        /// \brief Compares this vector with another for component-wise equality.
        ///
        /// \param Other The vector to compare against.
        /// \return The vector with component-wise comparison results (all bits set if equal).
        ZY_INLINE Vector4 operator==(Vector4 Other) const;

        /// \brief Compares this vector with another for component-wise inequality.
        ///
        /// \param Other The vector to compare against.
        /// \return The vector with component-wise comparison results (all bits set if unequal).
        ZY_INLINE Vector4 operator!=(Vector4 Other) const;

        /// \brief Compares this vector with another for component-wise less-than relationship.
        ///
        /// \param Other The vector to compare against.
        /// \return The vector with component-wise comparison results (all bits set if true).
        ZY_INLINE Vector4 operator<(Vector4 Other) const;

        /// \brief Compares this vector with another for component-wise less-than or equal relationship.
        ///
        /// \param Other The vector to compare against.
        /// \return The vector with component-wise comparison results (all bits set if true).
        ZY_INLINE Vector4 operator<=(Vector4 Other) const;

        /// \brief Compares this vector with another for component-wise greater-than relationship.
        ///
        /// \param Other The vector to compare against.
        /// \return The vector with component-wise comparison results (all bits set if true).
        ZY_INLINE Vector4 operator>(Vector4 Other) const;

        /// \brief Compares this vector with another for component-wise greater-than or equal relationship.
        ///
        /// \param Other The vector to compare against.
        /// \return The vector with component-wise comparison results (all bits set if true).
        ZY_INLINE Vector4 operator>=(Vector4 Other) const;

        /// \brief Gets a string representation of this object.
        ///
        /// \param Buffer The string buffer to write the output to.
        template<typename Output>
        ZY_INLINE constexpr void OnFormat(Ref<Output> Buffer) const
        {
            ZY_ALIGN(16) Array<Real32, 4> Result;
            Store(Result.GetData());

            ZyFormat::Processor::Format(Buffer, "({0}, {1}, {2}, {3})", Result[0], Result[1], Result[2], Result[3]);
        }

    public:

        /// \brief Gets the zero vector (0.0f, 0.0f, 0.0f, 0.0f).
        ///
        /// \return The zero vector.
        ZY_INLINE static Vector4 Zero()
        {
            return Vector4();
        }

        /// \brief Gets the one vector (1.0f, 1.0f, 1.0f, 1.0f).
        ///
        /// \return The one vector.
        ZY_INLINE static Vector4 One()
        {
            return Vector4(1.0f, 1.0f, 1.0f, 1.0f);
        }

        /// \brief Gets the unit vector along the X-axis (1.0f, 0.0f, 0.0f, 0.0f).
        ///
        /// \return The unit vector along the X-axis.
        ZY_INLINE static Vector4 UnitX()
        {
            return Vector4(1.0f, 0.0f, 0.0f, 0.0f);
        }

        /// \brief Gets the unit vector along the Y-axis (0.0f, 1.0f, 0.0f, 0.0f).
        ///
        /// \return The unit vector along the Y-axis.
        ZY_INLINE static Vector4 UnitY()
        {
            return Vector4(0.0f, 1.0f, 0.0f, 0.0f);
        }

        /// \brief Gets the unit vector along the Z-axis (0.0f, 0.0f, 1.0f, 0.0f).
        ///
        /// \return The unit vector along the Z-axis.
        ZY_INLINE static Vector4 UnitZ()
        {
            return Vector4(0.0f, 0.0f, 1.0f, 0.0f);
        }

        /// \brief Gets the unit vector along the W-axis (0.0f, 0.0f, 0.0f, 1.0f).
        ///
        /// \return The unit vector along the W-axis.
        ZY_INLINE static Vector4 UnitW()
        {
            return Vector4(0.0f, 0.0f, 0.0f, 1.0f);
        }

        /// \brief Projects the source vector onto the target vector, leaving W out of the dot products.
        ///
        /// \param Source The vector to be projected.
        /// \param Target The vector onto which the source is projected.
        /// \return The projection of source onto target.
        ZY_INLINE static Vector4 Project(Vector4 Source, Vector4 Target)
        {
            const Real32 Denominator = Dot3(Target, Target);
            ZY_ASSERT(!::IsAlmostZero(Denominator), "Cannot project onto zero-length vector");

            return Target * (Dot3(Source, Target) / Denominator);
        }

        /// \brief Normalizes the given vector to unit length.
        ///
        /// \param Vector The vector to normalize.
        /// \return The normalized vector with magnitude 1.0f.
        ZY_INLINE static Vector4 Normalize(Vector4 Vector)
        {
            const Real32 Length = Vector.GetLength();
            ZY_ASSERT(!::IsAlmostZero(Length), "Cannot normalize a zero-length vector");

            return Vector * (1.0f / Length);
        }

        /// \brief Normalizes the XYZ components of a vector to unit length, scaling W along with them.
        ///
        /// \param Vector The vector to normalize.
        /// \return The vector divided by its XYZ length, or unchanged when that length is almost zero.
        ZY_INLINE static Vector4 Normalize3(Vector4 Vector)
        {
            const Real32 Length = Vector.GetXYZ().GetLength();
            return ::IsAlmostZero(Length) ? Vector : Vector / Length;
        }

        /// \brief Reflects the incident vector over the given normal, leaving W out of the dot product.
        ///
        /// \param Incident The incoming vector to reflect.
        /// \param Normal   The surface normal to reflect across, unit length with W at zero.
        /// \return The reflected vector.
        ZY_INLINE static Vector4 Reflect(Vector4 Incident, Vector4 Normal)
        {
            ZY_ASSERT(Normal.IsNormalized(), "Normal must be normalized before reflection");

            return Incident - Normal * (2.0f * Dot3(Incident, Normal));
        }

        /// \brief Encodes a vector into the whole range of an integer per lane.
        ///
        /// \param Value The vector to encode, each lane held to the range the integer spans.
        /// \return The lanes in order, each spread over the integer's range.
        template<typename Integer>
        ZY_INLINE static Array<Integer, 4> EncodeNormalized(Vector4 Value)
            requires(IsIntegral<Integer>)
        {
            return Array(
                ::EncodeNormalized<Integer>(Value.GetX()),
                ::EncodeNormalized<Integer>(Value.GetY()),
                ::EncodeNormalized<Integer>(Value.GetZ()),
                ::EncodeNormalized<Integer>(Value.GetW()));
        }

        /// \brief Encodes a vector as fixed-point integers, at a given count of steps per unit.
        ///
        /// \param Value The vector to encode.
        /// \param Scale The count of steps one unit is cut into.
        /// \return The lanes in order, each in steps and held to what the integer can carry.
        template<typename Integer>
        ZY_INLINE static Array<Integer, 4> EncodeFixed(Vector4 Value, Real32 Scale)
            requires(IsIntegral<Integer>)
        {
            return Array(
                ::EncodeFixed<Integer>(Value.GetX(), Scale),
                ::EncodeFixed<Integer>(Value.GetY(), Scale),
                ::EncodeFixed<Integer>(Value.GetZ(), Scale),
                ::EncodeFixed<Integer>(Value.GetW(), Scale));
        }

        /// \brief Encodes a vector as half-precision lanes, the way a half vertex attribute reads it back.
        ///
        /// \param Value The vector to encode.
        /// \return The lanes in order, each rounded to the nearest half.
        ZY_INLINE static Array<Half, 4> EncodeHalf(Vector4 Value)
        {
            return Array(Half(Value.GetX()), Half(Value.GetY()), Half(Value.GetZ()), Half(Value.GetW()));
        }

        /// \brief Computes the dot product of two vectors.
        ///
        /// \param P0 The first vector.
        /// \param P1 The second vector.
        /// \return The dot product of the two vectors.
        ZY_INLINE static Real32 Dot(Vector4 P0, Vector4 P1);

        /// \brief Computes the dot product of the XYZ components of two vectors, ignoring W.
        ///
        /// \param P0 The first vector.
        /// \param P1 The second vector.
        /// \return The dot product of the XYZ components of the two vectors.
        ZY_INLINE static Real32 Dot3(Vector4 P0, Vector4 P1);

        /// \brief Computes the cross product of the XYZ components of two vectors.
        ///
        /// \param P0 The first vector.
        /// \param P1 The second vector.
        /// \return The vector containing the cross product of the XYZ components, with W = 0.
        ZY_INLINE static Vector4 Cross3(Vector4 P0, Vector4 P1);

        /// \brief Gets the component-wise minimum of two vectors.
        ///
        /// \param P0 The first vector.
        /// \param P1 The second vector.
        /// \return The vector with the component-wise minimum values.
        ZY_INLINE static Vector4 Min(Vector4 P0, Vector4 P1);

        /// \brief Gets the component-wise maximum of two vectors.
        ///
        /// \param P0 The first vector.
        /// \param P1 The second vector.
        /// \return The vector with the component-wise maximum values.
        ZY_INLINE static Vector4 Max(Vector4 P0, Vector4 P1);

        /// \brief Gets the component-wise absolute value of a vector.
        ///
        /// \param Vector The vector to take the absolute value of.
        /// \return The vector with the absolute value of each component.
        ZY_INLINE static Vector4 Abs(Vector4 Vector);

        /// \brief Clamps each component of a vector between the corresponding components of min and max vectors.
        ///
        /// \param Vector  The source vector to clamp.
        /// \param Minimum The vector specifying the minimum bounds.
        /// \param Maximum The vector specifying the maximum bounds.
        /// \return The vector with each component clamped between the min and max values.
        ZY_INLINE static Vector4 Clamp(Vector4 Vector, Vector4 Minimum, Vector4 Maximum)
        {
            return Max(Min(Vector, Maximum), Minimum);
        }

        /// \brief Gets a vector with each component floored to the nearest integer.
        ///
        /// \param Vector The vector to floor.
        /// \return The vector with all components rounded down.
        ZY_INLINE static Vector4 Floor(Vector4 Vector);

        /// \brief Gets a vector with each component ceiled to the nearest integer.
        ///
        /// \param Vector The vector to ceil.
        /// \return The vector with all components rounded up.
        ZY_INLINE static Vector4 Ceil(Vector4 Vector);

        /// \brief Computes the reciprocal square root of each component.
        ///
        /// \param Vector The vector to compute reciprocal square root of.
        /// \return The vector with the reciprocal square root of each component.
        ZY_INLINE static Vector4 ReciprocalSqrt(Vector4 Vector);

        /// \brief Computes an approximate reciprocal square root of each component.
        ///
        /// \param Vector The vector to compute the reciprocal square root of.
        /// \return The vector with an approximate reciprocal square root of each component.
        ZY_INLINE static Vector4 ReciprocalSqrtFast(Vector4 Vector);

        /// \brief Computes the square root of each component.
        ///
        /// \param Vector The vector to compute square root of.
        /// \return The vector with the square root of each component.
        ZY_INLINE static Vector4 Sqrt(Vector4 Vector);

        /// \brief Computes an approximate square root of each component.
        ///
        /// \param Vector The vector to compute the square root of.
        /// \return The vector with an approximate square root of each component.
        ZY_INLINE static Vector4 SqrtFast(Vector4 Vector);

        /// \brief Shuffles components with another vector using template indices.
        ///
        /// \tparam X The lane of \p P0 to place in the X component (0-3).
        /// \tparam Y The lane of \p P0 to place in the Y component (0-3).
        /// \tparam Z The lane of \p P1 to place in the Z component (0-3).
        /// \tparam W The lane of \p P1 to place in the W component (0-3).
        /// \param P0 The vector supplying the X and Y components.
        /// \param P1 The vector supplying the Z and W components.
        /// \return The vector (P0[X], P0[Y], P1[Z], P1[W]).
        template<SInt X, SInt Y, SInt Z, SInt W>
        ZY_INLINE static Vector4 Shuffle(Vector4 P0, Vector4 P1);

        /// \brief Swizzles components of a vector using template indices.
        ///
        /// \tparam X The index for the X component (0-3).
        /// \tparam Y The index for the Y component (0-3).
        /// \tparam Z The index for the Z component (0-3).
        /// \tparam W The index for the W component (0-3).
        /// \param Vector The vector to swizzle.
        /// \return The vector (Vector[X], Vector[Y], Vector[Z], Vector[W]).
        template<SInt X, SInt Y, SInt Z, SInt W>
        ZY_INLINE static Vector4 Swizzle(Vector4 Vector)
        {
            return Shuffle<X, Y, Z, W>(Vector, Vector);
        }

        /// \brief Replicates the X component to all components.
        ///
        /// \param Vector The vector to splat.
        /// \return The vector with all components set to the X value.
        ZY_INLINE static Vector4 SplatX(Vector4 Vector)
        {
            return Swizzle<0, 0, 0, 0>(Vector);
        }

        /// \brief Replicates the Y component to all components.
        ///
        /// \param Vector The vector to splat.
        /// \return The vector with all components set to the Y value.
        ZY_INLINE static Vector4 SplatY(Vector4 Vector)
        {
            return Swizzle<1, 1, 1, 1>(Vector);
        }

        /// \brief Replicates the Z component to all components.
        ///
        /// \param Vector The vector to splat.
        /// \return The vector with all components set to the Z value.
        ZY_INLINE static Vector4 SplatZ(Vector4 Vector)
        {
            return Swizzle<2, 2, 2, 2>(Vector);
        }

        /// \brief Replicates the W component to all components.
        ///
        /// \param Vector The vector to splat.
        /// \return The vector with all components set to the W value.
        ZY_INLINE static Vector4 SplatW(Vector4 Vector)
        {
            return Swizzle<3, 3, 3, 3>(Vector);
        }

        /// \brief Selects components from two vectors based on a compile-time mask.
        ///
        /// \tparam Mask The selection mask (bit i selects from P1 if set, else from P0).
        /// \param P0 The vector to select from when mask bits are clear.
        /// \param P1 The vector to select from when mask bits are set.
        /// \return The vector with selected components.
        template<UInt8 Mask>
        ZY_INLINE static Vector4 Select(Vector4 P0, Vector4 P1);

        /// \brief Selects components from two vectors based on a comparison mask.
        ///
        /// \param P0   The vector to select from where a mask lane is clear.
        /// \param P1   The vector to select from where a mask lane is set.
        /// \param Mask The comparison mask, each lane either all bits set or all bits clear.
        /// \return The vector with selected components.
        ZY_INLINE static Vector4 Select(Vector4 P0, Vector4 P1, Vector4 Mask);

        /// \brief Merges the lower components of two vectors.
        ///
        /// \param P0 The first vector providing lower components.
        /// \param P1 The second vector providing lower components.
        /// \return The vector (P0.x, P0.y, P1.x, P1.y).
        ZY_INLINE static Vector4 MergeLow(Vector4 P0, Vector4 P1);

        /// \brief Merges the higher components of two vectors.
        ///
        /// \param P0 The first vector providing higher components.
        /// \param P1 The second vector providing higher components.
        /// \return The vector (P0.z, P0.w, P1.z, P1.w).
        ZY_INLINE static Vector4 MergeHigh(Vector4 P0, Vector4 P1);

        /// \brief Zips the lower components of two vectors.
        ///
        /// \param P0 The first vector.
        /// \param P1 The second vector.
        /// \return The vector (P0.x, P1.x, P0.y, P1.y).
        ZY_INLINE static Vector4 ZipLow(Vector4 P0, Vector4 P1);

        /// \brief Zips the higher components of two vectors.
        ///
        /// \param P0 The first vector.
        /// \param P1 The second vector.
        /// \return The vector (P0.z, P1.z, P0.w, P1.w).
        ZY_INLINE static Vector4 ZipHigh(Vector4 P0, Vector4 P1);

        /// \brief Transposes four vectors, taken as the rows of a 4x4 block.
        ///
        /// \param P0 The first vector.
        /// \param P1 The second vector.
        /// \param P2 The third vector.
        /// \param P3 The fourth vector.
        /// \return The four vectors holding every X, every Y, every Z and every W component.
        ZY_INLINE static Array<Vector4, 4> Transpose(Vector4 P0, Vector4 P1, Vector4 P2, Vector4 P3)
        {
            const Vector4 Temp0 = ZipLow(P0, P1);
            const Vector4 Temp1 = ZipHigh(P0, P1);
            const Vector4 Temp2 = ZipLow(P2, P3);
            const Vector4 Temp3 = ZipHigh(P2, P3);

            return Array(
                MergeLow(Temp0, Temp2),
                MergeHigh(Temp0, Temp2),
                MergeLow(Temp1, Temp3),
                MergeHigh(Temp1, Temp3));
        }

        /// \brief Swizzles a vector to arrange components as (0, 0, 2, 2).
        ///
        /// \param Vector The vector to swizzle.
        /// \return The vector (Vector.x, Vector.x, Vector.z, Vector.z).
        ZY_INLINE static Vector4 Swizzle0022(Vector4 Vector);

        /// \brief Swizzles a vector to arrange components as (1, 1, 3, 3).
        ///
        /// \param Vector The vector to swizzle.
        /// \return The vector (Vector.y, Vector.y, Vector.w, Vector.w).
        ZY_INLINE static Vector4 Swizzle1133(Vector4 Vector);

        /// \brief Provides the name this type is registered under in the reflection system.
        ///
        /// \return The fully qualified reflection name of the type, and how it is shown.
        ZY_INLINE static constexpr auto OnClassify()
        {
            return ZyReflection::Presentation { .Name = "Math.Vector4" };
        }

    private:

        /// \brief Represents the platform SIMD register.
#if   defined(ZY_ARCH_X86_64)
        using Type = __m128;
#elif defined(ZY_ARCH_ARM64)
        using Type = float32x4_t;
#elif defined(ZY_ARCH_WASM32) || defined(ZY_ARCH_WASM64)
        using Type = v128_t;
#endif

        /// \brief Constructs a vector from a platform-specific SIMD register.
        ///
        /// \param Value The SIMD register value to initialize the vector with.
        ZY_INLINE Vector4(Type Value)
            : mData { Value }
        {
        }

    private:

        // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
        // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

        Type mData;
    };
}

#if   defined(ZY_ARCH_X86_64)
#   include "Vector4_SSE4.inl"
#elif defined(ZY_ARCH_ARM64)
#   error "Vector4 has no NEON backend yet, so ARM64 cannot build"
#elif defined(ZY_ARCH_WASM32) || defined(ZY_ARCH_WASM64)
#   include "Vector4_WASM.inl"
#endif