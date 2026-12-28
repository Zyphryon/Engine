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

#include "Tunnel.hpp"

// -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
// [   CODE   ]
// -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

namespace ZyNetwork::TCP
{
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    Tunnel::Tunnel(
        Connection             Link,
        ConstRef<Address>      Address,
        ConstRetainer<Handler> Listener,
        ConstSpan<Byte>        Authority)
        : Channel  { Link, Address, Listener },
          mExpiry  { 0.0 },
          mReached { false }
    {
        mAuthority.Append(Authority);
        mInbound.Resize(kMaxRead);
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    Tunnel::~Tunnel()
    {
        ZY_ASSERT(Channel::IsQuiet(), "A tunnel was destroyed while the platform still held an operation of its own");

        mSocket.Close();
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    Bool Tunnel::Verify(Connection Link) const
    {
        return mState == State::Live;
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    Bool Tunnel::Open(Ref<Proactor> Watcher, ConstRef<Endpoint> Address)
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

    void Tunnel::Complete(Ref<Proactor> Watcher, Real64 Time, ConstRef<Proactor::Event> Event, Ref<Mailbox> Output)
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
            else if (mState == State::Pending || mState == State::Live)
            {
                OnReceive(Watcher, Event.Size, Output);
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

    void Tunnel::Tick(Ref<Proactor> Watcher, Real64 Time, Ref<Mailbox> Output)
    {
        // A send that could not be queued or encrypted is found here, where there is a proactor to retire through.
        if (mCause != Reason::Closed)
        {
            Retire(Watcher, mLink, mCause, Output);
            return;
        }

        if (const Real64 Budget = (mState == State::Pending) ? kMaxHandshake : mTimeout; Budget > 0.0)
        {
            if (mExpiry == 0.0)
            {
                mExpiry = Time + Budget;
            }
            else if (Time >= mExpiry)
            {
                Retire(Watcher, mLink, (mState == State::Pending) ? Reason::Unreachable : Reason::Timeout, Output);
                return;
            }
        }

        Drain(Watcher);
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    void Tunnel::Send(Connection Link, Delivery Delivery, ConstSpan<Byte> Message)
    {
        if (mState != State::Pending && mState != State::Live)
        {
            return;
        }

        if (mPending.GetSize() + mOutbound.GetSize() + mTransmit.GetSize() > kMaxBacklog)
        {
            mCause = Reason::Congested;
        }
        else if (mState == State::Pending)
        {
            // Nothing can be encrypted before the keys are agreed, so what is sent meanwhile waits as it was written.
            mPending.Append(Message);
        }
        else if (!mCipher.Seal(Message, mOutbound))
        {
            mCause = Reason::Protocol;
        }

        mStats.Pending = static_cast<UInt32>(mPending.GetSize() + mOutbound.GetSize() + mTransmit.GetSize());
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    void Tunnel::Broadcast(Delivery Delivery, ConstSpan<Byte> Message)
    {
        Send(mLink, Delivery, Message);
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    void Tunnel::Retire(Ref<Proactor> Watcher, Connection Link, Reason Cause, Ref<Mailbox> Output)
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

    void Tunnel::Close(Ref<Proactor> Watcher, Connection Link, Ref<Mailbox> Output)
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

    void Tunnel::Probe(Connection Link, Ref<Statistics> Metrics, Ref<Address> Origin) const
    {
        Metrics = mStats;
        Origin  = mAddress;
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    void Tunnel::Drain(Ref<Proactor> Watcher)
    {
        if (mReached && mState != State::Retired && !IsAwaiting(Operation::Send))
        {
            if (mTransmit.IsEmpty() && !mOutbound.IsEmpty())
            {
                mTransmit = Move(mOutbound);
                mOutbound.Clear();
            }

            if (!mTransmit.IsEmpty())
            {
                Await(Operation::Send, Watcher.Send(mSocket, mLink, mTransmit));
            }
        }
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    void Tunnel::Fill(Ref<Proactor> Watcher)
    {
        if (mReached && (mState == State::Pending || mState == State::Live) && !IsAwaiting(Operation::Receive))
        {
            Await(Operation::Receive, Watcher.Receive(mSocket, mLink, mInbound));
        }
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    void Tunnel::OnConnect(Ref<Proactor> Watcher, Ref<Mailbox> Output)
    {
        mReached = true;

        // The server is always checked against the authorities, since a tunnel to an impostor protects nothing.
        if (!mCipher.Begin(mAddress.Host, true, mAuthority, mOutbound))
        {
            LOG_E("Network: the platform refused to begin an encrypted connection to '{0}'", mAddress.Host);

            Retire(Watcher, mLink, Reason::Protocol, Output);
            return;
        }

        Fill(Watcher);
        Drain(Watcher);
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    void Tunnel::OnReceive(Ref<Proactor> Watcher, UInt32 Size, Ref<Mailbox> Output)
    {
        mStats.Received += Size;
        mExpiry          = 0.0;

        mPlain.Clear();

        if (!mCipher.Feed(ConstSpan(mInbound.GetData(), Size), mPlain, mOutbound))
        {
            const Bool Closed = (mCipher.GetState() == TLS::State::Closed);

            if (!Closed)
            {
                LOG_E("Network: the encryption with '{0}' failed, or its certificate was refused", mAddress.Host);
            }

            Retire(Watcher, mLink, Closed ? Reason::Closed : Reason::Protocol, Output);
            return;
        }

        if (mState == State::Pending && mCipher.GetState() == TLS::State::Open)
        {
            mState = State::Live;

            Output.Connect(mLink, mAddress);

            // What was sent while the keys were being agreed goes out first, in the order it was handed over.
            if (!mPending.IsEmpty() && !mCipher.Seal(mPending, mOutbound))
            {
                Retire(Watcher, mLink, Reason::Protocol, Output);
                return;
            }
            mPending.Clear();
        }

        if (!mPlain.IsEmpty())
        {
            Output.Message(mLink, Delivery::Reliable, mPlain);
        }

        Fill(Watcher);
        Drain(Watcher);
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    void Tunnel::OnSend(Ref<Proactor> Watcher, UInt32 Size)
    {
        if (Size < mTransmit.GetSize())
        {
            mTransmit.Remove(0, Size);
        }
        else
        {
            mTransmit.Clear();
        }

        mStats.Sent   += Size;
        mStats.Pending = static_cast<UInt32>(mPending.GetSize() + mOutbound.GetSize() + mTransmit.GetSize());

        Drain(Watcher);
    }
}