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

#include "TLS.hpp"
#include "Zyphryon.Base/Lexical/String.hpp"
#include <openssl/err.h>
#include <openssl/pem.h>
#include <openssl/ssl.h>

// -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
// [   CODE   ]
// -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

inline namespace ZyBase
{
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    struct TLS::Backend final
    {
        /// The number of bytes moved between OpenSSL's buffers and a sequence at a time.
        static constexpr UInt32 kChunk = 4096;

        /// The OpenSSL context, which holds the protocol versions allowed and the authorities trusted.
        Ptr<SSL_CTX> Rules   = nullptr;

        /// The OpenSSL session, which owns both of its memory buffers.
        Ptr<SSL>     Session = nullptr;

        // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
        // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

        void Release()
        {
            SSL_free(Session);
            SSL_CTX_free(Rules);

            Session = nullptr;
            Rules   = nullptr;
        }

        // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
        // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

        Bool Trust(ConstSpan<Byte> Authority)
        {
            if (Authority.IsEmpty())
            {
                return SSL_CTX_set_default_verify_paths(Rules) == 1;
            }
            if (Authority.GetSize() > kMaximum<SInt32>)
            {
                return false;
            }

            const Ptr<BIO> Written = BIO_new_mem_buf(Authority.GetData(), static_cast<SInt32>(Authority.GetSize()));

            if (!Written)
            {
                return false;
            }

            const Ptr<X509_STORE> Trusted = SSL_CTX_get_cert_store(Rules);
            Bool                  Loaded  = false;

            while (const Ptr<X509> Certificate = PEM_read_bio_X509(Written, nullptr, nullptr, nullptr))
            {
                Loaded = X509_STORE_add_cert(Trusted, Certificate) == 1;
                X509_free(Certificate);

                if (!Loaded)
                {
                    break;
                }
            }
            BIO_free(Written);
            return Loaded;
        }

        // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
        // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

        void Drain(Ref<Sequence<Byte>> Output)
        {
            const Ptr<BIO> Leaving = SSL_get_wbio(Session);
            Ptr<Char>      Data    = nullptr;
            const SInt     Size    = BIO_get_mem_data(Leaving, AddressOf(Data));

            if (Size > 0)
            {
                Output.Append(ConstSpan(reinterpret_cast<ConstPtr<Byte>>(Data), static_cast<UInt>(Size)));
                BIO_reset(Leaving);
            }
        }

        // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
        // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

        State Handshake()
        {
            ERR_clear_error();
            const SInt32 Result = SSL_do_handshake(Session);

            if (Result == 1)
            {
                return State::Open;
            }

            const SInt32 Reason = SSL_get_error(Session, Result);
            return (Reason == SSL_ERROR_WANT_READ ? State::Handshaking : State::Failed);
        }
    };

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    Bool TLS::Begin(Text Host, Bool Verified, ConstSpan<Byte> Authority, Ref<Sequence<Byte>> Reply)
    {
        mBackend->Release();
        mState = State::Failed;

        if (Host.IsEmpty() || StrFind(Host, '\0') != -1)
        {
            return false;
        }

        mBackend->Rules = SSL_CTX_new(TLS_client_method());

        if (!mBackend->Rules || SSL_CTX_set_min_proto_version(mBackend->Rules, TLS1_2_VERSION) != 1)
        {
            return false;
        }
        if (Verified && !mBackend->Trust(Authority))
        {
            return false;
        }
        SSL_CTX_set_verify(mBackend->Rules, Verified ? SSL_VERIFY_PEER : SSL_VERIFY_NONE, nullptr);

        const Ptr<SSL> Session = SSL_new(mBackend->Rules);

        if (!Session)
        {
            return false;
        }
        mBackend->Session = Session;

        // The session owns each buffer as soon as it is attached.
        SSL_set0_rbio(Session, BIO_new(BIO_s_mem()));
        SSL_set0_wbio(Session, BIO_new(BIO_s_mem()));

        if (!SSL_get_rbio(Session) || !SSL_get_wbio(Session))
        {
            return false;
        }

        const Str Name(Host);

        if (SSL_set_tlsext_host_name(Session, Name.GetData()) != 1)
        {
            return false;
        }
        if (Verified && SSL_set1_host(Session, Name.GetData()) != 1)
        {
            return false;
        }

        SSL_set_connect_state(Session);
        mState = mBackend->Handshake();
        mBackend->Drain(Reply);

        return mState != State::Failed;
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    Bool TLS::Feed(ConstSpan<Byte> Wire, Ref<Sequence<Byte>> Plain, Ref<Sequence<Byte>> Reply)
    {
        if (mState != State::Handshaking && mState != State::Open)
        {
            return false;
        }

        if (!Wire.IsEmpty())
        {
            const Ptr<BIO> Arrived = SSL_get_rbio(mBackend->Session);
            UInt           Written = 0;
            const SInt32   Result  = BIO_write_ex(Arrived, Wire.GetData(), Wire.GetSize(), AddressOf(Written));

            if (!Result || Written != Wire.GetSize())
            {
                mState = State::Failed;
                return false;
            }
        }

        if (mState == State::Handshaking)
        {
            mState = mBackend->Handshake();
        }

        Byte Chunk[Backend::kChunk];

        while (mState == State::Open)
        {
            ERR_clear_error();
            const SInt32 Size = SSL_read(mBackend->Session, Chunk, Backend::kChunk);

            if (Size > 0)
            {
                Plain.Append(ConstSpan(Chunk, static_cast<UInt>(Size)));
                continue;
            }

            const SInt32 Reason = SSL_get_error(mBackend->Session, Size);

            if (Reason == SSL_ERROR_WANT_READ)
            {
                break;
            }
            mState = (Reason == SSL_ERROR_ZERO_RETURN ? State::Closed : State::Failed);
        }
        mBackend->Drain(Reply);

        return mState == State::Handshaking || mState == State::Open;
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    Bool TLS::Seal(ConstSpan<Byte> Plain, Ref<Sequence<Byte>> Wire)
    {
        if (mState != State::Open)
        {
            return false;
        }

        while (!Plain.IsEmpty())
        {
            const UInt Size = Min(Plain.GetSize(), Backend::kChunk);

            if (SSL_write(mBackend->Session, Plain.GetData(), static_cast<SInt32>(Size)) <= 0)
            {
                mState = State::Failed;
                return false;
            }
            Plain = Plain.Slice(Size);
        }
        mBackend->Drain(Wire);

        return true;
    }
}