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

#include "Plan.hpp"
#include "Zyphryon.Scene/Entity.hpp"

// -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
// [   CODE   ]
// -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

namespace ZyScene
{
    /// \brief Represents the ways a callback visits a query's matches, on one thread, spread, or parents first.
    class ZY_API Walk final
    {
        template<typename> friend class Cursor;

    public:

        /// \brief Declares a query for the fields of the first callback it is walked with, which it keeps from then on.
        ///
        /// \param Owner The storage the query belongs to.
        /// \param State The query, which asks only for its terms until it is declared.
        template<typename Callable>
        ZY_INLINE static void Declare(Ref<Storage> Owner, Ref<Selection> State)
        {
            if (!State.Declared)
            {
                Plan<Callable>::Declare(State);

                Owner.mLayout.Populate(State, Owner.mDirectory);
            }

            ZY_ASSERT(State.Declared == Plan<Callable>::GetKey(), "A query keeps the fields of its first callback");
        }

        /// \brief Hands every match to a callback on this thread, holding every structural change until it ends.
        ///
        /// \param Owner    The storage the query belongs to.
        /// \param State    The query, whose fields are declared for the callback.
        /// \param Callback The callable, taking the entity first when it asks for it, then its fields.
        template<typename Callable>
        static void Run(Ref<Storage> Owner, Ref<Selection> State, Ref<Callable> Callback)
        {
            // A walk with no row to visit holds nothing, which is what most idle systems cost.
            UInt32 First = 0;

            while (First < State.Chunks.GetSize() && State.Chunks[First]->GetSize() == 0)
            {
                ++First;
            }

            if (First == State.Chunks.GetSize() || !HasGlobals(Owner, State))
            {
                return;
            }

            Owner.Enter();

            for (UInt32 Match = First; Match < State.Chunks.GetSize(); ++Match)
            {
                if (const UInt32 Rows = State.Chunks[Match]->GetSize())
                {
                    Scan(Owner, State, Match, 0, Rows, Callback);
                }
            }

            Record(Owner, State);
            Owner.Leave();
        }

        /// \brief Hands every match to a callback, spread over the workers when it pays, a cascade one depth at a time.
        ///
        /// \param Owner    The storage the query belongs to.
        /// \param State    The query, whose fields are declared for the callback.
        /// \param Callback The callable, safe to call from many threads at once and writing only in place.
        template<typename Callable>
        ZY_INLINE static void Spread(Ref<Storage> Owner, Ref<Selection> State, Ref<Callable> Callback)
        {
            Spread(Owner, State, Errand(AddressOf(Visit<Callable>), AddressOf(Callback)));
        }

    private:

        /// The seconds of work left above which spreading pays for waking the workers.
        static constexpr Real64 kSpreadSeconds   = 12e-6;

        /// The seconds of work each share aims at, short enough to even out and long enough to be worth taking.
        static constexpr Real64 kShareSeconds    = 4e-6;

        /// The shares a spread walk cuts per thread at most, enough to even out what one thread was slow at.
        static constexpr UInt32 kSharesPerThread = 8;

        /// The workers a spread walk calls on at most.
        static constexpr UInt32 kMaxHelpers      = 63;

        /// The place one field is read from, spelled per field so a row loop can take one apart for each.
        template<typename Field>
        using Address = Ptr<Byte>;

        /// The instances one field steps per row, spelled per field for the same reason.
        template<typename Field>
        using Advance = UInt;

        /// \brief Represents where one field of a matched chunk is read from.
        struct Spot final
        {
            /// The one place every row reads the field from, when it does not step.
            Ptr<Byte> Fixed;

            /// The first byte of the field's run inside a page.
            UInt32    Offset;

            /// The instances the field steps per row, zero when it is read from one place.
            UInt32    Step;

            /// `true` when the field is read from the nearest ancestor, `false` otherwise.
            Bool      Climbs;

            /// \brief Gets where the field starts in a page, or the one place every row reads it from.
            ///
            /// \param Page The first byte of the page.
            /// \return The first byte.
            ZY_INLINE Ptr<Byte> Start(Ptr<Byte> Page) const
            {
                return Step ? Page + Offset : Fixed;
            }
        };

        /// \brief Represents the callback of a spread walk, handed a stretch of rows at a time whatever its type.
        struct Errand final
        {
            /// \brief The body of a walk made for one callback, as \ref Visit is.
            using Function = void (*)(Ref<Storage>, ConstRef<Selection>, ConstPtr<UInt64>, UInt32, UInt32, ConstPtr<void>);

            /// The body made for the callback.
            Function       Body;

            /// The callback, safe to call from many threads at once.
            ConstPtr<void> Callback;
        };

        /// \brief Specifies how the fields of a page step from one row to the next.
        enum class Stride : UInt8
        {
            Dense,   ///< Every field steps.
            Written, ///< The written fields step and the read ones stay in one place.
            Chunk,   ///< Each field steps as the chunk says.
            Climb,   ///< Each field steps as the chunk says, and the ancestor ones climb.
        };

        /// \brief Represents the loops of a walk for one list of fields, spelled out only with their positions.
        template<typename Positions, typename... Parts>
        struct Kernel;

        /// \brief Represents the loops of a walk for one list of fields, each known by its position in the callback.
        ///
        /// \tparam Index The position of each field.
        /// \tparam Parts The fields, in the order the callback takes them.
        template<UInt... Index, typename... Parts>
        struct Kernel<IntegerSequence<UInt, Index...>, Parts...> final
        {
            /// The number of fields.
            static constexpr UInt kCount = sizeof...(Parts);

            /// \brief Climbs the ancestor fields again for an entity below another parent than the last one.
            ///
            /// \param Owner The storage the query belongs to.
            /// \param State The query, naming the component of each field.
            /// \param Where The places each field of the chunk is read from.
            /// \param Actor The entity about to be handed over.
            /// \param Above The parent the fields last climbed from, which receives the entity's own.
            /// \param Bases The place each field reads from, which the ones that climb receive anew.
            template<typename... Pointers>
            ZY_INLINE static void Climb(
                Ref<Storage>         Owner,
                ConstRef<Selection>  State,
                ConstPtr<Spot>       Where,
                Handle               Actor,
                Ref<UInt32>          Above,
                Ref<Pointers>...     Bases)
            {
                const UInt32 Parent = Owner.mDirectory.GetParent(Actor.GetIndex());

                if (Parent != Above)
                {
                    Above = Parent;
                    ((Bases = Where[Index].Climbs ? FindAncestor(Owner, Parent, State.Fields[Index]) : Bases), ...);
                }
            }

            /// \brief Gets how many instances a field steps per row, as the way a page is walked says.
            ///
            /// \param Held The instances the field steps per row in the chunk.
            /// \return The instances, one for a field that steps and zero for one read from one place.
            template<Stride Mode, typename Field>
            ZY_INLINE static UInt Step(UInt Held)
            {
                if constexpr (Mode == Stride::Chunk || Mode == Stride::Climb)
                {
                    return Held;
                }
                else
                {
                    return Mode == Stride::Dense || Field::kWritten;
                }
            }

            /// \brief Works out where each field of one matched chunk is read from.
            ///
            /// \param Owner The storage the query belongs to.
            /// \param State The query, holding the source of each field per match.
            /// \param Match The position of the chunk among the matches.
            /// \param Into  Receives where each field is read from.
            /// \return The way the fields step from one row of the chunk to the next.
            static Stride Prepare(Ref<Storage> Owner, ConstRef<Selection> State, UInt32 Match, Ptr<Spot> Into)
            {
                constexpr Bool kTags[kCount + 1]   = { Parts::kTag..., false };
                constexpr Bool kWrites[kCount + 1] = { Parts::kWritten..., false };

                ConstRef<Chunk> Target = * State.Chunks[Match];

                Bool Dense     = true;
                Bool Invariant = true;
                Bool Climbing  = false;

                for (UInt32 Field = 0; Field < kCount; ++Field)
                {
                    const UInt16 Source = State.GetSource(Match, Field);
                    Ref<Spot>    Place  = Into[Field];

                    if (kTags[Field])
                    {
                        Place = Spot();
                        continue;
                    }

                    if (Source < Selection::kAncestor)
                    {
                        Place.Fixed  = nullptr;
                        Place.Offset = Target.GetColumns()[Source].Offset;
                        Place.Step   = 1;
                        Place.Climbs = false;
                        Invariant    = Invariant && kWrites[Field];
                        continue;
                    }

                    Place.Climbs = Source == Selection::kAncestor;
                    Place.Fixed  = Place.Climbs ? nullptr : Locate(Owner, Target, State.Fields[Field], Source);
                    Place.Offset = 0;
                    Place.Step   = 0;
                    Climbing     = Climbing || Place.Climbs;
                    Invariant    = Invariant && !kWrites[Field] && !Place.Climbs;
                    Dense        = false;
                }

                if (Dense)
                {
                    return Stride::Dense;
                }
                if (Invariant)
                {
                    return Stride::Written;
                }
                return Climbing ? Stride::Climb : Stride::Chunk;
            }

            /// \brief Hands the rows of a stretch of one matched chunk to a callback, page by page.
            ///
            /// \param Owner    The storage the query belongs to.
            /// \param State    The query whose matches are walked.
            /// \param Match    The position of the chunk among the matches.
            /// \param Begin    The first row of the stretch.
            /// \param End      The row past the last one.
            /// \param Callback The callable, handed each row.
            template<typename Callable>
            static void Scan(
                Ref<Storage>        Owner,
                ConstRef<Selection> State,
                UInt32              Match,
                UInt32              Begin,
                UInt32              End,
                Ref<Callable>       Callback)
            {
                ConstRef<Chunk> Target = * State.Chunks[Match];

                Spot         Where[kCount + 1];
                const Stride Mode = Prepare(Owner, State, Match, Where);

                // Page by page, each page's rows from where the stretch enters it to where it leaves.
                for (UInt32 Row = Begin; Row < End;)
                {
                    const UInt32      First   = Target.GetPlace(Row);
                    const UInt32      Last    = Min(First + (End - Row), Target.GetRows());
                    const Ptr<Byte>   Base    = Target.GetPage(Row);
                    const Ptr<Handle> Handles = Target.GetHandles(Row);

                    Ptr<Byte> Bases[kCount + 1];

                    for (UInt32 Field = 0; Field < kCount; ++Field)
                    {
                        Bases[Field] = Where[Field].Start(Base);
                    }

                    if (Mode == Stride::Dense)
                    {
                        Loop<Stride::Dense>(
                            Owner, Callback, State, Handles, Where, First, Last, Bases[Index]..., Where[Index].Step...);
                    }
                    else if (Mode == Stride::Written)
                    {
                        Loop<Stride::Written>(
                            Owner, Callback, State, Handles, Where, First, Last, Bases[Index]..., Where[Index].Step...);
                    }
                    else if ((Parts::kPointer || ...) && Mode == Stride::Climb)
                    {
                        Loop<Stride::Climb>(
                            Owner, Callback, State, Handles, Where, First, Last, Bases[Index]..., Where[Index].Step...);
                    }
                    else
                    {
                        Loop<Stride::Chunk>(
                            Owner, Callback, State, Handles, Where, First, Last, Bases[Index]..., Where[Index].Step...);
                    }
                    Row += Last - First;
                }
            }

            /// \brief Calls back for rows in the order given, a run of rows of one chunk at a time.
            ///
            /// \param Owner    The storage the query belongs to.
            /// \param State    The query whose matches are walked.
            /// \param Rows     The rows, each the match in the high half and the row in the low one.
            /// \param Callback The callable, which is handed one row at a time.
            template<typename Callable>
            static void Follow(
                Ref<Storage>        Owner,
                ConstRef<Selection> State,
                ConstSpan<UInt64>   Rows,
                Ref<Callable>       Callback)
            {
                const ConstPtr<UInt64> Last = Rows.GetData() + Rows.GetSize();

                for (ConstPtr<UInt64> Next = Rows.GetData(); Next != Last;)
                {
                    const UInt32 Match = static_cast<UInt32>(* Next >> 32);

                    Spot Where[kCount + 1];
                    Prepare(Owner, State, Match, Where);

                    Next = Chase(
                        Owner,
                        Callback,
                        State,
                        * State.Chunks[Match],
                        Where,
                        Next,
                        Last,
                        Where[Index].Fixed...,
                        Where[Index].Step...);
                }
            }

            /// \brief Calls back for the next rows while they share a chunk, each field held apart as in \ref Loop.
            ///
            /// \param Owner    The storage the query belongs to.
            /// \param Callback The callable, handed each row.
            /// \param State    The query whose matches are walked.
            /// \param Target   The chunk the first row sits in.
            /// \param Where    The places each field of the chunk is read from.
            /// \param Next     The first row, which the walk goes on from until one sits in another chunk.
            /// \param Last     The row past the last one.
            /// \param Bases    The one place each field is read from, or `nullptr` for the ones that step or climb.
            /// \param Steps    The instances each field steps per row.
            /// \return The first row that sits in another chunk, or the one past the last.
            template<typename Callable>
            ZY_INLINE static ConstPtr<UInt64> Chase(
                Ref<Storage>        Owner,
                Ref<Callable>       Callback,
                ConstRef<Selection> State,
                ConstRef<Chunk>     Target,
                ConstPtr<Spot>      Where,
                ConstPtr<UInt64>    Next,
                ConstPtr<UInt64>    Last,
                Address<Parts>...   Bases,
                Advance<Parts>...   Steps)
            {
                const UInt32 Match = static_cast<UInt32>(* Next >> 32);

                // The parent the ancestor fields last climbed from, which siblings sorted side by side share.
                UInt32    Above = ~0u;
                Ptr<Byte> Page  = nullptr;

                do
                {
                    const UInt32 Row = static_cast<UInt32>(* Next);

                    // Siblings mostly sit side by side too, so the page rarely changes from one row to the next.
                    if (const Ptr<Byte> Base = Target.GetPage(Row); Base != Page)
                    {
                        Page = Base;
                        ((Bases = Steps ? Base + Where[Index].Offset : Bases), ...);
                    }

                    const Handle Actor = Target.GetHandle(Row);

                    if constexpr ((Parts::kPointer || ...))
                    {
                        Climb(Owner, State, Where, Actor, Above, Bases...);
                    }

                    ZY_INLINE_CALL Call(
                        Owner,
                        Callback,
                        Actor,
                        Fetch<Parts>(Bases, Steps, Target.GetPlace(Row))...);
                }
                while (++Next != Last && static_cast<UInt32>(* Next >> 32) == Match);

                return Next;
            }

            /// \brief Calls back once per row, each field's start and step held apart so they stay in registers.
            ///
            /// \param Owner    The storage the query belongs to.
            /// \param Callback The callable, handed each row.
            /// \param State    The query whose matches are walked.
            /// \param Handles  The entities of the page.
            /// \param Where    The places each field of the chunk is read from.
            /// \param First    The first row of the page.
            /// \param Last     The row past the last one.
            /// \param Bases    The start of each field in the page, or the one place every row reads it from.
            /// \param Steps    The instances each field steps per row.
            template<Stride Mode, typename Callable>
            ZY_INLINE static void Loop(
                Ref<Storage>        Owner,
                Ref<Callable>       Callback,
                ConstRef<Selection> State,
                ConstPtr<Handle>    Handles,
                ConstPtr<Spot>      Where,
                UInt                First,
                UInt                Last,
                Address<Parts>...   Bases,
                Advance<Parts>...   Steps)
            {
                // The parent the ancestor fields last climbed from, which siblings share.
                UInt32 Above = ~0u;

                for (UInt Row = First; Row < Last; ++Row)
                {
                    if constexpr (Mode == Stride::Climb)
                    {
                        Climb(Owner, State, Where, Handles[Row], Above, Bases...);
                    }

                    ZY_INLINE_CALL Call(
                        Owner,
                        Callback,
                        Handles[Row],
                        Fetch<Parts>(Bases, Step<Mode, Parts>(Steps), Row)...);
                }
            }

            /// \brief Checks whether a prepared chunk carries every field a callback needs, as a reader requires.
            ///
            /// \param Where The places each field of the chunk is read from.
            /// \return `true` if every field it must be handed has a place, `false` otherwise.
            ZY_INLINE static Bool IsComplete(ConstPtr<Spot> Where)
            {
                return ((Parts::kPointer || Parts::kTag || Where[Index].Step || Where[Index].Fixed) && ...);
            }

            /// \brief Calls back for one row of a prepared chunk, as a reader does for each.
            ///
            /// \param Owner    The storage the entity lives in.
            /// \param Where    The places each field of the chunk is read from.
            /// \param Holder   The chunk the entity sits in.
            /// \param Actor    The entity, alive and matching.
            /// \param Row      The row the entity sits at in its chunk.
            /// \param Callback The callable, handed the entity's fields.
            template<typename Callable>
            ZY_INLINE static void Hand(
                Ref<Storage>    Owner,
                ConstPtr<Spot>  Where,
                ConstRef<Chunk> Holder,
                Handle          Actor,
                UInt32          Row,
                Ref<Callable>   Callback)
            {
                const Ptr<Byte> Base  = Holder.GetPage(Row);
                const UInt      Place = Holder.GetPlace(Row);

                Call(Owner, Callback, Actor, Fetch<Parts>(Where[Index].Start(Base), Where[Index].Step, Place)...);
            }
        };

        /// \brief Represents the rows of a spread walk still to hand out, drained by the caller and the workers.
        struct Pool final
        {
            /// The storage the query belongs to.
            Ptr<Storage>     Owner;

            /// The query whose matches are walked.
            Ptr<Selection>   State;

            /// The callback each share is walked with.
            Errand           Work;

            /// The next share to hand out.
            Atomic<UInt32>   Next;

            /// The rows of each share.
            UInt32           Grain;

            /// The number of shares.
            UInt32           Shares;

            /// The first row the shares cover.
            UInt32           First;

            /// The row past the last one they cover.
            UInt32           End;

            /// The rows of an ordered walk, sorted parents first, or `nullptr` for the matches laid end to end.
            ConstPtr<UInt64> Sorted;

            /// \brief Constructs the work of a spread walk, cut into shares of as many rows each.
            ///
            /// \param Owner  The storage the query belongs to.
            /// \param State  The query whose matches are walked.
            /// \param Work   The callback each share is walked with.
            /// \param Begin  The first row the shares cover.
            /// \param End    The row past the last one.
            /// \param Shares The number of shares to aim at, never zero.
            /// \param Sorted The rows of an ordered walk, or `nullptr` for the matches laid end to end.
            Pool(
                Ref<Storage>     Owner,
                Ref<Selection>   State,
                ConstRef<Errand> Work,
                UInt32           Begin,
                UInt32           End,
                UInt32           Shares,
                ConstPtr<UInt64> Sorted);

            /// \brief Takes the next share, when one is left, and holds what the calling thread changes in it apart.
            ///
            /// \param Begin Receives the first row of the share, when one is taken.
            /// \param Until Receives the row past the last one, when one is taken.
            /// \return `true` if a share was taken, `false` when none is left.
            Bool Take(Ref<UInt32> Begin, Ref<UInt32> Until);

            /// \brief Walks shares until none is left.
            void Drain();
        };

        /// \brief Hands every match to a callback, whatever its type, as the walk made for it asks.
        ///
        /// \param Owner The storage the query belongs to.
        /// \param State The query, whose fields are declared for the callback.
        /// \param Work  The callback.
        static void Spread(Ref<Storage> Owner, Ref<Selection> State, ConstRef<Errand> Work);

        /// \brief Finds the one place every row of a chunk reads a field from, when no column of its own holds it.
        ///
        /// \param Owner      The storage the query belongs to.
        /// \param Target     The chunk.
        /// \param Identifier The identifier of the component the field reads.
        /// \param Source     The source of the field, past the columns.
        /// \return The first byte of the value, or `nullptr` when nothing holds it.
        static Ptr<Byte> Locate(Ref<Storage> Owner, ConstRef<Chunk> Target, UInt32 Identifier, UInt16 Source);

        /// \brief Checks whether the world holds every singleton the query reads, without which it walks nothing.
        ///
        /// \param Owner The storage holding the world entity.
        /// \param State The query, listing the singletons it reads.
        /// \return `true` if the world entity holds them all, `false` otherwise.
        static Bool HasGlobals(Ref<Storage> Owner, ConstRef<Selection> State);

        /// \brief Marks the components a walk declared it writes, before its waiting changes move any row.
        ///
        /// \param Owner The storage the query belongs to.
        /// \param State The query just walked.
        static void Record(Ref<Storage> Owner, ConstRef<Selection> State);

        /// \brief Gets where the world entity keeps a component.
        ///
        /// \param Owner      The storage holding the world entity.
        /// \param Identifier The identifier of the component to find.
        /// \return The first byte of the value, or `nullptr` when the world holds none.
        static Ptr<Byte> GetSingleton(Ref<Storage> Owner, UInt32 Identifier);

        /// \brief Finds where the nearest entity up a chain keeps a component, held or lent.
        ///
        /// \param Owner      The storage holding the hierarchy.
        /// \param From       The slot to look at first, or zero for none.
        /// \param Identifier The identifier of the component to find.
        /// \return The first byte of the value, or `nullptr` when nothing up the chain carries it.
        ZY_INLINE static Ptr<Byte> FindAncestor(Ref<Storage> Owner, UInt32 From, UInt32 Identifier)
        {
            // The first one nearly always holds it, so only the climb past it is a call.
            if (From)
            {
                ConstRef<Directory::Slot> Entry = Owner.mDirectory[From];

                if (const SInt16 Column = Entry.Holder->Find(Identifier); Column >= 0)
                {
                    return const_cast<Ptr<Byte>>(Entry.Holder->At(Column, Entry.Row));
                }
            }

            UInt32 Cursor = From;
            return const_cast<Ptr<Byte>>(Owner.mDirectory.FindAncestor(Cursor, Identifier));
        }

        /// \brief Gets the time on a steady clock.
        ///
        /// \return The seconds since an arbitrary start.
        static Real64 GetTime();

        /// \brief Hands a stretch of rows to a callback, out of the sorted rows of an ordered walk or the matches.
        ///
        /// \param Owner  The storage the query belongs to.
        /// \param State  The query, whose offsets are laid out when the rows are not sorted.
        /// \param Sorted The rows of an ordered walk, sorted parents first, or `nullptr` for the matches.
        /// \param Begin  The first row of the stretch.
        /// \param End    The row past the last one.
        /// \param Target The callable, handed each row.
        template<typename Callable>
        static void Visit(
            Ref<Storage>        Owner,
            ConstRef<Selection> State,
            ConstPtr<UInt64>    Sorted,
            UInt32              Begin,
            UInt32              End,
            ConstPtr<void>      Target)
        {
            Ref<Callable> Callback = * static_cast<Ptr<Callable>>(const_cast<Ptr<void>>(Target));

            if (Sorted)
            {
                const ConstSpan Rows(Sorted + Begin, End - Begin);

                Plan<Callable>::template Apply<Kernel>::Follow(Owner, State, Rows, Callback);
                return;
            }

            // The matches laid end to end, each walked from where the stretch enters it to where it leaves.
            for (UInt32 Match = FindMatch(State, Begin); Begin < End; ++Match)
            {
                const UInt32 Start = State.Offsets[Match];
                const UInt32 Stop  = Min(End, State.Offsets[Match + 1]);

                if (Stop > Begin)
                {
                    Scan(Owner, State, Match, Begin - Start, Stop - Start, Callback);
                }
                Begin = Stop;
            }
        }

        /// \brief Finds the match a row of the matches laid end to end falls in.
        ///
        /// \param State The query, whose offsets are laid out.
        /// \param Row   The row, counted across the matches laid end to end.
        /// \return The position of the last match starting at or before the row.
        static UInt32 FindMatch(ConstRef<Selection> State, UInt32 Row);

        /// \brief Hands a stretch of rows to a callback on this thread, timing it.
        ///
        /// \param Owner  The storage the query belongs to.
        /// \param State  The query, whose offsets are laid out when the rows are not sorted.
        /// \param Begin  The first row of the stretch.
        /// \param End    The row past the last one, which is past the first.
        /// \param Work   The callback, handed each row.
        /// \param Sorted The rows of an ordered walk, sorted parents first, or `nullptr` for the matches.
        /// \return The seconds one row took.
        static Real64 Measure(
            Ref<Storage>        Owner,
            ConstRef<Selection> State,
            UInt32              Begin,
            UInt32              End,
            ConstRef<Errand>    Work,
            ConstPtr<UInt64>    Sorted = nullptr);

        /// \brief Spreads a stretch of rows over the caller and the compute workers, in shares of a few microseconds.
        ///
        /// \param Owner  The storage the query belongs to.
        /// \param State  The query, whose cost per row is known and whose offsets are laid out when not sorted.
        /// \param Begin  The first row of the stretch.
        /// \param End    The row past the last one.
        /// \param Work   The callback, thread-safe and changing only its own entity.
        /// \param Sorted The rows of an ordered walk, sorted parents first, or `nullptr` for the matches.
        /// \return The seconds one row took on the share the caller timed.
        static Real64 Distribute(
            Ref<Storage>     Owner,
            Ref<Selection>   State,
            UInt32           Begin,
            UInt32           End,
            ConstRef<Errand> Work,
            ConstPtr<UInt64> Sorted = nullptr);

        /// \brief Gets how many shares a spread walk cuts its rows into.
        ///
        /// \param State   The query, whose cost per row is known.
        /// \param Rows    The number of rows, never zero.
        /// \param Threads The threads that drain the shares, the caller included.
        /// \return The number of shares, never zero.
        static UInt32 GetShares(ConstRef<Selection> State, UInt32 Rows, UInt32 Threads);

        /// \brief Hands a stretch of rows to a callback, spread when the cost of a row says it pays, and times it.
        ///
        /// \param Owner  The storage the query belongs to.
        /// \param State  The query, whose offsets are laid out when the rows are not sorted.
        /// \param Begin  The first row of the stretch.
        /// \param End    The row past the last one, which is past the first.
        /// \param Work   The callback, thread-safe and changing only its own entity.
        /// \param Sorted The rows of an ordered walk, sorted parents first, or `nullptr` for the matches.
        static void Dispatch(
            Ref<Storage>     Owner,
            Ref<Selection>   State,
            UInt32           Begin,
            UInt32           End,
            ConstRef<Errand> Work,
            ConstPtr<UInt64> Sorted = nullptr);

        /// \brief Hands every match to a callback parents first, each depth spread over the workers when it pays.
        ///
        /// \param Owner The storage the query belongs to.
        /// \param State The query, which is ordered.
        /// \param Work  The callback, reading only what the depths above it wrote and writing only in place.
        static void Cascade(Ref<Storage> Owner, Ref<Selection> State, ConstRef<Errand> Work);

        /// \brief Sorts the rows of every match parents first, unless the last order still holds.
        ///
        /// \param Owner The storage holding the hierarchy.
        /// \param State The query, which keeps the sorted rows and where each depth ends.
        static void Sort(Ref<Storage> Owner, Ref<Selection> State);

        /// \brief Checks whether the rows an ordered walk sorted last are still where they were and as deep.
        ///
        /// \param Owner The storage holding the hierarchy.
        /// \param State The query, holding the version each match had when its rows were sorted.
        /// \return `true` if no row was put in or taken out and no link changed since, `false` otherwise.
        static Bool IsSorted(Ref<Storage> Owner, ConstRef<Selection> State);

        /// \brief Hands the rows of a stretch of one matched chunk to a callback, through the loops for its fields.
        ///
        /// \param Owner    The storage the query belongs to.
        /// \param State    The query whose matches are walked.
        /// \param Match    The position of the chunk among the matches.
        /// \param Begin    The first row of the stretch.
        /// \param End      The row past the last one.
        /// \param Callback The callable, handed each row.
        template<typename Callable>
        ZY_INLINE static void Scan(
            Ref<Storage>        Owner,
            ConstRef<Selection> State,
            UInt32              Match,
            UInt32              Begin,
            UInt32              End,
            Ref<Callable>       Callback)
        {
            Plan<Callable>::template Apply<Kernel>::Scan(Owner, State, Match, Begin, End, Callback);
        }

        /// \brief Gets what a field hands the callback for one row.
        ///
        /// \param Base The first instance in the page, or the one place every row reads it from.
        /// \param Step The instances it steps per row, one or zero.
        /// \param Row  The row within the page.
        /// \return The value, a pointer to it, or a fresh tag.
        template<typename Field>
        ZY_INLINE static decltype(auto) Fetch(Ptr<Byte> Base, UInt Step, UInt Row)
        {
            if constexpr (Field::kTag)
            {
                return StripAll<typename Field::Value>();
            }
            else
            {
                using Value = typename Field::Value;

                const Ptr<Value> Where = reinterpret_cast<Ptr<Value>>(Base) + Row * Step;

                if constexpr (Field::kPointer)
                {
                    return Where;
                }
                else
                {
                    return static_cast<Ref<Value>>(* Where);
                }
            }
        }

        /// \brief Calls back for one entity, handing it first when the callback asks for it.
        ///
        /// \param Owner     The storage the entity lives in.
        /// \param Callback  The callable, handed the fields.
        /// \param Actor     The entity the fields belong to.
        /// \param Arguments The value or pointer of each field, in the callback's order.
        template<typename Callable, typename... Values>
        ZY_INLINE static void Call(
            Ref<Storage>      Owner,
            Ref<Callable>     Callback,
            Handle            Actor,
            AnyRef<Values>... Arguments)
        {
            if constexpr (Plan<Callable>::kEntity)
            {
                ZY_INLINE_CALL Callback(Entity(AddressOf(Owner), Actor), Forward<Values>(Arguments)...);
            }
            else
            {
                ZY_INLINE_CALL Callback(Forward<Values>(Arguments)...);
            }
        }
    };
}