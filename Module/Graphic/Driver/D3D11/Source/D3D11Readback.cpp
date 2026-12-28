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

#include "D3D11Readback.hpp"
#include "Zyphryon.Graphic/Metadata.hpp"

// -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
// [   CODE   ]
// -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

namespace ZyGraphic::D3D11
{
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    void Readback::Copy(ConstRef<Device> Device, Ptr<ID3D11Resource> Source, TextureFormat Format)
    {
        Ref<Request> Request = mRequests.Append();

        ComPtr<ID3D11Texture2D> Texture;

        if (!Source || !Check(Source->QueryInterface(IID_PPV_ARGS(Texture.GetAddressOf()))))
        {
            return;
        }

        ZY_ASSERT(GetTextureMetadata(Format).IsSampler(), "Only a color texture is read back");
        ZY_ASSERT(!GetTextureMetadata(Format).IsCompressed(), "A compressed texture is not read back");

        D3D11_TEXTURE2D_DESC Description;
        Texture->GetDesc(AddressOf(Description));
        Description.MipLevels      = 1;
        Description.ArraySize      = 1;
        Description.Usage          = D3D11_USAGE_STAGING;
        Description.BindFlags      = 0;
        Description.CPUAccessFlags = D3D11_CPU_ACCESS_READ;
        Description.MiscFlags      = 0;

        if (!Check(Device.GetHandle()->CreateTexture2D(AddressOf(Description), nullptr, Request.Memory.GetAddressOf())))
        {
            return;
        }

        Request.Result.Width  = static_cast<UInt16>(Description.Width);
        Request.Result.Height = static_cast<UInt16>(Description.Height);
        Request.Result.Format = Format;

        Device.GetContext()->CopySubresourceRegion(Request.Memory.Get(), 0, 0, 0, 0, Texture.Get(), 0, nullptr);

        // A frame that presents nothing would leave the copy queued on the CPU, and never be answered.
        Device.GetContext()->Flush();
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    void Readback::Collect(ConstRef<Device> Device, Ref<Sequence<Capture>> Output)
    {
        // Pixels a receiver only looked at come back with the frame, for a later read to fill.
        for (Ref<Capture> Capture : Output)
        {
            if (Capture.Data && mPixels.GetSize() < kMaxSpares)
            {
                mPixels.Append(Move(Capture.Data));
            }
        }
        Output.Clear();

        while (!mRequests.IsEmpty() && Resolve(Device, mRequests[0]))
        {
            Output.Append(Move(mRequests[0].Result));
            mRequests.Remove(0);
        }
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    Blob Readback::Allocate(UInt32 Size)
    {
        while (!mPixels.IsEmpty())
        {
            Blob Pixels = Move(mPixels.GetBack());
            mPixels.RemoveLast();

            if (Pixels.GetSize() == Size)
            {
                return Pixels;
            }
        }
        return Blob::Allocate<Byte>(Size);
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    Bool Readback::Resolve(ConstRef<Device> Device, Ref<Request> Request)
    {
        if (!Request.Memory)
        {
            return true;
        }

        constexpr UINT           Flags = D3D11_MAP_FLAG_DO_NOT_WAIT;
        D3D11_MAPPED_SUBRESOURCE Mapping;

        const HRESULT Result = Device.GetContext()->Map(
            Request.Memory.Get(), 0, D3D11_MAP_READ, Flags, AddressOf(Mapping));

        if (Result == DXGI_ERROR_WAS_STILL_DRAWING)
        {
            return false;
        }

        // A lost device maps nothing, and the capture is handed over without pixels.
        if (!Check(Result))
        {
            return true;
        }

        D3D11_TEXTURE2D_DESC Description;
        Request.Memory->GetDesc(AddressOf(Description));

        Ref<Capture> Capture = Request.Result;
        const UInt32 Pitch   = GetLevelPitch(Capture.Format, Capture.Width, 0);

        Capture.Data = Allocate(Pitch * Capture.Height);

        for (UInt Row = 0; Row < Capture.Height; ++Row)
        {
            const ConstPtr<Byte> Source = static_cast<ConstPtr<Byte>>(Mapping.pData) + Row * Mapping.RowPitch;
            const Ptr<Byte>      Target = Capture.Data.GetData() + Row * Pitch;

            // The display keeps its bytes as BGRA, which no format of the engine names.
            if (Description.Format == DXGI_FORMAT_B8G8R8A8_UNORM)
            {
                const ConstPtr<UInt32> Input  = reinterpret_cast<ConstPtr<UInt32>>(Source);
                const Ptr<UInt32>      Output = reinterpret_cast<Ptr<UInt32>>(Target);

                for (UInt32 Column = 0; Column < Capture.Width; ++Column)
                {
                    const UInt32 Pixel = Input[Column];
                    Output[Column] = (Pixel & 0xFF00FF00) | ((Pixel >> 16) & 0xFF) | ((Pixel & 0xFF) << 16);
                }
            }
            else
            {
                Blit(Target, Pitch, Source);
            }
        }

        Device.GetContext()->Unmap(Request.Memory.Get(), 0);
        return true;
    }
}