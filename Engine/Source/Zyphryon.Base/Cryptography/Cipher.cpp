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

#include "Cipher.hpp"

// -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
// [   CODE   ]
// -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

inline namespace ZyBase
{
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    Cipher::Cipher(Signer Key)
    {
        for (UInt32 Index = 0; Index < mKey.GetSize(); Index += 2)
        {
            const UInt64 Half = Key.Sign(static_cast<UInt64>(Index));

            mKey[Index]     = static_cast<UInt32>(Half);
            mKey[Index + 1] = static_cast<UInt32>(Half >> 32);
        }
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    void Cipher::Apply(UInt64 Nonce, ConstSpan<Byte> Input, Ptr<Byte> Output) const
    {
        // The words every block opens with, then the key, the number of the block and the nonce.
        const Array<UInt32, kWords> Start =
        {
            0x61707865u, 0x3320646Eu, 0x79622D32u, 0x6B206574u,
            mKey[0],     mKey[1],     mKey[2],     mKey[3],
            mKey[4],     mKey[5],     mKey[6],     mKey[7],
            0u,          0u,          static_cast<UInt32>(Nonce), static_cast<UInt32>(Nonce >> 32),
        };

        Array<Lane, kWords> Opening;
        Array<Byte, kChunk> Stream;

        for (UInt32 Word = 0; Word < kWords; ++Word)
        {
            for (UInt32 Index = 0; Index < kLanes; ++Index)
            {
                Opening[Word][Index] = Start[Word] + (Word == 12 ? Index : 0);
            }
        }

        for (UInt Offset = 0; Offset < Input.GetSize(); Offset += kChunk)
        {
            Array<Lane, kWords> State = Opening;

            for (UInt32 Turn = 0; Turn < 10; ++Turn)
            {
                Round(State[0], State[4], State[8],  State[12]);
                Round(State[1], State[5], State[9],  State[13]);
                Round(State[2], State[6], State[10], State[14]);
                Round(State[3], State[7], State[11], State[15]);

                Round(State[0], State[5], State[10], State[15]);
                Round(State[1], State[6], State[11], State[12]);
                Round(State[2], State[7], State[8],  State[13]);
                Round(State[3], State[4], State[9],  State[14]);
            }

            for (UInt32 Word = 0; Word < kWords; ++Word)
            {
                for (UInt32 Index = 0; Index < kLanes; ++Index)
                {
                    const UInt32 Value = State[Word][Index] + Opening[Word][Index];
                    Blit(Stream.GetData() + (Index * kWords + Word) * sizeof(Value), sizeof(Value), AddressOf(Value));
                }
            }

            const UInt Count = Min(Input.GetSize() - Offset, static_cast<UInt>(kChunk));

            for (UInt Index = 0; Index < Count; ++Index)
            {
                Output[Offset + Index] = Input[Offset + Index] ^ Stream[Index];
            }

            for (UInt32 Index = 0; Index < kLanes; ++Index)
            {
                Opening[12][Index] += kLanes;
            }
        }
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    void Cipher::Round(Ref<Lane> A, Ref<Lane> B, Ref<Lane> C, Ref<Lane> D)
    {
        Mix<16>(A, B, D);
        Mix<12>(C, D, B);
        Mix<8>(A, B, D);
        Mix<7>(C, D, B);
    }
}