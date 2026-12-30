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

#include "Locus.hpp"
#include "Manifest.hpp"
#include "Owner.hpp"
#include "Replica.hpp"
#include "Wire.hpp"
#include "Zyphryon.Job/Service.hpp"
#include "Zyphryon.Network/Service.hpp"
#include "Zyphryon.Scene/Service.hpp"

// -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
// [   CODE   ]
// -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

namespace ZyReplication
{
    /// \brief Represents the serving side, which sends each peer the difference between what it knows and should see.
    class Publisher final
    {
    public:

        /// \brief Constructs a publisher of everything in a world that holds a \ref Locus.
        ///
        /// \param Scene    The world to publish.
        /// \param Jobs     The service the frames are built on.
        /// \param Network  The service the frames are sent through.
        /// \param Manifest The components that travel, sealed.
        Publisher(
            Ref<ZyScene::Service>   Scene,
            Ref<ZyJob::Service>     Jobs,
            Ref<ZyNetwork::Service> Network,
            ConstRef<Manifest>      Manifest);

        /// \brief Takes in a peer, which sees the world entity alone at first.
        ///
        /// \param Link The connection the peer is reached through.
        /// \return The key the peer is known by.
        UInt64 Admit(ZyNetwork::Connection Link);

        /// \brief Forgets a peer, admitted or not, after telling it why.
        ///
        /// \param Link   The connection the peer is reached through.
        /// \param Reason The reason the peer is told, or empty to tell none.
        void Expel(ZyNetwork::Connection Link, Text Reason = Text::Empty());

        /// \brief Replaces the keys a peer sees.
        ///
        /// \param Peer The key the peer is known by.
        /// \param Keys The interest keys it sees from here on, the cells of what it owns implied.
        void Subscribe(UInt64 Peer, ConstSpan<UInt64> Keys);

        /// \brief Sends a peer all it sees once more, after it missed some of it.
        ///
        /// \param Peer The key the peer is known by.
        void Renew(UInt64 Peer);

        /// \brief Sends a message to a peer, behind its next frame.
        ///
        /// \param Peer    The key the peer is known by.
        /// \param Message The payload.
        void Post(UInt64 Peer, ConstSpan<Byte> Message);

        /// \brief Sends a message to the peers that see an entity, behind their next frame.
        ///
        /// \param Actor    The entity it is about, the world entity to reach every peer.
        /// \param Audience The peers that receive the message, as they would a component of the entity.
        /// \param Message  The payload.
        void Post(ZyScene::Entity Actor, Audience Audience, ConstSpan<Byte> Message);

        /// \brief Takes in every change made so far.
        ///
        /// \param Loaded `true` when the peers load the same from disk, `false` when the changes have to travel.
        void Gather(Bool Loaded);

        /// \brief Sends every peer what changed since the last call.
        void Publish();

        /// \brief Checks whether any peer sees an entity.
        ///
        /// \param Actor The entity, alive or destroyed since the last publish.
        /// \return `true` if a peer sees it, `false` if none does or it was never published.
        Bool IsWatched(ZyScene::Entity Actor) const;

        /// \brief Finds the entity that travels under an identifier.
        ///
        /// \param Identifier The identifier of the replica.
        /// \return The entity, or one naming nothing when none does.
        ZyScene::Entity Find(UInt64 Identifier) const;

    private:

        /// The bit of a cell whose members the peer was sent before.
        static constexpr UInt8  kKnown = 1;

        /// The bit of a cell the peer sees.
        static constexpr UInt8  kSeen  = 2;

        /// The cell of the world entity, which every peer sees.
        static constexpr UInt32 kWorld = 1;

        /// The bytes past which a frame is sent and the next one opened.
        static constexpr UInt32 kFrame = 1u << 15;

        /// The seconds of real time between two tellings of the clock to a peer.
        static constexpr Real64 kBeat  = 0.5;

        /// \brief Represents an entity that travels.
        struct Body final
        {
            /// The entity.
            ZyScene::Entity Actor;

            /// The identifier it travels under, zero for the world entity.
            UInt64          Identifier = 0;

            /// The key of the peer that owns it, or zero for none.
            UInt64          Owner      = 0;

            /// The components that changed since the last publish.
            Mask            Dirty;

            /// The components that differ from what a peer starts with, its archetype or its copy on disk.
            Mask            Diverged;

            /// The components the peers that see it hold already, which then receive only what they changed.
            Mask            Held;

            /// The nearest replica it hangs from, or zero for none.
            UInt32          Above      = 0;

            /// The cell it stands in, or zero for none.
            UInt32          Cell       = 0;

            /// The cell the peers knew it in after the last publish, or zero for none.
            UInt32          Was        = 0;

            /// The member after it in its cell, where what hangs from it follows, or zero at the end.
            UInt32          Next       = 0;

            /// The member before it in its cell, or zero at the front.
            UInt32          Prior      = 0;

            /// `true` while it waits in the list of what changed, `false` otherwise.
            Bool            Touched    = false;

            /// `true` while it may have moved and waits to be placed, `false` otherwise.
            Bool            Moved      = false;

            /// `true` if its parent or owner changed since the last publish, `false` if both stayed.
            Bool            Placed     = false;

            /// `true` if its parent or owner is not the one it was loaded with, `false` otherwise.
            Bool            Adrift     = false;

            /// `true` until its first publish, `false` after.
            Bool            Fresh      = true;

            /// `true` if it is gone and only waits to be told, `false` while it stands.
            Bool            Dead       = false;

            /// \brief Checks whether both sides load it from disk.
            ///
            /// \return `true` if it is persistent, `false` if only a frame makes it.
            ZY_INLINE Bool IsPersistent() const
            {
                return (Identifier & kPersistent) != 0;
            }
        };

        /// \brief Represents everything that stands under one interest key.
        struct Cell final
        {
            /// The key, or zero for the cell of the world entity and one that is free.
            UInt64 Key      = 0;

            /// The first member, or zero for none.
            UInt32 First    = 0;

            /// The number of peers that see it.
            UInt32 Watchers = 0;

            /// The page of what changed in it since the last publish, or zero for none.
            UInt32 Page     = 0;
        };

        /// \brief Represents a member that came into a cell, written for who knew it before and who did not.
        struct Arrival final
        {
            /// The cell it was known in before, or zero for none.
            UInt32 Was;

            /// The first byte of what changed for a peer that knew it.
            UInt32 Start;

            /// The first byte of its whole record for a peer that did not, behind the last byte of what changed.
            UInt32 Middle;

            /// The byte behind the last one.
            UInt32 End;
        };

        /// \brief Represents a message about an entity.
        struct Letter final
        {
            /// The entity.
            ZyScene::Entity Actor;

            /// The body of the entity, or zero while it has none.
            UInt32          Body;

            /// The key of the peer left out, or zero for none.
            UInt64          Except;

            /// The first byte of the message.
            UInt32          Start;

            /// The number of bytes of the message.
            UInt32          Size;
        };

        /// \brief Represents what changed in a cell since the last publish, written once for every peer that sees it.
        struct Page final
        {
            /// The cell.
            UInt32            Cell   = 0;

            /// `true` if a peer needs the whole cell, `false` if every one knows it.
            Bool              Wanted = false;

            /// The records of the page, with the changes of the members that stayed first.
            Writer            Bytes;

            /// The byte behind the changes of the members that stayed, where their whole records follow when wanted.
            UInt32            Middle = 0;

            /// The byte behind the whole records of the members that stayed.
            UInt32            End    = 0;

            /// The members that came.
            Sequence<Arrival> Arrivals;

            /// The bodies of the members that left.
            Sequence<UInt32>  Losses;
        };

        /// \brief Represents a cell a peer sees, or saw until the last publish.
        struct Slot final
        {
            /// The cell.
            UInt32 Cell;

            /// `true` while a key of the peer names it, `false` otherwise.
            Bool   Watched = false;

            /// `true` while something the peer owns stands in it, `false` otherwise.
            Bool   Own     = false;

            /// `true` once the peer was sent what stands in it, `false` before.
            Bool   Known   = false;

            /// \brief Checks whether the peer sees the cell.
            ///
            /// \return `true` if it does, `false` if it has to be told that it does not any more.
            ZY_INLINE Bool IsSeen() const
            {
                return Watched || Own;
            }
        };

        /// \brief Represents a peer and what it knows.
        struct Session final
        {
            /// The connection the peer is reached through.
            ZyNetwork::Connection Link;

            /// The cells the peer sees, the one of the world entity first.
            Sequence<Slot>        Slots;

            /// The bodies of the entities the peer owns.
            Sequence<UInt32>      Owned;

            /// The messages to the peer alone, each behind its length.
            Writer                Mail;

            /// The last bytes sent to the peer.
            History               Past;

            /// The real time in seconds the peer is next told the clock at, or zero before its first frame.
            Real64                Beat    = 0.0;

            /// The speed of the clock the peer was told last.
            Real32                Speed   = 0.0f;

            /// `true` while the cells the peer sees may have changed, `false` otherwise.
            Bool                  Shifted = false;

            /// `true` to send all the peer sees once more, `false` to send only what changed.
            Bool                  Stale   = false;

            /// \brief Checks whether the peer has to be sent all that stands in a cell.
            ///
            /// \param Entry The place of the cell in what the peer sees.
            /// \return `true` if it was never sent or asked for once more, `false` otherwise.
            ZY_INLINE Bool IsWanting(ConstRef<Slot> Entry) const
            {
                return !Entry.Known || (Stale && Entry.Cell != kWorld);
            }
        };

        /// \brief Finds the body of an entity.
        ///
        /// \param Actor The entity.
        /// \return The place of the body, or zero for none.
        UInt32 Find(ZyScene::Entity Actor) const;

        /// \brief Finds or makes the body of an entity.
        ///
        /// \param Actor  The entity.
        /// \param Loaded `true` if the peers load the same from disk, `false` if it has to travel.
        /// \return The place of the body, or zero for an entity that never travels.
        UInt32 Enroll(ZyScene::Entity Actor, Bool Loaded);

        /// \brief Puts a body into the list of what changed.
        ///
        /// \param Index The place of the body.
        void Touch(UInt32 Index);

        /// \brief Puts a body into the list of what changed, as one that may have moved.
        ///
        /// \param Index The place of the body.
        void Stir(UInt32 Index);

        /// \brief Works out what a body hangs from, who owns it and which cell it stands in.
        ///
        /// \param Index The place of the body, passed over when neither it nor what it hangs from may have moved.
        void Place(UInt32 Index);

        /// \brief Hands a body to the peer its entity names as the owner.
        ///
        /// \param Index The place of the body.
        /// \param Owner The key of the peer, or zero for none.
        void Award(UInt32 Index, UInt64 Owner);

        /// \brief Moves a body from the members of its cell to those of another.
        ///
        /// \param Index The place of the body.
        /// \param Cell  The cell, or zero for none.
        /// \param After The member of the cell it goes behind, or zero to go to the front.
        void Link(UInt32 Index, UInt32 Cell, UInt32 After);

        /// \brief Checks whether a body goes wherever the one it hangs from goes.
        ///
        /// \param Body The body.
        /// \return `true` if it does, `false` if it stands by itself or beneath one that is persistent.
        ZY_INLINE Bool IsCarried(ConstRef<Body> Body) const
        {
            return Body.Above && !mBodies[Body.Above].IsPersistent();
        }

        /// \brief Checks whether a peer that loses a body has to be told so.
        ///
        /// \param Body The body.
        /// \return `true` if it has, `false` if it keeps the body or drops it along with the one it hangs from.
        ZY_INLINE Bool IsTold(ConstRef<Body> Body) const
        {
            const Bool Follows = !Body.Placed && IsCarried(Body) && (!Body.Dead || mBodies[Body.Above].Dead);
            return !Body.IsPersistent() && !Follows;
        }

        /// \brief Finds or makes the cell of a key.
        ///
        /// \param Key The interest key.
        /// \return The cell.
        UInt32 Locate(UInt64 Key);

        /// \brief Gives a cell back once nothing stands in it and no peer sees it.
        ///
        /// \param Index The cell.
        void Release(UInt32 Index);

        /// \brief Finds or makes the slot of a cell.
        ///
        /// \param Session The peer that sees the cell.
        /// \param Cell    The cell.
        /// \return The slot.
        Ref<Slot> See(Ref<Session> Session, UInt32 Cell);

        /// \brief Gets the page of a cell.
        ///
        /// \param Cell The cell.
        /// \return The page, which holds until the next one is asked for.
        Ref<Page> GetPage(UInt32 Cell);

        /// \brief Works out everything the pages need to be written and the frames to be put together.
        void Arrange();

        /// \brief Works out the cells a peer sees after its keys or the place of what it owns changed.
        ///
        /// \param Session The peer.
        void Attend(Ref<Session> Session);

        /// \brief Writes the records of a page.
        ///
        /// \param Page The page.
        void Compose(Ref<Page> Page);

        /// \brief Writes the record of a body, or nothing when there is nothing to tell.
        ///
        /// \param Output   The writer to append to.
        /// \param Body     The body.
        /// \param Placed   `true` to tell where it hangs and whose it is, `false` to write its components alone.
        /// \param Whole    `true` to write all it is, `false` to write what changed since the last publish.
        /// \param Audience The components that may be written.
        void Record(Ref<Writer> Output, Ref<Body> Body, Bool Placed, Bool Whole, Mask Audience) const;

        /// \brief Puts together and sends what a peer has to be told.
        ///
        /// \param Session The peer.
        void Assemble(Ref<Session> Session);

        /// \brief Writes who the peer is on its first frame, and what time it is.
        ///
        /// \param Session The peer.
        /// \param Stream  The frame.
        void Greet(Ref<Session> Session, Ref<Writer> Stream);

        /// \brief Writes what came and changed in the cells a peer sees.
        ///
        /// \param Session The peer.
        /// \param Sights  The \ref kKnown and \ref kSeen bits the peer has for each cell.
        /// \param Stream  The frame.
        void Show(Ref<Session> Session, ConstSpan<UInt8> Sights, Ref<Writer> Stream);

        /// \brief Writes what a peer does not see any more.
        ///
        /// \param Session The peer.
        /// \param Sights  The \ref kKnown and \ref kSeen bits the peer has for each cell.
        /// \param Stream  The frame.
        void Hide(ConstRef<Session> Session, ConstSpan<UInt8> Sights, Ref<Writer> Stream);

        /// \brief Writes a message, sending the frame first once it is full.
        ///
        /// \param Session The peer.
        /// \param Stream  The frame.
        /// \param Message The payload.
        void Tell(Ref<Session> Session, Ref<Writer> Stream, ConstSpan<Byte> Message);

        /// \brief Sends a frame and opens the next one.
        ///
        /// \param Session The peer.
        /// \param Stream  The frame, passed over when it is empty.
        void Send(Ref<Session> Session, Ref<Writer> Stream);

        /// \brief Forgets what changed once every peer was told.
        void Finish();

    private:

        // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
        // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

        Ref<ZyScene::Service>          mScene;
        Ref<ZyJob::Service>            mJobs;
        Ref<ZyNetwork::Service>        mNetwork;
        ConstRef<Manifest>             mManifest;
        Manifest::Feed                 mLoci;
        Manifest::Feed                 mOwners;
        Sequence<Manifest::Feed>       mFeeds;
        Sequence<Body>                 mBodies;
        Sequence<UInt32>               mVacantBodies;
        Sequence<UInt32>               mPlaces;
        Table<UInt64, UInt32>          mNames;
        Sequence<Cell>                 mCells;
        Sequence<UInt32>               mVacantCells;
        Table<UInt64, UInt32>          mKeys;
        Sequence<Page>                 mPages;
        UInt32                         mUsed;
        Table<UInt64, Unique<Session>> mSessions;
        Sequence<UInt32>               mTouched;
        Sequence<Letter>               mLetters;
        Writer                         mMail;
        UInt64                         mSerial;
        UInt64                         mTick;
    };
}