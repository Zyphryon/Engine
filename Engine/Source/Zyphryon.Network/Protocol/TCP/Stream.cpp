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

#include "Stream.hpp"

// -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
// [   CODE   ]
// -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

namespace ZyNetwork::TCP
{
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    Stream::Stream(Connection Link, ConstRef<Address> Address, ConstRetainer<Handler> Listener)
        : Channel  { Link, Address, Listener },
          mExpiry  { 0.0 },
          mProbe   { 0.0 },
          mCompact { 0.0 },
          mTrim    { 0.0 }
    {
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    Stream::Stream(Connection Link, ConstRef<Address> Address, ConstRetainer<Handler> Listener, ConstRef<Socket> Socket)
        : Stream { Link, Address, Listener }
    {
        mSocket = Socket;
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    Stream::~Stream()
    {
        ZY_ASSERT(Channel::IsQuiet(), "A stream was destroyed while the platform still held an operation of its own");

        mSocket.Close();
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    Bool Stream::Verify(Connection Link) const
    {
        return mState == State::Live;
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    Bool Stream::Open(Ref<Proactor> Watcher, ConstRef<Endpoint> Address)
    {
        const Bool Ready = mSocket.Open(Transport::TCP, Address) && Watcher.Attach(mSocket);

        if (!Ready || !Watcher.Connect(mSocket, mLink, Address))
        {
            mSocket.Close();
            return false;
        }

        mState = State::Pending;

        Await(Operation::Connect);
        return true;
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    Bool Stream::Adopt(Ref<Proactor> Watcher)
    {
        if (!Watcher.Attach(mSocket))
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

    void Stream::Complete(Ref<Proactor> Watcher, Real64 Time, ConstRef<Proactor::Event> Event, Ref<Mailbox> Output)
    {
        Settle(Event.Kind);

        if (Event.Cause != Reason::None)
        {
            Retire(Watcher, mLink, Event.Cause, Output);
            return;
        }

        switch (Event.Kind)
        {
        case Operation::Connect:
            OnConnect(Watcher, Output);
            break;
        case Operation::Receive:
            if (Event.Size == 0)
            {
                Retire(Watcher, mLink, Reason::Closed, Output);
            }
            else if (mState == State::Live)
            {
                OnReceive(Watcher, Time, Event.Size, Output);
            }
            break;
        case Operation::Send:
            OnSend(Watcher, Event.Size);

            if (mState == State::Closing && !IsAwaiting(Operation::Send))
            {
                Retire(Watcher, mLink, Reason::Closed, Output);
            }
            break;
        default:
            break;
        }
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    void Stream::Tick(Ref<Proactor> Watcher, Real64 Time, Ref<Mailbox> Output)
    {
        if (mCause == Reason::Congested)
        {
            Retire(Watcher, mLink, mCause, Output);
            return;
        }

        // No read is out while the application is behind, so the peer's silence counts only from when it caught up.
        if (mState == State::Live && !IsAwaiting(Operation::Receive))
        {
            mExpiry = Time + mTimeout;

            if (!Output.IsFull())
            {
                OnReceive(Watcher, Time, 0, Output);
            }
        }

        if (const Real64 Budget = (mState == State::Pending) ? kMaxHandshake : mTimeout; Budget > 0.0)
        {
            if (mExpiry == 0.0)
            {
                mExpiry = Time + Budget;
                mProbe  = Time + Budget / 3.0;
            }
            else if (Time >= mExpiry)
            {
                Retire(Watcher, mLink, (mState == State::Pending) ? Reason::Unreachable : Reason::Timeout, Output);
                return;
            }
            else if (mState == State::Live && Time >= mProbe)
            {
                Enqueue(Tag::Ping, ConstSpan(reinterpret_cast<ConstPtr<Byte>>(AddressOf(Time)), sizeof(Time)));

                mProbe = Time + Budget / 3.0;
            }
        }

        // Given back only while nothing is out on it, since a write in flight is reading straight out of it.
        if (Time >= mTrim && !IsAwaiting(Operation::Send))
        {
            mTransmit.Compact();
            mOutbound.Compact();

            mTrim = Time + kMaxHoard;
        }

        Drain(Watcher);
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    void Stream::Send(Connection Link, Delivery Delivery, ConstSpan<Byte> Message)
    {
        if (mState == State::Pending || mState == State::Live)
        {
            Enqueue(Tag::Message, Message);
        }
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    void Stream::Broadcast(Delivery Delivery, ConstSpan<Byte> Message)
    {
        Send(mLink, Delivery, Message);
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    void Stream::Retire(Ref<Proactor> Watcher, Connection Link, Reason Cause, Ref<Mailbox> Output)
    {
        if (mState != State::Retired)
        {
            mState = State::Retired;
            mCause = Cause;

            Watcher.Cancel(mSocket);
        }
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    void Stream::Close(Ref<Proactor> Watcher, Connection Link, Ref<Mailbox> Output)
    {
        if (mState == State::Live && (!mTransmit.IsEmpty() || !mOutbound.IsEmpty()))
        {
            mState = State::Closing;

            Drain(Watcher);
        }
        else
        {
            Retire(Watcher, Link, Reason::Closed, Output);
        }
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    void Stream::Probe(Connection Link, Ref<Statistics> Metrics, Ref<Address> Origin) const
    {
        Metrics = mStats;
        Origin  = mAddress;
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    void Stream::Enqueue(Tag Kind, ConstSpan<Byte> Payload)
    {
        if (mTransmit.GetSize() + mOutbound.GetSize() > kMaxBacklog)
        {
            mCause = Reason::Congested;
            return;
        }

        mOutbound.Frame(static_cast<UInt32>(Payload.GetSize()) + 1);
        mOutbound.Append(ZyEnum::Cast(Kind));
        mOutbound.Append(Payload);

        mStats.Pending = mTransmit.GetSize() + mOutbound.GetSize();
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    void Stream::Drain(Ref<Proactor> Watcher)
    {
        if ((mState == State::Live || mState == State::Closing) && !IsAwaiting(Operation::Send))
        {
            if (mTransmit.IsEmpty() && !mOutbound.IsEmpty())
            {
                mTransmit.Swap(mOutbound);
            }

            if (!mTransmit.IsEmpty())
            {
                Await(Operation::Send, Watcher.Send(mSocket, mLink, mTransmit));
            }
        }
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    void Stream::Fill(Ref<Proactor> Watcher)
    {
        if (mState == State::Live && !IsAwaiting(Operation::Receive))
        {
            Await(Operation::Receive, Watcher.Receive(mSocket, mLink, mInbound.Stage(kMaxRead)));
        }
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    void Stream::OnConnect(Ref<Proactor> Watcher, Ref<Mailbox> Output)
    {
        mState  = State::Live;
        mExpiry = 0.0;

        Output.Connect(mLink, mAddress);

        Fill(Watcher);
        Drain(Watcher);
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    void Stream::OnReceive(Ref<Proactor> Watcher, Real64 Time, UInt32 Size, Ref<Mailbox> Output)
    {
        mInbound.Commit(Size);

        mStats.Received += Size;

        while (!Output.IsFull() && mInbound.IsWhole())
        {
            const ConstSpan<Byte> Frame = mInbound.Take();

            // Only a whole frame proves the peer alive, so one that trickles a frame byte by byte still times out.
            mExpiry = 0.0;

            if (Frame.IsEmpty())
            {
                LOG_E("Network: a peer sent a frame carrying not even the byte that says what it is");

                Retire(Watcher, mLink, Reason::Protocol, Output);
                return;
            }

            switch (static_cast<Tag>(Frame[0]))
            {
            case Tag::Message:
                Output.Message(mLink, Delivery::Reliable, ConstSpan(Frame.GetData() + 1, Frame.GetSize() - 1));
                break;
            case Tag::Ping:
                if (Frame.GetSize() != 1 + sizeof(Real64))
                {
                    Retire(Watcher, mLink, Reason::Protocol, Output);
                    return;
                }

                Enqueue(Tag::Pong, ConstSpan(Frame.GetData() + 1, Frame.GetSize() - 1));

                Drain(Watcher);
                break;
            case Tag::Pong:
                if (Frame.GetSize() == 1 + sizeof(Real64))
                {
                    Real64 Sent = 0.0;
                    Blit(reinterpret_cast<Ptr<Byte>>(AddressOf(Sent)), sizeof(Sent), Frame.GetData() + 1);

                    mStats.Latency = static_cast<Real32>(Max(0.0, Time - Sent) * 1000.0);
                }
                break;
            default:
                LOG_E("Network: a peer sent a frame of a kind this build cannot read");

                Retire(Watcher, mLink, Reason::Protocol, Output);
                return;
            }
        }

        if (mInbound.IsBroken())
        {
            LOG_E("Network: a peer announced a {0} byte message, beyond what is accepted", mInbound.Peek());

            Retire(Watcher, mLink, Reason::Protocol, Output);
            return;
        }

        // Given back between reads, since the platform holds a pointer into this queue while one is out on it.
        if (Time >= mCompact)
        {
            mInbound.Compact();

            mCompact = Time + kMaxHoard;
        }

        if (!Output.IsFull())
        {
            Fill(Watcher);

            // A socket cut while nothing was read from it refuses the read itself, which no event would report.
            if (!IsAwaiting(Operation::Receive))
            {
                Retire(Watcher, mLink, Reason::Closed, Output);
            }
        }
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    void Stream::OnSend(Ref<Proactor> Watcher, UInt32 Size)
    {
        mTransmit.Consume(Size);

        mStats.Sent   += Size;
        mStats.Pending = mTransmit.GetSize() + mOutbound.GetSize();

        Drain(Watcher);
    }
}