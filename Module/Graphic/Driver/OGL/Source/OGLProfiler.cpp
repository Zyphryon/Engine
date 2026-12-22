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

#include "OGLProfiler.hpp"

// -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
// [   CODE   ]
// -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

namespace ZyGraphic::OGL
{
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    Profiler::Profiler()
        : mCursor  { 0 },
          mEnabled { false }
#if defined(ZY_PROFILE_BACKEND_TRACY) && !defined(ZY_PLATFORM_WEB)
        , mOpened  { false }
#endif
    {
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    void Profiler::Initialize(ConstRef<Device> Device)
    {
        // The GPU is timed through queries, which an ES context or a browser may not have.
        mEnabled = Device.Has(Feature::TimerQuery);

        if (!mEnabled)
        {
            LOG_W("Graphics: The context has no timer queries, so the GPU is not timed");
        }

#if defined(ZY_PROFILE_BACKEND_TRACY) && !defined(ZY_PLATFORM_WEB)
        if (mEnabled)
        {
            TracyGpuContext;
        }
#endif
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    void Profiler::Record(GLenum Topology, UInt32 Count, UInt32 Instances)
    {
        Ref<Statistics::Section> Pass = mFrames[mCursor].Passes.GetBack();
        Pass.Batches   += 1;
        Pass.Instances += Instances;

        if (Topology == GL_TRIANGLES)
        {
            Pass.Triangles += Count / 3 * Instances;
        }
        else if (Topology == GL_TRIANGLE_STRIP && Count > 2)
        {
            Pass.Triangles += (Count - 2) * Instances;
        }
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    void Profiler::Open(Text Name)
    {
        Ref<Frame> Frame = mFrames[mCursor];
        Frame.Passes.Append().Name = Name;

        if (mEnabled)
        {
            if (Frame.Queries.GetSize() < Frame.Passes.GetSize())
            {
                glGenQueries(1, AddressOf(Frame.Queries.Append()));
            }
            glBeginQuery(GL_TIME_ELAPSED, Frame.Queries[Frame.Passes.GetSize() - 1]);
        }

#if defined(ZY_PROFILE_BACKEND_TRACY) && !defined(ZY_PLATFORM_WEB)
        ZY_ASSERT(!mOpened, "A render pass was prepared while another was still open");

        if (!mEnabled)
        {
            return;
        }

        static constexpr Char kZone[] = "OGL::Driver::Prepare";

        Construct<tracy::GpuCtxScope>(
            reinterpret_cast<Ptr<tracy::GpuCtxScope>>(mZone),
            static_cast<UInt32>(__LINE__),
            __FILE__,
            sizeof(__FILE__) - 1,
            kZone,
            sizeof(kZone) - 1,
            Name.GetData(),
            Name.GetSize(),
            true);
        mOpened = true;
#endif
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    void Profiler::Close()
    {
        if (mEnabled)
        {
            glEndQuery(GL_TIME_ELAPSED);
        }

#if defined(ZY_PROFILE_BACKEND_TRACY) && !defined(ZY_PLATFORM_WEB)
        if (mOpened)
        {
            Destruct(* reinterpret_cast<Ptr<tracy::GpuCtxScope>>(mZone));
            mOpened = false;
        }
#endif
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    ConstRef<Statistics> Profiler::Collect()
    {
        if (!mFrames[mCursor].Passes.IsEmpty())
        {
            mCursor = (mCursor + 1) % kFrames;
        }

        // The next slot holds the oldest frame, which is given up when the GPU has not finished it by now.
        Resolve(mFrames[mCursor]);
        mFrames[mCursor].Passes.Clear();

#if defined(ZY_PROFILE_BACKEND_TRACY) && !defined(ZY_PLATFORM_WEB)
        if (mEnabled)
        {
            TracyGpuCollect;
        }
#endif

        return mStatistics;
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    void Profiler::Resolve(Ref<Frame> Frame)
    {
        if (Frame.Passes.IsEmpty())
        {
            return;
        }

        if (mEnabled)
        {
            // Queries are answered in order, so the last one stands for all of them.
            GLuint Ready = GL_FALSE;
            glGetQueryObjectuiv(Frame.Queries[Frame.Passes.GetSize() - 1], GL_QUERY_RESULT_AVAILABLE, AddressOf(Ready));

            if (!Ready)
            {
                return;
            }

            for (UInt Index = 0; Index < Frame.Passes.GetSize(); ++Index)
            {
                GLuint Elapsed = 0;
                glGetQueryObjectuiv(Frame.Queries[Index], GL_QUERY_RESULT, AddressOf(Elapsed));

                Frame.Passes[Index].Time = static_cast<Real64>(Elapsed) / 1'000'000.0;
            }
        }

        Swap(mStatistics.Passes, Frame.Passes);
    }
}