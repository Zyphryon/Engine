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

#include "Types.hpp"

// -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
// [   CODE   ]
// -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

namespace ZyJob
{
    /// \brief Represents one lane's runtime state, the jobs queued on it and the workers that drain them.
    class Executor final
    {
    public:

        /// \brief Starts the workers that drain this executor.
        ///
        /// \param Count The number of worker threads to run.
        /// \param Body  The thread body, copied once per worker and handed a stop token.
        template<typename Function>
        void Start(UInt32 Count, ConstRef<Function> Body)
        {
            mThreads.Reserve(Count);

            for (UInt32 Worker = 0; Worker < Count; ++Worker)
            {
                mThreads.Append(Body);
            }
        }

        /// \brief Asks every worker to stop and waits for them to leave.
        ///
        /// \param Barrier The scheduler's mutex the workers wait under, which the caller must not hold.
        void Stop(Ref<Mutex> Barrier);

        /// \brief Appends a slot to the tail of the queue.
        ///
        /// \param Value The slot to enqueue.
        /// \return `true` if a worker has to be woken for it, `false` if one still looking for work takes it.
        ZY_INLINE Bool Push(Slot Value)
        {
            if (mQueue.IsFull())
            {
                mQueue.Compact();
            }
            mQueue.Append(Value);
            mBacklog.store(static_cast<UInt32>(mQueue.GetSize()), std::memory_order_relaxed);

            return mQueue.GetSize() > mSeekers.load(std::memory_order_relaxed);
        }

        /// \brief Removes the slot at the head of the queue.
        ///
        /// \return The dequeued slot, or `0` if the executor is empty.
        ZY_INLINE Slot Pop()
        {
            if (mQueue.IsEmpty())
            {
                return 0;
            }

            const Slot Value = mQueue.Peek();
            mQueue.Pop();

            // Rewinding once the queue runs dry keeps compaction for the rare queue that never empties.
            if (mQueue.IsEmpty())
            {
                mQueue.Clear();
            }
            mBacklog.store(static_cast<UInt32>(mQueue.GetSize()), std::memory_order_relaxed);
            return Value;
        }

        /// \brief Checks whether the executor holds no queued job.
        ///
        /// \return `true` if nothing is queued, otherwise `false`.
        ZY_INLINE Bool IsEmpty() const
        {
            return mQueue.IsEmpty();
        }

        /// \brief Gets how many jobs are queued.
        ///
        /// \return The number of slots waiting to be taken.
        ZY_INLINE UInt GetSize() const
        {
            return mQueue.GetSize();
        }

        /// \brief Forgets every queued job without running it.
        ZY_INLINE void Clear()
        {
            mQueue.Clear();
            mBacklog.store(0, std::memory_order_relaxed);
        }

        /// \brief Looks for queued work for a moment, which a worker does before each \ref Await.
        ZY_INLINE void Seek()
        {
            mSeekers.fetch_add(1, std::memory_order_relaxed);

            for (UInt32 Look = 0; Look < kMaxLooks && mBacklog.load(std::memory_order_relaxed) == 0; ++Look)
            {
                Thread::Pause();
            }
        }

        /// \brief Wakes one worker after a job was queued.
        ZY_INLINE void Signal()
        {
            mGate.Signal();
        }

        /// \brief Blocks the calling worker until the executor has work or it is asked to stop.
        ///
        /// \param Barrier   The held lock, released while parked.
        /// \param Condition The predicate that ends the wait.
        template<typename Predicate>
        ZY_INLINE void Await(Ref<Lock> Barrier, AnyRef<Predicate> Condition)
        {
            mSeekers.fetch_sub(1, std::memory_order_relaxed);
            mGate.Wait(Barrier, Forward<Predicate>(Condition));
        }

        /// \brief Gets how many workers back this executor.
        ///
        /// \return The number of worker threads, which is `0` for an executor drained by the main thread.
        ZY_INLINE UInt32 GetConcurrency() const
        {
            return static_cast<UInt32>(mThreads.GetSize());
        }

    private:

        /// \brief The looks a worker takes at an empty queue before it is parked.
        static constexpr UInt32 kMaxLooks = 2000;

    private:

        // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
        // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

        Spool<Slot, kMaxJobs> mQueue;
        Atomic<UInt32>        mBacklog;
        Atomic<UInt32>        mSeekers;
        Gate                  mGate;
        Sequence<Thread>      mThreads;
    };
}