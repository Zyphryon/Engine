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

#include "Server.hpp"

// -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
// [   CODE   ]
// -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

namespace ZyNetwork::UDP
{
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    Server::Server(Connection Link, ConstRef<Address> Address, ConstRetainer<Handler> Listener)
        : Channel  { Link, Address, Listener },
          mClock   { 0.0 },
          mCursor  { 1 }
    {
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    Server::~Server()
    {
        ZY_ASSERT(IsQuiet(), "An endpoint was destroyed while the platform still held an operation of its own");

        mSocket.Close();
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    Bool Server::IsQuiet() const
    {
        return Channel::IsQuiet() && mFlights.IsEmpty();
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    Bool Server::Verify(Connection Link) const
    {
        return mState == State::Live && (Link == mLink || mPeers.IsAllocated(Link.GetPeer()));
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    Bool Server::Open(Ref<Proactor> Watcher, ConstRef<Endpoint> Address)
    {
        if (!mSocket.Open(Transport::UDP, Address) || !mSocket.Bind(Address) || !Watcher.Attach(mSocket))
        {
            mSocket.Close();
            return false;
        }

        mState = State::Live;

        Fill(Watcher);
        return IsAwaiting(Operation::Receive);
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    void Server::Complete(Ref<Proactor> Watcher, Real64 Time, ConstRef<Proactor::Event> Event, Ref<Mailbox> Output)
    {
        Settle(Event.Kind);

        switch (Event.Kind)
        {
        case Operation::Receive:
            if (Event.Cause == Reason::None)
            {
                OnReceive(Watcher, Time, Event.Origin, Event.Size, Output);
            }
            else
            {
                Retire(Watcher, mLink, Event.Cause, Output);
            }
            break;
        case Operation::Send:
            OnSend(Watcher, Time, Event);
            break;
        default:
            break;
        }
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    void Server::Tick(Ref<Proactor> Watcher, Real64 Time, Ref<Mailbox> Output)
    {
        mClock = Time;

        mSentry.Rotate(Time);

        mPeers.ForEachOrRemove([&](ConstRef<Peer> Entry)
        {
            return Lapse(Time, Entry, Output);
        });

        Drain(Watcher, Time);
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    void Server::Send(Connection Link, Delivery Delivery, ConstSpan<Byte> Message)
    {
        if (mState == State::Live)
        {
            if (const Ptr<Peer> Entry = mPeers.TryGet(Link.GetPeer()))
            {
                Entry->Session.Push(Delivery, Message);
            }
        }
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    void Server::Broadcast(Delivery Delivery, ConstSpan<Byte> Message)
    {
        if (mState == State::Live)
        {
            mPeers.ForEach([Delivery, Message](Ref<Peer> Entry)
            {
                Entry.Session.Push(Delivery, Message);
            });
        }
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    void Server::Retire(Ref<Proactor> Watcher, Connection Link, Reason Cause, Ref<Mailbox> Output)
    {
        if (!Link.IsPeer())
        {
            Fold(Watcher, Cause, Output);
        }
        else if (const Ptr<Peer> Entry = mPeers.TryGet(Link.GetPeer()))
        {
            Output.Disconnect(Entry->Link, Cause);

            Forget(* Entry);

            mPeers.Free(Link.GetPeer());
        }
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    void Server::Probe(Connection Link, Ref<Statistics> Metrics, Ref<Address> Origin) const
    {
        if (const ConstPtr<Peer> Entry = mPeers.TryGet(Link.GetPeer()))
        {
            Metrics = Entry->Session.GetStats();
            Origin  = Entry->Origin;
        }
        else
        {
            Metrics = Statistics();
            Origin  = mAddress;
        }
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    Connection::Peer Server::Locate(ConstRef<Endpoint> Origin) const
    {
        if (const ConstPtr<Connection::Peer> Found = mRegistry.Find(Digest(Origin.Hash())))
        {
            if (ConstRef<Peer> Entry = mPeers[* Found]; Entry.Remote == Origin)
            {
                return * Found;
            }

            LOG_W("Network: two peers hashed alike, so the later one was turned away");
        }
        return Connection::Peer();
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    Connection::Peer Server::Admit(ConstRef<Endpoint> Origin, UInt64 Cookie, Ref<Mailbox> Output)
    {
        if (mPeers.IsFull())
        {
            return Connection::Peer();
        }

        // The slot is the connection's peer half as it stands, and comes constructed fresh past its last tenant.
        const Connection::Peer Slot = mPeers.Allocate();
        mRegistry.Assign(Digest(Origin.Hash()), Slot);

        Ref<Peer> Entry = mPeers[Slot];
        Entry.Link      = mLink.Derive(Slot);
        Entry.Remote    = Origin;
        Entry.Freshness = mClock;
        Entry.Cookie    = Cookie;
        Origin.Describe(Entry.Origin);

        Output.Connect(Entry.Link, Entry.Origin);
        return Slot;
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    void Server::Question(Ref<Proactor> Watcher, ConstRef<Endpoint> Origin)
    {
        if (mState != State::Live || mFlights.IsFull())
        {
            return;
        }

        const auto  Index = mFlights.Allocate();
        Ref<Flight> Carry = mFlights[Index];

        Carry.Peer = Connection::Peer();
        Carry.Data.Resize(kChallenge);

        mSentry.Inscribe(Origin, Span(Carry.Data.GetData(), kChallenge));

        const Connection Link = mLink.Derive(Index.Rebind<kMaxPeers>());

        if (!Watcher.Send(mSocket, Link, ConstSpan(Carry.Data.GetData(), kChallenge), Origin))
        {
            mFlights.Free(Index);
        }
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    void Server::Absorb(Ref<Proactor> Watcher, Real64 Time, Connection::Peer Slot, UInt32 Size, Ref<Mailbox> Output)
    {
        Ref<Peer>        Entry = mPeers[Slot];
        const Connection Link  = Entry.Link;

        UInt64 Cookie = 0;
        Blit(AddressOf(Cookie), sizeof(Cookie), mInbound.GetData() + kEnvelope);

        // A packet without the peer's proof came from someone else forging its address, and is dropped unread.
        if (Cookie != Entry.Cookie)
        {
            return;
        }

        Entry.Freshness = mClock;

        Entry.Session.Parse(
            Time,
            ConstSpan(mInbound.GetData() + kChallenge, Size - kChallenge),
            [&](Delivery Mode, ConstSpan<Byte> Message)
            {
                Output.Message(Link, Mode, Message);
            });

        if (Entry.Session.IsBroken())
        {
            LOG_W("Network: a peer sent a packet this build cannot read and was let go of");

            Retire(Watcher, Link, Reason::Protocol, Output);
        }
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    void Server::Forget(ConstRef<Peer> Entry)
    {
        mRegistry.Erase(Digest(Entry.Remote.Hash()));
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    Bool Server::Lapse(Real64 Time, ConstRef<Peer> Entry, Ref<Mailbox> Output)
    {
        if (mTimeout > 0.0 && Time - Entry.Freshness > mTimeout)
        {
            Output.Disconnect(Entry.Link, Reason::Timeout);

            Forget(Entry);
            return true;
        }
        return false;
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    void Server::Drain(Ref<Proactor> Watcher, Real64 Time)
    {
        const UInt Top = mPeers.GetTop();

        if (mState != State::Live || Top == 0)
        {
            return;
        }

        // Resumed after the last peer served, and the start is held fixed so every round visits each peer once.
        const UInt Start = mCursor;
        mCursor = (Start + 1) % Top;

        while (!mFlights.IsFull())
        {
            UInt32 Sent = 0;

            for (UInt Step = 0; Step < Top && !mFlights.IsFull(); ++Step)
            {
                const UInt             Position = (Start + Step) % Top;
                const Connection::Peer Slot     = mPeers.GetKey(static_cast<Connection::Peer::Slot>(1 + Position));

                if (const Ptr<Peer> Entry = mPeers.TryGet(Slot); Entry && Push(Watcher, Time, Slot, * Entry))
                {
                    mCursor = 1 + Position;

                    ++Sent;
                }
            }

            if (Sent == 0)
            {
                break;
            }
        }
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    Bool Server::Push(Ref<Proactor> Watcher, Real64 Time, Connection::Peer Slot, Ref<Peer> Entry)
    {
        if (mState != State::Live || mFlights.IsFull())
        {
            return false;
        }

        const auto  Index = mFlights.Allocate();
        Ref<Flight> Carry = mFlights[Index];

        const Ptr<Byte> Data = Carry.Data.GetData();
        const UInt32    Size = Entry.Session.Build(Time, Span(Data + kEnvelope, Carry.Data.GetCapacity() - kEnvelope));

        if (Size == 0)
        {
            mFlights.Free(Index);
            return false;
        }

        Data[0]    = ZyEnum::Cast(Envelope::Data);
        Carry.Peer = Slot;

        // Posted under the flight rather than the peer, since the completion has to name the flight to free it.
        const Connection Link = mLink.Derive(Index.Rebind<kMaxPeers>());

        if (!Watcher.Send(mSocket, Link, ConstSpan(Data, kEnvelope + Size), Entry.Remote))
        {
            mFlights.Free(Index);
            return false;
        }
        return true;
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    void Server::Fill(Ref<Proactor> Watcher)
    {
        if (mState == State::Live && !IsAwaiting(Operation::Receive))
        {
            Await(Operation::Receive, Watcher.ReceiveFrom(mSocket, mLink, mInbound));
        }
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    void Server::Fold(Ref<Proactor> Watcher, Reason Cause, Ref<Mailbox> Output)
    {
        if (mState != State::Retired)
        {
            mState = State::Retired;
            mCause = Cause;

            Watcher.Cancel(mSocket);

            mPeers.ForEach([&](ConstRef<Peer> Entry)
            {
                Output.Disconnect(Entry.Link, Cause);
            });

            mPeers.Clear();
            mRegistry.Clear();
        }
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    void Server::OnReceive(
        Ref<Proactor>      Watcher,
        Real64             Time,
        ConstRef<Endpoint> Origin,
        UInt32             Size,
        Ref<Mailbox>       Output)
    {
        if (Size >= kEnvelope)
        {
            const Envelope Kind  = static_cast<Envelope>(mInbound[0]);
            const Bool     Whole = (Size >= kChallenge);

            if (const Connection::Peer Slot = Locate(Origin))
            {
                if (Kind == Envelope::Data && Whole)
                {
                    Absorb(Watcher, Time, Slot, Size, Output);
                }
            }
            else if (Kind == Envelope::Answer)
            {
                if (mSentry.Approve(Origin, ConstSpan(mInbound.GetData(), Size)))
                {
                    UInt64 Cookie = 0;
                    Blit(AddressOf(Cookie), sizeof(Cookie), mInbound.GetData() + kEnvelope);

                    Admit(Origin, Cookie, Output);
                }
            }
            else if (Kind == Envelope::Data && Whole)
            {
                Question(Watcher, Origin);
            }
        }

        Fill(Watcher);
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    void Server::OnSend(Ref<Proactor> Watcher, Real64 Time, ConstRef<Proactor::Event> Event)
    {
        const auto Index = Event.Link.GetPeer().Rebind<kMaxFlight>();

        // The key's epoch keeps a late completion from retiring whichever send took the flight's slot since.
        const Ptr<Flight> Carry = mFlights.TryGet(Index);

        if (Carry == nullptr)
        {
            return;
        }

        const Connection::Peer Slot = Carry->Peer;

        mFlights.Free(Index);

        if (const Ptr<Peer> Entry = mPeers.TryGet(Slot))
        {
            Push(Watcher, Time, Slot, * Entry);
        }
    }
}