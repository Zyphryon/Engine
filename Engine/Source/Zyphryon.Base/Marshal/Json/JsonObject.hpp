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

#include "JsonValue.hpp"
#include "Zyphryon.Base/Pattern/Enumerator.hpp"

// -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
// [   CODE   ]
// -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

inline namespace ZyBase
{
    class JsonArray;

    /// \brief Provides a convenient interface for manipulating JSON objects.
    class ZY_API JsonObject final
    {
    public:

        /// \brief Constructs a null JSON object.
        ZY_INLINE JsonObject()
            : mNode { nullptr }
        {
        }

        /// \brief Constructs a JSON object from a JSON value node.
        ///
        /// \param Node The JSON value node that holds an object.
        ZY_INLINE JsonObject(Ref<JsonValue> Node)
            : mNode { AddressOf(Node) }
        {
            ZY_ASSERT(mNode->IsObject(), "Node is not an object.");
        }

        /// \brief Checks whether the object is valid.
        ///
        /// \return `true` if the object wraps a node that is not null, `false` otherwise.
        ZY_INLINE Bool IsValid() const
        {
            return !IsNull();
        }

        /// \brief Checks whether the object is null.
        ///
        /// \return `true` if the object wraps no node or a null one, `false` otherwise.
        ZY_INLINE Bool IsNull() const
        {
            return (mNode == nullptr || mNode->IsNull());
        }

        /// \brief Checks whether the object is empty.
        ///
        /// \return `true` if the object is empty or wraps no node, `false` otherwise.
        ZY_INLINE Bool IsEmpty() const
        {
            return GetSize() == 0;
        }

        /// \brief Gets the number of key-value pairs in the object.
        ///
        /// \return The number of key-value pairs, or `0` if the object wraps no node.
        ZY_INLINE UInt GetSize() const
        {
            return mNode ? mNode->GetObject().GetSize() : 0;
        }

        /// \brief Gets the underlying JSON value node.
        ///
        /// \return The constant pointer to the JSON value node.
        ZY_INLINE ConstPtr<JsonValue> GetNode() const
        {
            return mNode;
        }

        /// \brief Gets the untyped value for the specified key.
        ///
        /// \param Key The key to look up.
        /// \return The untyped \ref JsonValue, or `nullptr` if the key is not found.
        ZY_INLINE ConstPtr<JsonValue> GetValue(Text Key) const
        {
            return Find(Key);
        }

        /// \brief Checks whether the specified key is present.
        ///
        /// \param Key The key to look up.
        /// \return `true` if the key is present, `false` otherwise.
        ZY_INLINE Bool Contains(Text Key) const
        {
            return Find(Key) != nullptr;
        }

        /// \brief Sets a boolean value for the specified key.
        ///
        /// \param Key   The key to associate with the value.
        /// \param Value `true` or `false` to set.
        ZY_INLINE void SetBool(Text Key, Bool Value)
        {
            mNode->GetObject().Assign(Key, Value);
        }

        /// \brief Gets the boolean value for the specified key.
        ///
        /// \param Key     The key to look up.
        /// \param Default `true` or `false` to return if the key is not found or the value is not a boolean.
        /// \return `true` or `false` as the key holds it, or the default if it is not found or not a boolean.
        ZY_INLINE Bool GetBool(Text Key, Bool Default = false) const
        {
            const ConstPtr<JsonValue> Value = Find(Key);

            return (Value && Value->IsBool()) ? Value->GetBool() : Default;
        }

        /// \brief Sets a numeric value for the specified key.
        ///
        /// \param Key   The key to associate with the value.
        /// \param Value The numeric value to set.
        template<IsNumeric Type>
        ZY_INLINE void SetNumber(Text Key, Type Value)
        {
            mNode->GetObject().Assign(Key, Value);
        }

        /// \brief Gets the numeric value for the specified key.
        ///
        /// \param Key     The key to look up.
        /// \param Default The value to return if the key is not found or the value is not a number.
        /// \return The number as \p Type, or the default if the key is missing or not a number.
        template<IsNumeric Type>
        ZY_INLINE Type GetNumber(Text Key, Type Default = { }) const
        {
            const ConstPtr<JsonValue> Value = Find(Key);

            return (Value && Value->IsNumber()) ? Value->GetNumber<Type>() : Default;
        }

        /// \brief Sets a string value for the specified key.
        ///
        /// \param Key   The key to associate with the value.
        /// \param Value The text value to set.
        ZY_INLINE void SetString(Text Key, Text Value)
        {
            mNode->GetObject().Assign(Key, Value);
        }

        /// \brief Gets the string value for the specified key.
        ///
        /// \param Key     The key to look up.
        /// \param Default The value to return if the key is not found or the value is not a string.
        /// \return The string value, or the default if the key is not found or the value is not a string.
        ZY_INLINE Text GetString(Text Key, Text Default = Text::Empty()) const
        {
            const ConstPtr<JsonValue> Value = Find(Key);

            return (Value && Value->IsString()) ? Value->GetString() : Default;
        }

        /// \brief Sets an enumeration value for the specified key as its name.
        ///
        /// \param Key   The key to associate with the value.
        /// \param Value The enumeration value to set.
        template<IsEnum Type>
        ZY_INLINE void SetEnum(Text Key, Type Value)
        {
            mNode->GetObject().Assign(Key, ZyEnum::GetName(Value));
        }

        /// \brief Gets the enumeration value for the specified key.
        ///
        /// \param Key     The key to look up.
        /// \param Default The value to return if the key is not found or the value is not a valid enumeration name.
        /// \return The parsed enumeration, or the default if the key is missing or not a valid name.
        template<IsEnum Type>
        ZY_INLINE Type GetEnum(Text Key, Type Default = { }) const
        {
            const ConstPtr<JsonValue> Value = Find(Key);

            return (Value && Value->IsString()) ? ZyEnum::Cast<Type>(Value->GetString(), Default) : Default;
        }

        /// \brief Sets an array value for the specified key and returns a wrapper for it.
        ///
        /// \param Key The key to associate with the array.
        /// \return The JSON array wrapper for the newly created element.
        JsonArray SetArray(Text Key);

        /// \brief Gets the array value for the specified key.
        ///
        /// \param Key The key to look up.
        /// \return The JSON array wrapper, or a null wrapper if the key is not found or the value is not an array.
        JsonArray GetArray(Text Key) const;

        /// \brief Sets an object value for the specified key and returns a wrapper for it.
        ///
        /// \param Key The key to associate with the object.
        /// \return The JSON object wrapper for the newly created element.
        ZY_INLINE JsonObject SetObject(Text Key)
        {
            Ref<JsonValue> Value = mNode->GetObject().FindOrInsert(Key);
            Value.SetObject();

            return JsonObject(Value);
        }

        /// \brief Gets the object value for the specified key.
        ///
        /// \param Key The key to look up.
        /// \return The JSON object wrapper, or a null wrapper if the key is not found or the value is not an object.
        ZY_INLINE JsonObject GetObject(Text Key) const
        {
            const Ptr<JsonValue> Value = Find(Key);

            return (Value && Value->IsObject()) ? JsonObject(* Value) : JsonObject();
        }

        /// \brief Visits every member of the object, in storage order.
        ///
        /// \param Callback The callback invoked with each key and a reference to its value.
        template<typename Function>
        ZY_INLINE void ForEach(AnyRef<Function> Callback) const
        {
            if (mNode)
            {
                mNode->GetObject().ForEach(Forward<Function>(Callback));
            }
        }

        /// \brief Gets a string representation of this object.
        ///
        /// \param Buffer The string buffer to write the output to.
        template<typename Output>
        ZY_INLINE constexpr void OnFormat(Ref<Output> Buffer) const
        {
            if (mNode)
            {
                mNode->OnFormat(Buffer);
            }
            else
            {
                Buffer.Append("Null");
            }
        }

    private:

        /// \brief Gets the value stored under the given key.
        ///
        /// \param Key The key to look up.
        /// \return The value, or `nullptr` when the key is not found or the object wraps no node.
        ZY_INLINE Ptr<JsonValue> Find(Text Key) const
        {
            return mNode ? mNode->GetObject().Find(Key) : nullptr;
        }

    private:

        // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
        // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

        Ptr<JsonValue> mNode;
    };
}