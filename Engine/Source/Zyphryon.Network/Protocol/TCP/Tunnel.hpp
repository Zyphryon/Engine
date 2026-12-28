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

#include "Zyphryon.Network/Channel.hpp"

// -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
// [   CODE   ]
// -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

namespace ZyNetwork::TCP
{
    /// \brief Represents an encrypted connection reached for over a stream, carrying a server's own protocol as bytes.
    class Tunnel final : public Channel
    {
    public:

        /// \brief Constructs a tunnel that will reach for a server.
        ///
        /// \param Link      The connection naming this tunnel.
        /// \param Address   The address it reaches for, whose host the server's certificate must be for.
        /// \param Listener  The handler told about it.
        /// \param Authority The PEM certificates of the only authorities trusted, or empty to trust the system's.
        Tunnel(
            Connection             Link,
            ConstRef<Address>      Address,
            ConstRetainer<Handler> Listener,
            ConstSpan<Byte>        Authority);

        /// \brief Destroys the tunnel, closing whatever socket it still holds.
        ~Tunnel() override;

        /// \see Channel::Verify(Connection)
        Bool Verify(Connection Link) const override;

        /// \see Channel::Open(Ref<Proactor>, ConstRef<Endpoint>)
        Bool Open(Ref<Proactor> Watcher, ConstRef<Endpoint> Address) override;

        /// \see Channel::Complete(Ref<Proactor>, Real64, ConstRef<Proactor::Event>, Ref<Mailbox>)
        void Complete(
            Ref<Proactor>             Watcher,
            Real64                    Time,
            ConstRef<Proactor::Event> Event,
            Ref<Mailbox>              Output) override;

        /// \see Channel::Tick(Ref<Proactor>, Real64, Ref<Mailbox>)
        void Tick(Ref<Proactor> Watcher, Real64 Time, Ref<Mailbox> Output) override;

        /// \see Channel::Send(Connection, Delivery, ConstSpan<Byte>)
        void Send(Connection Link, Delivery Delivery, ConstSpan<Byte> Message) override;

        /// \see Channel::Broadcast(Delivery, ConstSpan<Byte>)
        void Broadcast(Delivery Delivery, ConstSpan<Byte> Message) override;

        /// \see Channel::Retire(Ref<Proactor>, Connection, Reason, Ref<Mailbox>)
        void Retire(Ref<Proactor> Watcher, Connection Link, Reason Cause, Ref<Mailbox> Output) override;

        /// \see Channel::Close(Ref<Proactor>, Connection, Ref<Mailbox>)
        void Close(Ref<Proactor> Watcher, Connection Link, Ref<Mailbox> Output) override;

        /// \see Channel::Probe(Connection, Ref<Statistics>, Ref<Address>)
        void Probe(Connection Link, Ref<Statistics> Metrics, Ref<Address> Origin) const override;

    private:

        /// \brief Maximum time, in seconds, reaching the server and agreeing the encryption may take together.
        static constexpr Real64 kMaxHandshake = 10.0;

        /// \brief Posts the write that empties the outbound queue, if one is not out already.
        ///
        /// \param Watcher The proactor the write is posted to.
        void Drain(Ref<Proactor> Watcher);

        /// \brief Posts the read that fills the inbound buffer, if one is not out already.
        ///
        /// \param Watcher The proactor the read is posted to.
        void Fill(Ref<Proactor> Watcher);

        /// \brief Acts on the attempt that settled, beginning the encryption over the stream it opened.
        ///
        /// \param Watcher The proactor the first read and write are posted to.
        /// \param Output  Receives nothing yet, since the tunnel is open only once the encryption is agreed.
        void OnConnect(Ref<Proactor> Watcher, Ref<Mailbox> Output);

        /// \brief Acts on a read that finished, delivering what it decrypted and posting the next.
        ///
        /// \param Watcher The proactor the next read is posted to.
        /// \param Size    The number of bytes the read moved, which is never zero.
        /// \param Output  Receives the notice that the tunnel is open, and the bytes the server sent.
        void OnReceive(Ref<Proactor> Watcher, UInt32 Size, Ref<Mailbox> Output);

        /// \brief Acts on a write that finished, taking it off the transmit queue and posting the next.
        ///
        /// \param Watcher The proactor the next write is posted to.
        /// \param Size    The number of bytes the write moved.
        void OnSend(Ref<Proactor> Watcher, UInt32 Size);

    private:

        // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
        // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

        Socket         mSocket;
        TLS            mCipher;
        Sequence<Byte> mAuthority;
        Sequence<Byte> mInbound;
        Sequence<Byte> mPlain;
        Sequence<Byte> mPending;
        Sequence<Byte> mOutbound;
        Sequence<Byte> mTransmit;
        Statistics     mStats;
        Real64         mExpiry;
        Bool           mReached;
    };
}