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

#include "Common.hpp"
#include "Zyphryon.Scene/World.hpp"

// -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
// [   CODE   ]
// -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

namespace ZyReplication
{
    /// \brief The most component types that can replicate, one bit each in a mask and one place left to mark a loss.
    inline constexpr UInt8 kMaxComponents = 127;

    /// \brief Names a set of replicated components, one bit per place in the manifest.
    using Mask = Bitset<kMaxComponents + 1, UInt64>;

    /// \brief Concept that is satisfied when \p Type serializes either whole or as what changed since its last delta.
    template<typename Type>
    concept IsIncremental = requires(Ref<Type> Object, Ref<Archive<Writer>> Output)
    {
        Object.Serialize(Output, true);
    };

    /// \brief Represents the table of every component type that travels, ordered by name once a session opens.
    class Manifest final
    {
    public:

        /// \brief Names what is called with each entity a pull list gained.
        using Visitor = Delegate<void(ZyScene::Entity)>;

        /// \brief Names a reader of one pull list, visiting the entities it gained since the last call.
        using Drain = Delegate<void(ConstRef<Visitor>)>;

        /// \brief Represents a world's readers of one component's pull lists.
        struct Feed final
        {
            /// The reader of the entities that came to hold the component or wrote it.
            Drain Changes;

            /// The reader of the entities that lost the component, destroyed ones included.
            Drain Removals;
        };

        /// \brief Names the function that makes a world's readers of one component's pull lists.
        using Watcher = Feed (*)(Ref<ZyScene::Storage> Scene);

        /// \brief Represents the functions one component type travels through, made where the type is known.
        struct Adapter final
        {
            /// The function making a world's readers of the component's pull lists.
            Watcher Watch;

            /// The function writing what the component changed since its last delta, or `nullptr` to travel whole.
            void (* Emit)(Ref<Writer> Output, Ptr<void> Source);

            /// The function reading what the component changed over the value held, or `nullptr` to travel whole.
            void (* Apply)(Ref<Reader> Input, Ptr<void> Target);
        };

        /// \brief Represents one replicated component type, with everything the wire needs resolved once.
        struct Entry final
        {
            /// The identifier of the component in the registry.
            UInt32                      Identifier;

            /// The layout and lifecycle of the component, whose save and load write and read its payload.
            ConstPtr<ZyScene::Metatype> Info;

            /// The peers that receive the component.
            Audience                    Policy;

            /// The number of ticks between two reads of its changes, one reading on every tick.
            UInt8                       Rate;

            /// The functions the component travels through.
            Manifest::Adapter           Adapter;
        };

    public:

        /// \brief Constructs an empty table.
        Manifest();

        /// \brief Declares a component type replicated, once, before the table is sealed.
        ///
        /// \param Audience The peers that receive the component.
        /// \param Rate     The ticks between two reads of its changes, one to read them on every tick.
        template<typename Type>
        ZY_INLINE void Register(Audience Audience, UInt8 Rate)
        {
            Register(ZyScene::IdentifierOf<Type>(), Audience, Rate, Bind<Type>());
        }

        /// \brief Declares a component type replicated by its identifier, once, before the table is sealed.
        ///
        /// \param Identifier The identifier of the component in the registry.
        /// \param Audience   The peers that receive the component.
        /// \param Rate       The ticks between two reads of its changes, one to read them on every tick.
        /// \param Adapter    The functions the component travels through, from \ref Bind.
        void Register(UInt32 Identifier, Audience Audience, UInt8 Rate, ConstRef<Adapter> Adapter);

        /// \brief Takes a component type back out of the table, which a sealed table never does.
        ///
        /// \param Identifier The identifier of the component in the registry.
        void Forget(UInt32 Identifier);

        /// \brief Orders the table by type name and builds its masks, so both sides agree whatever order they declared.
        void Seal();

        /// \brief Gets the number of replicated component types.
        ///
        /// \return The number of entries in the table.
        ZY_INLINE UInt8 GetCount() const
        {
            return mCount;
        }

        /// \brief Gets one replicated component type by its place in the table.
        ///
        /// \param Index The place in the table, below \ref GetCount.
        /// \return The entry, which holds while the table stands.
        ZY_INLINE ConstRef<Entry> GetEntry(UInt8 Index) const
        {
            ZY_ASSERT(Index < mCount, "Wire index names no replicated component");
            return mEntries[Index];
        }

        /// \brief Gets the components written once for every peer that sees the entity.
        ///
        /// \return The mask of the `Everyone` and `Others` components.
        ZY_INLINE Mask GetSharedMask() const
        {
            return mShared;
        }

        /// \brief Gets the components written for the owner alone.
        ///
        /// \return The mask of the `Owner` components.
        ZY_INLINE Mask GetOwnerMask() const
        {
            return mOwner;
        }

        /// \brief Checks whether a component's changes are read on a tick, which its rate and place spread.
        ///
        /// \param Index The place of the component in the table.
        /// \param Tick  The number of the publish being built.
        /// \return `true` if its changes are read on this tick, `false` if they wait in the list.
        ZY_INLINE Bool IsDue(UInt8 Index, UInt64 Tick) const
        {
            return (Tick + Index) % GetEntry(Index).Rate == 0;
        }

        /// \brief Gets the hash of the table, which both sides compare before anything else travels.
        ///
        /// \return The hash of the wire format and of every entry's name, size and audience, in order.
        UInt64 GetHash() const;

        /// \brief Finds the components an entity holds otherwise than an instance of an archetype does at first.
        ///
        /// \param Actor The entity, which must be alive.
        /// \param Base  The archetype, or an entity naming nothing to find every component the entity holds.
        /// \return The components that differ, those the entity lost among them.
        Mask Compare(ZyScene::Entity Actor, ZyScene::Entity Base) const;

        /// \brief Writes components of an entity one after another, those its owner ignores last.
        ///
        /// \param Output The writer to append to.
        /// \param Actor  The entity, the world entity for singletons.
        /// \param Wanted The components to write, told lost when the entity does not hold them.
        /// \param Held   The components the peers hold, written as what they changed, and receives those written whole.
        void Write(Ref<Writer> Output, ZyScene::Entity Actor, Mask Wanted, Ref<Mask> Held) const;

        /// \brief Reads components over an entity until the reader ends.
        ///
        /// \param Input The reader, holding nothing but the components.
        /// \param Actor The entity, which must be alive, the world entity for singletons.
        /// \param Owned `true` to keep the `Others` components as this side decided them, `false` to read every one.
        /// \return `true` if every byte made sense, `false` if one names no component.
        Bool Read(Ref<Reader> Input, ZyScene::Entity Actor, Bool Owned) const;

    private:

        /// The version of the wire format, which goes up whenever anything is written another way.
        static constexpr UInt64 kFormat = 4;

        /// The bit set on the place of a component when only what it changed follows.
        static constexpr UInt8  kDelta  = 0x80;

        /// The byte ahead of the place of a component the entity lost, past every place a component takes.
        static constexpr UInt8  kLost   = 0xFF;

        /// \brief Represents a reader of one pull list, kept inside a \ref Drain.
        template<typename List>
        struct Probe final
        {
            /// The cursor over the list.
            ZyScene::Cursor<List> Source;

            /// \brief Visits every entity the list gained since the last call.
            ///
            /// \param Visit The function called with each of them.
            ZY_INLINE void operator()(ConstRef<Visitor> Visit)
            {
                Source.Each(Visit);
            }
        };

        /// \brief Writes what a component changed since its last delta.
        ///
        /// \param Output The writer to append to.
        /// \param Source The component, whose delta write forgets what it carried.
        template<typename Type>
        static void Emit(Ref<Writer> Output, Ptr<void> Source)
        {
            static_cast<Ptr<Type>>(Source)->Serialize(Archive(Output), true);
        }

        /// \brief Reads what a component changed over the value held.
        ///
        /// \param Input  The reader, at the delta, left after it.
        /// \param Target The component to read over.
        template<typename Type>
        static void Apply(Ref<Reader> Input, Ptr<void> Target)
        {
            static_cast<Ptr<Type>>(Target)->Serialize(Archive(Input), true);
        }

    public:

        /// \brief Makes the functions a component type travels through, for \ref Register.
        ///
        /// \return The functions, each taking the component as \p Type, with deltas only when it serializes them.
        template<typename Type>
        static Adapter Bind()
        {
            if constexpr (IsIncremental<Type>)
            {
                return Adapter(AddressOf(Watch<Type>), AddressOf(Emit<Type>), AddressOf(Apply<Type>));
            }
            else
            {
                return Adapter(AddressOf(Watch<Type>), nullptr, nullptr);
            }
        }

        /// \brief Makes a world's readers of one component's pull lists.
        ///
        /// \param Scene The world whose changes are read.
        /// \return The readers, which see every change from now on.
        template<typename Type>
        static Feed Watch(Ref<ZyScene::Storage> Scene)
        {
            Probe<ZyScene::Set<Type>>     Changes
            {
                ZyScene::Cursor<ZyScene::Set<Type>>(Scene)
            };
            Probe<ZyScene::Removed<Type>> Removals
            {
                ZyScene::Cursor<ZyScene::Removed<Type>>(Scene)
            };
            return Feed(Drain(Move(Changes)), Drain(Move(Removals)));
        }

    private:

        // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
        // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

        Array<Entry, kMaxComponents> mEntries;
        UInt8                        mCount;
        Mask                         mShared;
        Mask                         mOwner;
        Mask                         mOthers;
        Bool                         mSealed;
    };
}