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

#include "OGLDevice.hpp"
#include "OGLCommon.hpp"

#if defined(ZY_PROFILE_BACKEND_TRACY) && !defined(ZY_PLATFORM_WEB)
#include <tracy/TracyOpenGL.hpp>
#endif

// -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
// [   CODE   ]
// -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

namespace ZyGraphic::OGL
{
    /// \brief Represents what times the passes, for the profiler and for the statistics the driver hands out.
    class Profiler final
    {
    public:

        /// \brief Constructs a profiler that times nothing until \ref Initialize.
        Profiler();

        /// \brief Creates the profiler context for the current OpenGL context, where it can time the GPU.
        ///
        /// \param Device The device of the context, which must offer timer queries for the GPU to be timed.
        void Initialize(ConstRef<Device> Device);

        /// \brief Counts a draw into the pass that is open.
        ///
        /// \param Topology  The topology the draw assembles.
        /// \param Count     The number of vertices or indices of one instance.
        /// \param Instances The number of instances drawn.
        void Record(GLenum Topology, UInt32 Count, UInt32 Instances);

        /// \brief Opens the zone a pass is timed by.
        ///
        /// \param Name The name the zone is shown with.
        void Open(Text Name);

        /// \brief Closes the zone opened by \ref Open, if any.
        void Close();

        /// \brief Ends the frame and gathers whatever the timing queries have answered.
        ///
        /// \return The statistics of the last frame answered, empty before the first is.
        ConstRef<Statistics> Collect();

    private:

        /// \brief Holds the queries of one frame and the passes they time.
        struct Frame final
        {
            /// The queries, one for each pass, or none when the GPU cannot be timed.
            Sequence<GLuint>              Queries;

            /// The passes measured, empty once the frame was answered.
            Sequence<Statistics::Section> Passes;
        };

        /// \brief The number of frames measured at once, enough that a slot is answered before it is used again.
        static constexpr UInt32 kFrames = 4;

        /// \brief Turns a frame into the statistics once its queries have answered.
        ///
        /// \param Frame The frame to read, which gives its passes away once answered.
        void Resolve(Ref<Frame> Frame);

    private:

        // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
        // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

        Array<Frame, kFrames>             mFrames;
        UInt32                            mCursor;
        Bool                              mEnabled;
        Statistics                        mStatistics;

#if defined(ZY_PROFILE_BACKEND_TRACY) && !defined(ZY_PLATFORM_WEB)
        ZY_ALIGN(tracy::GpuCtxScope) Byte mZone[sizeof(tracy::GpuCtxScope)];
        Bool                              mOpened;
#endif
    };
}