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

#include "Listener.hpp"
#include "Manifest.hpp"
#include "Replica.hpp"
#include "Wire.hpp"
#include "Zyphryon.Scene/Service.hpp"

// -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
// [   CODE   ]
// -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

namespace ZyReplication
{
    /// \brief Represents the following side, which writes what the serving side sends over a world.
    class Subscriber final : public Retainable<Subscriber>
    {
    public:

        /// \brief Constructs a subscriber writing over a world.
        ///
        /// \param Scene    The world to write over.
        /// \param Manifest The components that travel, sealed.
        /// \param Listener The listener told about messages and what this side plays.
        Subscriber(Ref<ZyScene::Service> Scene, ConstRef<Manifest> Manifest, ConstRetainer<Listener> Listener);

        /// \brief Applies a frame.
        ///
        /// \param Frame The frame, as it arrived.
        /// \return `true` if every record made sense, `false` once one did not, after which nothing is applied anymore.
        Bool Receive(ConstSpan<Byte> Frame);

        /// \brief Takes in what was loaded from disk since the last call.
        ///
        /// \return `true` if the serving side has to send all this side sees once more, `false` otherwise.
        Bool Refresh();

        /// \brief Stops applying records, also those left of a frame being applied, and leaves the world as it is.
        ZY_INLINE void Stop()
        {
            mRejected = true;
        }

        /// \brief Finds the entity a replica identifier names.
        ///
        /// \param Identifier The identifier the replica travels under.
        /// \return The entity, or one naming nothing while none is held.
        ZyScene::Entity Find(UInt64 Identifier);

        /// \brief Gets the reason the serving side gave for letting this side go.
        ///
        /// \return The reason, or empty when it gave none.
        ZY_INLINE Text GetReason() const
        {
            return mReason;
        }

    private:

        /// The most entities a replica may hang beneath, which bounds how deep a walk over them goes.
        static constexpr UInt32 kDepth = 64;

        /// \brief Represents a replica this side holds.
        struct Held final
        {
            /// The entity.
            ZyScene::Entity Actor;

            /// `true` until all its values were read, `false` once it only needs what changes.
            Bool            Fresh = true;
        };

        /// \brief Applies the records of a frame.
        ///
        /// \param Input The reader over the records.
        /// \return `true` if every one made sense, `false` at the first that did not.
        Bool Apply(Ref<Reader> Input);

        /// \brief Applies a record that concerns no replica.
        ///
        /// \param Type  The kind of note.
        /// \param Input The reader, behind the opening of the record, left after it.
        /// \return `true` if the note made sense, `false` otherwise.
        Bool Heed(Note Type, Ref<Reader> Input);

        /// \brief Puts a replica where a record tells it hangs, making it when it is not held, and reads its values.
        ///
        /// \param Identifier The identifier of the replica.
        /// \param Input      The reader over the record, at the archetype.
        /// \return `true` if the record made sense, `false` otherwise.
        Bool Place(UInt64 Identifier, Ref<Reader> Input);

        /// \brief Marks a replica as this side's to steer or another's.
        ///
        /// \param Actor The replica.
        /// \param Peer  The key of the peer that owns it, or zero for none.
        void Award(ZyScene::Entity Actor, UInt64 Peer);

        /// \brief Takes in the persistent replicas that landed since the last call.
        void Land();

        /// \brief Checks whether what hangs from an entity goes no deeper than allowed.
        ///
        /// \param Actor The entity.
        /// \param Room  The number of entities that may hang one beneath another.
        /// \return `true` if it goes no deeper, `false` otherwise.
        static Bool IsShallow(ZyScene::Entity Actor, UInt32 Room);

    private:

        // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
        // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

        Ref<ZyScene::Service>                  mScene;
        ConstRef<Manifest>                     mManifest;
        Retainer<Listener>                     mListener;
        ZyScene::Cursor<ZyScene::Set<Replica>> mLandings;
        Table<UInt64, Held>                    mReplicas;
        History                                mPast;
        Writer                                 mStream;
        Str                                    mReason;
        UInt64                                 mPeer;
        Bool                                   mSkipped;
        Bool                                   mStale;
        Bool                                   mRejected;
    };
}