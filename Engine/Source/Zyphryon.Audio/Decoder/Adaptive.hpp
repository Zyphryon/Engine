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

#include "Zyphryon.Audio/Decoder.hpp"
#include "Zyphryon.Audio/Types.hpp"

// -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
// [   CODE   ]
// -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

namespace ZyAudio::Codec
{
    /// \brief Represents a decoder that expands the IMA ADPCM blocks of a baked sound into floating-point frames.
    class ZY_API Adaptive final : public Decoder
    {
    public:

        /// \brief The number of frames one ADPCM block carries for a single channel.
        static constexpr UInt32 kBlockFrames = 512;

        /// \brief The bytes one ADPCM block occupies for a single channel.
        static constexpr UInt32 kBlockStride = 4 + kBlockFrames / 2;

        /// \brief Holds the state one channel's decoder carries from each sample to the next.
        struct Channel final
        {
            /// The most recently reconstructed sample.
            SInt32 Predictor = 0;

            /// The index into the step table the next nibble is scaled by.
            SInt32 Step      = 0;
        };

    public:

        /// \brief Constructs a decoder over the blocks of a baked sound.
        ///
        /// \param Samples   The block runs to read from.
        /// \param Frequency The rate the blocks were baked at, in hertz.
        /// \param Stride    The number of channels per frame.
        /// \param Frames    The number of frames the blocks hold.
        Adaptive(ConstSpan<Byte> Samples, UInt32 Frequency, UInt16 Stride, UInt64 Frames);

        /// \see Decoder::Seek(UInt64)
        Bool Seek(UInt64 Frame) override;

        /// \see Decoder::Read(Span<Real32>)
        UInt64 Read(Span<Real32> Output) override;

        /// \see Decoder::Skip(UInt64)
        UInt64 Skip(UInt64 Frames) override;

    public:

        /// \brief Encodes one sample as four bits, updating the channel just as decoding them would.
        ///
        /// \param State The channel state to advance.
        /// \param Value The sample to quantize.
        /// \return The four bits that encode the sample.
        static UInt8 Compress(Ref<Channel> State, SInt16 Value);

    private:

        /// \brief The step index adjustment each nibble applies, as defined by IMA ADPCM.
        static constexpr Array<SInt32, 16> kStepIndex =
        {
            -1, -1, -1, -1, 2, 4, 6, 8, -1, -1, -1, -1, 2, 4, 6, 8
        };

        /// \brief The largest index the step table accepts.
        static constexpr SInt32            kStepLimit = 88;

        /// \brief The quantizer step each index selects, as defined by IMA ADPCM.
        static constexpr Array<SInt32, 89> kStepTable =
        {
            7,     8,     9,     10,    11,    12,    13,    14,    16,    17,
            19,    21,    23,    25,    28,    31,    34,    37,    41,    45,
            50,    55,    60,    66,    73,    80,    88,    97,    107,   118,
            130,   143,   157,   173,   190,   209,   230,   253,   279,   307,
            337,   371,   408,   449,   494,   544,   598,   658,   724,   796,
            876,   963,   1060,  1166,  1282,  1411,  1552,  1707,  1878,  2066,
            2272,  2499,  2749,  3024,  3327,  3660,  4026,  4428,  4871,  5358,
            5894,  6484,  7132,  7845,  8630,  9493,  10442, 11487, 12635, 13899,
            15289, 16818, 18500, 20350, 22385, 24623, 27086, 29794, 32767
        };

        /// \brief Restarts every channel from the preamble of the given block.
        ///
        /// \param Block The zero-based index of the block to restart from.
        void Prime(UInt64 Block);

        /// \brief Decodes a run of frames within one block, advancing every channel past it.
        ///
        /// \param Block  The zero-based index of the block the run lies in.
        /// \param First  The zero-based frame of the block the run starts at, which the channels must stand before.
        /// \param Count  The number of frames in the run, which must end within the block.
        /// \param Output Receives the interleaved samples of the run.
        void Unpack(UInt64 Block, UInt32 First, UInt32 Count, Ptr<Real32> Output);

        /// \brief Creates the signed change each nibble makes at each step, which is the reconstruction IMA specifies.
        ///
        /// \return The changes, sixteen for each step of \ref kStepTable.
        ZY_INLINE static constexpr Array<SInt32, 89 * 16> CreateStepDelta()
        {
            Array<SInt32, 89 * 16> Table;

            for (UInt32 Index = 0; Index < Table.GetSize(); ++Index)
            {
                const SInt32 Step  = kStepTable[Index >> 4];
                const SInt32 Delta = (Step >> 3)
                    + ((Index & 0x1) ? Step >> 2 : 0)
                    + ((Index & 0x2) ? Step >> 1 : 0)
                    + ((Index & 0x4) ? Step : 0);

                Table[Index] = (Index & 0x8) ? -Delta : Delta;
            }
            return Table;
        }

        /// \brief Reconstructs one sample from a single nibble, advancing the channel that produced it.
        ///
        /// \param State  The channel state to advance.
        /// \param Nibble The four bits to expand.
        /// \return The reconstructed sample.
        ZY_INLINE static SInt32 Expand(Ref<Channel> State, UInt8 Nibble)
        {
            static constexpr Array kStepDelta = CreateStepDelta();

            State.Predictor = Clamp<SInt32>(State.Predictor + kStepDelta[State.Step * 16 + Nibble], -32768, 32767);
            State.Step      = Clamp<SInt32>(State.Step + kStepIndex[Nibble], 0, kStepLimit);
            return State.Predictor;
        }

    private:

        // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
        // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

        ConstSpan<Byte>              mSamples;
        Bool                         mStale;
        Array<Channel, kMixerStride> mChannels;
    };
}