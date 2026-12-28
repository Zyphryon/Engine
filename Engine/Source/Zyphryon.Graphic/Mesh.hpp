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

#include "Service.hpp"
#include "Zyphryon.Content/Resource.hpp"
#include "Zyphryon.Math/Geometry/Box.hpp"

// -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
// [   CODE   ]
// -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

namespace ZyGraphic
{
    /// \brief Represents a GPU-backed geometry asset, one shared vertex/index buffer split into drawable primitives.
    class ZY_API Mesh final : public ZyContent::AbstractResource<Mesh>
    {
    public:

        /// \brief The most levels of detail a mesh may carry.
        static constexpr UInt8 kMaxDetail = 8;

        /// \brief Describes where one level's primitives sit in the flat list, and the coverage it serves.
        struct Range final
        {
            /// The index of the level's first primitive.
            UInt16 First;

            /// The number of primitives the level draws.
            UInt16 Count;

            /// The number of primitives shadow maps draw in the level's place, which follow its own.
            UInt16 Casters;

            /// The smallest fraction of the viewport's height drawn at this level.
            Real32 Coverage;
        };

        /// \brief Describes one vertex attribute's physical placement in the shared buffer, keyed by `VertexSlot`.
        struct Binding final
        {
            /// The element format of this attribute.
            VertexFormat Format = VertexFormat::Float32x4;

            /// The byte stride between consecutive vertices in this attribute's interleaving group, or `0` if absent.
            UInt16       Stride = 0;

            /// The byte offset where this attribute's data begins within the shared buffer.
            UInt32       Offset = 0;
        };

        /// \brief Describes one drawable subrange of the mesh, sharing its bindings and drawn with one material slot.
        struct Primitive final
        {
            /// The draw range into the mesh's buffers, as its index count, base vertex and first index.
            Invocation Range;

            /// The slot into the owning model's material table this primitive is drawn with.
            UInt8      Material = 0;

            /// The level of detail this primitive belongs to, `0` being the geometry unreduced.
            UInt8      Level    = 0;

            /// `true` when only shadow maps draw it, in place of its level's own, `false` when everything does.
            Bool       Caster   = false;
        };

        /// \brief Enumerates optional per-mesh flags.
        enum class Property : UInt8
        {
            None     = 0,      ///< No flags set.
            Extended = 1 << 0, ///< Stores 32-bit indices rather than 16-bit ones.
        };
        ZY_DEFINE_BITWISE_FRIEND_ENUM(Property)

    public:

        /// \brief Constructs a mesh resource with the given content key.
        ///
        /// \param Key The unique content key identifying this mesh.
        explicit Mesh(AnyRef<ZyContent::Uri> Key);

        /// \brief Sets the mesh's full property mask, replacing any previously set flags.
        ///
        /// \param Value The complete set of properties to assign.
        ZY_INLINE void SetProperties(Property Value)
        {
            mProperties = Value;
        }

        /// \brief Checks whether a property is enabled.
        ///
        /// \param Value The property to test.
        /// \return `true` if the property is set, `false` otherwise.
        ZY_INLINE Bool HasProperty(Property Value) const
        {
            return HasBit(mProperties, Value);
        }

        /// \brief Gets the mesh's full property mask.
        ///
        /// \return The set of enabled properties.
        ZY_INLINE Property GetProperties() const
        {
            return mProperties;
        }

        /// \brief Appends a primitive that draws a subrange of the shared buffers.
        ///
        /// \param Definition The primitive to append.
        void AddPrimitive(ConstRef<Primitive> Definition);

        /// \brief Gets the primitives that compose this mesh, across every level.
        ///
        /// \return The read-only view over the mesh's primitives.
        ZY_INLINE ConstSpan<Primitive> GetPrimitives() const
        {
            return mPrimitives;
        }

        /// \brief Gets the primitives belonging to one level of detail.
        ///
        /// \param Level The level to read, clamped to the coarsest the mesh carries.
        /// \return The read-only view over that level's primitives.
        ConstSpan<Primitive> GetPrimitives(UInt8 Level) const;

        /// \brief Gets the primitives shadow maps draw for one level of detail.
        ///
        /// \param Level The level to read, clamped to the coarsest the mesh carries.
        /// \return The read-only view over that level's casters, or its own primitives where it has none.
        ConstSpan<Primitive> GetCasters(UInt8 Level) const;

        /// \brief Declares a level of detail and the coverage below which the next one takes over.
        ///
        /// \param Coverage The smallest fraction of the viewport's height drawn at this level.
        void AddDetail(Real32 Coverage);

        /// \brief Gets the level of detail to draw an instance at.
        ///
        /// \param Coverage The fraction of the viewport's height the instance spans.
        /// \return The index of the first level whose threshold the coverage clears, or the coarsest otherwise.
        ZY_INLINE UInt8 GetDetail(Real32 Coverage) const
        {
            for (UInt8 Level = 0, Limit = mDetail.GetSize(); Level < Limit; ++Level)
            {
                if (Coverage >= mDetail[Level].Coverage)
                {
                    return Level;
                }
            }
            return mDetail.IsEmpty() ? 0 : mDetail.GetSize() - 1;
        }

        /// \brief Gets the number of levels of detail the mesh carries.
        ///
        /// \return The level count.
        ZY_INLINE UInt8 GetDetailCount() const
        {
            return static_cast<UInt8>(mDetail.GetSize());
        }

        /// \brief Sets the local-space axis-aligned bounds enclosing every vertex position.
        ///
        /// \param Extent The bounding box in the mesh's own coordinate space.
        ZY_INLINE void SetExtent(ConstRef<Box> Extent)
        {
            mExtent = Extent;
        }

        /// \brief Gets the local-space axis-aligned bounds enclosing every vertex position.
        ///
        /// \return The bounding box in the mesh's own coordinate space.
        ZY_INLINE ConstRef<Box> GetExtent() const
        {
            return mExtent;
        }

        /// \brief Sets the shared vertex buffer's CPU data, uploaded on the next `Upload`.
        ///
        /// \param Data The raw vertex data holding every attribute region for the mesh.
        void SetVertices(AnyRef<Blob> Data);

        /// \brief Gets the shared vertex buffer handle.
        ///
        /// \return The GPU buffer object, or `0` before upload.
        ZY_INLINE Object GetVertices() const
        {
            return mVertices;
        }

        /// \brief Declares the physical placement of a vertex attribute within the shared buffer.
        ///
        /// \param Slot   The attribute's semantic slot.
        /// \param Format The attribute's element format.
        /// \param Stride The byte stride between consecutive vertices in the attribute's interleaving group.
        /// \param Offset The byte offset where the attribute's data begins within the shared buffer.
        void SetBinding(VertexSlot Slot, VertexFormat Format, UInt16 Stride, UInt32 Offset);

        /// \brief Gets the physical placement of a vertex attribute.
        ///
        /// \param Slot The attribute's semantic slot.
        /// \return The attribute's binding, whose `Stride` is `0` when the mesh does not provide the attribute.
        ZY_INLINE Binding GetBinding(VertexSlot Slot) const
        {
            return mBindings[ZyEnum::Cast(Slot)];
        }

        /// \brief Checks whether the mesh provides a vertex attribute.
        ///
        /// \param Slot The attribute's semantic slot.
        /// \return `true` if the attribute is present, `false` otherwise.
        ZY_INLINE Bool HasBinding(VertexSlot Slot) const
        {
            return mBindings[ZyEnum::Cast(Slot)].Stride != 0;
        }

        /// \brief Sets the shared index buffer's CPU data.
        ///
        /// \param Data The raw index data uploaded on the next `Upload`.
        void SetIndices(AnyRef<Blob> Data);

        /// \brief Gets the shared index buffer handle.
        ///
        /// \return The GPU buffer object, or `0` for non-indexed geometry or before upload.
        ZY_INLINE Object GetIndices() const
        {
            return mIndices;
        }

        /// \brief Gets the shared vertex buffer's CPU data, held until the next `Upload`.
        ///
        /// \return The raw vertex data, empty once the mesh has uploaded.
        ZY_INLINE ConstRef<Blob> GetGeometry() const
        {
            return mGeometry;
        }

        /// \brief Gets the shared index buffer's CPU data, held until the next `Upload`.
        ///
        /// \return The raw index data, empty once the mesh has uploaded.
        ZY_INLINE ConstRef<Blob> GetElements() const
        {
            return mElements;
        }

        /// \brief Uploads the shared vertex/index buffers to the GPU, creating the buffer resources.
        ///
        /// \param Service The graphic service used to create the resources.
        /// \return `true` if the vertex buffer uploaded successfully, `false` otherwise.
        Bool Upload(Ref<Service> Service);

        /// \brief Unloads the shared vertex/index buffers from the GPU, destroying the buffer resources.
        ///
        /// \param Service The graphic service used to destroy the resources.
        void Unload(Ref<Service> Service);

        /// \see ZyContent::Resource::OnCreate(Ref<ZyEngine::Subsystem::Host>)
        Bool OnCreate(Ref<ZyEngine::Subsystem::Host> Host) override
        {
            return Upload(* Host.GetService<Service>());
        }

        /// \see ZyContent::Resource::OnDelete(Ref<ZyEngine::Subsystem::Host>)
        void OnDelete(Ref<ZyEngine::Subsystem::Host> Host) override
        {
            Unload(* Host.GetService<Service>());
        }

    private:

        // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
        // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

        Property                                    mProperties;
        Object                                      mVertices;
        Object                                      mIndices;
        Array<Binding, ZyEnum::Count<VertexSlot>()> mBindings;
        Sequence<Primitive>                         mPrimitives;
        Sequence<Range, kMaxDetail>                 mDetail;
        Box                                         mExtent;

        // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
        // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

        Blob                                        mGeometry;
        Blob                                        mElements;
    };
}