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

#include "Mixer.hpp"
#include "Zyphryon.Math/Vector4.hpp"

// -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
// [   CODE   ]
// -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

namespace ZyAudio
{
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    static Real32 ResolveCutoff(Real32 Cutoff)
    {
        return (Cutoff > 0.0f ? Cutoff : static_cast<Real32>(kMixerCutoff));
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    static void MixAccumulate(Ptr<Real32> Destination, ConstPtr<Real32> Source, UInt32 Count, Real32 Start, Real32 End)
    {
        if (Count == 0)
        {
            return;
        }

        if (Count == kMixerBlock && Start == End)
        {
            const Vector4 Gain(Start);

            for (UInt32 Index = 0; Index < kMixerBlock; Index += 4)
            {
                const Vector4 Mixed = Vector4(Destination + Index) + Vector4(Source + Index) * Gain;
                Mixed.Store(Destination + Index);
            }
            return;
        }

        const Real32 Step       = (End - Start) / static_cast<Real32>(Count);
        const UInt32 Vectorized = Count & ~3u;

        Vector4       Gain(Start, Start + Step, Start + 2.0f * Step, Start + 3.0f * Step);
        const Vector4 Advance(Step * 4.0f);

        UInt32 Index = 0;
        for (; Index < Vectorized; Index += 4)
        {
            const Vector4 Samples(Source + Index);
            const Vector4 Accumulated = Vector4(Destination + Index) + Samples * Gain;
            Accumulated.Store(Destination + Index);

            Gain = Gain + Advance;
        }

        Real32 Scalar = Start + Step * Index;
        for (; Index < Count; ++Index)
        {
            Destination[Index] += Source[Index] * Scalar;
            Scalar             += Step;
        }
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    Mixer::Mixer()
        : mMasterVolume  { 1.0f },
          mMasterLimiter { true },
          mMasterGain    { 1.0f },
          mMasterLevel   { 1.0f }
    {
        for (UInt32 Index = 0; Index < ZyEnum::Count<Category>(); ++Index)
        {
            mSubmixVolume[Index].store(1.0f, std::memory_order_relaxed);
        }

        for (UInt32 Index = 0; Index < kMaxInstances; ++Index)
        {
            mRanks[Index].store(0.0f, std::memory_order_relaxed);
        }
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    void Mixer::Render(Span<Real32> Output, UInt32 Frames)
    {
        for (Command Command; mCommands.Pop(Command); )
        {
            Apply(Command);
        }

        for (UInt32 Offset = 0; Offset < Frames; )
        {
            const UInt32 Count = Min(Frames - Offset, static_cast<UInt32>(kMixerBlock));
            Block(Output.GetData() + Offset * kMixerStride, Count);
            Offset += Count;
        }

        // Free the voices that finished this render and report why each one ended.
        mVoices.ForEachOrRemove([this](ConstRef<Voice> Voice)
        {
            return Voice.Finished && mCompletions.Push(Completion(Voice.Handle, Voice.Reason));
        });
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    void Mixer::Drain(Ref<Sequence<Completion>> Output)
    {
        for (Completion Completion; mCompletions.Pop(Completion); )
        {
            Output.Append(Completion);
        }
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    Bool Mixer::Play(
        Object            Handle,
        Category          Category,
        Ptr<Decoder>      Decoder,
        UInt32            Stride,
        Real32            Volume,
        ConstPtr<Emitter> Emitter,
        Vector3           Position,
        Vector3           Forward)
    {
        if (Stride == 0 || Stride > mDecode.GetSize())
        {
            return false;
        }

        Command Command  = Make(Op::Play, Handle);
        Command.Category = Category;
        Command.Spatial  = (Emitter != nullptr);
        Command.Volume   = Volume;
        Command.Decoder  = Decoder;
        Command.Stride   = Stride;

        if (Emitter)
        {
            Command.Emitter  = * Emitter;
            Command.Position = Position;
            Command.Forward  = Forward;
        }
        return mCommands.Push(Command);
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    void Mixer::SetLooping(Object Handle, Bool Looping)
    {
        Command Command = Make(Op::Loop, Handle);
        Command.Flag    = Looping;
        mCommands.Push(Command);
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    void Mixer::SetVolume(Object Handle, Real32 Volume)
    {
        Command Command = Make(Op::Volume, Handle);
        Command.Volume  = Volume;
        mCommands.Push(Command);
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    void Mixer::SetCutoff(Object Handle, Real32 Cutoff)
    {
        Command Command = Make(Op::Cutoff, Handle);
        Command.Cutoff  = Cutoff;
        mCommands.Push(Command);
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    void Mixer::SetPose(Object Handle, Vector3 Position, Vector3 Forward)
    {
        Command Command  = Make(Op::Move, Handle);
        Command.Position = Position;
        Command.Forward  = Forward;
        mCommands.Push(Command);
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    void Mixer::Stop(Object Handle)
    {
        mCommands.Push(Make(Op::Stop, Handle));
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    void Mixer::Pause(Object Handle)
    {
        mCommands.Push(Make(Op::Pause, Handle));
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    void Mixer::Resume(Object Handle)
    {
        mCommands.Push(Make(Op::Resume, Handle));
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    void Mixer::SetListener(Vector3 Position, Vector3 Forward, Vector3 Right)
    {
        Command Command  = Make(Op::Listener);
        Command.Position = Position;
        Command.Forward  = Forward;
        Command.Right    = Right;
        mCommands.Push(Command);
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    void Mixer::SetListenerCone(Angle InnerAngle, Angle OuterAngle, Real32 OuterGain)
    {
        Command Command    = Make(Op::Cone);
        Command.InnerAngle = InnerAngle;
        Command.OuterAngle = OuterAngle;
        Command.OuterGain  = OuterGain;
        mCommands.Push(Command);
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    void Mixer::Apply(ConstRef<Command> Command)
    {
        switch (Command.Kind)
        {
        case Op::Play:
        {
            // A slot a superseded voice still holds is taken over in silence.
            if (mVoices.IsOccupied(Command.Handle.GetSlot()))
            {
                mVoices.Release(Command.Handle.GetSlot());
            }

            mVoices.Acquire(Command.Handle);

            Ref<Voice> Voice = mVoices[Command.Handle];
            Voice.Handle     = Command.Handle;
            Voice.Decoder    = Unique(Command.Decoder);
            Voice.Category   = Command.Category;
            Voice.Stride     = static_cast<UInt16>(Command.Stride);
            Voice.Spatial    = Command.Spatial;
            Voice.Volume     = Command.Volume;

            // A voice ranks at nothing until it has mixed once, so a sound is never stolen before it is heard.
            mRanks[Command.Handle.GetSlot() - 1].store(0.0f, std::memory_order_relaxed);

            if (Command.Spatial)
            {
                Voice.Emitter      = Command.Emitter;
                Voice.Position     = Command.Position;
                Voice.Forward      = Command.Forward;
                Voice.Cutoff       = ResolveCutoff(Command.Emitter.GetCutoff());
                Voice.CutoffTarget = Voice.Cutoff;
            }
            break;
        }
        case Op::Stop:
            if (const Ptr<Voice> Voice = mVoices.TryGet(Command.Handle))
            {
                Voice->Reason   = Reason::Stopped;
                Voice->Finished = true;
            }
            break;
        case Op::Pause:
            if (const Ptr<Voice> Voice = mVoices.TryGet(Command.Handle))
            {
                Voice->Paused = true;
            }
            break;
        case Op::Resume:
            if (const Ptr<Voice> Voice = mVoices.TryGet(Command.Handle))
            {
                Voice->Paused = false;
            }
            break;
        case Op::Loop:
            if (const Ptr<Voice> Voice = mVoices.TryGet(Command.Handle))
            {
                Voice->Looping = Command.Flag;
            }
            break;
        case Op::Volume:
            if (const Ptr<Voice> Voice = mVoices.TryGet(Command.Handle))
            {
                Voice->Volume = Command.Volume;
            }
            break;
        case Op::Cutoff:
            if (const Ptr<Voice> Voice = mVoices.TryGet(Command.Handle))
            {
                Voice->CutoffTarget = ResolveCutoff(Command.Cutoff);
            }
            break;
        case Op::Move:
            if (const Ptr<Voice> Voice = mVoices.TryGet(Command.Handle))
            {
                Voice->Position = Command.Position;
                Voice->Forward  = Command.Forward;
            }
            break;
        case Op::Listener:
            mSpatializer.SetListener(Command.Position, Command.Forward, Command.Right);
            break;
        case Op::Cone:
            mSpatializer.SetListenerCone(Command.InnerAngle, Command.OuterAngle, Command.OuterGain);
            break;
        }
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    void Mixer::Glide(Ref<Voice> Voice, UInt32 Frames)
    {
        if (Voice.Cutoff == Voice.CutoffTarget)
        {
            return;
        }

        const Real32 Count  = static_cast<Real32>(Frames);
        const Real32 Factor = Count / (Count + 0.03f * static_cast<Real32>(kMixerFrequency));

        Voice.Cutoff = Lerp(Voice.Cutoff, Voice.CutoffTarget, Factor);

        if (Abs(Voice.CutoffTarget - Voice.Cutoff) < 1.0f)
        {
            Voice.Cutoff = Voice.CutoffTarget;
        }
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    void Mixer::Mix(Ref<Voice> Voice, UInt32 Frames)
    {
        const Real32 Submix = mSubmixVolume[ZyEnum::Cast(Voice.Category)].load(std::memory_order_relaxed);

        Real32 TargetLeft;
        Real32 TargetRight;

        if (Voice.Spatial)
        {
            const Vector2 Placement = mSpatializer.Compute(Voice.Position, Voice.Forward, Voice.Emitter);
            TargetLeft  = Placement.GetX() * Voice.Volume * Submix;
            TargetRight = Placement.GetY() * Voice.Volume * Submix;
        }
        else
        {
            TargetLeft = TargetRight = Voice.Volume * Submix;
        }

        // Publishes what the voice is worth this block, so the game thread can weigh a newcomer against it.
        const Real32 Worth = Rank(Voice.Category, Max(TargetLeft, TargetRight));
        mRanks[Voice.Handle.GetSlot() - 1].store(Worth, std::memory_order_relaxed);

        if (!Voice.Primed)
        {
            Voice.Gain   = Vector2(TargetLeft, TargetRight);
            Voice.Primed = true;
        }

        Glide(Voice, Frames);

        // Under a sixteen-bit step the voice cannot move the output, and it is not still ramping down into one.
        constexpr Real32 kSilent = 1.0f / 32768.0f;

        if (Max(TargetLeft, TargetRight) <= kSilent && Max(Voice.Gain.GetX(), Voice.Gain.GetY()) <= kSilent)
        {
            const UInt32 Skipped = Advance(Voice, Frames);

            Voice.Gain = Vector2(TargetLeft, TargetRight);

            if (Skipped < Frames && !Voice.Looping)
            {
                Voice.Reason   = Reason::Completed;
                Voice.Finished = true;
            }
            return;
        }

        const UInt32 Produced = Read(Voice, Frames);

        if (Produced > 0)
        {
            // Only a voice under the open cutoff pays for a section, whose coefficients follow from that cutoff alone.
            const Bool Occluded = Voice.Cutoff < static_cast<Real32>(kMixerCutoff);

            // A spatial or a mono voice has its one image in the left scratch, filtered once and read by both sides.
            const Bool        Single = (Voice.Spatial || Voice.Stride == 1);
            const Ptr<Real32> Right  = (Single ? mScratchLeft.GetData() : mScratchRight.GetData());

            if (Occluded)
            {
                const Filter Section(Voice.Cutoff);

                Section.Apply(Voice.FilterLeft, mScratchLeft.GetData(), Produced);

                if (!Single)
                {
                    Section.Apply(Voice.FilterRight, mScratchRight.GetData(), Produced);
                }
            }

            MixAccumulate(mMasterLeft.GetData(),  mScratchLeft.GetData(), Produced, Voice.Gain.GetX(), TargetLeft);
            MixAccumulate(mMasterRight.GetData(), Right,                  Produced, Voice.Gain.GetY(), TargetRight);

            Voice.Gain = Vector2(TargetLeft, TargetRight);
        }

        // A short read with no looping means the stream reached its end.
        if (Produced < Frames && !Voice.Looping)
        {
            Voice.Reason   = Reason::Completed;
            Voice.Finished = true;
        }
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    UInt32 Mixer::Read(Ref<Voice> Voice, UInt32 Frames)
    {
        const UInt32 Stride = Voice.Stride;

        if (Stride == 1)
        {
            return Advance(Voice, Frames, mScratchLeft.GetData());
        }

        // Stereo fits in one block. Wider sources can take several passes through the decode buffer.
        const UInt32 Capacity = static_cast<UInt32>(mDecode.GetSize()) / Stride;

        UInt32 Done = 0;

        while (Done < Frames)
        {
            const UInt32 Request = Min(Frames - Done, Capacity);
            const UInt32 Count   = Advance(Voice, Request, mDecode.GetData());

            UInt32 Frame = (Stride == 2 ? Split(Count, Voice.Spatial) : 0);

            for (; Frame < Count; ++Frame)
            {
                const UInt32 Base = Frame * Stride;

                if (Voice.Spatial)
                {
                    mScratchLeft[Done + Frame] = 0.5f * (mDecode[Base] + mDecode[Base + 1]);
                }
                else
                {
                    mScratchLeft[Done + Frame]  = mDecode[Base];
                    mScratchRight[Done + Frame] = mDecode[Base + 1];
                }
            }
            Done += Count;

            if (Count < Request)
            {
                break;
            }
        }
        return Done;
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    UInt32 Mixer::Split(UInt32 Frames, Bool Spatial)
    {
        const UInt32 Count = Frames & ~3u;

        for (UInt32 Frame = 0; Frame < Count; Frame += 4)
        {
            const Vector4 First(mDecode.GetData() + Frame * 2);
            const Vector4 Second(mDecode.GetData() + Frame * 2 + 4);
            const Vector4 Left  = Vector4::Shuffle<0, 2, 0, 2>(First, Second);
            const Vector4 Right = Vector4::Shuffle<1, 3, 1, 3>(First, Second);

            if (Spatial)
            {
                ((Left + Right) * Vector4(0.5f)).Store(mScratchLeft.GetData() + Frame);
            }
            else
            {
                Left.Store(mScratchLeft.GetData() + Frame);
                Right.Store(mScratchRight.GetData() + Frame);
            }
        }
        return Count;
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    UInt32 Mixer::Advance(Ref<Voice> Voice, UInt32 Frames, Ptr<Real32> Output)
    {
        const UInt32 Stride  = Voice.Stride;
        UInt32       Done    = 0;
        Bool         Rewound = false;

        while (Done < Frames)
        {
            const UInt32 Left  = Frames - Done;
            const UInt64 Count = Output
                ? Voice.Decoder->Read(Span(Output + Done * Stride, Left * Stride))
                : Voice.Decoder->Skip(Left);

            if (Count == 0)
            {
                // An empty stream can seek to its start without yielding a frame.
                if (Rewound || !Rewind(Voice))
                {
                    break;
                }
                Rewound = true;
                continue;
            }
            Done   += static_cast<UInt32>(Count);
            Rewound = false;
        }
        return Done;
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    Bool Mixer::Rewind(Ref<Voice> Voice)
    {
        // A stream that cannot go back to its start stops looping, so it is not asked to again on every block.
        if (Voice.Looping && !Voice.Decoder->Seek(0))
        {
            Voice.Looping = false;
        }
        return Voice.Looping;
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    void Mixer::Block(Ptr<Real32> Output, UInt32 Frames)
    {
        // With no voices the limiter alone can still be recovering from the last peak.
        if (mVoices.IsEmpty() && mMasterGain == 1.0f)
        {
            mMasterLevel = mMasterVolume.load(std::memory_order_relaxed);
            Zero(Output, Frames * kMixerStride);
            return;
        }

        Zero(mMasterLeft.GetData(), Frames);
        Zero(mMasterRight.GetData(), Frames);

        mVoices.ForEach([this, Frames](Ref<Voice> Voice)
        {
            if (!Voice.Finished && !Voice.Paused)
            {
                Mix(Voice, Frames);
            }
        });

        const Real32 Master  = mMasterVolume.load(std::memory_order_relaxed);
        const Bool   Limited = mMasterLimiter.load(std::memory_order_relaxed);

        // The gain climbs back by this much a frame, so a mix eased all the way down recovers in a sixth of a second.
        constexpr Real32 kRelease = 1.0f / (0.15f * static_cast<Real32>(kMixerFrequency));

        // The master volume walks from where the last block left it to where it is now, so a change makes no jump.
        const Real32 Step = (Master - mMasterLevel) / static_cast<Real32>(Frames);

        Real32 Gain  = mMasterGain;
        Real32 Level = mMasterLevel;

        for (UInt32 Frame = 0; Frame < Frames; ++Frame)
        {
            Level += Step;

            const Real32 Left  = mMasterLeft[Frame]  * Level;
            const Real32 Right = mMasterRight[Frame] * Level;

            // The gain drops at once to hold a peak at full scale, then climbs back so the wave keeps its shape.
            const Real32 Peak = Max(Abs(Left), Abs(Right));
            const Real32 Held = (Limited && Peak > 1.0f ? 1.0f / Peak : 1.0f);

            Gain = Min(Held, Gain + kRelease);

            Output[Frame * kMixerStride + 0] = Clamp(Left  * Gain, -1.0f, 1.0f);
            Output[Frame * kMixerStride + 1] = Clamp(Right * Gain, -1.0f, 1.0f);
        }

        mMasterGain  = Gain;
        mMasterLevel = Master;
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    Mixer::Command Mixer::Make(Op Kind, Object Handle)
    {
        Command Command { };
        Command.Kind   = Kind;
        Command.Handle = Handle;
        return Command;
    }
}