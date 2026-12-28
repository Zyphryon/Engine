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

#include "Animator3D.hpp"

// -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
// [   CODE   ]
// -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

namespace ZyRender
{
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    void Animator3D::Scratch::Reserve(UInt Bones, UInt Count)
    {
        // Every pose shares one set of buffers, so a wider rig or a larger graph grows all of them together.
        if (const UInt Total = Bones * Count; mPosition.GetSize() < Total)
        {
            mPosition.Resize(Total);
            mScale.Resize(Total);
            mRotation.Resize(Total);
        }
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    Skeleton3D::Pose Animator3D::Scratch::Acquire(UInt Bones, UInt Slot)
    {
        ZY_ASSERT((Slot + 1) * Bones <= mPosition.GetSize(), "Scratch hands out only the poses it was reserved for");

        const UInt Offset = Slot * Bones;

        return Skeleton3D::Pose(
            Span(mPosition.GetData() + Offset, Bones),
            Span(mScale.GetData() + Offset, Bones),
            Span(mRotation.GetData() + Offset, Bones));
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    Animator3D::Animator3D()
        : mRate { 1.0f }
    {
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    void Animator3D::SetModel(ConstRetainer<Model3D> Model)
    {
        mModel = Model;

        // The bone count is unknown until the rig lands, so sizing the palette again pairs every source with it anew.
        mPalette.Clear();

        // An animator that never played has no slot to carry over.
        if (mLanes.IsEmpty())
        {
            return;
        }

        // The first slot plays on over the arriving rig, while a pose fading out stands on bones it need not carry.
        if (mLanes.GetSize() > 1)
        {
            mLanes.Remove(1, mLanes.GetSize() - 1);
        }
        Retire(mLanes[0].Sources[mLanes[0].Active ^ 1]);
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    UInt Animator3D::Find(UInt64 Name) const
    {
        if (!mModel || !mModel->HasCompleted())
        {
            return 0;
        }

        const ConstSpan<UInt64> Slots = mModel->GetSlots();

        for (UInt Index = 0; Index < Slots.GetSize(); ++Index)
        {
            if (Slots[Index] == Name)
            {
                return Index;
            }
        }
        return 0;
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    ConstPtr<Model3D::Clip> Animator3D::GetClip(UInt Slot) const
    {
        if (!mModel || !mModel->HasCompleted() || Slot >= mLanes.GetSize())
        {
            return nullptr;
        }

        ConstRef<Source>               Active = mLanes[Slot].Sources[mLanes[Slot].Active];
        const ConstSpan<Model3D::Clip> Clips  = mModel->GetClips();
        const UInt                     Place  = Active.Place;
        const Bool                     Found  = Place < Clips.GetSize() && Clips[Place].Name == Active.Name;
        return Found ? AddressOf(Clips[Place]) : nullptr;
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    Real32 Animator3D::GetPhase(UInt Slot) const
    {
        if (Slot >= mLanes.GetSize())
        {
            return 0.0f;
        }

        ConstRef<Source> Active = mLanes[Slot].Sources[mLanes[Slot].Active];
        return Active.Bound ? Active.Cursor.GetProgress() : Active.Phase;
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    Bool Animator3D::HasEnded(UInt Slot) const
    {
        if (Slot >= mLanes.GetSize())
        {
            return false;
        }

        ConstRef<Source> Active = mLanes[Slot].Sources[mLanes[Slot].Active];
        return Active.Bound && Active.Cursor.IsComplete();
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    Real32 Animator3D::GetShare(UInt Slot) const
    {
        return (Slot < mLanes.GetSize() ? mLanes[Slot].Share : 0.0f);
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    void Animator3D::SetRate(Real32 Rate)
    {
        mRate = Max(Rate, 0.0f);

        for (Ref<Lane> Entry : mLanes)
        {
            for (Ref<Source> Each : Entry.Sources)
            {
                Each.Cursor.SetSpeed(mRate * Each.Rate);
            }
        }
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    void Animator3D::SetParameter(UInt64 Name, Real32 Value)
    {
        for (Ref<Parameter> Entry : mParameters)
        {
            if (Entry.Name == Name)
            {
                Entry.Value = Value;
                return;
            }
        }
        mParameters.Append(Name, Value);
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    void Animator3D::Play(UInt Slot, UInt64 Clip, Real64 Timestamp, Real32 Phase, Real64 Fade, Real64 Length, Bool Hold)
    {
        Fit();

        Ref<Lane> Entry = mLanes[Slot];

        // Asked for no clip, the slot eases out of the one it holds as it would once a clip played once ends.
        if (Clip == 0)
        {
            Entry.Fade  = Fade;
            Entry.Hold  = false;
            Entry.Ended = (Entry.Ended > 0.0 ? Entry.Ended : Timestamp);
            return;
        }

        // The slot weighs in on from where it stands, so a clip arriving as another eases out takes over unbroken.
        const Real32 Standing = Weigh(Entry, Timestamp);

        // Only a clip already paired with the rig has a pose worth fading out of.
        if (Fade > 0.0 && Entry.Sources[Entry.Active].Motion && Entry.Sources[Entry.Active].Bound)
        {
            // A fade cut short before its half keeps fading out of the clip that still weighs more.
            if (!Entry.Sources[Entry.Active ^ 1].Motion || Timestamp - Entry.Epoch >= Entry.Fade * 0.5)
            {
                Entry.Active ^= 1;
            }
            Entry.Epoch = Timestamp;
        }
        else
        {
            Retire(Entry.Sources[Entry.Active ^ 1]);
        }

        Entry.Fade  = Fade;
        Entry.Raise = Timestamp - Standing * Fade;
        Entry.Ended = 0.0;
        Entry.Hold  = Hold;

        Ref<Source> Incoming = Entry.Sources[Entry.Active];
        Incoming.Name      = Clip;
        Incoming.Timestamp = Timestamp;
        Incoming.Phase     = Phase;
        Incoming.Length    = Length;
        Incoming.Bound     = false;

        // Found at once in a model that has landed, so the clip asked for is the one reported from here on.
        if (mModel && mModel->HasCompleted())
        {
            const ConstPtr<Model3D::Clip> Found = mModel->FindClip(Clip);
            Incoming.Place = Found ? static_cast<UInt16>(Found - mModel->GetClips().GetData()) : kUnresolved;
        }
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    Skeleton3D::Pose Animator3D::Sample(Real64 Time, Ref<Scratch> Scratch)
    {
        using Kind = Model3D::Node::Kind;

        // The rig and every clip load with the model, so there is nothing to pose until it has landed.
        if (!mModel || !mModel->HasCompleted())
        {
            mPalette.Clear();
            return Skeleton3D::Pose();
        }

        ConstRetainer<Skeleton3D> Rig = mModel->GetSkeleton();

        if (!Rig || Rig->IsEmpty())
        {
            return Skeleton3D::Pose();
        }

        const UInt Bones = Rig->GetBones().GetSize();

        if (mPalette.GetSize() != Bones)
        {
            mPalette.Resize(Bones);

            for (Ref<Lane> Entry : mLanes)
            {
                Entry.Sources[0].Bound = false;
                Entry.Sources[1].Bound = false;
            }
        }

        // No clip in any slot, or ones the model does not list, leaves the model in its rest pose.
        if (!Step(Time, * Rig))
        {
            return Skeleton3D::Pose();
        }

        const ConstSpan<Model3D::Node> Graph = mModel->GetGraph();
        const UInt                     Count = Graph.GetSize();

        // Each node has a pose of its own, and one more holds the clip a slot fades out of.
        Scratch.Reserve(Bones, Count + 1);

        // How far each node stands in, and each blend toward its second input, so no weight is worked out twice.
        Plan Plan;
        Balance(Time, Plan);

        for (UInt Index = 0; Index < Count; ++Index)
        {
            ConstRef<Model3D::Node> Node = Graph[Index];

            if (Node.Type == Kind::Slot)
            {
                mLanes[Node.Slot].Share = Plan.Reach[Index];
            }
        }

        for (UInt Index = 0; Index < Count; ++Index)
        {
            ConstRef<Model3D::Node> Node = Graph[Index];

            if (!Plan.Needed[Index])
            {
                continue;
            }

            Skeleton3D::Pose Pose = Scratch.Acquire(Bones, Node.Register);

            switch (Node.Type)
            {
            case Kind::Slot:
            {
                ConstRef<Lane>   Entry    = mLanes[Node.Slot];
                ConstRef<Source> Active   = Entry.Sources[Entry.Active];
                ConstRef<Source> Outgoing = Entry.Sources[Entry.Active ^ 1];

                // A slot holding nothing stands the rig at rest, which its weight keeps out of sight.
                if (!Active.Motion)
                {
                    Rig->Rest(Pose);
                    break;
                }
                Evaluate(Active, * Rig, Pose);

                // Toward the clip fading out by what is left of the fade.
                if (Outgoing.Motion)
                {
                    const Skeleton3D::Pose Fading = Scratch.Acquire(Bones, Count);
                    const Real64           Spent  = (Time - Entry.Epoch) / Entry.Fade;

                    Evaluate(Outgoing, * Rig, Fading);
                    Skeleton3D::Blend(Pose, Fading, 1.0f - static_cast<Real32>(Clamp(Spent, 0.0, 1.0)));
                }
                break;
            }
            case Kind::Layered:
            {
                // A base no other node reads was posed in this node's own room, so it is laid over as it stands.
                if (Graph[Node.First].Register != Node.Register)
                {
                    Assign(Pose, Scratch.Acquire(Bones, Graph[Node.First].Register));
                }

                // Each branch lays its input over the base by how far that input stands in, on its own bones alone.
                for (ConstRef<Model3D::Branch> Part : Node.Branches)
                {
                    const Real32 Weight = Plan.Shown[Part.Input];

                    // A branch laid out over a rig since reloaded with fewer bones is passed over, not read past.
                    if (Weight > 0.0f && !Part.Bones.IsEmpty() && Part.Bones[Part.Bones.GetSize() - 1] < Bones)
                    {
                        Skeleton3D::Blend(
                            Pose, Scratch.Acquire(Bones, Graph[Part.Input].Register), Weight, Part.Bones, Part.Shares);
                    }
                }
                break;
            }
            case Kind::Blend:
            {
                const Real32 Turned = Plan.Toward[Index];
                const UInt8  Taken  = Graph[Turned < 1.0f ? Node.First : Node.Second].Register;

                if (Taken != Node.Register)
                {
                    Assign(Pose, Scratch.Acquire(Bones, Taken));
                }

                if (Turned > 0.0f && Turned < 1.0f)
                {
                    Skeleton3D::Blend(Pose, Scratch.Acquire(Bones, Graph[Node.Second].Register), Turned);
                }
                break;
            }
            }
        }
        return Scratch.Acquire(Bones, Graph[Count - 1].Register);
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    void Animator3D::Compose(ConstRef<Skeleton3D::Pose> Pose)
    {
        if (mPalette.IsEmpty())
        {
            return;
        }

        ConstRetainer<Skeleton3D> Rig = mModel->GetSkeleton();

        if (Pose.GetSize() == 0)
        {
            Rig->Skin(mPalette);
        }
        else
        {
            // Folded in place, since skinning reads only each slot's own transform.
            Rig->Compose(Pose, mPalette);
            Rig->Skin(mPalette, mPalette);
        }
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    void Animator3D::Update(Real64 Time, Ref<Scratch> Scratch)
    {
        Compose(Sample(Time, Scratch));
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    void Animator3D::Advance(Real64 Time)
    {
        // The rig and every clip load with the model, so there is nothing to play until it has landed.
        if (!mModel || !mModel->HasCompleted())
        {
            return;
        }

        ConstRetainer<Skeleton3D> Rig = mModel->GetSkeleton();

        if (Rig && !Rig->IsEmpty())
        {
            Step(Time, * Rig);
        }
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    UInt64 Animator3D::Likeness(Real64 Time, UInt32 Grain) const
    {
        using Kind = Model3D::Node::Kind;

        if (!mModel || !mModel->HasCompleted() || mLanes.GetSize() < mModel->GetSlots().GetSize())
        {
            return 0;
        }

        Plan Plan;
        Balance(Time, Plan);

        const ConstSpan<Model3D::Node> Graph  = mModel->GetGraph();
        const Real32                   Scale  = static_cast<Real32>(Grain);
        UInt64                         Result = Graph.GetSize();

        // Only the nodes the pose reads tell it apart, each clip by where it stands and each weight by its part.
        for (UInt Index = 0; Index < Graph.GetSize(); ++Index)
        {
            ConstRef<Model3D::Node> Node = Graph[Index];

            if (!Plan.Needed[Index])
            {
                continue;
            }

            if (Node.Type == Kind::Slot)
            {
                ConstRef<Lane>   Entry    = mLanes[Node.Slot];
                ConstRef<Source> Outgoing = Entry.Sources[Entry.Active ^ 1];
                const Bool       Fading   = (Outgoing.Motion && Entry.Fade > 0.0);
                const Real64     Spent    = (Fading ? (Time - Entry.Epoch) / Entry.Fade : 1.0);

                Result = HashCombine(
                    Result,
                    Entry.Sources[Entry.Active].Name,
                    static_cast<UInt32>(GetPhase(Node.Slot) * Scale),
                    static_cast<UInt32>(Plan.Shown[Index] * Scale));

                if (Spent < 1.0)
                {
                    const Real32 Along = Outgoing.Bound ? Outgoing.Cursor.GetProgress() : Outgoing.Phase;

                    Result = HashCombine(
                        Result,
                        Outgoing.Name,
                        static_cast<UInt32>(Along * Scale),
                        static_cast<UInt32>(Spent * Scale));
                }
            }
            else if (Node.Type == Kind::Blend)
            {
                Result = HashCombine(Result, static_cast<UInt32>(Plan.Toward[Index] * Scale));
            }
        }
        return Result;
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    void Animator3D::Fit()
    {
        const Bool Landed = mModel && mModel->HasCompleted();
        const UInt Count  = Landed ? Max<UInt>(mModel->GetSlots().GetSize(), 1) : 1;

        // Reserved to the count, since growing on its own a sequence would make room for many more.
        mLanes.Reserve(Count);
        mLanes.Expand(Count);
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    Bool Animator3D::Step(Real64 Time, ConstRef<Skeleton3D> Rig)
    {
        Fit();

        // A slot given nothing loops the clip its node names, so a gait plays without being asked for.
        for (ConstRef<Model3D::Node> Node : mModel->GetGraph())
        {
            if (Node.Clip != 0 && mLanes[Node.Slot].Sources[mLanes[Node.Slot].Active].Name == 0)
            {
                Play(Node.Slot, Node.Clip, Time);
            }
        }

        Bool Playing = false;

        for (Ref<Lane> Entry : mLanes)
        {
            Playing = Proceed(Entry, Time, Rig) || Playing;
        }
        return Playing;
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    Bool Animator3D::Proceed(Ref<Lane> Entry, Real64 Time, ConstRef<Skeleton3D> Rig)
    {
        Ref<Source> Active   = Entry.Sources[Entry.Active];
        Ref<Source> Outgoing = Entry.Sources[Entry.Active ^ 1];

        if (Active.Name == 0)
        {
            return false;
        }

        // Paired before the advance, so the clip runs from its timestamp however long the model took to land.
        Rebind(Active, Rig);
        Active.Cursor.Advance(Time);

        // The clip fading out keeps playing, so a stride caught mid-swing finishes instead of sliding.
        if (Outgoing.Motion && Time - Entry.Epoch < Entry.Fade)
        {
            Rebind(Outgoing, Rig);
            Outgoing.Cursor.Advance(Time);
        }
        else if (Outgoing.Name != 0)
        {
            Retire(Outgoing);
        }

        // A clip played once holds its end, and the slot eases out of it after unless it was asked to hold.
        if (Active.Motion && Active.Cursor.IsComplete() && Entry.Ended <= 0.0)
        {
            Entry.Ended = Time;
        }

        if (!Active.Motion || (!Entry.Hold && Entry.Ended > 0.0 && Time - Entry.Ended >= Entry.Fade))
        {
            Retire(Active);
            Retire(Outgoing);
            return false;
        }
        return true;
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    Real32 Animator3D::Weigh(ConstRef<Lane> Entry, Real64 Time)
    {
        if (Entry.Sources[Entry.Active].Name == 0)
        {
            return 0.0f;
        }

        if (Entry.Fade <= 0.0)
        {
            return 1.0f;
        }

        // In over the fade from when it rose, and out over the fade from when its clip ran out unless it holds.
        const Real64 Into = Time - Entry.Raise;
        const Real64 Left = (Entry.Ended > 0.0 && !Entry.Hold) ? Entry.Fade - (Time - Entry.Ended) : Entry.Fade;

        return static_cast<Real32>(Clamp(Min(Into, Left) / Entry.Fade, 0.0, 1.0));
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    Real32 Animator3D::Lean(ConstRef<Model3D::Node> Node) const
    {
        Real32 Value = 0.0f;

        for (ConstRef<Parameter> Entry : mParameters)
        {
            if (Entry.Name == Node.Parameter)
            {
                Value = Entry.Value;
                break;
            }
        }

        // A blend authored over no range turns over at once where its two values meet.
        const Vector2 Range = Node.Range;

        if (Range.GetX() == Range.GetY())
        {
            return Value >= Range.GetY() ? 1.0f : 0.0f;
        }
        return Clamp((Value - Range.GetX()) / (Range.GetY() - Range.GetX()), 0.0f, 1.0f);
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    void Animator3D::Balance(Real64 Time, Ref<Plan> Output) const
    {
        using Kind = Model3D::Node::Kind;

        const ConstSpan<Model3D::Node> Graph = mModel->GetGraph();
        const UInt                     Count = Graph.GetSize();

        // Sized to the graph, so a small one clears a handful of entries and not room for the largest.
        Output.Shown.Resize(Count);
        Output.Toward.Resize(Count);
        Output.Reach.Resize(Count);
        Output.Needed.Resize(Count);

        for (UInt Index = 0; Index < Count; ++Index)
        {
            ConstRef<Model3D::Node> Node = Graph[Index];

            switch (Node.Type)
            {
            case Kind::Slot:
                Output.Shown[Index] = Weigh(mLanes[Node.Slot], Time);
                break;
            case Kind::Layered:
                Output.Shown[Index] = Output.Shown[Node.First];
                break;
            case Kind::Blend:
                Output.Toward[Index] = Lean(Node);
                Output.Shown[Index]  = Lerp(Output.Shown[Node.First], Output.Shown[Node.Second], Output.Toward[Index]);
                break;
            }
            Output.Needed[Index] = (Index + 1 == Count);
            Output.Reach[Index]  = (Index + 1 == Count ? 1.0f : 0.0f);
        }

        // The pose is handed from the last node back to the ones it reads, each taking the share of it it shows.
        for (UInt Index = Count; Index-- > 0;)
        {
            ConstRef<Model3D::Node> Node = Graph[Index];

            if (!Output.Needed[Index])
            {
                continue;
            }

            if (Node.Type == Kind::Layered)
            {
                Output.Needed[Node.First] = true;

                // A branch over the whole rig hides its base by as much as it stands in.
                Real32 Under = Output.Reach[Index];

                for (ConstRef<Model3D::Branch> Part : Node.Branches)
                {
                    const Real32 Over = Output.Reach[Index] * Output.Shown[Part.Input];

                    Output.Needed[Part.Input] = Output.Needed[Part.Input] || Output.Shown[Part.Input] > 0.0f;
                    Output.Reach[Part.Input] += Over;
                    Under                    -= (Part.Root == 0 ? Over : 0.0f);
                }
                Output.Reach[Node.First] += Max(Under, 0.0f);
            }
            else if (Node.Type == Kind::Blend)
            {
                Output.Needed[Node.First]  = Output.Needed[Node.First]  || Output.Toward[Index] < 1.0f;
                Output.Needed[Node.Second] = Output.Needed[Node.Second] || Output.Toward[Index] > 0.0f;
                Output.Reach[Node.First]  += Output.Reach[Index] * (1.0f - Output.Toward[Index]);
                Output.Reach[Node.Second] += Output.Reach[Index] * Output.Toward[Index];
            }
        }
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    void Animator3D::Rebind(Ref<Source> Entry, ConstRef<Skeleton3D> Rig)
    {
        if (Entry.Bound)
        {
            return;
        }

        const ConstPtr<Model3D::Clip> Clip = mModel->FindClip(Entry.Name);

        // A name the model does not list plays nothing, as a source holding no clip does.
        Entry.Place   = Clip ? static_cast<UInt16>(Clip - mModel->GetClips().GetData()) : kUnresolved;
        Entry.Motion  = Clip ? Clip->Motion : Retainer<Animation3D>();
        Entry.Rate    = Clip ? Clip->Rate : 1.0f;
        Entry.Covered = Entry.Motion && Entry.Motion->Resolve(Rig, Entry.Binding);

        const Real64 Duration = Entry.Motion ? Entry.Motion->GetDuration() : 0.0;

        // A clip asked to play over a length runs at the rate that fits it to that length instead of its own.
        if (Entry.Length > 0.0 && Duration > 0.0)
        {
            Entry.Rate = static_cast<Real32>(Duration / Entry.Length);
        }

        // Move the clock to the start time first, so playback is anchored there and not at the last advance.
        Entry.Cursor.Advance(Entry.Timestamp);
        Entry.Cursor.SetDuration(Duration);
        Entry.Cursor.SetRepeat(Clip ? Clip->Mode : Repeat::Loop);
        Entry.Cursor.SetSpeed(mRate * Entry.Rate);
        Entry.Cursor.Seek(Entry.Phase * Duration);
        Entry.Cursor.Play();

        Entry.Bound = true;
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    void Animator3D::Evaluate(ConstRef<Source> Entry, ConstRef<Skeleton3D> Rig, ConstRef<Skeleton3D::Pose> Output) const
    {
        // Seeded first, so a bone the clip never names rests where the hierarchy puts it.
        if (!Entry.Covered)
        {
            Rig.Rest(Output);
        }
        Entry.Motion->Sample(Entry.Cursor.GetTime(), Entry.Binding, Output);
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    void Animator3D::Retire(Ref<Source> Entry)
    {
        Entry.Name    = 0;
        Entry.Place   = kUnresolved;
        Entry.Motion  = Retainer<Animation3D>();
        Entry.Binding.Clear();
        Entry.Bound   = false;
        Entry.Covered = false;
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    void Animator3D::Assign(ConstRef<Skeleton3D::Pose> Output, ConstRef<Skeleton3D::Pose> Input)
    {
        for (UInt Index = 0; Index < Output.GetSize(); ++Index)
        {
            Output.Position[Index] = Input.Position[Index];
            Output.Scale[Index]    = Input.Scale[Index];
            Output.Rotation[Index] = Input.Rotation[Index];
        }
    }
}