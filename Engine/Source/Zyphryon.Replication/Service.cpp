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

#include "Service.hpp"
#include "Publisher.hpp"
#include "Subscriber.hpp"

// -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
// [   CODE   ]
// -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

namespace ZyReplication
{
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    Service::Service(Ref<Host> Host)
        : Subsystem { Host }
    {
        Ref<ZyScene::Service> Scene = * GetHost().GetService<ZyScene::Service>();

        Scene.Declare<Replica>().Serializable().Local();
        Scene.Declare<Locus>().Serializable().Local();
        Scene.Declare<Owner>().Local();
        Scene.Declare<Possessed>().Local();
        Scene.Declare<Remote>().Local();
        Scene.Declare<Server>().Local();
        Scene.Declare<Client>().Local();
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    Service::~Service()
    {
        Close();
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    void Service::OnTick(Real64 Delta)
    {
        if (mPublisher)
        {
            mGate->Tick(Delta);
            mPublisher->Publish();
        }
        else if (mSubscriber && mSubscriber->Refresh())
        {
            Submit(Ask::Renew, ConstSpan<Byte>());
        }
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    void Service::OnTeardown()
    {
        Close();
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    Bool Service::Serve(
        ConstRef<ZyNetwork::Address> Address,
        ZyNetwork::Transport         Transport,
        ConstRetainer<Listener>      Listener)
    {
        return Open(Address, Transport, Listener, true, ConstSpan<Byte>());
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    Bool Service::Join(
        ConstRef<ZyNetwork::Address> Address,
        ZyNetwork::Transport         Transport,
        ConstRetainer<Listener>      Listener,
        ConstSpan<Byte>              Ticket)
    {
        ZY_ASSERT(Ticket.GetSize() <= kTicket, "The ticket is longer than the serving side takes");

        return Open(Address, Transport, Listener, false, Ticket);
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    void Service::Close()
    {
        if (mLink.IsValid())
        {
            if (ConstRetainer<ZyNetwork::Service> Network = GetHost().GetService<ZyNetwork::Service>())
            {
                Network->Close(mLink);
            }
            mLink = ZyNetwork::Connection();
        }

        if (mSubscriber)
        {
            // The game may close the session while it hears a message out of the middle of a frame.
            mSubscriber->Stop();
        }

        mPublisher  = Unique<Publisher>();
        mSubscriber = Retainer<Subscriber>();
        mGate       = Retainer<Gate>();
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    void Service::Watch(UInt64 Peer, ConstSpan<UInt64> Keys)
    {
        if (mPublisher)
        {
            mPublisher->Subscribe(Peer, Keys);
        }
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    void Service::Possess(UInt64 Peer, ZyScene::Entity Actor)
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

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    void Service::Expel(UInt64 Peer, Text Reason)
    {
        if (mPublisher)
        {
            mGate->Part(Peer, Reason);
        }
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    ConstPtr<ZyNetwork::Address> Service::GetAddress(UInt64 Peer) const
    {
        return mPublisher ? mGate->GetAddress(Peer) : nullptr;
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    void Service::Send(ConstSpan<Byte> Message)
    {
        if (mSubscriber)
        {
            Submit(Ask::Message, Message);
        }
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    void Service::Send(UInt64 Peer, ConstSpan<Byte> Message)
    {
        if (mPublisher)
        {
            mPublisher->Post(Peer, Message);
        }
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    void Service::Send(ZyScene::Entity Actor, Audience Audience, ConstSpan<Byte> Message)
    {
        if (mPublisher)
        {
            mPublisher->Post(Actor, Audience, Message);
        }
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    Bool Service::IsWatched(ZyScene::Entity Actor)
    {
        return mPublisher && mPublisher->IsWatched(Actor);
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    ZyScene::Entity Service::Find(UInt64 Identifier)
    {
        if (mPublisher)
        {
            return mPublisher->Find(Identifier);
        }
        return mSubscriber ? mSubscriber->Find(Identifier) : ZyScene::Entity();
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    ZyScene::Entity Service::Resolve(Ref<Link> Value)
    {
        return Value.Resolve([this](UInt64 Identifier)
        {
            return Find(Identifier);
        });
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    Service::Gate::Gate(Ref<Service> Owner, ConstRetainer<Listener> Listener, ConstSpan<Byte> Ticket)
        : mOwner    { Owner },
          mListener { Listener }
    {
        mTicket.Append(Ticket);
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    void Service::Gate::OnConnect(ZyNetwork::Connection Link, ConstRef<ZyNetwork::Address> Origin)
    {
        if (!IsOpen())
        {
            return;
        }

        // The endpoint of the serving side tells that it opened too, and is no peer.
        if (mOwner.mPublisher && Link.IsPeer())
        {
            mGuests.Assign(Link.GetValue(), Guest(Link, Origin));
        }
        else if (mOwner.mSubscriber)
        {
            Ref<ZyNetwork::Service> Network = * mOwner.GetHost().GetService<ZyNetwork::Service>();
            Network.Send(Link, ZyNetwork::Delivery::Reliable, mTicket);

            mListener->OnJoin(0);
        }
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    void Service::Gate::OnDisconnect(ZyNetwork::Connection Link, ZyNetwork::Reason Reason)
    {
        if (!IsOpen())
        {
            return;
        }

        if (mOwner.mSubscriber)
        {
            LOG_W("Replication: the serving side went away ({0})", ZyEnum::Cast(Reason));

            // What was received stays as it is until the game closes the session.
            mOwner.mLink = ZyNetwork::Connection();
            mListener->OnLeave(0, Str(mOwner.mSubscriber->GetReason()));
        }
        else if (Guest Gone; mGuests.Extract(Link.GetValue(), Gone) && Gone.Joined)
        {
            mOwner.mPublisher->Expel(Link);
            mListener->OnLeave(Link.GetValue(), Text::Empty());
        }
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    void Service::Gate::OnMessage(ZyNetwork::Connection Link, ZyNetwork::Delivery Delivery, ConstSpan<Byte> Message)
    {
        if (!IsOpen())
        {
            return;
        }

        if (mOwner.mPublisher)
        {
            Hear(Link.GetValue(), Message);
        }
        else if (const Retainer<Subscriber> Follower = mOwner.mSubscriber; !Follower->Receive(Message) && IsOpen())
        {
            mOwner.GetHost().GetService<ZyNetwork::Service>()->Close(Link);
        }
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    void Service::Gate::Tick(Real64 Delta)
    {
        mGuests.ForEach([this, Delta](UInt64 Peer, Ref<Guest> Entry)
        {
            Entry.Age += Delta;

            if (Entry.Age > kMaxKnock && !Entry.Joined)
            {
                Part(Peer, "Ticket");
            }
        });
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    void Service::Gate::Part(UInt64 Peer, Text Reason)
    {
        if (const Ptr<Guest> Entry = mGuests.Find(Peer); Entry && !Exchange(Entry->Parted, true))
        {
            // The network closes the connection once the reason went out ahead of it.
            mOwner.mPublisher->Expel(Entry->Link, Reason.Slice(0, Min<UInt>(Reason.GetSize(), kMaximum<UInt8>)));
            mOwner.GetHost().GetService<ZyNetwork::Service>()->Close(Entry->Link);
        }
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    ConstPtr<ZyNetwork::Address> Service::Gate::GetAddress(UInt64 Peer) const
    {
        const ConstPtr<Guest> Found = mGuests.Find(Peer);
        return Found ? AddressOf(Found->Origin) : nullptr;
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    Bool Service::Gate::IsOpen() const
    {
        return mOwner.mGate && AddressOf(* mOwner.mGate) == this;
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    void Service::Gate::Hear(UInt64 Peer, ConstSpan<Byte> Message)
    {
        const Ptr<Guest> Entry = mGuests.Find(Peer);

        if (!Entry || Entry->Parted)
        {
            return;
        }

        if (Entry->Joined)
        {
            Reader Input(Message);

            switch (Input.Read<Ask>())
            {
            case Ask::Message:
                mListener->OnMessage(Peer, ConstSpan<Byte>(Message.GetData() + 1, Message.GetSize() - 1));
                break;
            case Ask::Renew:
                mOwner.mPublisher->Renew(Peer);
                break;
            }
            return;
        }

        const Bool Welcome = Message.GetSize() <= kTicket && mListener->OnKnock(Peer, Message);

        // The game may have closed the session or let the peer go while it looked at the ticket.
        if (!IsOpen() || Entry->Parted)
        {
            return;
        }

        if (Welcome)
        {
            Entry->Joined = true;
            mOwner.mPublisher->Admit(Entry->Link);
            mListener->OnJoin(Peer);
        }
        else
        {
            Part(Peer, "Ticket");
        }
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    Bool Service::Open(
        ConstRef<ZyNetwork::Address> Address,
        ZyNetwork::Transport         Transport,
        ConstRetainer<Listener>      Listener,
        Bool                         Serving,
        ConstSpan<Byte>              Ticket)
    {
        ConstRetainer<ZyNetwork::Service> Network = GetHost().GetService<ZyNetwork::Service>();

        if (!Network || mPublisher || mSubscriber)
        {
            return false;
        }

        // Both sides order the table alike before anything is written with it.
        mManifest.Seal();

        Ref<ZyScene::Service> Scene = * GetHost().GetService<ZyScene::Service>();

        // A game that hears nothing still gets a listener, so nothing asks whether it has one.
        const Retainer<ZyReplication::Listener> Hearing
            = Listener ? Listener : Retainer<ZyReplication::Listener>::Create();

        if (Serving)
        {
            Ref<ZyJob::Service> Jobs = * GetHost().GetService<ZyJob::Service>();
            mPublisher = Unique<Publisher>::Create(Scene, Jobs, * Network, mManifest);
        }
        else
        {
            mSubscriber = Retainer<Subscriber>::Create(Scene, mManifest, Hearing);
        }

        mGate = Retainer<Gate>::Create(* this, Hearing, Ticket);
        mLink = Serving ? Network->Listen(Address, Transport, mGate) : Network->Connect(Address, Transport, mGate);

        if (!mLink.IsValid())
        {
            Close();
            return false;
        }
        return true;
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    void Service::Settle(Bool Loaded)
    {
        if (mPublisher)
        {
            mPublisher->Gather(Loaded);
        }
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    void Service::Submit(Ask Type, ConstSpan<Byte> Message)
    {
        mOutput.Clear();
        mOutput.Write(Type);
        mOutput.Write(Message.GetData(), static_cast<UInt32>(Message.GetSize()));

        GetHost().GetService<ZyNetwork::Service>()->Send(mLink, ZyNetwork::Delivery::Reliable, mOutput);
    }
}