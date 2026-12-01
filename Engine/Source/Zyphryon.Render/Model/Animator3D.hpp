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

#include "Model3D.hpp"

// -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
// [   CODE   ]
// -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

namespace ZyRender
{
    /// \brief Represents one playing instance of a model, the clip in each slot of its graph and the palette posed.
    class ZY_API Animator3D final
    {
    public:

        /// \brief The value a slot takes while the clip asked for has not been found in the model.
        static constexpr UInt16 kUnresolved = kMaximum<UInt16>;

        /// \brief Represents the scratch space for posing, shared by every animator advanced on one thread.
        ///
        /// \note Local poses are never read once folded into the palette, so one set per thread is enough.
        class Scratch final
        {
        public:

            /// \brief Makes room for a number of poses of a rig, growing the buffers when they are too small.
            ///
            /// \param Bones The number of bones the caller is about to pose.
            /// \param Count The number of poses to make room for.
            void Reserve(UInt Bones, UInt Count);

            /// \brief Gets a pose out of the room reserved, the same one each time it is asked for again.
            ///
            /// \param Bones The number of bones the room was reserved for.
            /// \param Slot  The pose to hand out, below the count reserved.
            /// \return The pose covering exactly \p Bones, whose contents are indeterminate until written.
            Skeleton3D::Pose Acquire(UInt Bones, UInt Slot);

        private:

            // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
            // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

            Sequence<Vector3>    mPosition;
            Sequence<Vector3>    mScale;
            Sequence<Quaternion> mRotation;
        };

    public:

        /// \brief Constructs an animator that is not yet wearing a model.
        Animator3D();

        /// \brief Attaches the model to be posed.
        ///
        /// \param Model The model to wear.
        void SetModel(ConstRetainer<Model3D> Model);

        /// \brief Gets the model being posed.
        ///
        /// \return The model, or an empty retainer when none was attached.
        ZY_INLINE ConstRetainer<Model3D> GetModel() const
        {
            return mModel;
        }

        /// \brief Finds the slot of the model's graph a name belongs to.
        ///
        /// \param Name The hash of the slot's name.
        /// \return The place of the slot, or the first one while the model loads or when its graph has no such slot.
        UInt Find(UInt64 Name) const;

        /// \brief Gets the clip a slot plays.
        ///
        /// \param Slot The place of the slot.
        /// \return The clip, or `nullptr` while the slot holds none or the model has not listed the one asked for.
        ConstPtr<Model3D::Clip> GetClip(UInt Slot) const;

        /// \brief Gets how far through its clip a slot is, counted the way \ref Play takes it back.
        ///
        /// \param Slot The place of the slot.
        /// \return The share of the clip's duration elapsed from zero to one, or the share asked for until it starts.
        Real32 GetPhase(UInt Slot) const;

        /// \brief Checks whether a slot's clip that plays once has reached its end.
        ///
        /// \param Slot The place of the slot.
        /// \return `true` when a play-once clip is holding on its final pose, otherwise `false`.
        Bool HasEnded(UInt Slot) const;

        /// \brief Gets how much of the posed rig a slot's clip makes up, as the graph weighs and blends it in.
        ///
        /// \param Slot The place of the slot.
        /// \param Time The current simulation time, in seconds, on the same clock every call is given.
        /// \return The share, from `0` for a slot seen nowhere to `1` for one that alone poses the rig.
        Real32 GetShare(UInt Slot, Real64 Time) const;

        /// \brief Sets the playback rate relative to the speed every clip plays at by its own rate.
        ///
        /// \param Rate The rate, where `1` plays as authored, `0` holds the current pose and a negative one is `0`.
        void SetRate(Real32 Rate);

        /// \brief Gets the playback rate relative to the speed every clip plays at by its own rate.
        ///
        /// \return The rate, where `1` plays as authored.
        ZY_INLINE Real32 GetRate() const
        {
            return mRate;
        }

        /// \brief Sets a parameter the blends of the model's graph are driven by.
        ///
        /// \param Name  The hash of the parameter's name.
        /// \param Value The value to set, in whatever units the blends reading it were authored in.
        void SetParameter(UInt64 Name, Real32 Value);

        /// \brief Starts a clip of the model in a slot of its graph, played the way its \ref Model3D::Clip::Mode says.
        ///
        /// \param Slot      The place of the slot, as \ref Find gives it.
        /// \param Clip      The hash of the clip's name, or zero to fade the slot out of the one it holds.
        /// \param Timestamp The time playback starts, in seconds, on the clock \ref Sample is given.
        /// \param Phase     The share of the clip to start at, where zero is its first pose.
        /// \param Fade      The seconds the slot fades out of its last clip, and in or out of holding none, over.
        /// \param Length    The seconds to play the clip over, or zero to play it at its own rate.
        /// \param Hold      `true` to keep a play-once clip's final pose, `false` to fade the slot out once it ends.
        void Play(
            UInt   Slot,
            UInt64 Clip,
            Real64 Timestamp,
            Real32 Phase  = 0.0f,
            Real64 Fade   = 0.0,
            Real64 Length = 0.0,
            Bool   Hold   = false);

        /// \brief Advances every slot and samples the local pose the graph puts the rig in, leaving the palette be.
        ///
        /// \param Time    The current simulation time, in seconds, on the same clock every call is given.
        /// \param Scratch The working room to pose in, which holds the returned pose until it is reserved again.
        /// \return The local transform of every bone, or an empty pose while the model rests or is still loading.
        Skeleton3D::Pose Sample(Real64 Time, Ref<Scratch> Scratch);

        /// \brief Folds a local pose into the palette the vertex shader deforms by.
        ///
        /// \param Pose The local transform of every bone as \ref Sample returned it, adjusted or not.
        void Compose(ConstRef<Skeleton3D::Pose> Pose);

        /// \brief Advances every slot and rebuilds the palette the graph puts the rig in.
        ///
        /// \param Time    The current simulation time, in seconds, on the same clock every call is given.
        /// \param Scratch The working room to pose in, which the call leaves in an indeterminate state.
        void Update(Real64 Time, Ref<Scratch> Scratch);

        /// \brief Advances every slot without posing the rig, leaving the palette as it was.
        ///
        /// \param Time The current simulation time, in seconds, on the same clock every call is given.
        void Advance(Real64 Time);

        /// \brief Gets the matrices the vertex shader deforms by, one per bone.
        ///
        /// \return The palette, or an empty span until the model has landed and been posed.
        ZY_INLINE ConstSpan<Matrix4x3> GetPalette() const
        {
            return mPalette;
        }

    private:

        /// \brief Represents one clip paired with a rig, where it has reached and how its lanes reach the bones.
        struct Source final
        {
            /// The hash of the clip's name, or zero when the source holds none.
            UInt64                Name      = 0;

            /// The motion of the clip last paired, empty when none was or the model lists no such clip.
            Retainer<Animation3D> Motion;

            /// The time the clip starts at, in seconds, on the clock \ref Sample is given.
            Real64                Timestamp = 0.0;

            /// The share of the clip to start at, where zero is its first pose.
            Real32                Phase     = 0.0f;

            /// The seconds to play the clip over, or zero to play it at its own rate.
            Real64                Length    = 0.0;

            /// The rate of the clip last paired, as its \ref Model3D::Clip::Rate gives it or as fits it to the length.
            Real32                Rate      = 1.0f;

            /// The place of the clip in the model's list, or \ref kUnresolved while the model lists no such clip.
            UInt16                Slot      = kUnresolved;

            /// The cursor tracking where the clip has reached.
            Playback              Cursor;

            /// The bone index of every lane, as resolved by \ref Animation3D::Resolve.
            Sequence<SInt32>      Binding;

            /// `true` once the clip is paired with the rig, so a frame need not rediscover it, `false` until then.
            Bool                  Bound     = false;

            /// `true` when the clip writes every component of every bone, so no rest pose is seeded, otherwise `false`.
            Bool                  Covered   = false;
        };

        /// \brief Represents a slot of the graph as it plays, the clip it holds and the one that clip fades out of.
        struct Lane final
        {
            /// The clip playing and the one it fades out of, by \ref Active.
            Array<Source, 2> Sources;

            /// The moment the slot began fading between its two clips, in seconds.
            Real64           Epoch  = 0.0;

            /// The seconds the slot fades between clips, and in or out of holding none, over.
            Real64           Fade   = 0.0;

            /// The moment the slot would have begun weighing in from nothing to stand where it stands, in seconds.
            Real64           Raise  = 0.0;

            /// The moment its play-once clip ran out, in seconds, or zero while it plays.
            Real64           Ended  = 0.0;

            /// The place of the clip playing in \ref Sources.
            UInt8            Active = 0;

            /// `true` to keep a play-once clip's final pose, `false` to fade the slot out once it ends.
            Bool             Hold   = false;
        };

        /// \brief Represents a parameter the graph's blends are driven by.
        struct Parameter final
        {
            /// The hash of the parameter's name.
            UInt64 Name  = 0;

            /// The value it was last set to.
            Real32 Value = 0.0f;
        };

        /// \brief Represents one weight for each node of a graph, by the node's place.
        using Weights = Array<Real32, kMaximum<UInt8> + 1>;

        /// \brief Gives every slot of the model's graph a lane, once the model has landed.
        void Fit();

        /// \brief Moves every slot's clips to a time, letting go of what ran out.
        ///
        /// \param Time The current simulation time, in seconds.
        /// \param Rig  The skeleton the clips are playing over.
        /// \return `true` when any slot holds a clip, `false` when the model rests.
        Bool Step(Real64 Time, ConstRef<Skeleton3D> Rig);

        /// \brief Moves one slot's clips to a time, letting go of what ran out.
        ///
        /// \param Entry The slot.
        /// \param Time  The current simulation time, in seconds.
        /// \param Rig   The skeleton the clips are playing over.
        /// \return `true` when the slot still holds a clip, `false` when it holds none.
        Bool Proceed(Ref<Lane> Entry, Real64 Time, ConstRef<Skeleton3D> Rig);

        /// \brief Works out how far into the pose a slot stands, as it weighs in from nothing and out again.
        ///
        /// \param Entry The slot.
        /// \param Time  The current simulation time, in seconds.
        /// \return The weight, from `0` for a slot holding nothing to `1` for one wholly in.
        static Real32 Weigh(ConstRef<Lane> Entry, Real64 Time);

        /// \brief Works out how far each node of the model's graph stands in, and where each blend leans.
        ///
        /// \param Time   The current simulation time, in seconds.
        /// \param Shown  Receives the weight each node stands in by, from `0` to `1`.
        /// \param Toward Receives the weight of each blend's second input, from `0` to `1`.
        void Gauge(Real64 Time, Ref<Weights> Shown, Ref<Weights> Toward) const;

        /// \brief Works out where a blend stands between its inputs, by the parameter driving it.
        ///
        /// \param Node The blend.
        /// \return The weight of the second input, from `0` to `1`.
        Real32 Lean(ConstRef<Model3D::Node> Node) const;

        /// \brief Finds the clip in the model and pairs it with the rig, starting it from its timestamp and phase.
        ///
        /// \param Entry The source to pair, left as it is once paired.
        /// \param Rig   The skeleton the clip is playing over.
        void Rebind(Ref<Source> Entry, ConstRef<Skeleton3D> Rig);

        /// \brief Seeds a pose and samples one source's clip over it.
        ///
        /// \param Entry  The source to sample, which must be paired and carrying a clip.
        /// \param Rig    The skeleton the clip is playing over.
        /// \param Output Receives the local transform of every bone.
        void Evaluate(ConstRef<Source> Entry, ConstRef<Skeleton3D> Rig, ConstRef<Skeleton3D::Pose> Output) const;

        /// \brief Lets a source go, so it holds no clip.
        ///
        /// \param Entry The source to empty.
        static void Retire(Ref<Source> Entry);

        /// \brief Copies one pose over another.
        ///
        /// \param Output Receives the local transform of every bone.
        /// \param Input  The pose to copy, covering the same bones.
        static void Assign(ConstRef<Skeleton3D::Pose> Output, ConstRef<Skeleton3D::Pose> Input);

    private:

        // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
        // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

        Retainer<Model3D>   mModel;
        Sequence<Lane>      mLanes;
        Sequence<Parameter> mParameters;
        Sequence<Matrix4x3> mPalette;
        Real32              mRate;
    };
}