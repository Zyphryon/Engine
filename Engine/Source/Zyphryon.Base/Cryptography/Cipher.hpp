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

#include "Zyphryon.Base/Container/Array.hpp"
#include "Zyphryon.Base/Cryptography/Signer.hpp"

// -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
// [   CODE   ]
// -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

inline namespace ZyBase
{
    /// \brief Represents a key that hides runs of bytes and shows them again, as the ChaCha20 stream cipher.
    class ZY_API Cipher final
    {
    public:

        /// \brief Constructs a cipher under a key.
        ///
        /// \param Key The key, which is stretched to the size the cipher takes.
        explicit Cipher(Signer Key);

        /// \brief Hides a run of bytes, or shows one already hidden under the same key and nonce.
        ///
        /// \param Nonce  The number set apart for this run, never one another run under the key was hidden with.
        /// \param Input  The bytes to read, up to 256 GiB.
        /// \param Output Receives as many bytes as were read, which may be the very ones read.
        void Apply(UInt64 Nonce, ConstSpan<Byte> Input, Ptr<Byte> Output) const;

    private:

        /// \brief The number of blocks worked through at a time.
        static constexpr UInt32 kLanes = 32;

        /// \brief The number of words a block takes.
        static constexpr UInt32 kWords = 16;

        /// \brief The bytes the blocks worked through at a time hide.
        static constexpr UInt32 kChunk = kLanes * kWords * sizeof(UInt32);

        /// \brief The same word of every block worked through at a time.
        using Lane = Array<UInt32, kLanes>;

        /// \brief Runs the ChaCha quarter round, which scrambles one column or diagonal of each block's 4x4 words.
        ///
        /// \param A The word from the first row, which starts as one of the fixed constants.
        /// \param B The word from the second row, which starts as part of the first half of the key.
        /// \param C The word from the third row, which starts as part of the second half of the key.
        /// \param D The word from the last row, which starts as part of the block number or of the nonce.
        static void Round(Ref<Lane> A, Ref<Lane> B, Ref<Lane> C, Ref<Lane> D);

        /// \brief Runs one add, xor and rotate step, four of which make a quarter round.
        ///
        /// \tparam Count The bits to rotate left by, which ChaCha sets to 16, 12, 8 and 7 in turn.
        /// \param  Sum   The word that `Term` is added to, wrapping at 32 bits.
        /// \param  Term  The word to add, which is left as it is.
        /// \param  Turn  The word to xor with the new `Sum` and then rotate.
        template<UInt32 Count>
        ZY_INLINE static void Mix(Ref<Lane> Sum, ConstRef<Lane> Term, Ref<Lane> Turn)
        {
            for (UInt32 Index = 0; Index < kLanes; ++Index)
            {
                Sum[Index] += Term[Index];
            }

            for (UInt32 Index = 0; Index < kLanes; ++Index)
            {
                const UInt32 Value = Turn[Index] ^ Sum[Index];
                Turn[Index] = (Value << Count) | (Value >> (32 - Count));
            }
        }

    private:

        // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
        // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

        Array<UInt32, 8> mKey;
    };
}