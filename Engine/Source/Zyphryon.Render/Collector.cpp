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

#include "Collector.hpp"

// -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
// [   CODE   ]
// -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

namespace ZyRender
{
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    ConstPtr<Collector::Command> Collector::Sort()
    {
        ZY_PROFILE_SCOPE("Render::Collector::Sort");

        Ptr<Command> Input = mQueue.GetData();
        const UInt32 Count = mQueue.GetSize();

        UInt32 Start = 1;
        while (Start < Count && Input[Start - 1].Order <= Input[Start].Order)
        {
            ++Start;
        }

        if (Start >= Count)
        {
            return Input;
        }

        // Insert short runs in place instead of building all eight histograms.
        if (Count <= kThreshold)
        {
            for (UInt32 Index = Start; Index < Count; ++Index)
            {
                const Command Current = Input[Index];
                UInt32        Slot    = Index;

                while (Slot > 0 && Current.Order < Input[Slot - 1].Order)
                {
                    Input[Slot] = Input[Slot - 1];
                    --Slot;
                }
                Input[Slot] = Current;
            }
            return Input;
        }

        if (mScratch.GetSize() < Count * sizeof(Command))
        {
            mScratch = Blob::Allocate<Command>(mQueue.GetCapacity());
        }
        Ptr<Command> Output = mScratch.GetData<Command>();

        constexpr UInt32 kRadixBits = 8;
        constexpr UInt32 kRadixSize = 1u << kRadixBits;
        constexpr UInt32 kRadixMask = kRadixSize - 1;
        constexpr UInt32 kPasses    = 64 / kRadixBits;

        Array<Array<UInt32, kRadixSize>, kPasses> Histograms;

        for (UInt32 Element = 0; Element < Count; ++Element)
        {
            const UInt64 Key = Input[Element].Order;

            ++Histograms[0][(Key >>  0) & kRadixMask];
            ++Histograms[1][(Key >>  8) & kRadixMask];
            ++Histograms[2][(Key >> 16) & kRadixMask];
            ++Histograms[3][(Key >> 24) & kRadixMask];
            ++Histograms[4][(Key >> 32) & kRadixMask];
            ++Histograms[5][(Key >> 40) & kRadixMask];
            ++Histograms[6][(Key >> 48) & kRadixMask];
            ++Histograms[7][(Key >> 56) & kRadixMask];
        }

        UInt32 Executed = 0;

        for (UInt32 Pass = 0; Pass < kPasses; ++Pass)
        {
            const UInt32      Shift     = Pass * kRadixBits;
            const Ptr<UInt32> Histogram = Histograms[Pass].GetData();

            if (Histogram[(Input[0].Order >> Shift) & kRadixMask] == Count)
            {
                continue;
            }
            ++Executed;

            UInt32 Offset = 0;

            for (UInt32 Digit = 0; Digit < kRadixSize; ++Digit)
            {
                const UInt32 BucketCount = Histogram[Digit];
                Histogram[Digit] = Offset;

                Offset += BucketCount;
            }

            for (UInt32 Index = 0; Index < Count; ++Index)
            {
                const UInt32 Digit = (Input[Index].Order >> Shift) & kRadixMask;
                Output[Histogram[Digit]++] = Input[Index];
            }
            Swap(Input, Output);
        }

        ZY_PROFILE_INTEGER("Render.Sort.Commands", Count);
        ZY_PROFILE_INTEGER("Render.Sort.Passes",   Executed);

        return Input;
    }
}