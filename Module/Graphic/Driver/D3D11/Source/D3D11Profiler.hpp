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

#include "D3D11Device.hpp"
#include <dxgi1_4.h>

#if defined(ZY_PROFILE_BACKEND_TRACY)
#include <tracy/TracyD3D11.hpp>
#endif

// -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
// [   CODE   ]
// -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

namespace ZyGraphic::D3D11
{
    /// \brief Represents what times the passes, for the profiler and for the statistics the driver hands out.
    class Profiler final
    {
    public:

        /// \brief Constructs a profiler that times nothing until \ref Initialize.
        Profiler();

        /// \brief Closes any open zone and destroys the profiler context.
        ~Profiler();

        /// \brief Creates the profiler context for the device.
        ///
        /// \param Device The device the zones are timed on, and whose context they are recorded into.
        void Initialize(ConstRef<Device> Device);

        /// \brief Counts a draw into the pass that is open.
        ///
        /// \param Topology  The topology the draw assembles.
        /// \param Count     The number of vertices or indices of one instance.
        /// \param Instances The number of instances drawn.
        void Record(D3D11_PRIMITIVE_TOPOLOGY Topology, UInt32 Count, UInt32 Instances);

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
            /// The query telling the rate of the timestamps, and whether they can be trusted.
            ComPtr<ID3D11Query>           Clock;

            /// The timestamps, two for each pass.
            Sequence<ComPtr<ID3D11Query>> Stamps;

            /// The passes measured, empty once the frame was answered.
            Sequence<Statistics::Section> Passes;
        };

        /// \brief The number of frames measured at once, enough that a slot is answered before it is used again.
        static constexpr UInt32 kFrames = 4;

        /// \brief Records a timestamp, creating its query the first time.
        ///
        /// \param Frame The frame the timestamp belongs to.
        /// \param Index The position of the timestamp in the frame.
        void Stamp(Ref<Frame> Frame, UInt Index);

        /// \brief Turns a frame into the statistics once its queries have answered.
        ///
        /// \param Frame The frame to read, which gives its passes away once answered.
        void Resolve(Ref<Frame> Frame);

    private:

        // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
        // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

        ConstPtr<Device>                     mDevice;
        ComPtr<IDXGIAdapter3>                mAdapter;
        Array<Frame, kFrames>                mFrames;
        UInt32                               mCursor;
        Statistics                           mStatistics;

#if defined(ZY_PROFILE_BACKEND_TRACY)
        TracyD3D11Ctx                        mContext;
        ZY_ALIGN(tracy::D3D11ZoneScope) Byte mZone[sizeof(tracy::D3D11ZoneScope)];
        Bool                                 mOpened;
#endif
    };
}