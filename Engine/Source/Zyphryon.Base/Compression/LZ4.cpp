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

#include "LZ4.hpp"
#include "Zyphryon.Base/Container/Array.hpp"
#include "Zyphryon.Base/Scalar.hpp"
#include "Zyphryon.Base/Utility.hpp"

// -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
// [   CODE   ]
// -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

inline namespace ZyBase
{
    namespace
    {
        /// The stride used by the wild-copy fast paths, in bytes.
        constexpr UInt32 kLZ4WildStride      = 32;

        /// The smallest match the format can encode, below which runs stay as literals.
        constexpr UInt32 kLZ4MinMatch        = 4;

        /// The number of trailing bytes always emitted as literals (format requirement).
        constexpr UInt32 kLZ4LastLiterals    = 5;

        /// The distance from the end inside which no match may start, so a trailing literal run always remains.
        constexpr UInt32 kLZ4MatchFindMargin = 12;

        /// The largest back-reference distance a two-byte offset can encode.
        constexpr UInt32 kLZ4MaxOffset       = 0xFFFF;

        /// The base-two size of the match-finder hash table, in entries.
        constexpr UInt32 kLZ4HashLog         = 12;

        /// The number of buckets the fast hash table holds.
        constexpr UInt32 kLZ4HashSize        = 1u << kLZ4HashLog;

        /// The skip exponent that sets how fast the match finder strides over incompressible input.
        constexpr UInt32 kLZ4SkipTrigger     = 6;

        /// The base-two size of the high-compression match-finder hash table, in entries.
        constexpr UInt32 kLZ4HighHashLog     = 15;

        /// The number of buckets the high-compression hash table holds.
        constexpr UInt32 kLZ4HighHashSize    = 1u << kLZ4HighHashLog;

        /// The chain spans the whole window a two-byte offset can reach, so no reachable match falls out of it.
        constexpr UInt32 kLZ4HighChainSize   = kLZ4MaxOffset + 1;

        /// The mask wrapping a position onto its slot in the chain.
        constexpr UInt32 kLZ4HighChainMask   = kLZ4MaxOffset;

        /// \brief Represents the hash-chain match finder of the high-compression path.
        struct LZ4HighFinder final
        {
            /// The first byte of the input, which every stored position is relative to.
            ConstPtr<Byte> Origin;

            /// The most recent position per hash, biased by one so zero reads as empty.
            Ptr<UInt32>    Table;

            /// The previous position sharing each position's hash, under the same bias.
            Ptr<UInt32>    Chain;

            /// The next position still to be filed into the table and chain.
            UInt32         Cursor;

            /// The number of links of one chain walked before settling for the best match so far.
            UInt32         Attempts;
        };
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    ZY_INLINE static void LZ4CopyWild(Ptr<Byte> Destination, ConstPtr<Byte> Source, UInt32 Count)
    {
        Ptr<Byte>       Cursor = Destination;
        const Ptr<Byte> Finish = Destination + Count;

        do
        {
            // Two blocks a turn cover nearly every run and match, which leaves the loop nothing to guess.
            Blit(Cursor,      16, Source);
            Blit(Cursor + 16, 16, Source + 16);
            Cursor += kLZ4WildStride;
            Source += kLZ4WildStride;
        }
        while (Cursor < Finish);
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    ZY_INLINE static UInt64 LZ4Read64(ConstPtr<Byte> Pointer)
    {
        UInt64 Value;
        Blit(AddressOf(Value), sizeof(Value), Pointer);
        return Value;
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    ZY_INLINE static void LZ4CopyPattern(Ptr<Byte> Destination, ConstPtr<Byte> Match, UInt32 Length, UInt32 Offset)
    {
        Ptr<Byte>       Cursor = Destination;
        const Ptr<Byte> Finish = Destination + Length;

        if (Offset >= sizeof(UInt64))
        {
            // The two words covering the pattern are held, so no turn waits on the bytes the last one wrote.
            const UInt64 Head = LZ4Read64(Match);
            const UInt64 Tail = LZ4Read64(Match + Offset - sizeof(UInt64));

            do
            {
                Blit(Cursor, sizeof(Head), AddressOf(Head));
                Blit(Cursor + Offset - sizeof(Tail), sizeof(Tail), AddressOf(Tail));
                Cursor += Offset;
            }
            while (Cursor < Finish);
        }
        else
        {
            // The pattern is doubled until it fills a word, which then advances by a whole number of patterns.
            UInt64 Word = LZ4Read64(Match) & ((UInt64(1) << (Offset * 8)) - 1);

            for (UInt32 Bits = Offset * 8; Bits < 64; Bits *= 2)
            {
                Word |= Word << Bits;
            }

            // The largest multiple of each offset that a word holds.
            static constexpr Array kStrides = Array(0u, 8u, 8u, 6u, 8u, 5u, 6u, 7u);

            const UInt32 Stride = kStrides[Offset];

            do
            {
                Blit(Cursor, sizeof(Word), AddressOf(Word));
                Cursor += Stride;
            }
            while (Cursor < Finish);
        }
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    ZY_INLINE static void LZ4CopyOverlap(Ptr<Byte> Destination, ConstPtr<Byte> Match, UInt32 Length, UInt32 Offset)
    {
        if (Offset == 1)
        {
            Fill(Destination, Length, * Match);
            return;
        }

        Ptr<Byte>       Cursor = Destination;
        const Ptr<Byte> Finish = Destination + Length;

        do
        {
            const UInt32 Available = static_cast<UInt32>(Cursor - Match);
            const UInt32 Chunk     = Min(Available, static_cast<UInt32>(Finish - Cursor));

            Blit(Cursor, Chunk, Match);
            Cursor += Chunk;
        }
        while (Cursor < Finish);
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    ZY_INLINE static UInt32 LZ4Read32(ConstPtr<Byte> Pointer)
    {
        UInt32 Value;
        Blit(AddressOf(Value), sizeof(Value), Pointer);
        return Value;
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    ZY_INLINE static ConstPtr<Byte> LZ4Extend(ConstPtr<Byte> Cursor, ConstPtr<Byte> Reference, ConstPtr<Byte> Limit)
    {
        // Eight bytes are compared at a time, and the lowest set bit of their difference names the first that differs.
        while (Cursor + sizeof(UInt64) <= Limit)
        {
            const UInt64 Difference = LZ4Read64(Cursor) ^ LZ4Read64(Reference);

            if (Difference != 0)
            {
                return Cursor + (CountTrailingZeros(Difference) >> 3);
            }
            Cursor    += sizeof(UInt64);
            Reference += sizeof(UInt64);
        }

        while (Cursor < Limit && * Cursor == * Reference)
        {
            ++Cursor;
            ++Reference;
        }
        return Cursor;
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    ZY_INLINE static UInt32 LZ4Hash(ConstPtr<Byte> Pointer, UInt32 Shift)
    {
        return (LZ4Read32(Pointer) * 2654435761u) >> Shift;
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    ZY_INLINE static void LZ4WriteLength(Ref<Ptr<Byte>> Output, UInt32 Remainder)
    {
        while (Remainder >= 255)
        {
            (* Output++) = 255;
            Remainder -= 255;
        }
        (* Output++) = static_cast<Byte>(Remainder);
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    ZY_INLINE static Ptr<Byte> LZ4WriteLiterals(
        Ref<Ptr<Byte>> Output,
        ConstPtr<Byte> Anchor,
        UInt32         Literals,
        ConstPtr<Byte> WildEnd)
    {
        const Ptr<Byte> Token = Output++;

        if (Literals >= 15)
        {
            LZ4WriteLength(Output, Literals - 15);
            (* Token) = 0xF0;
        }
        else
        {
            (* Token) = static_cast<Byte>(Literals << 4);
        }

        // The bound leaves the output room past every run but the last, so only the end of the input can be too near.
        if (Anchor + Literals < WildEnd)
        {
            LZ4CopyWild(Output, Anchor, Literals);
        }
        else
        {
            Blit(Output, Literals, Anchor);
        }
        Output += Literals;

        return Token;
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    ZY_INLINE static void LZ4WriteMatch(Ref<Ptr<Byte>> Output, Ptr<Byte> Token, UInt32 Offset, UInt32 Excess)
    {
        (* Output++) = static_cast<Byte>(Offset & 0xFF);
        (* Output++) = static_cast<Byte>(Offset >> 8);

        if (Excess >= 15)
        {
            LZ4WriteLength(Output, Excess - 15);
            (* Token) |= 0x0F;
        }
        else
        {
            (* Token) |= static_cast<Byte>(Excess);
        }
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    static void LZ4HighUpdate(Ref<LZ4HighFinder> Finder, UInt32 Position)
    {
        while (Finder.Cursor < Position)
        {
            const UInt32 Hash = LZ4Hash(Finder.Origin + Finder.Cursor, 32 - kLZ4HighHashLog);

            Finder.Chain[Finder.Cursor & kLZ4HighChainMask] = Finder.Table[Hash];
            Finder.Table[Hash]                              = Finder.Cursor + 1;

            ++Finder.Cursor;
        }
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    static UInt32 LZ4HighFind(Ref<LZ4HighFinder> Finder, UInt32 Position, ConstPtr<Byte> MatchLimit, Ref<UInt32> Output)
    {
        LZ4HighUpdate(Finder, Position);

        const ConstPtr<Byte> Input     = Finder.Origin + Position;
        UInt32               Best      = kLZ4MinMatch - 1;
        UInt32               Attempts  = Finder.Attempts;
        UInt32               Candidate = Finder.Table[LZ4Hash(Input, 32 - kLZ4HighHashLog)];

        while (Candidate != 0 && Attempts-- > 0)
        {
            const UInt32 Match = Candidate - 1;

            // Chain slots recycle every 64 KiB, so a link that fails to step backward is stale and would loop.
            if (Match >= Position || Position - Match > kLZ4MaxOffset)
            {
                break;
            }

            const ConstPtr<Byte> Reference = Finder.Origin + Match;
            const UInt32         Tail      = Best + 1 - kLZ4MinMatch;

            // A longer match agrees on the four bytes that end just past the best one.
            if (LZ4Read32(Reference + Tail) == LZ4Read32(Input + Tail))
            {
                const UInt32 Length = static_cast<UInt32>(LZ4Extend(Input, Reference, MatchLimit) - Input);

                if (Length > Best)
                {
                    Best   = Length;
                    Output = Match;
                }
            }

            const UInt32 Next = Finder.Chain[Match & kLZ4HighChainMask];

            if (Next >= Candidate)
            {
                break;
            }
            Candidate = Next;
        }
        return Best;
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    template<typename Callable>
    ZY_INLINE static UInt32 LZ4EncodeFast(
        ConstSpan<Byte>  Stream,
        UInt32           Start,
        Ptr<Byte>        Destination,
        AnyRef<Callable> Find)
    {
        const ConstPtr<Byte> Origin   = Stream.GetData();
        const UInt32         Length   = static_cast<UInt32>(Stream.GetSize());
        const ConstPtr<Byte> InputEnd = Origin + Length;

        Ptr<Byte>            Output   = Destination;
        ConstPtr<Byte>       Anchor   = Origin + Start;

        // Inputs too small to hold a match are emitted verbatim as a single literal run.
        if (Length - Start >= kLZ4MatchFindMargin + 1)
        {
            const ConstPtr<Byte> MatchFindLimit = InputEnd - kLZ4MatchFindMargin;
            const ConstPtr<Byte> MatchLimit     = InputEnd - kLZ4LastLiterals;
            const ConstPtr<Byte> WildEnd        = Length >= kLZ4WildStride ? InputEnd - kLZ4WildStride : Origin;

            // An empty table names the first byte of the stream, so that one is never looked for itself.
            ConstPtr<Byte> Input  = Origin + Max(Start, 1u);
            UInt32         Search = 1 << kLZ4SkipTrigger;

            while (Input <= MatchFindLimit)
            {
                ConstPtr<Byte> Match = Find(Input);

                // Skip ahead faster the longer we go without a match.
                if (static_cast<UInt32>(Input - Match) > kLZ4MaxOffset || LZ4Read32(Match) != LZ4Read32(Input))
                {
                    Input += Search++ >> kLZ4SkipTrigger;
                    continue;
                }

                // Extend the match backward over identical bytes preceding both cursors.
                while (Input > Anchor && Match > Origin && Input[-1] == Match[-1])
                {
                    --Input;
                    --Match;
                }

                const Ptr<Byte> Token = LZ4WriteLiterals(Output, Anchor, static_cast<UInt32>(Input - Anchor), WildEnd);

                // Count the match length past the guaranteed minimum, then fold it into the token.
                const ConstPtr<Byte> Cursor = LZ4Extend(Input + kLZ4MinMatch, Match + kLZ4MinMatch, MatchLimit);

                LZ4WriteMatch(
                    Output,
                    Token,
                    static_cast<UInt32>(Input - Match),
                    static_cast<UInt32>(Cursor - Input) - kLZ4MinMatch);

                Anchor = Cursor;
                Input  = Cursor;
                Search = 1 << kLZ4SkipTrigger;
            }
        }

        // Emit the trailing literal run, where the decoder stops without reading a match.
        LZ4WriteLiterals(Output, Anchor, static_cast<UInt32>(InputEnd - Anchor), Origin);

        return static_cast<UInt32>(Output - Destination);
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    UInt32 LZ4Encode(ConstSpan<Byte> Source, Ptr<Byte> Destination, UInt32 Capacity)
    {
        ZY_ASSERT(Capacity >= LZ4Bound(Source.GetSize()), "LZ4Encode requires Capacity >= LZ4Bound(Source size)");

        // A short input reaches few buckets, so the table is cut to its size and cleared only that far.
        const UInt32 Log = Min(CountDigitsBinary(Max(static_cast<UInt32>(Source.GetSize()), 1u)), kLZ4HashLog);

        UInt32 Table[kLZ4HashSize];
        Zero(Table, 1u << Log);

        const ConstPtr<Byte> Origin = Source.GetData();

        return LZ4EncodeFast(Source, 0, Destination, [&Table, Origin, Log](ConstPtr<Byte> Input)
        {
            const UInt32         Hash  = LZ4Hash(Input, 32 - Log);
            const ConstPtr<Byte> Match = Origin + Table[Hash];

            Table[Hash] = static_cast<UInt32>(Input - Origin);
            return Match;
        });
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    UInt32 LZ4Encode(
        Ref<LZ4Index>   Index,
        ConstSpan<Byte> Stream,
        UInt32          Start,
        Ptr<Byte>       Destination,
        UInt32          Capacity)
    {
        ZY_ASSERT(Capacity >= LZ4Bound(Stream.GetSize() - Start), "LZ4Encode requires room for the worst case");

        static constexpr UInt32 kLog = CountDigitsBinary(LZ4Index().Places.GetSize()) - 1;

        const ConstPtr<Byte> Origin  = Stream.GetData();
        const UInt32         Dropped = Index.Dropped;

        return LZ4EncodeFast(Stream, Start, Destination, [&Index, Origin, Dropped](ConstPtr<Byte> Input)
        {
            const UInt32 Hash  = LZ4Hash(Input, 32 - kLog - 16);
            const UInt32 Place = static_cast<UInt32>(Input - Origin);
            const UInt32 Entry = (Hash << 16) | ((Dropped + Place) & 0xFFFF);
            const UInt32 Known = Exchange(Index.Places[Hash >> 16], Entry);

            // A place met under another tag, or dropped from the stream since, is told too far back to be taken.
            const UInt32 Offset = (Entry - Known) & 0xFFFF;
            const Bool   Likely = (Entry ^ Known) >> 16 == 0 && Offset > 0 && Offset <= Place;
            return Input - (Likely ? Offset : kLZ4MaxOffset + 1);
        });
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    UInt32 LZ4Encode(ConstSpan<Byte> Source, Ptr<Byte> Destination, UInt32 Capacity, UInt32 Level)
    {
        ZY_ASSERT(Capacity >= LZ4Bound(Source.GetSize()), "LZ4Encode requires Capacity >= LZ4Bound(Source size)");

        const ConstPtr<Byte> Origin   = Source.GetData();
        const UInt32         Length   = static_cast<UInt32>(Source.GetSize());
        const ConstPtr<Byte> InputEnd = Origin + Length;

        Ptr<Byte>            Output   = Destination;
        ConstPtr<Byte>       Anchor   = Origin;

        // Inputs too small to hold a match are emitted verbatim as a single literal run.
        if (Length >= kLZ4MatchFindMargin + 1)
        {
            const ConstPtr<Byte> MatchFindLimit = InputEnd - kLZ4MatchFindMargin;
            const ConstPtr<Byte> MatchLimit     = InputEnd - kLZ4LastLiterals;
            const ConstPtr<Byte> WildEnd        = Length >= kLZ4WildStride ? InputEnd - kLZ4WildStride : Origin;

            // Table and chain together run to 384 KiB, far past what belongs on a stack.
            const Ptr<UInt32> Scratch = Allocate<UInt32>(kLZ4HighHashSize + kLZ4HighChainSize);
            Zero(Scratch, kLZ4HighHashSize + kLZ4HighChainSize);

            LZ4HighFinder Finder;
            Finder.Origin   = Origin;
            Finder.Table    = Scratch;
            Finder.Chain    = Scratch + kLZ4HighHashSize;
            Finder.Cursor   = 0;
            Finder.Attempts = 1u << (Clamp(Level, kLZ4LevelMin, kLZ4LevelMax) - 1);

            UInt32 Position = 0;

            while (Origin + Position <= MatchFindLimit)
            {
                UInt32 Match = 0;
                UInt32 Found = LZ4HighFind(Finder, Position, MatchLimit, Match);

                if (Found < kLZ4MinMatch)
                {
                    ++Position;
                    continue;
                }

                while (Origin + Position + 1 <= MatchFindLimit)
                {
                    UInt32       Later = 0;
                    const UInt32 Extra = LZ4HighFind(Finder, Position + 1, MatchLimit, Later);

                    if (Extra <= Found)
                    {
                        break;
                    }

                    ++Position;
                    Found = Extra;
                    Match = Later;
                }

                const UInt32 Floor = static_cast<UInt32>(Anchor - Origin);

                while (Position > Floor && Match > 0 && Origin[Position - 1] == Origin[Match - 1])
                {
                    --Position;
                    --Match;
                    ++Found;
                }

                const Ptr<Byte> Token = LZ4WriteLiterals(
                    Output,
                    Anchor,
                    static_cast<UInt32>((Origin + Position) - Anchor),
                    WildEnd);

                LZ4WriteMatch(Output, Token, Position - Match, Found - kLZ4MinMatch);

                Position += Found;
                Anchor    = Origin + Position;
            }

            Free(Scratch);
        }

        // Emit the trailing literal run, where the decoder stops without reading a match.
        LZ4WriteLiterals(Output, Anchor, static_cast<UInt32>(InputEnd - Anchor), Origin);

        return static_cast<UInt32>(Output - Destination);
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    UInt32 LZ4Decode(ConstSpan<Byte> Source, Ptr<Byte> Destination, UInt32 Capacity, UInt32 Prefix)
    {
        ConstPtr<Byte>       Input         = Source.GetData();
        const ConstPtr<Byte> InputEnd      = Source.GetData() + Source.GetSize();
        const ConstPtr<Byte> InputWildEnd  = Source.GetSize() >= kLZ4WildStride ? InputEnd  - kLZ4WildStride : Input;

        Ptr<Byte>            Output        = Destination;
        const Ptr<Byte>      OutputEnd     = Destination + Capacity;
        const Ptr<Byte>      OutputWildEnd = Capacity >= kLZ4WildStride ? OutputEnd - kLZ4WildStride : Output;

        while (Input < InputEnd)
        {
            const UInt32 Token = * Input++;

            UInt32 Literals = Token >> 4;

            if (Literals == 15)
            {
                UInt8 Extra;

                do
                {
                    if (Input >= InputEnd)
                    {
                        return 0;
                    }
                    Extra     = * Input++;
                    Literals += Extra;
                }
                while (Extra == 255);
            }

            if (Literals > static_cast<UInt32>(InputEnd - Input) || Literals > static_cast<UInt32>(OutputEnd - Output))
            {
                return 0;
            }

            if (Input + Literals < InputWildEnd && Output + Literals < OutputWildEnd)
            {
                LZ4CopyWild(Output, Input, Literals);
            }
            else
            {
                Blit(Output, Literals, Input);
            }
            Output += Literals;
            Input  += Literals;

            if (Input >= InputEnd)
            {
                break;
            }

            if (InputEnd - Input < 2)
            {
                return 0;
            }

            const UInt32 Offset = static_cast<UInt32>(Input[0]) | (static_cast<UInt32>(Input[1]) << 8);
            Input += 2;

            if (Offset == 0 || Offset > static_cast<UInt32>(Output - Destination) + Prefix)
            {
                return 0;
            }

            UInt32 Length = (Token & 0x0F) + kLZ4MinMatch;

            if ((Token & 0x0F) == 15)
            {
                UInt8 Extra;

                do
                {
                    if (Input >= InputEnd)
                    {
                        return 0;
                    }
                    Extra   = * Input++;
                    Length += Extra;
                }
                while (Extra == 255);
            }

            if (Length > static_cast<UInt32>(OutputEnd - Output))
            {
                return 0;
            }

            const ConstPtr<Byte> Match = Output - Offset;

            if (Output + Length < OutputWildEnd)
            {
                if (Offset >= 16)
                {
                    LZ4CopyWild(Output, Match, Length);
                }
                else
                {
                    LZ4CopyPattern(Output, Match, Length, Offset);
                }
            }
            else if (Offset < Length)
            {
                LZ4CopyOverlap(Output, Match, Length, Offset);
            }
            else
            {
                Blit(Output, Length, Match);
            }
            Output += Length;
        }
        return static_cast<UInt32>(Output - Destination);
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    Blob LZ4Expand(ConstSpan<Byte> Source, UInt32 Size)
    {
        if (Size == 0 || Source.IsEmpty())
        {
            return Blob();
        }

        // A byte of LZ4 grows into at most 255, so a larger claim is malformed and is refused before it is allocated.
        if (Size > static_cast<UInt64>(Source.GetSize()) * 255u)
        {
            return Blob();
        }

        Blob Result = Blob::Allocate<Byte>(Size);

        if (Size == Source.GetSize())
        {
            Result.Copy<Byte>(Source.GetData(), Size);
        }
        else if (LZ4Decode(Source, Result.GetData<Byte>(), Size) != Size)
        {
            return Blob();
        }
        return Result;
    }
}