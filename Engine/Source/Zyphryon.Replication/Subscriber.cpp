// -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
// Copyright (C) 2021-2026 by Agustin L. Alvarez. All rights reserved.
//
// This work is licensed under the terms of the MIT license.
//
// For a copy, see <https://opensource.org/licenses/MIT>.
// -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

// -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
// [  HEADER  ]
// -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

#include "Subscriber.hpp"
#include "Owner.hpp"

// -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
// [   CODE   ]
// -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

namespace ZyReplication
{
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    Subscriber::Subscriber(Ref<ZyScene::Service> Scene, ConstRef<Manifest> Manifest, ConstRetainer<Listener> Listener)
        : mScene    { Scene },
          mManifest { Manifest },
          mListener { Listener },
          mLandings { Scene },
          mPeer     { 0 },
          mSkipped  { false },
          mStale    { false },
          mRejected { false }
    {
        // What stands already is told as landed by a write over it, which the first read of the list finds.
        const ZyScene::Query Loaded = mScene.Query<const Replica>().Also<ZyScene::Asleep>();

        Loaded.Run([](ZyScene::Entity Actor, ConstRef<Replica>)
        {
            Actor.Notify<Replica>();
        });
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    Bool Subscriber::Receive(ConstSpan<Byte> Frame)
    {
        if (!mRejected)
        {
            Reader Input(mPast.Unpack(mStream, Frame));

            Land();
            mRejected = Input.GetSize() == 0 || !Apply(Input);
        }
        return !mRejected;
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    Bool Subscriber::Refresh()
    {
        Land();

        // The serving side takes no message before it let this side in, which its first frame tells.
        return mPeer != 0 && Exchange(mStale, false);
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    ZyScene::Entity Subscriber::Find(UInt64 Identifier)
    {
        const ConstPtr<Held> Found = mReplicas.Find(Identifier);

        if (Found && !Found->Actor.IsAlive())
        {
            mReplicas.Erase(Identifier);
            return ZyScene::Entity();
        }
        return Found ? Found->Actor : ZyScene::Entity();
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    Bool Subscriber::Apply(Ref<Reader> Input)
    {
        while (Input.GetAvailable() > 0 && !mRejected)
        {
            const Head Entry = Head::Read(Input);

            if (Entry.Type == Kind::Note)
            {
                if (!Heed(static_cast<Note>(Entry.Value), Input))
                {
                    return false;
                }
                continue;
            }

            if (mPeer == 0)
            {
                return false;
            }

            if (Entry.Type == Kind::Gone)
            {
                if (Entry.Value == 0 || (Entry.Value & kPersistent))
                {
                    return false;
                }

                if (const ZyScene::Entity Actor = Find(Entry.Value); Actor.IsAlive())
                {
                    Actor.Destruct();
                    mReplicas.Erase(Entry.Value);
                }
                continue;
            }

            const UInt32 Size = Input.ReadUInt<UInt32>();

            if (Size > Input.GetAvailable())
            {
                return false;
            }

            Reader Body = Input.Split(Size);

            if (Entry.Type == Kind::Place)
            {
                if (!Place(Entry.Value, Body))
                {
                    return false;
                }
                continue;
            }

            const ZyScene::Entity Actor = Entry.Value ? Find(Entry.Value) : mScene.GetWorld();

            // What is not held is passed over, and asked for once what it may stand on landed.
            if (!Actor.IsAlive())
            {
                mSkipped = true;
            }
            else if (!mManifest.Read(Body, Actor, Actor.Has<Possessed>()))
            {
                return false;
            }
        }
        return true;
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    Bool Subscriber::Heed(Note Type, Ref<Reader> Input)
    {
        switch (Type)
        {
        case Note::Message:
        {
            const UInt32 Size = Input.ReadUInt<UInt32>();

            if (Size > Input.GetAvailable())
            {
                return false;
            }

            const Reader Body = Input.Split(Size);

            mListener->OnMessage(0, ConstSpan<Byte>(Body.GetData(), Size));
            return true;
        }
        case Note::Clock:
        {
            const Real64 Absolute   = Input.Read<Real64>();
            const Real32 Multiplier = Input.Read<Real32>();

            // Written so that what is no number fails too.
            const Bool Sane = Absolute >= 0.0 && Absolute < 1e12 && Multiplier >= 0.0f && Multiplier < 1e6f;

            if (!Sane)
            {
                return false;
            }
            mScene.GetWorld().Get<ZyScene::Clock>()->Follow(ZyScene::Clock(Absolute, 0.0, Multiplier));
            return true;
        }
        case Note::Hello:
        {
            const UInt64 Hash = Input.Read<UInt64>();
            const UInt64 Peer = Input.ReadUInt<UInt64>();

            if (Hash != mManifest.GetHash() || Peer == 0 || mPeer != 0)
            {
                LOG_E("Replication: the serving side replicates other components than this one");
                return false;
            }
            mPeer = Peer;

            // The first frame is whole already.
            mStale = false;
            return true;
        }
        case Note::Farewell:
            mReason = Input.ReadText();
            return true;
        }
        return false;
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    Bool Subscriber::Place(UInt64 Identifier, Ref<Reader> Input)
    {
        const UInt64 Shape = Input.ReadUInt<UInt64>();
        const UInt64 Peer  = Shape & 1 ? Input.ReadUInt<UInt64>() : 0;
        const UInt64 Above = Head::Unfold(Input.ReadUInt<UInt64>());

        const ZyScene::Entity Parent = Above ? Find(Above) : ZyScene::Entity();
        const Bool            Rooted = Above == 0 || Parent.IsAlive();
        ZyScene::Entity       Actor  = Find(Identifier);

        mSkipped |= !Rooted || ((Identifier & kPersistent) && !Actor.IsAlive());

        if (Identifier == 0)
        {
            return false;
        }

        // What this side plays cannot wait for the game to come near, so the game is told what it stands on.
        if (!Rooted && Peer == mPeer && (Above & kPersistent))
        {
            mListener->OnAwait(Above);
        }

        if (!Actor.IsAlive())
        {
            if (!Rooted || (Identifier & kPersistent))
            {
                return true;
            }

            // Passed over while what it hung from was not held, so only what changed since then came.
            if (!(Shape & 2))
            {
                mStale = true;
                return true;
            }

            const ZyScene::Entity Archetype = mScene.GetEntity(static_cast<UInt32>(Shape >> 2));

            if ((Shape >> 2) != 0 && !Archetype.IsArchetype())
            {
                return false;
            }

            Actor = mScene.Spawn(Archetype, ZyScene::Entity(), Replica(Identifier), Remote());
            mReplicas.Assign(Identifier, Held(Actor));
        }

        if (Rooted && Actor.Find<Replica>() != Parent)
        {
            UInt32 Depth = 0;

            for (ZyScene::Entity Next = Parent; Next.IsAlive(); Next = Next.GetParent())
            {
                ++Depth;
            }

            if (Depth >= kDepth || !IsShallow(Actor, kDepth - Depth) || !Actor.Attach(Parent))
            {
                return false;
            }
        }
        Award(Actor, Peer);

        // What is held already has these values, and setting them again would start them over.
        if ((Shape & 2) && !Exchange(mReplicas.Find(Identifier)->Fresh, false))
        {
            return true;
        }
        return mManifest.Read(Input, Actor, Actor.Has<Possessed>());
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    void Subscriber::Award(ZyScene::Entity Actor, UInt64 Peer)
    {
        const ConstPtr<Owner> Claim = Actor.Get<const Owner>();

        if ((Claim ? Claim->GetPeer() : 0) != Peer)
        {
            if (Peer)
            {
                Actor.Set(Owner(Peer));
            }
            else
            {
                Actor.Remove<Owner>();
            }
        }

        const Bool Mine = Peer != 0 && Peer == mPeer;

        if (Mine && !Actor.Has<Possessed>())
        {
            Actor.Remove<Remote>();
            Actor.Add<Possessed>();
        }
        else if (!Mine && !Actor.Has<Remote>())
        {
            Actor.Remove<Possessed>();
            Actor.Add<Remote>();
        }
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    void Subscriber::Land()
    {
        mLandings.Each([this](ZyScene::Entity Actor, ConstRef<Replica> Record)
        {
            if (!Record.IsPersistent())
            {
                return;
            }

            // What was passed over may stand on it, and what hung from an earlier copy of it went with that.
            mStale |= mSkipped || mReplicas.Contains(Record.GetIdentifier());
            mSkipped = false;
            mReplicas.Assign(Record.GetIdentifier(), Held(Actor));

            if (!Actor.Has<Possessed>())
            {
                Actor.Add<Remote>();
            }
        });
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    Bool Subscriber::IsShallow(ZyScene::Entity Actor, UInt32 Room)
    {
        Bool Result = Room > 0;

        if (Result)
        {
            Actor.Children([&Result, Room](ZyScene::Entity Child)
            {
                Result = Result && IsShallow(Child, Room - 1);
            });
        }
        return Result;
    }
}