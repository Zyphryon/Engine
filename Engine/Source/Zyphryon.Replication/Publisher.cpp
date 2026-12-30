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

#include "Publisher.hpp"

// -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
// [   CODE   ]
// -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

namespace ZyReplication
{
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    Publisher::Publisher(
        Ref<ZyScene::Service>   Scene,
        Ref<ZyJob::Service>     Jobs,
        Ref<ZyNetwork::Service> Network,
        ConstRef<Manifest>      Manifest)
        : mScene    { Scene },
          mJobs     { Jobs },
          mNetwork  { Network },
          mManifest { Manifest },
          mLoci     { Manifest::Watch<Locus>(Scene) },
          mOwners   { Manifest::Watch<Owner>(Scene) },
          mUsed     { 0 },
          mSerial   { 0 },
          mTick     { 0 }
    {
        for (UInt8 Index = 0; Index < mManifest.GetCount(); ++Index)
        {
            mFeeds.Append(mManifest.GetEntry(Index).Adapter.Watch(mScene));
        }

        // The first of each list stands for none, and the world entity is the one member of a cell without a key.
        mBodies.Expand(2);
        mCells.Expand(2);
        mPages.Expand(1);

        const ZyScene::Entity World = mScene.GetWorld();

        mBodies[1].Actor = World;
        mPlaces.Expand(static_cast<UInt32>(World.GetID()) + 1);
        mPlaces[static_cast<UInt32>(World.GetID())] = 1;

        Link(1, kWorld, 0);
        Touch(1);

        const ZyScene::Query Placed = mScene.Query<const Locus>().Also<ZyScene::Asleep>();

        // What an earlier session named keeps its name, so new names begin past every one of those.
        Placed.Run([this](ZyScene::Entity Actor, ConstRef<Locus>)
        {
            if (const ConstPtr<Replica> Record = Actor.Get<const Replica>(); Record && !Record->IsPersistent())
            {
                mSerial = Max(mSerial, Record->GetIdentifier());
            }
        });

        Placed.Run([this](ZyScene::Entity Actor, ConstRef<Locus>)
        {
            Enroll(Actor, false);
        });
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    UInt64 Publisher::Admit(ZyNetwork::Connection Link)
    {
        Unique<Session> Entry = Unique<Session>::Create();

        Entry->Link    = Link;
        Entry->Shifted = true;
        See(* Entry, kWorld).Watched = true;

        mSessions.Assign(Link.GetValue(), Move(Entry));
        return Link.GetValue();
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    void Publisher::Expel(ZyNetwork::Connection Link, Text Reason)
    {
        const Ptr<Unique<Session>> Found = mSessions.Find(Link.GetValue());

        if (!Reason.IsEmpty())
        {
            // A peer that never joined holds no bytes yet, so its frame reaches back to nothing.
            History      Empty;
            Ref<History> Past = Found ? (* Found)->Past : Empty;
            Writer       Stream;

            Past.Open(Stream);
            Head::Write(Stream, Kind::Note, ZyEnum::Cast(Note::Farewell));
            Stream.WriteText(Reason);

            mNetwork.Send(Link, ZyNetwork::Delivery::Reliable, Past.Pack(Stream));
        }

        if (Found)
        {
            for (ConstRef<Slot> Entry : (* Found)->Slots)
            {
                --mCells[Entry.Cell].Watchers;
                Release(Entry.Cell);
            }
            mSessions.Erase(Link.GetValue());
        }
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    void Publisher::Subscribe(UInt64 Peer, ConstSpan<UInt64> Keys)
    {
        const Ptr<Unique<Session>> Found = mSessions.Find(Peer);

        if (!Found)
        {
            return;
        }

        Ref<Session> Session = ** Found;
        Session.Shifted = true;

        for (Ref<Slot> Entry : Session.Slots)
        {
            Entry.Watched = (Entry.Cell == kWorld);
        }

        for (const UInt64 Key : Keys)
        {
            See(Session, Locate(Key)).Watched = true;
        }
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    void Publisher::Renew(UInt64 Peer)
    {
        if (const Ptr<Unique<Session>> Found = mSessions.Find(Peer))
        {
            (* Found)->Shifted = true;
            (* Found)->Stale   = true;
        }
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    void Publisher::Post(UInt64 Peer, ConstSpan<Byte> Message)
    {
        if (const Ptr<Unique<Session>> Found = mSessions.Find(Peer))
        {
            Ref<Writer> Mail = (* Found)->Mail;

            Mail.WriteUInt(Message.GetSize());
            Mail.Write(Message.GetData(), static_cast<UInt32>(Message.GetSize()));
        }
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    void Publisher::Post(ZyScene::Entity Actor, Audience Audience, ConstSpan<Byte> Message)
    {
        const ConstPtr<Owner> Claim = Actor.Get<const Owner>();
        const UInt64          Peer  = Claim ? Claim->GetPeer() : 0;

        if (Audience == Audience::Owner)
        {
            Post(Peer, Message);
            return;
        }

        const UInt32 Size = static_cast<UInt32>(Message.GetSize());

        mLetters.Append(Actor, Find(Actor), Audience == Audience::Others ? Peer : 0, mMail.GetSize(), Size);
        mMail.Write(Message.GetData(), Size);
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    void Publisher::Gather(Bool Loaded)
    {
        // The dead go first, since an entity made since then may have taken the slot of one.
        mLoci.Removals([this](ZyScene::Entity Actor)
        {
            const UInt32 Index = Find(Actor);

            if (Index == 0 || Actor.Has<Locus>())
            {
                return;
            }

            mBodies[Index].Dead                       = true;
            mPlaces[static_cast<UInt32>(Actor.GetID())] = 0;
            Touch(Index);

            // One that only stops travelling leaves what hung from it to hang from the next replica above.
            if (Actor.IsAlive())
            {
                Actor.Descendants([this](ZyScene::Entity Child)
                {
                    if (const UInt32 Found = Find(Child))
                    {
                        Stir(Found);
                    }
                });
            }
        });

        mLoci.Changes([this, Loaded](ZyScene::Entity Actor)
        {
            if (const UInt32 Index = Enroll(Actor, Loaded))
            {
                Stir(Index);
            }
        });

        const auto OnAward = [this](ZyScene::Entity Actor)
        {
            if (const UInt32 Index = Find(Actor))
            {
                Stir(Index);
            }
        };
        mOwners.Changes(OnAward);
        mOwners.Removals(OnAward);

        for (UInt8 Component = 0; Component < mFeeds.GetSize(); ++Component)
        {
            if (!Loaded && !mManifest.IsDue(Component, mTick))
            {
                continue;
            }

            const auto OnChange = [&](ZyScene::Entity Actor)
            {
                const UInt32 Index = Find(Actor);

                // What a load brought in is no change, unless it is something the peers do not load themselves.
                if (Index && !(Loaded && mBodies[Index].IsPersistent() && mBodies[Index].Was == 0))
                {
                    mBodies[Index].Dirty.Set(Component);
                    mBodies[Index].Diverged.Set(Component);
                    Touch(Index);
                }
            };

            mFeeds[Component].Removals([&](ZyScene::Entity Actor)
            {
                mBodies[Find(Actor)].Held.Reset(Component);
                OnChange(Actor);
            });
            mFeeds[Component].Changes(OnChange);
        }
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    void Publisher::Publish()
    {
        ZY_PROFILE_SCOPE("Replication::Publish");

        ++mTick;

        Gather(false);
        Arrange();

        mJobs.Parallel(ZyJob::Lane::Compute, mUsed, [this](UInt32 First, UInt32 Last)
        {
            for (UInt32 Index = First; Index < Last; ++Index)
            {
                Compose(mPages[Index + 1]);
            }
        });

        mJobs.Parallel(ZyJob::Lane::Compute, static_cast<UInt32>(mSessions.GetSize()), [this](UInt32 First, UInt32 Last)
        {
            for (UInt32 Index = First; Index < Last; ++Index)
            {
                Assemble(* mSessions.GetData()[Index].Second);
            }
        });

        Finish();
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    Bool Publisher::IsWatched(ZyScene::Entity Actor) const
    {
        const UInt32 Index = Find(Actor);

        return mCells[mBodies[Index].Cell].Watchers > 0;
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    ZyScene::Entity Publisher::Find(UInt64 Identifier) const
    {
        const ConstPtr<UInt32> Index = mNames.Find(Identifier);

        return Index && mBodies[* Index].Actor.IsAlive() ? mBodies[* Index].Actor : ZyScene::Entity();
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    UInt32 Publisher::Find(ZyScene::Entity Actor) const
    {
        const UInt32 Place = static_cast<UInt32>(Actor.GetID());
        const UInt32 Index = Place < mPlaces.GetSize() ? mPlaces[Place] : 0;

        return Index && mBodies[Index].Actor == Actor ? Index : 0;
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    UInt32 Publisher::Enroll(ZyScene::Entity Actor, Bool Loaded)
    {
        if (const UInt32 Index = Find(Actor))
        {
            return Index;
        }

        if (!Actor.IsAlive() || Actor.Find<Server>(true).IsAlive())
        {
            return 0;
        }

        if (mVacantBodies.IsEmpty())
        {
            mVacantBodies.Append(static_cast<UInt32>(mBodies.GetSize()));
            mBodies.Append();
        }

        const UInt32 Index = mVacantBodies.GetBack();
        mVacantBodies.RemoveLast();

        Ref<Body>               Body   = mBodies[Index];
        const ConstPtr<Replica> Record = Actor.Get<const Replica>();

        if (Record && Record->IsValid())
        {
            Body.Identifier = Record->GetIdentifier();
        }
        else
        {
            Body.Identifier = ++mSerial;
            Actor.Set(Replica(Body.Identifier));
        }
        Body.Actor = Actor;

        // What the peers load too holds what they hold, while anything else is measured on its first publish.
        if (Loaded && Body.IsPersistent())
        {
            Body.Held  = mManifest.Compare(Actor, ZyScene::Entity());
            Body.Fresh = false;
        }

        const UInt32 Place = static_cast<UInt32>(Actor.GetID());

        if (Place >= mPlaces.GetSize())
        {
            mPlaces.Expand(Place + 1);
        }
        mPlaces[Place] = Index;
        mNames.Assign(Body.Identifier, Index);

        Stir(Index);
        return Index;
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    void Publisher::Touch(UInt32 Index)
    {
        if (!Exchange(mBodies[Index].Touched, true))
        {
            mTouched.Append(Index);
        }
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    void Publisher::Stir(UInt32 Index)
    {
        Touch(Index);
        mBodies[Index].Moved = true;
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    void Publisher::Place(UInt32 Index)
    {
        if (Index == 0 || mBodies[Index].Dead)
        {
            return;
        }

        const ZyScene::Entity Actor = mBodies[Index].Actor;
        const UInt32          Above = mBodies[Index].Moved ? Enroll(Actor.Find<Locus>(), false) : mBodies[Index].Above;

        // All it hangs from is placed first, since one that moves takes this out of its cell.
        Place(Above);

        if (!Exchange(mBodies[Index].Moved, false))
        {
            return;
        }

        const ConstPtr<Owner> Claim = Actor.Get<const Owner>();
        const UInt64          Peer  = Claim ? Claim->GetPeer() : 0;
        const UInt64          Key   = Actor.Get<const Locus>()->GetKey();
        Ref<Body>             Body  = mBodies[Index];
        const Bool            Hung  = Exchange(Body.Above, Above) != Above;

        if (Hung || Body.Owner != Peer)
        {
            Award(Index, Peer);
            Body.Placed  = true;
            Body.Adrift |= Body.Was || Peer;
        }

        const UInt32 Cell = Key && !IsCarried(Body) ? Locate(Key) : mBodies[Above].Cell;

        if (Hung || Body.Cell != Cell)
        {
            Link(Index, Cell, IsCarried(Body) ? Above : 0);

            // What hangs from it is taken out, so placing that puts it behind once more.
            Actor.Descendants([this](ZyScene::Entity Child)
            {
                if (const UInt32 Found = Find(Child))
                {
                    Link(Found, 0, 0);
                    Stir(Found);
                }
            });
        }
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    void Publisher::Award(UInt32 Index, UInt64 Owner)
    {
        Ref<Body> Body = mBodies[Index];

        if (Body.Owner == Owner)
        {
            return;
        }

        if (const Ptr<Unique<Session>> Found = mSessions.Find(Exchange(Body.Owner, Owner)))
        {
            (* Found)->Owned.EraseAll(Index);
            (* Found)->Shifted = true;
        }

        if (const Ptr<Unique<Session>> Found = mSessions.Find(Owner))
        {
            (* Found)->Owned.Append(Index);
            (* Found)->Shifted = true;
        }
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    void Publisher::Link(UInt32 Index, UInt32 Cell, UInt32 After)
    {
        Ref<Body> Body = mBodies[Index];

        if (Body.Cell)
        {
            (Body.Prior ? mBodies[Body.Prior].Next : mCells[Body.Cell].First) = Body.Next;
            mBodies[Body.Next].Prior = Body.Prior;
        }

        Body.Cell  = Cell;
        Body.Prior = After;
        Body.Next  = 0;

        if (Cell)
        {
            Body.Next = Exchange(After ? mBodies[After].Next : mCells[Cell].First, Index);
            mBodies[Body.Next].Prior = Index;
        }
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    UInt32 Publisher::Locate(UInt64 Key)
    {
        Ref<UInt32> Index = mKeys.FindOrInsert(Key);

        if (Index == 0)
        {
            if (mVacantCells.IsEmpty())
            {
                mVacantCells.Append(static_cast<UInt32>(mCells.GetSize()));
                mCells.Append();
            }
            Index = mVacantCells.GetBack();
            mVacantCells.RemoveLast();
            mCells[Index].Key = Key;
        }
        return Index;
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    void Publisher::Release(UInt32 Index)
    {
        if (ConstRef<Cell> Cell = mCells[Index]; Cell.Key && Cell.First == 0 && Cell.Watchers == 0)
        {
            mKeys.Erase(Cell.Key);
            mCells[Index] = Publisher::Cell();
            mVacantCells.Append(Index);
        }
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    Ref<Publisher::Slot> Publisher::See(Ref<Session> Session, UInt32 Cell)
    {
        const SInt Found = Session.Slots.Find([Cell](ConstRef<Slot> Entry)
        {
            return Entry.Cell == Cell;
        });

        if (Found >= 0)
        {
            return Session.Slots[Found];
        }

        ++mCells[Cell].Watchers;
        return Session.Slots.Append(Cell);
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    Ref<Publisher::Page> Publisher::GetPage(UInt32 Cell)
    {
        Ref<UInt32> Index = mCells[Cell].Page;

        if (Index == 0)
        {
            Index = ++mUsed;

            if (Index == mPages.GetSize())
            {
                mPages.Append();
            }
            mPages[Index].Cell = Cell;
        }
        return mPages[Index];
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    void Publisher::Arrange()
    {
        // Placing one may stir others, which join the end of the list.
        for (UInt Entry = 0; Entry < mTouched.GetSize(); ++Entry)
        {
            Place(mTouched[Entry]);
        }

        for (const UInt32 Index : mTouched)
        {
            Ref<Body> Body = mBodies[Index];

            if (Body.Dead)
            {
                Award(Index, 0);
                Link(Index, 0, 0);
            }
            else if (Body.Fresh || (Body.Placed && Body.Was))
            {
                const ZyScene::Entity Base = Body.IsPersistent() ? ZyScene::Entity() : Body.Actor.GetArchetype();

                // A spawn sets what the archetype has as well, which every side spawns it with.
                if (Body.Fresh)
                {
                    Body.Diverged.Reset();
                }

                // Its values are measured from what it hangs from and kept from some by who owns it, so all go along.
                Body.Diverged |= mManifest.Compare(Body.Actor, Base);
                Body.Dirty     = Body.Diverged;
                Body.Held.Reset();
            }

            if (Body.Was != Body.Cell)
            {
                if (const Ptr<Unique<Session>> Found = mSessions.Find(Body.Owner))
                {
                    (* Found)->Shifted = true;
                }

                if (mCells[Body.Was].Watchers > 0 && IsTold(Body))
                {
                    GetPage(Body.Was).Losses.Append(Index);
                }
            }

            if (mCells[Body.Cell].Watchers > 0)
            {
                GetPage(Body.Cell);
            }
        }

        mSessions.ForEach([this](UInt64, Ref<Unique<Session>> Entry)
        {
            if (Entry->Shifted)
            {
                Attend(* Entry);
            }
        });

        // What a message is about may have been made after it was posted.
        for (Ref<Letter> Letter : mLetters)
        {
            Letter.Body = Letter.Body ? Letter.Body : Find(Letter.Actor);
        }
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    void Publisher::Attend(Ref<Session> Session)
    {
        for (Ref<Slot> Entry : Session.Slots)
        {
            Entry.Own = false;
        }

        // A peer sees where the things it owns stand, whatever keys it was given.
        for (const UInt32 Index : Session.Owned)
        {
            if (const UInt32 Cell = mBodies[Index].Cell)
            {
                See(Session, Cell).Own = true;
            }
        }

        for (ConstRef<Slot> Entry : Session.Slots)
        {
            if (Entry.IsSeen() && Session.IsWanting(Entry))
            {
                GetPage(Entry.Cell).Wanted = true;
            }
        }
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    void Publisher::Compose(Ref<Page> Page)
    {
        const UInt32 Cell  = Page.Cell;
        const UInt32 First = mCells[Cell].First;

        const auto Write = [&](Ref<Body> Body, Bool Whole)
        {
            // What was loaded from disk stands right already, so it is only told when its values went elsewhere.
            const Mask Shared = mManifest.GetSharedMask();
            const Bool Loaded = Body.IsPersistent() && !Body.Adrift && (Body.Diverged & Shared).None();
            Record(Page.Bytes, Body, Whole ? Body.Identifier != 0 && !Loaded : Body.Placed, Whole, Shared);
        };

        for (UInt32 Index = First; Index; Index = mBodies[Index].Next)
        {
            if (Ref<Body> Body = mBodies[Index]; Body.Was == Cell && Body.Touched)
            {
                Write(Body, false);
            }
        }
        Page.Middle = Page.Bytes.GetSize();

        for (UInt32 Index = Page.Wanted ? First : 0; Index; Index = mBodies[Index].Next)
        {
            if (Ref<Body> Body = mBodies[Index]; Body.Was == Cell)
            {
                Write(Body, true);
            }
        }
        Page.End = Page.Bytes.GetSize();

        for (UInt32 Index = First; Index; Index = mBodies[Index].Next)
        {
            if (Ref<Body> Body = mBodies[Index]; Body.Was != Cell)
            {
                const UInt32 Start = Page.Bytes.GetSize();

                if (mCells[Body.Was].Watchers > 0)
                {
                    Write(Body, false);
                }

                const UInt32 Middle = Page.Bytes.GetSize();
                Write(Body, true);

                Page.Arrivals.Append(Body.Was, Start, Middle, Page.Bytes.GetSize());
            }
        }
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    void Publisher::Record(Ref<Writer> Output, Ref<Body> Body, Bool Placed, Bool Whole, Mask Audience) const
    {
        const Mask Wanted = (Whole ? Body.Diverged : Body.Dirty) & Audience;

        if (!Placed && Wanted.None())
        {
            return;
        }

        thread_local Writer Content;
        Content.Clear();

        if (Placed)
        {
            // The archetype goes above two bits, one for a whole record and one for an owner.
            const UInt64 Shape = static_cast<UInt32>(Body.Actor.GetArchetype().GetID());
            Content.WriteUInt<UInt64>(Shape << 2 | (Whole ? 2 : 0) | (Body.Owner ? 1 : 0));

            if (Body.Owner)
            {
                Content.WriteUInt<UInt64>(Body.Owner);
            }
            Content.WriteUInt<UInt64>(Head::Fold(mBodies[Body.Above].Identifier));
        }

        Mask None;
        mManifest.Write(Content, Body.Actor, Wanted, Whole ? None : Body.Held);

        Head::Write(Output, Placed ? Kind::Place : Kind::Change, Body.Identifier);
        Output.WriteUInt<UInt32>(Content.GetSize());
        Output.Write(Content.GetData(), Content.GetSize());
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    void Publisher::Assemble(Ref<Session> Session)
    {
        thread_local Writer          Stream;
        thread_local Sequence<UInt8> Sights;

        Sights.Expand(mCells.GetSize());

        for (ConstRef<Slot> Entry : Session.Slots)
        {
            Sights[Entry.Cell] = (Entry.Known ? kKnown : 0) | (Entry.IsSeen() ? kSeen : 0);
        }

        Session.Past.Open(Stream);

        Greet(Session, Stream);
        Show(Session, Sights, Stream);

        // Nothing is taken away before what it held had the chance to be placed somewhere else.
        Hide(Session, Sights, Stream);

        for (ConstRef<Letter> Letter : mLetters)
        {
            ConstRef<Body> Body = mBodies[Letter.Body];

            if ((Sights[Body.Dead ? Body.Was : Body.Cell] & kSeen) && Letter.Except != Session.Link.GetValue())
            {
                Tell(Session, Stream, ConstSpan<Byte>(mMail.GetData() + Letter.Start, Letter.Size));
            }
        }

        for (ConstRef<Slot> Entry : Session.Slots)
        {
            Sights[Entry.Cell] = 0;
        }

        for (Reader Mail(Session.Mail); Mail.GetAvailable() > 0;)
        {
            const UInt32 Size = Mail.ReadUInt<UInt32>();
            Tell(Session, Stream, ConstSpan<Byte>(Mail.GetData() + Mail.GetOffset(), Size));
            Mail.Skip(Size);
        }
        Session.Mail.Clear();

        Send(Session, Stream);
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    void Publisher::Greet(Ref<Session> Session, Ref<Writer> Stream)
    {
        if (Session.Beat == 0.0)
        {
            Head::Write(Stream, Kind::Note, ZyEnum::Cast(Note::Hello));
            Stream.Write<UInt64>(mManifest.GetHash());
            Stream.WriteUInt<UInt64>(Session.Link.GetValue());
        }

        ConstRef<ZyScene::Clock> Clock = * mScene.GetWorld().Get<const ZyScene::Clock>();

        if (Clock.GetElapsed() >= Session.Beat || Clock.GetMultiplier() != Session.Speed)
        {
            Session.Beat  = Clock.GetElapsed() + kBeat;
            Session.Speed = Clock.GetMultiplier();

            Head::Write(Stream, Kind::Note, ZyEnum::Cast(Note::Clock));
            Stream.Write<Real64>(Clock.GetAbsolute());
            Stream.Write<Real32>(Session.Speed);
        }
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    void Publisher::Show(Ref<Session> Session, ConstSpan<UInt8> Sights, Ref<Writer> Stream)
    {
        for (ConstRef<Slot> Entry : Session.Slots)
        {
            const UInt32 Index = mCells[Entry.Cell].Page;

            if (Index == 0 || !Entry.IsSeen())
            {
                continue;
            }

            ConstRef<Page>       Page  = mPages[Index];
            const ConstPtr<Byte> Bytes = Page.Bytes.GetData();

            // All of it comes first, so the changes behind it find every replica there.
            if (Session.IsWanting(Entry))
            {
                Stream.Write(Bytes + Page.Middle, Page.End - Page.Middle);
            }

            if (Entry.Known)
            {
                Stream.Write(Bytes, Page.Middle);
            }

            for (ConstRef<Arrival> Arrival : Page.Arrivals)
            {
                const Bool Held = Sights[Arrival.Was] & kKnown;

                if (!Held || Session.Stale)
                {
                    Stream.Write(Bytes + Arrival.Middle, Arrival.End - Arrival.Middle);
                }

                if (Held)
                {
                    Stream.Write(Bytes + Arrival.Start, Arrival.Middle - Arrival.Start);
                }
            }

            if (Stream.GetSize() > kFrame)
            {
                Send(Session, Stream);
            }
        }

        for (const UInt32 Index : Session.Owned)
        {
            if (Ref<Body> Body = mBodies[Index]; Body.Cell)
            {
                Record(Stream, Body, false, Session.Stale || !(Sights[Body.Was] & kKnown), mManifest.GetOwnerMask());
            }
        }
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    void Publisher::Hide(ConstRef<Session> Session, ConstSpan<UInt8> Sights, Ref<Writer> Stream)
    {
        for (ConstRef<Slot> Entry : Session.Slots)
        {
            if (!Entry.Known)
            {
                continue;
            }

            for (const UInt32 Index : mPages[mCells[Entry.Cell].Page].Losses)
            {
                if (ConstRef<Body> Body = mBodies[Index]; !(Sights[Body.Cell] & kSeen))
                {
                    Head::Write(Stream, Kind::Gone, Body.Identifier);
                }
            }

            if (Entry.IsSeen())
            {
                continue;
            }

            for (UInt32 Index = mCells[Entry.Cell].First; Index; Index = mBodies[Index].Next)
            {
                if (ConstRef<Body> Body = mBodies[Index]; Body.Was == Entry.Cell && IsTold(Body))
                {
                    Head::Write(Stream, Kind::Gone, Body.Identifier);
                }
            }
        }
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    void Publisher::Tell(Ref<Session> Session, Ref<Writer> Stream, ConstSpan<Byte> Message)
    {
        if (Stream.GetSize() > kFrame)
        {
            Send(Session, Stream);
        }

        Head::Write(Stream, Kind::Note, ZyEnum::Cast(Note::Message));
        Stream.WriteUInt(Message.GetSize());
        Stream.Write(Message.GetData(), static_cast<UInt32>(Message.GetSize()));
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    void Publisher::Send(Ref<Session> Session, Ref<Writer> Stream)
    {
        if (Session.Past.IsOpen(Stream))
        {
            mNetwork.Send(Session.Link, ZyNetwork::Delivery::Reliable, Session.Past.Pack(Stream));
            Session.Past.Open(Stream);
        }
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    void Publisher::Finish()
    {
        for (UInt32 Index = 1; Index <= mUsed; ++Index)
        {
            Ref<Page> Page = mPages[Index];
            mCells[Page.Cell].Page = 0;

            Page.Wanted = false;
            Page.Bytes.Clear();
            Page.Arrivals.Clear();
            Page.Losses.Clear();
        }
        mUsed = 0;

        mSessions.ForEach([this](UInt64, Ref<Unique<Session>> Entry)
        {
            if (Exchange(Entry->Shifted, false))
            {
                Entry->Stale = false;
                Entry->Slots.RemoveFastSomeIf([this](Ref<Slot> Seen)
                {
                    Seen.Known = Seen.IsSeen();

                    if (!Seen.Known)
                    {
                        --mCells[Seen.Cell].Watchers;
                        Release(Seen.Cell);
                    }
                    return !Seen.Known;
                });
            }
        });

        for (const UInt32 Index : mTouched)
        {
            Ref<Body> Body = mBodies[Index];
            Release(Exchange(Body.Was, Body.Cell));

            if (Body.Dead)
            {
                mNames.Erase(Body.Identifier, Index);
                Body = Publisher::Body();
                mVacantBodies.Append(Index);
                continue;
            }

            Body.Touched = false;
            Body.Placed  = false;
            Body.Fresh   = false;
            Body.Dirty.Reset();
        }
        mTouched.Clear();

        mLetters.Clear();
        mMail.Clear();
    }
}