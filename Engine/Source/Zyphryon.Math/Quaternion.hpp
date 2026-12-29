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

#include "Vector4.hpp"

// -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
// [   CODE   ]
// -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

inline namespace ZyMath
{
    /// \brief Represents a quaternion for 3D rotations.
    class ZY_API ZY_ALIGN(16) Quaternion final
    {
    public:

        /// \brief Constructs an identity quaternion.
        ZY_INLINE Quaternion()
            : mData { 0.0f, 0.0f, 0.0f, 1.0f }
        {
        }

        /// \brief Constructs a quaternion from an existing vector.
        ///
        /// \param Data The vector containing the (x, y, z, w) components.
        ZY_INLINE explicit Quaternion(Vector4 Data)
            : mData { Data }
        {
        }

        /// \brief Constructs a quaternion from explicit components.
        ///
        /// \param X The x-component of the quaternion.
        /// \param Y The y-component of the quaternion.
        /// \param Z The z-component of the quaternion.
        /// \param W The w-component of the quaternion.
        ZY_INLINE Quaternion(Real32 X, Real32 Y, Real32 Z, Real32 W)
            : mData { X, Y, Z, W }
        {
        }

        /// \brief Constructs a quaternion from its imaginary (vector) part and real (scalar) part.
        ///
        /// \param Imaginary The vector part of the quaternion (x, y, z components).
        /// \param Real      The scalar (real) part of the quaternion (w component).
        ZY_INLINE Quaternion(Vector3 Imaginary, Real32 Real)
            : mData { Imaginary.GetX(), Imaginary.GetY(), Imaginary.GetZ(), Real }
        {
        }

        /// \brief Stores the quaternion components into a float array.
        ///
        /// \param Output Receives the four components, at an address that must be 16-byte aligned.
        ZY_INLINE void Store(Ptr<Real32> Output) const
        {
            mData.Store(Output);
        }

        /// \brief Checks if the quaternion is the zero quaternion.
        ///
        /// \return `true` if all components are approximately zero, `false` otherwise.
        ZY_INLINE Bool IsAlmostZero() const
        {
            return mData.IsAlmostZero();
        }

        /// \brief Checks if all components are approximately equal to the given values.
        ///
        /// \param X The value to compare with the X component.
        /// \param Y The value to compare with the Y component.
        /// \param Z The value to compare with the Z component.
        /// \param W The value to compare with the W component.
        /// \return `true` if all components are within epsilon, `false` otherwise.
        ZY_INLINE Bool IsAlmostEqual(Real32 X, Real32 Y, Real32 Z, Real32 W) const
        {
            return mData.IsAlmostEqual(Vector4(X, Y, Z, W));
        }

        /// \brief Checks if the quaternion is normalized.
        ///
        /// \return `true` if its length is one within tolerance, `false` otherwise.
        ZY_INLINE Bool IsNormalized() const
        {
            return mData.IsNormalized();
        }

        /// \brief Checks if the quaternion is finite.
        ///
        /// \return `true` if no component is NaN or infinite, `false` otherwise.
        ZY_INLINE Bool IsFinite() const
        {
            return mData.IsFinite();
        }

        /// \brief Gets the x-component of the quaternion.
        ///
        /// \return The x-component.
        ZY_INLINE Real32 GetX() const
        {
            return mData.GetX();
        }

        /// \brief Gets the y-component of the quaternion.
        ///
        /// \return The y-component.
        ZY_INLINE Real32 GetY() const
        {
            return mData.GetY();
        }

        /// \brief Gets the z-component of the quaternion.
        ///
        /// \return The z-component.
        ZY_INLINE Real32 GetZ() const
        {
            return mData.GetZ();
        }

        /// \brief Gets the w-component of the quaternion.
        ///
        /// \return The w-component.
        ZY_INLINE Real32 GetW() const
        {
            return mData.GetW();
        }

        /// \brief Calculates the length (magnitude) of the quaternion.
        ///
        /// \return The length of the quaternion.
        ZY_INLINE Real32 GetLength() const
        {
            return mData.GetLength();
        }

        /// \brief Calculates the squared length of the quaternion.
        ///
        /// \return The squared length of the quaternion (no square root).
        ZY_INLINE Real32 GetLengthSquared() const
        {
            return mData.GetLengthSquared();
        }

        /// \brief Gets the forward (Z+) direction vector rotated by this quaternion.
        ///
        /// \return The forward direction in world space.
        ZY_INLINE Vector3 GetForward() const
        {
            return Rotate(* this, Vector3::UnitZ());
        }

        /// \brief Gets the backward (Z-) direction vector rotated by this quaternion.
        ///
        /// \return The backward direction in world space.
        ZY_INLINE Vector3 GetBackward() const
        {
            return -GetForward();
        }

        /// \brief Gets the up (Y+) direction vector rotated by this quaternion.
        ///
        /// \return The up direction in world space.
        ZY_INLINE Vector3 GetUp() const
        {
            return Rotate(* this, Vector3::UnitY());
        }

        /// \brief Gets the down (Y-) direction vector rotated by this quaternion.
        ///
        /// \return The down direction in world space.
        ZY_INLINE Vector3 GetDown() const
        {
            return -GetUp();
        }

        /// \brief Gets the right (X+) direction vector rotated by this quaternion.
        ///
        /// \return The right direction in world space.
        ZY_INLINE Vector3 GetRight() const
        {
            return Rotate(* this, Vector3::UnitX());
        }

        /// \brief Gets the left (X-) direction vector rotated by this quaternion.
        ///
        /// \return The left direction in world space.
        ZY_INLINE Vector3 GetLeft() const
        {
            return -GetRight();
        }

        /// \brief Gets the rotation axis and angle of this quaternion.
        ///
        /// \param Rotation Receives the rotation angle.
        /// \return The normalized rotation axis, or the X axis when the angle is near zero.
        ZY_INLINE Vector3 GetAxis(Ref<Angle> Rotation) const
        {
            ZY_ASSERT(IsNormalized(), "Quaternion must be normalized to extract axis-angle");

            const Real32 CosHalfAngle = Clamp(GetW(), -1.0f, 1.0f);
            const Real32 Sin          = Sqrt(1.0f - CosHalfAngle * CosHalfAngle);

            Rotation = Angle::FromCosine(CosHalfAngle) * 2.0f;
            return (Sin > kEpsilon<Real32>) ? mData.GetXYZ() / Sin : Vector3::UnitX();
        }

        /// \brief Decomposes the quaternion into Euler angles (pitch, yaw, roll).
        ///
        /// \return The pitch, yaw and roll as X, Y and Z, in radians.
        Vector3 ToEulerAngles() const;

        /// \brief Adds another quaternion to this quaternion.
        ///
        /// \param Other The quaternion to add.
        /// \return The sum of this quaternion and the input quaternion.
        ZY_INLINE Quaternion operator+(Quaternion Other) const
        {
            return Quaternion(mData + Other.mData);
        }

        /// \brief Negates the quaternion.
        ///
        /// \return The negation of this quaternion.
        ZY_INLINE Quaternion operator-() const
        {
            return Quaternion(- mData);
        }

        /// \brief Subtracts another quaternion from this quaternion.
        ///
        /// \param Other The quaternion to subtract.
        /// \return The difference of the two quaternions.
        ZY_INLINE Quaternion operator-(Quaternion Other) const
        {
            return Quaternion(mData - Other.mData);
        }

        /// \brief Multiplies this quaternion by another (Hamilton product).
        ///
        /// \param Other The rotation applied before this one.
        /// \return The quaternion with the combined rotation.
        ZY_INLINE Quaternion operator*(Quaternion Other) const
        {
            ZY_ASSERT(IsNormalized(), "Quaternion must be normalized before rotating");

            const Vector4 W1 = Vector4::SplatW(mData);
            const Vector4 W2 = Vector4::SplatW(Other.mData);

            const Vector4 XYZ = W1 * Other.mData + W2 * mData + Vector4::Cross3(mData, Other.mData);
            const Vector4 W   = W1 * W2 - Vector4(Vector4::Dot3(mData, Other.mData));

            return Quaternion(Vector4::Select<0b1000>(XYZ, W));
        }

        /// \brief Multiplies all components of this quaternion by a scalar.
        ///
        /// \param Scalar The scalar to multiply by.
        /// \return The quaternion with the scalar multiplied by all components.
        ZY_INLINE Quaternion operator*(Real32 Scalar) const
        {
            return Quaternion(mData * Scalar);
        }

        /// \brief Adds another quaternion to the current quaternion.
        ///
        /// \param Other The quaternion to add.
        /// \return This quaternion.
        ZY_INLINE Ref<Quaternion> operator+=(Quaternion Other)
        {
            mData += Other.mData;
            return (* this);
        }

        /// \brief Subtracts another quaternion from the current quaternion.
        ///
        /// \param Other The quaternion to subtract.
        /// \return This quaternion.
        ZY_INLINE Ref<Quaternion> operator-=(Quaternion Other)
        {
            mData -= Other.mData;
            return (* this);
        }

        /// \brief Multiplies this quaternion by another in place (Hamilton product).
        ///
        /// \param Other The rotation applied before this one.
        /// \return This quaternion.
        ZY_INLINE Ref<Quaternion> operator*=(Quaternion Other)
        {
            return (* this) = (* this) * Other;
        }

        /// \brief Multiplies all components of this quaternion by a scalar.
        ///
        /// \param Scalar The scalar to multiply by.
        /// \return This quaternion.
        ZY_INLINE Ref<Quaternion> operator*=(Real32 Scalar)
        {
            mData *= Scalar;
            return (* this);
        }

        /// \brief Checks if this quaternion is equal to another quaternion.
        ///
        /// \param Other The quaternion to compare to.
        /// \return `true` if the quaternions are approximately equal or opposite, `false` otherwise.
        ZY_INLINE Bool operator==(Quaternion Other) const
        {
            return mData.IsAlmostEqual(Other.mData) || mData.IsAlmostEqual(-Other.mData);
        }

        /// \brief Checks if this quaternion is not equal to another quaternion.
        ///
        /// \param Other The quaternion to compare to.
        /// \return `true` if the quaternions are neither approximately equal nor opposite, `false` otherwise.
        ZY_INLINE Bool operator!=(Quaternion Other) const
        {
            return !(* this == Other);
        }

        /// \brief Converts the quaternion into a vector laid out as (X, Y, Z, W).
        ///
        /// \return The four components, in imaginary-then-real order.
        ZY_INLINE operator Vector4() const
        {
            return mData;
        }

        /// \brief Gets a string representation of this object.
        ///
        /// \param Buffer The string buffer to write the output to.
        template<typename Output>
        ZY_INLINE constexpr void OnFormat(Ref<Output> Buffer) const
        {
            mData.OnFormat(Buffer);
        }

    public:

        /// \brief Normalizes the given quaternion.
        ///
        /// \param Value The quaternion to normalize.
        /// \return The normalized quaternion.
        ZY_INLINE static Quaternion Normalize(Quaternion Value)
        {
            return Quaternion(Vector4::Normalize(Value.mData));
        }

        /// \brief Conjugates the given quaternion.
        ///
        /// \param Value The quaternion to conjugate.
        /// \return The conjugated quaternion.
        ZY_INLINE static Quaternion Conjugate(Quaternion Value)
        {
            return Quaternion(Value.mData * Vector4(-1.0f, -1.0f, -1.0f, 1.0f));
        }

        /// \brief Inverts the given quaternion.
        ///
        /// \param Value The quaternion to invert, which must not be zero.
        /// \return The inverse quaternion.
        ZY_INLINE static Quaternion Inverse(Quaternion Value)
        {
            const Real32 LengthSquared = Value.GetLengthSquared();
            ZY_ASSERT(LengthSquared > kEpsilon<Real32>, "Cannot invert a zero-length quaternion");

            return Quaternion(Conjugate(Value).mData / LengthSquared);
        }

        /// \brief Computes the dot product of two quaternions.
        ///
        /// \param P0 The first quaternion.
        /// \param P1 The second quaternion.
        /// \return The dot product of the two quaternions.
        ZY_INLINE static Real32 Dot(Quaternion P0, Quaternion P1)
        {
            return Vector4::Dot(P0.mData, P1.mData);
        }

        /// \brief Rotates a 3D vector by the given quaternion.
        ///
        /// \param Rotation The rotation to apply, which must be normalized.
        /// \param Vector   The vector to rotate (treated as a direction, w = 0).
        /// \return The rotated vector.
        ZY_INLINE static Vector3 Rotate(Quaternion Rotation, Vector3 Vector)
        {
            ZY_ASSERT(Rotation.IsNormalized(), "Quaternion must be normalized before rotating");

            const Vector4 BV = Vector4(Vector.GetX(), Vector.GetY(), Vector.GetZ(), 0.0f);
            const Vector4 T  = Vector4::Cross3(Rotation.mData, BV) * 2.0f;
            const Vector4 VP = BV + Vector4::SplatW(Rotation.mData) * T + Vector4::Cross3(Rotation.mData, T);

            return VP.GetXYZ();
        }

        /// \brief Creates a quaternion from an angle and an axis of rotation.
        ///
        /// \param Rotation The angle to rotate by.
        /// \param Axis     The axis to rotate around (normalized).
        /// \return The quaternion representing the rotation.
        ZY_INLINE static Quaternion FromAngles(Angle Rotation, Vector3 Axis)
        {
            ZY_ASSERT(Axis.IsNormalized(), "Axis must be normalized before constructing a quaternion");

            const Angle HalfAngle = Rotation * 0.5f;
            return Quaternion(Axis * Angle::Sine(HalfAngle), Angle::Cosine(HalfAngle));
        }

        /// \brief Creates a quaternion from a rotation vector, whose direction is the axis and whose length the angle.
        ///
        /// \param Rotation The rotation vector, such as an angular velocity times the time it acted for, in radians.
        /// \return The quaternion representing the rotation, or the identity when the vector is zero.
        ZY_INLINE static Quaternion FromAngles(Vector3 Rotation)
        {
            const Real32 Magnitude = Rotation.GetLength();

            if (::IsAlmostZero(Magnitude))
            {
                return Quaternion();
            }
            return FromAngles(Angle(Magnitude), Rotation / Magnitude);
        }

        /// \brief Creates a quaternion from Euler angles.
        ///
        /// \param Angles The pitch, yaw and roll as X, Y and Z, in radians.
        /// \return The quaternion representing the combined rotation.
        static Quaternion FromEulerAngles(Vector3 Angles);

        /// \brief Creates a quaternion from the given direction and up vectors.
        ///
        /// \param Direction The desired forward (normalized) direction vector.
        /// \param Up        The desired up (normalized) vector.
        /// \return The rotation turning the Z axis onto \p Direction and the Y axis toward \p Up.
        static Quaternion FromDirection(Vector3 Direction, Vector3 Up);

        /// \brief Performs a spherical linear interpolation between two quaternions.
        ///
        /// \param Start      The starting quaternion.
        /// \param End        The ending quaternion.
        /// \param Percentage The interpolation amount, between 0 and 1.
        /// \return The normalized quaternion interpolated between Start and End.
        ZY_INLINE static Quaternion Slerp(Quaternion Start, Quaternion End, Real32 Percentage)
        {
            const Real32 Cosine = Quaternion::Dot(Start, End);

            const Quaternion Nearest = (Cosine < 0.0f ? -End : End);
            const Real32     Angular = Abs(Cosine);

            // Past a small angle, the percentage is bent so a straight blend lands where one along the arc would.
            if (Angular <= 0.966f)
            {
                const Real32 Middle = Percentage - 0.5f;
                const Real32 Outer  = 1.051812f + Angular * (-3.033572f + Angular * (4.070104f - Angular * 2.479655f));
                const Real32 Inner  = 0.8510792f + Angular * (-1.111958f + Angular * 0.2929972f);

                Percentage += Percentage * Middle * (Percentage - 1.0f) * (Outer * Middle * Middle + Inner);
            }
            return Normalize(Lerp(Start, Nearest, Percentage));
        }

        /// \brief Performs four spherical linear interpolations at once.
        ///
        /// \param Start      The four starting quaternions.
        /// \param End        The four ending quaternions.
        /// \param Percentage The interpolation amount of each pair, between 0 and 1.
        /// \return The four normalized quaternions, each interpolated between its Start and End.
        ZY_INLINE static Array<Quaternion, 4> Slerp(
            ConstRef<Array<Quaternion, 4>> Start,
            ConstRef<Array<Quaternion, 4>> End,
            Vector4                        Percentage)
        {
            const Array<Vector4, 4> From = Vector4::Transpose(
                Start[0].mData, 
                Start[1].mData, 
                Start[2].mData, 
                Start[3].mData);
            const Array<Vector4, 4> To   = Vector4::Transpose(
                End[0].mData, 
                End[1].mData, 
                End[2].mData, 
                End[3].mData);

            const Vector4 Cosine  = (From[0] * To[0] + From[1] * To[1]) + (From[2] * To[2] + From[3] * To[3]);
            const Vector4 Sign    = Cosine & Vector4(-0.0f);
            const Vector4 Angular = Cosine ^ Sign;

            // Past a small angle, the percentage is bent the way it is for a single pair.
            const Vector4 Middle = Percentage - 0.5f;
            const Vector4 Outer  = Angular * (Angular * (Angular * -2.479655f + 4.070104f) - 3.033572f) + 1.051812f;
            const Vector4 Inner  = Angular * (Angular * 0.2929972f - 1.111958f) + 0.8510792f;
            const Vector4 Offset = Percentage * Middle * (Percentage - 1.0f) * (Outer * Middle * Middle + Inner);
            const Vector4 Along  = Percentage + (Offset & (Angular <= Vector4(0.966f)));

            const Vector4 X = From[0] + ((To[0] ^ Sign) - From[0]) * Along;
            const Vector4 Y = From[1] + ((To[1] ^ Sign) - From[1]) * Along;
            const Vector4 Z = From[2] + ((To[2] ^ Sign) - From[2]) * Along;
            const Vector4 W = From[3] + ((To[3] ^ Sign) - From[3]) * Along;

            const Vector4           Scale  = Vector4(1.0f) / Vector4::Sqrt((X * X + Y * Y) + (Z * Z + W * W));
            const Array<Vector4, 4> Result = Vector4::Transpose(X * Scale, Y * Scale, Z * Scale, W * Scale);

            return Array(Quaternion(Result[0]), Quaternion(Result[1]), Quaternion(Result[2]), Quaternion(Result[3]));
        }

        /// \brief Provides the name this type is registered under in the reflection system.
        ///
        /// \return The fully qualified reflection name of the type, and how it is shown.
        ZY_INLINE static constexpr auto OnClassify()
        {
            return ZyReflection::Presentation { .Name = "Math.Quaternion" };
        }

    private:

        // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
        // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

        Vector4 mData;
    };
}