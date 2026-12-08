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

#include "Cursor.hpp"

// -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
// [   CODE   ]
// -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

namespace ZyPlatform
{
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    Bool Cursor::Load(ConstSpan<Byte> File, Real32 Scale)
    {
        // A cursor file is a count of images, each listed in 16 bytes after the first 6, by side, hotspot and bytes.
        const ConstPtr<Byte> Data  = File.GetData();
        const UInt           Size  = File.GetSize();
        const UInt           Count = Size >= 6 ? (Data[4] | Data[5] << 8) : 0;

        if (Count == 0 || Size < 6 + 16 * Count)
        {
            return false;
        }

        const auto GetSide = [Data](UInt Entry)
        {
            return Data[6 + 16 * Entry] == 0 ? 256 : static_cast<SInt32>(Data[6 + 16 * Entry]);
        };
        const auto GetWord = [](ConstPtr<Byte> Bytes)
        {
            return Bytes[0] | Bytes[1] << 8 | Bytes[2] << 16 | static_cast<UInt32>(Bytes[3]) << 24;
        };
        const SInt32 Side = Clamp(static_cast<SInt32>(Round(GetSide(0) * Scale)), 16, 256);

        // The image closest in size is drawn, the larger of two as close, so it is shrunk rather than stretched.
        UInt Best = 0;

        for (UInt Entry = 1; Entry < Count; ++Entry)
        {
            const SInt32 Gap  = Abs(GetSide(Entry) - Side);
            const SInt32 Kept = Abs(GetSide(Best) - Side);

            if (Gap < Kept || (Gap == Kept && GetSide(Entry) > GetSide(Best)))
            {
                Best = Entry;
            }
        }

        const ConstPtr<Byte> Row    = Data + 6 + 16 * Best;
        const UInt32         Length = GetWord(Row + 8);
        const UInt32         Offset = GetWord(Row + 12);

        if (Offset > Size || Length > Size - Offset)
        {
            return false;
        }

        mFile.Clear();
        mFile.Append(File);

        // The hotspot is listed for the image chosen, so it is scaled from that image's side to the side drawn.
        const SInt32 Drawn = GetSide(Best);

        mOffset = Offset;
        mLength = Length;
        mSide   = Side;
        mSpot   = IntVector2((Row[4] | Row[5] << 8) * Side / Drawn, (Row[6] | Row[7] << 8) * Side / Drawn);
        return true;
    }
}