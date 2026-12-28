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

#include "Zyphryon.Math/Matrix3x2.hpp"
#include "Zyphryon.Math/Matrix4x3.hpp"
#include "Zyphryon.Math/Pivot2D.hpp"

// -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
// [   CODE   ]
// -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

inline namespace ZyMath
{
    /// \brief Represents a 2D line segment defined by two points.
    class Line final
    {
    public:

        /// \brief Constructs a line with both points at the origin.
        ZY_INLINE constexpr Line() = default;

        /// \brief Constructs a line from a start point and an end point.
        ///
        /// \param Start The start point of the line.
        /// \param End   The end point of the line.
        ZY_INLINE constexpr Line(Vector2 Start, Vector2 End)
            : mStart { Start },
              mEnd   { End }
        {
        }

        /// \brief Checks if the line is the zero line.
        ///
        /// \return `true` if both points are approximately zero, `false` otherwise.
        ZY_INLINE constexpr Bool IsAlmostZero() const
        {
            return mStart.IsAlmostZero() && mEnd.IsAlmostZero();
        }

        /// \brief Checks if the line is valid.
        ///
        /// \return `true` if the start and end differ, `false` otherwise.
        ZY_INLINE constexpr Bool IsValid() const
        {
            return mStart != mEnd;
        }

        /// \brief Checks if the line has zero length.
        ///
        /// \return `true` if the line has zero length, `false` otherwise.
        ZY_INLINE constexpr Bool IsEmpty() const
        {
            return mStart == mEnd;
        }

        /// \brief Sets the start and end points of the line.
        ///
        /// \param Start The new start point.
        /// \param End   The new end point.
        ZY_INLINE constexpr void Set(Vector2 Start, Vector2 End)
        {
            mStart = Start;
            mEnd   = End;
        }

        /// \brief Sets the start point of the line.
        ///
        /// \param Start The new start point.
        ZY_INLINE constexpr void SetStart(Vector2 Start)
        {
            mStart = Start;
        }

        /// \brief Gets the start point of the line.
        ///
        /// \return The start point of the line.
        ZY_INLINE constexpr Vector2 GetStart() const
        {
            return mStart;
        }

        /// \brief Sets the end point of the line.
        ///
        /// \param End The new end point.
        ZY_INLINE constexpr void SetEnd(Vector2 End)
        {
            mEnd = End;
        }

        /// \brief Gets the end point of the line.
        ///
        /// \return The end point of the line.
        ZY_INLINE constexpr Vector2 GetEnd() const
        {
            return mEnd;
        }

        /// \brief Calculates the length of the line.
        ///
        /// \return The length of the line.
        ZY_INLINE Real32 GetLength() const
        {
            return mStart.GetDistance(mEnd);
        }

        /// \brief Calculates the squared length of the line.
        ///
        /// \return The squared length of the line.
        ZY_INLINE constexpr Real32 GetLengthSquared() const
        {
            return mStart.GetDistanceSquared(mEnd);
        }

        /// \brief Calculates the direction vector of the line.
        ///
        /// \return The normalized direction vector of the line.
        ZY_INLINE Vector2 GetDirection() const
        {
            ZY_ASSERT(mStart != mEnd, "Cannot compute direction of a zero-length line");

            return Vector2::Normalize(mEnd - mStart);
        }

        /// \brief Calculates the midpoint of the line.
        ///
        /// \return The midpoint of the line.
        ZY_INLINE constexpr Vector2 GetMidpoint() const
        {
            return (mStart + mEnd) * 0.5f;
        }

        /// \brief Calculates the normal vector of the line.
        ///
        /// \tparam Clockwise `true` for the normal `Vector2::Perpendicular` gives, `false` for its negation.
        /// \return The normalized normal vector of the line.
        template<Bool Clockwise = false>
        ZY_INLINE constexpr Vector2 GetNormal() const
        {
            ZY_ASSERT(mStart != mEnd, "Cannot compute normal of a zero-length line");

            const Vector2 Normal = Vector2::Perpendicular(GetDirection());

            if constexpr (Clockwise)
            {
                return Normal;
            }
            else
            {
                return -Normal;
            }
        }

        /// \brief Gets a point on the line segment by linear interpolation.
        ///
        /// \param Factor The interpolation parameter (0 = start, 1 = end).
        /// \return The point \p Factor of the way from start to end.
        ZY_INLINE constexpr Vector2 GetPoint(Real32 Factor) const
        {
            return ::Lerp(mStart, mEnd, Factor);
        }

        /// \brief Gets the point on the line segment closest to a given point.
        ///
        /// \param Point The point to measure from.
        /// \return The closest point of the segment, the start when the segment has no length.
        ZY_INLINE constexpr Vector2 GetNearest(Vector2 Point) const
        {
            const Vector2 Direction = mEnd - mStart;
            const Real32  Length    = Vector2::Dot(Direction, Direction);
            const Real32  Ratio     = Length > 0.0f ? Vector2::Dot(Point - mStart, Direction) / Length : 0.0f;

            return GetPoint(Clamp(Ratio, 0.0f, 1.0f));
        }

        /// \brief Gets the shortest distance from the line segment to a point.
        ///
        /// \param Point The point to measure to.
        /// \return The distance between the point and the segment.
        ZY_INLINE Real32 GetDistance(Vector2 Point) const
        {
            return (Point - GetNearest(Point)).GetLength();
        }

        /// \brief Checks if the line segment contains a point (point lies on the segment).
        ///
        /// \param Point The point to check for containment.
        /// \return `true` if the point lies on the line segment, `false` otherwise.
        ZY_INLINE constexpr Bool Contains(Vector2 Point) const
        {
            const Vector2 Direction = mEnd - mStart;
            const Vector2 Offset    = Point - mStart;
            const Real32  Length    = Vector2::Dot(Direction, Direction);

            // Two points this near count as one, squared, measured against how large the coordinates at hand are.
            const Real32 Span   = Max(mStart.GetLengthSquared(), mEnd.GetLengthSquared());
            const Real32 Extent = Max(1.0f, Span, Point.GetLengthSquared());
            const Real32 Reach  = kTolerance<Real32> * kTolerance<Real32> * Extent;

            // A line of no length is a point, which holds nothing but itself.
            if (Length <= Reach)
            {
                return Vector2::Dot(Offset, Offset) <= Reach;
            }

            if (const Real32 Cross = Vector2::Cross(Direction, Offset); Cross * Cross > Reach * Length)
            {
                return false;
            }

            const Real32 Projection = Vector2::Dot(Direction, Offset);
            const Real32 Beyond     = Max(-Projection, Projection - Length, 0.0f);

            return Beyond * Beyond <= Reach * Length;
        }

        /// \brief Checks if this line segment intersects with another line segment.
        ///
        /// \param Other The other line segment to check for intersection.
        /// \return `true` if the segments cross or touch, `false` otherwise.
        ZY_INLINE constexpr Bool Test(Line Other) const
        {
            const Real32 O1 = Vector2::Cross(mStart, mEnd, Other.mStart);
            const Real32 O2 = Vector2::Cross(mStart, mEnd, Other.mEnd);
            const Real32 O3 = Vector2::Cross(Other.mStart, Other.mEnd, mStart);
            const Real32 O4 = Vector2::Cross(Other.mStart, Other.mEnd, mEnd);

            if ((O1 * O2 < 0.0f) && (O3 * O4 < 0.0f))
            {
                return true;
            }

            return ((::IsAlmostZero(O1) && Contains(Other.mStart))
                ||  (::IsAlmostZero(O2) && Contains(Other.mEnd))
                ||  (::IsAlmostZero(O3) && Other.Contains(mStart))
                ||  (::IsAlmostZero(O4) && Other.Contains(mEnd)));
        }

        /// \brief Checks if this line is equal to another line.
        ///
        /// \param Other The line to compare to.
        /// \return `true` if both points approximately match, in either order, `false` otherwise.
        ZY_INLINE constexpr Bool operator==(Line Other) const
        {
            return (mStart == Other.mStart && mEnd == Other.mEnd) ||
                   (mStart == Other.mEnd   && mEnd == Other.mStart);
        }

        /// \brief Checks if this line is not equal to another line.
        ///
        /// \param Other The line to compare to.
        /// \return `true` if the lines are not equal, `false` otherwise.
        ZY_INLINE constexpr Bool operator!=(Line Other) const
        {
            return !(* this == Other);
        }

    public:

        /// \brief Gets a unit line segment in a specified direction from the origin.
        ///
        /// \param Direction The direction vector for the unit line (will be normalized).
        /// \return The unit line segment in the specified direction starting from origin.
        ZY_INLINE static constexpr Line Unit(Vector2 Direction)
        {
            ZY_ASSERT(!Direction.IsAlmostZero(), "Direction must be non-zero");

            return Line(Vector2::Zero(), Vector2::Normalize(Direction));
        }

        /// \brief Gets a unit line segment along the X-axis from (0, 0) to (1, 0).
        ///
        /// \return The unit line segment along the X-axis.
        ZY_INLINE static constexpr Line UnitX()
        {
            return Line(Vector2::Zero(), Vector2::UnitX());
        }

        /// \brief Gets a unit line segment along the Y-axis from (0, 0) to (0, 1).
        ///
        /// \return The unit line segment along the Y-axis.
        ZY_INLINE static constexpr Line UnitY()
        {
            return Line(Vector2::Zero(), Vector2::UnitY());
        }

        /// \brief Anchors a line relative to a pivot point.
        ///
        /// \param Source The line to place, its start taken as the anchor.
        /// \param Origin The point to put on the anchor, as an offset from the start in shares of the size.
        /// \return The line moved so that point sits where its start was.
        ZY_INLINE static constexpr Line Anchor(Line Source, Pivot2D Origin)
        {
            const Vector2 Size = Vector2::Abs(Source.GetEnd() - Source.GetStart());
            const Vector2 Translation(Origin.GetX() * Size.GetX(), Origin.GetY() * Size.GetY());

            return Line(Source.GetStart() - Translation, Source.GetEnd() - Translation);
        }

        /// \brief Linearly interpolates between two lines.
        ///
        /// \param Start      The line at zero.
        /// \param End        The line at one.
        /// \param Percentage The interpolation percentage (range between 0 and 1).
        /// \return The line interpolated between the start and end lines.
        ZY_INLINE static constexpr Line Lerp(Line Start, Line End, Real32 Percentage)
        {
            ZY_ASSERT(Percentage >= 0.0f && Percentage <= 1.0f, "Percentage must be in [0, 1]");

            return Line(::Lerp(Start.mStart, End.mStart, Percentage),
                        ::Lerp(Start.mEnd,   End.mEnd,   Percentage));
        }

        /// \brief Transforms a line using an affine transformation matrix.
        ///
        /// \param Source The line to transform.
        /// \param Matrix The affine transformation matrix to apply.
        /// \return The line with both points transformed.
        ZY_INLINE static Line Transform(Line Source, ConstRef<Matrix4x3> Matrix)
        {
            const Vector4 RowX = Matrix.GetColumn(0);
            const Vector4 RowY = Matrix.GetColumn(1);

            const Vector4 EndsX(Source.mStart.GetX(), Source.mEnd.GetX(), 0.0f, 0.0f);
            const Vector4 EndsY(Source.mStart.GetY(), Source.mEnd.GetY(), 0.0f, 0.0f);

            const Vector4 OutX = EndsX * Vector4::SplatX(RowX) + EndsY * Vector4::SplatY(RowX) + Vector4::SplatW(RowX);
            const Vector4 OutY = EndsX * Vector4::SplatX(RowY) + EndsY * Vector4::SplatY(RowY) + Vector4::SplatW(RowY);

            return Line(Vector2(OutX.GetX(), OutY.GetX()), Vector2(OutX.GetY(), OutY.GetY()));
        }

        /// \brief Transforms a line using a 3x2 transformation matrix.
        ///
        /// \param Source The line to transform.
        /// \param Matrix The 3x2 transformation matrix to apply.
        /// \return The line with both points transformed.
        ZY_INLINE static constexpr Line Transform(Line Source, ConstRef<Matrix3x2> Matrix)
        {
            return Line(Matrix3x2::Project(Matrix, Source.GetStart()),
                        Matrix3x2::Project(Matrix, Source.GetEnd()));
        }

        /// \brief Provides the name this type is registered under in the reflection system.
        ///
        /// \return The fully qualified reflection name of the type, and how it is shown.
        ZY_INLINE static constexpr auto OnClassify()
        {
            return ZyReflection::Presentation { .Name = "Math.Line" };
        }

        /// \brief Provides the reflected members of this type.
        ///
        /// \return The set of reflected fields.
        ZY_INLINE static constexpr auto OnDescribe()
        {
            return Array(
                ZyReflection::Field::Property<&Line::mStart>("Start"),
                ZyReflection::Field::Property<&Line::mEnd>("End"));
        }

    private:

        // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
        // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

        Vector2 mStart;
        Vector2 mEnd;
    };
}