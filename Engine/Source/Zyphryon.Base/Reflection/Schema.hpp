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

#include "Field.hpp"
#include "Zyphryon.Base/Marshal/Binary/Reader.hpp"
#include "Zyphryon.Base/Marshal/Binary/Writer.hpp"
#include "Zyphryon.Base/Marshal/Json/JsonValue.hpp"

// -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
// [   CODE   ]
// -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

namespace ZyReflection
{
    /// \brief Represents the fields of one type, in the order they were declared.
    class Schema final
    {
    public:

        /// \brief Constructs a schema over no fields.
        ZY_INLINE constexpr Schema()
            : mWidth     { 0 },
              mAlignment { 0 }
        {
        }

        /// \brief Constructs a schema over the fields of a type of the given shape.
        ///
        /// \param Fields    The fields to view, which must outlive the schema.
        /// \param Name      The name the type named itself with, empty when it named none.
        /// \param Size      The width of the type the fields are reached through, or zero when it is not known.
        /// \param Alignment The alignment of the type the fields are reached through, or zero when it is not known.
        ZY_INLINE constexpr explicit Schema(ConstSpan<Field> Fields, Text Name, UInt Size = 0, UInt Alignment = 0)
            : mFields    { Fields },
              mName      { Name },
              mWidth     { static_cast<UInt16>(Size) },
              mAlignment { static_cast<UInt8>(Alignment) }
        {
        }

        /// \brief Constructs a schema over no fields, for a type of the given shape.
        ///
        /// \param Size      The width of the type the fields are reached through, or zero when it is not known.
        /// \param Alignment The alignment of the type the fields are reached through, or zero when it is not known.
        ZY_INLINE constexpr explicit Schema(UInt Size, UInt Alignment)
            : Schema(ConstSpan<Field>(), Text::Empty(), Size, Alignment)
        {
        }

        /// \brief Checks whether the schema describes no fields.
        ///
        /// \return `true` when the schema describes nothing, otherwise `false`.
        ZY_INLINE constexpr Bool IsEmpty() const
        {
            return mFields.IsEmpty();
        }

        /// \brief Gets the name the type named itself with.
        ///
        /// \return The name of the type, empty when it never named itself.
        ZY_INLINE constexpr Text GetName() const
        {
            return mName;
        }

        /// \brief Gets the number of fields the schema describes.
        ///
        /// \return The count of fields.
        ZY_INLINE constexpr UInt GetSize() const
        {
            return mFields.GetSize();
        }

        /// \brief Gets the width of the type the schema describes.
        ///
        /// \return The width in bytes, or zero when the schema was taken from a field rather than from a type.
        ZY_INLINE constexpr UInt GetWidth() const
        {
            return mWidth;
        }

        /// \brief Gets the alignment of the type the schema describes.
        ///
        /// \return The alignment in bytes, or zero when the schema was taken from a field rather than from a type.
        ZY_INLINE constexpr UInt GetAlignment() const
        {
            return mAlignment;
        }

        /// \brief Gets the fields the schema describes, in the order they were declared.
        ///
        /// \return The fields of the schema.
        ZY_INLINE constexpr ConstSpan<Field> GetFields() const
        {
            return mFields;
        }

        /// \brief Gets the field at the specified position.
        ///
        /// \param Index The position of the field.
        /// \return The field at that position.
        ZY_INLINE constexpr ConstRef<Field> operator[](UInt Index) const
        {
            return mFields[Index];
        }

        /// \brief Finds a field by name.
        ///
        /// \param Name The name of the field to find.
        /// \return The pointer to the field, or `nullptr` when the schema has no field by that name.
        ZY_INLINE constexpr ConstPtr<Field> Find(Text Name) const
        {
            for (UInt Index = 0; Index < mFields.GetSize(); ++Index)
            {
                if (mFields[Index].GetName() == Name)
                {
                    return AddressOf(mFields[Index]);
                }
            }
            return nullptr;
        }

        /// \brief Writes the fields a JSON object gives into an instance, over the values it already holds.
        ///
        /// \param Fields   The JSON object to read, where a missing field keeps its value and unknown keys are skipped.
        /// \param Instance The instance to write into, laid out as this schema describes.
        /// \return `true` if every field the object gives was written, `false` if one had a wrong kind or option.
        ZY_API Bool Decode(ConstRef<JsonValue> Fields, Ptr<void> Instance) const;

        /// \brief Writes the fields of an instance as they travel, each by its kind and a nested one in place.
        ///
        /// \param Instance The instance to read, laid out as this schema describes.
        /// \param Output   Receives the fields, in the order the schema lays them out.
        /// \return `true` if every field was written, `false` when one is of a kind that cannot travel.
        ZY_API Bool Write(Ptr<void> Instance, Ref<Writer> Output) const;

        /// \brief Reads the fields \ref Write wrote into an instance, refusing any past what its field declares.
        ///
        /// \param Input    The bytes to read, which may come from a peer that cannot be trusted.
        /// \param Instance The instance to write into, laid out as this schema describes.
        /// \return `true` if every field was read, `false` when one falls past its bounds or options, or cannot travel.
        ZY_API Bool Read(Ref<Reader> Input, Ptr<void> Instance) const;

    public:

        /// \brief Gets the schema of a described type.
        ///
        /// \tparam Type The type whose schema to get.
        /// \return The schema of that type.
        template<typename Type>
        ZY_INLINE static constexpr Schema Of()
        {
            static_assert(IsDescribed<Type>, "The type has no ZyReflection::Describe of its own");

            const ConstSpan<Field> Fields(Describe<Type>::kFields);
            return Schema(Fields, Detail::TagOf<Type>(), sizeof(Type), alignof(Type));
        }

        /// \brief Gets the schema of the value a nested field steps into.
        ///
        /// \param Source The field to step into.
        /// \return The schema of the value, empty when the field steps into nothing.
        ZY_INLINE static constexpr Schema Of(ConstRef<Field> Source)
        {
            return Schema(Source.GetNested(), Text::Empty());
        }

    private:

        // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
        // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

        ConstSpan<Field> mFields;
        Text             mName;
        UInt16           mWidth;
        UInt8            mAlignment;
    };
}