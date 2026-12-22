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

#include "D3D11Profiler.hpp"

// -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
// [   CODE   ]
// -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

namespace ZyGraphic::D3D11
{
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    Profiler::Profiler()
        : mDevice  { nullptr },
          mCursor  { 0 }
#if defined(ZY_PROFILE_BACKEND_TRACY)
        , mContext { nullptr },
          mOpened  { false }
#endif
    {
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    Profiler::~Profiler()
    {
#if defined(ZY_PROFILE_BACKEND_TRACY)
        Close();

        if (mContext)
        {
            TracyD3D11Destroy(mContext);
        }
#endif
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    void Profiler::Initialize(ConstRef<Device> Device)
    {
        mDevice = AddressOf(Device);

        ComPtr<IDXGIDevice>  Interface;
        ComPtr<IDXGIAdapter> Adapter;

        // Only DXGI 1.4 tells the memory in use, so the adapter stays empty on an older system.
        if (Check(Device.GetHandle()->QueryInterface(IID_PPV_ARGS(Interface.GetAddressOf()))))
        {
            Check(Interface->GetAdapter(Adapter.GetAddressOf()));
            Adapter.As<IDXGIAdapter3>(AddressOf(mAdapter));
        }

        for (Ref<Frame> Entry : mFrames)
        {
            const CD3D11_QUERY_DESC Description(D3D11_QUERY_TIMESTAMP_DISJOINT);
            Check(Device.GetHandle()->CreateQuery(AddressOf(Description), Entry.Clock.GetAddressOf()));
        }

#if defined(ZY_PROFILE_BACKEND_TRACY)
        mContext = TracyD3D11Context(Device.GetHandle(), Device.GetContext());
#endif
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    void Profiler::Record(D3D11_PRIMITIVE_TOPOLOGY Topology, UInt32 Count, UInt32 Instances)
    {
        Ref<Statistics::Section> Pass = mFrames[mCursor].Passes.GetBack();
        Pass.Batches   += 1;
        Pass.Instances += Instances;

        if (Topology == D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST)
        {
            Pass.Triangles += Count / 3 * Instances;
        }
        else if (Topology == D3D11_PRIMITIVE_TOPOLOGY_TRIANGLESTRIP && Count > 2)
        {
            Pass.Triangles += (Count - 2) * Instances;
        }
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    void Profiler::Open(Text Name)
    {
        Ref<Frame> Frame = mFrames[mCursor];

        if (Frame.Passes.IsEmpty())
        {
            mDevice->GetContext()->Begin(Frame.Clock.Get());
        }

        Frame.Passes.Append().Name = Name;
        Stamp(Frame, Frame.Passes.GetSize() * 2 - 2);

#if defined(ZY_PROFILE_BACKEND_TRACY)
        ZY_ASSERT(!mOpened, "A render pass was prepared while another was still open");

        static constexpr Char kZone[] = "D3D11::Driver::Prepare";

        Construct<tracy::D3D11ZoneScope>(
            reinterpret_cast<Ptr<tracy::D3D11ZoneScope>>(mZone),
            mContext,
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
        // Nothing is open when the profiler closes for the last time.
        if (Ref<Frame> Frame = mFrames[mCursor]; !Frame.Passes.IsEmpty())
        {
            Stamp(Frame, Frame.Passes.GetSize() * 2 - 1);
        }

#if defined(ZY_PROFILE_BACKEND_TRACY)
        if (mOpened)
        {
            Destruct(* reinterpret_cast<Ptr<tracy::D3D11ZoneScope>>(mZone));
            mOpened = false;
        }
#endif
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    ConstRef<Statistics> Profiler::Collect()
    {
        if (Ref<Frame> Frame = mFrames[mCursor]; !Frame.Passes.IsEmpty())
        {
            mDevice->GetContext()->End(Frame.Clock.Get());
            mCursor = (mCursor + 1) % kFrames;
        }

        // The next slot holds the oldest frame, which is given up when the GPU has not finished it by now.
        Resolve(mFrames[mCursor]);
        mFrames[mCursor].Passes.Clear();

#if defined(ZY_PROFILE_BACKEND_TRACY)
        TracyD3D11Collect(mContext);
#endif

        return mStatistics;
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    void Profiler::Stamp(Ref<Frame> Frame, UInt Index)
    {
        if (Index == Frame.Stamps.GetSize())
        {
            const CD3D11_QUERY_DESC Description(D3D11_QUERY_TIMESTAMP);
            Check(mDevice->GetHandle()->CreateQuery(AddressOf(Description), Frame.Stamps.Append().GetAddressOf()));
        }
        mDevice->GetContext()->End(Frame.Stamps[Index].Get());
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    void Profiler::Resolve(Ref<Frame> Frame)
    {
        if (Frame.Passes.IsEmpty())
        {
            return;
        }

        // Asked without a flush, so a query that has not answered costs nothing.
        const auto Fetch = [this]<typename Type>(ConstRef<ComPtr<ID3D11Query>> Query, Ref<Type> Output)
        {
            constexpr UINT Flags = D3D11_ASYNC_GETDATA_DONOTFLUSH;
            return mDevice->GetContext()->GetData(Query.Get(), AddressOf(Output), sizeof(Type), Flags) == S_OK;
        };

        D3D11_QUERY_DATA_TIMESTAMP_DISJOINT Clock;

        if (!Fetch(Frame.Clock, Clock))
        {
            return;
        }

        const Real64 Rate = 1000.0 / static_cast<Real64>(Clock.Frequency);

        for (UInt Index = 0; Index < Frame.Passes.GetSize(); ++Index)
        {
            UINT64 Start;
            UINT64 Stop;

            if (!Fetch(Frame.Stamps[Index * 2], Start) || !Fetch(Frame.Stamps[Index * 2 + 1], Stop))
            {
                return;
            }
            Frame.Passes[Index].Time = static_cast<Real64>(Stop - Start) * Rate;
        }

        // The GPU changed its clock midway through a disjoint frame, so its times mean nothing.
        if (!Clock.Disjoint)
        {
            Swap(mStatistics.Passes, Frame.Passes);
        }

        constexpr DXGI_MEMORY_SEGMENT_GROUP Group = DXGI_MEMORY_SEGMENT_GROUP_LOCAL;
        DXGI_QUERY_VIDEO_MEMORY_INFO        Info;

        if (mAdapter && SUCCEEDED(mAdapter->QueryVideoMemoryInfo(0, Group, AddressOf(Info))))
        {
            mStatistics.Memory = static_cast<UInt32>(Info.CurrentUsage >> 20);
            mStatistics.Budget = static_cast<UInt32>(Info.Budget >> 20);
        }
    }
}