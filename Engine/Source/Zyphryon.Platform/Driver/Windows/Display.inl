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

#include <windows.h>
#include <shellscalingapi.h>

// -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
// [   CODE   ]
// -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

namespace ZyPlatform
{
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    static BOOL CALLBACK OnEnumerateMonitor(HMONITOR Handle, HDC, LPRECT, LPARAM Context)
    {
        const Ptr<Sequence<Monitor>> Output = reinterpret_cast<Ptr<Sequence<Monitor>>>(Context);

        MONITORINFOEXW Info { };
        Info.cbSize = sizeof(Info);

        if (::GetMonitorInfoW(Handle, AddressOf(Info)))
        {
            Ref<Monitor> Monitor = Output->Append(Handle);
            Monitor.SetName(Str::ConvertFromUTF16(StrConvert(Info.szDevice)));
            Monitor.SetArea(IntRect(Info.rcMonitor.left,  Info.rcMonitor.top,
                                    Info.rcMonitor.right, Info.rcMonitor.bottom));
            Monitor.SetWork(IntRect(Info.rcWork.left, Info.rcWork.top, Info.rcWork.right, Info.rcWork.bottom));

            if (HasBit(Info.dwFlags, MONITORINFOF_PRIMARY))
            {
                Monitor.SetAttribute(Monitor::Attribute::Primary);
            }

            // The effective DPI is the scale a window on the monitor is laid out at, custom scaling included.
            UINT DpiX = USER_DEFAULT_SCREEN_DPI;
            UINT DpiY = USER_DEFAULT_SCREEN_DPI;
            ::GetDpiForMonitor(Handle, MDT_EFFECTIVE_DPI, AddressOf(DpiX), AddressOf(DpiY));

            Monitor.SetScale(static_cast<Real32>(DpiX) / static_cast<Real32>(USER_DEFAULT_SCREEN_DPI));
        }
        return TRUE;
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    void Display::Poll()
    {
        mMonitors.Clear();

        ::EnumDisplayMonitors(nullptr, nullptr, OnEnumerateMonitor, reinterpret_cast<LPARAM>(AddressOf(mMonitors)));

        // The friendly names, HDR state and refresh rates come from the DisplayConfig paths, matched by GDI name.
        UINT32 PathCount = 0;
        UINT32 ModeCount = 0;

        if (::GetDisplayConfigBufferSizes(QDC_ONLY_ACTIVE_PATHS, AddressOf(PathCount), AddressOf(ModeCount)) != ERROR_SUCCESS)
        {
            return;
        }

        Sequence<DISPLAYCONFIG_PATH_INFO> Paths(PathCount);
        Sequence<DISPLAYCONFIG_MODE_INFO> Modes(ModeCount);

        Paths.Advance(PathCount);
        Modes.Advance(ModeCount);

        if (::QueryDisplayConfig(QDC_ONLY_ACTIVE_PATHS, AddressOf(PathCount), Paths.GetData(), AddressOf(ModeCount), Modes.GetData(), nullptr) != ERROR_SUCCESS)
        {
            return;
        }

        for (ConstRef<DISPLAYCONFIG_PATH_INFO> Path : Paths)
        {
            DISPLAYCONFIG_SOURCE_DEVICE_NAME SourceName { };
            SourceName.header.type      = DISPLAYCONFIG_DEVICE_INFO_GET_SOURCE_NAME;
            SourceName.header.size      = sizeof(SourceName);
            SourceName.header.adapterId = Path.sourceInfo.adapterId;
            SourceName.header.id        = Path.sourceInfo.id;

            if (::DisplayConfigGetDeviceInfo(AddressOf(SourceName.header)) != ERROR_SUCCESS)
            {
                continue;
            }

            const Str  Name = Str::ConvertFromUTF16(StrConvert(SourceName.viewGdiDeviceName));
            const SInt Slot = mMonitors.Find([&](ConstRef<Monitor> Monitor)
            {
                return Monitor.GetName() == Name;
            });

            if (Slot < 0)
            {
                continue;
            }

            Ref<Monitor> Entry = mMonitors[Slot];

            DISPLAYCONFIG_TARGET_DEVICE_NAME TargetName { };
            TargetName.header.type      = DISPLAYCONFIG_DEVICE_INFO_GET_TARGET_NAME;
            TargetName.header.size      = sizeof(TargetName);
            TargetName.header.adapterId = Path.targetInfo.adapterId;
            TargetName.header.id        = Path.targetInfo.id;

            // Built-in panels often report no friendly name, and those keep their GDI one.
            if (::DisplayConfigGetDeviceInfo(AddressOf(TargetName.header)) == ERROR_SUCCESS && TargetName.monitorFriendlyDeviceName[0] != L'\0')
            {
                Entry.SetName(Str::ConvertFromUTF16(StrConvert(TargetName.monitorFriendlyDeviceName)));
            }

            DISPLAYCONFIG_GET_ADVANCED_COLOR_INFO ColorInfo { };
            ColorInfo.header.type      = DISPLAYCONFIG_DEVICE_INFO_GET_ADVANCED_COLOR_INFO;
            ColorInfo.header.size      = sizeof(ColorInfo);
            ColorInfo.header.adapterId = Path.targetInfo.adapterId;
            ColorInfo.header.id        = Path.targetInfo.id;

            if (::DisplayConfigGetDeviceInfo(AddressOf(ColorInfo.header)) == ERROR_SUCCESS)
            {
                if (ColorInfo.advancedColorEnabled != 0)
                {
                    Entry.SetAttribute(Monitor::Attribute::HDR);

                    DISPLAYCONFIG_SDR_WHITE_LEVEL WhiteLevel { };
                    WhiteLevel.header.type      = DISPLAYCONFIG_DEVICE_INFO_GET_SDR_WHITE_LEVEL;
                    WhiteLevel.header.size      = sizeof(WhiteLevel);
                    WhiteLevel.header.adapterId = Path.targetInfo.adapterId;
                    WhiteLevel.header.id        = Path.targetInfo.id;

                    // The level counts thousandths of the 80 nits a value of one shows at, which Windows before 1709 keeps.
                    const Bool  Known = ::DisplayConfigGetDeviceInfo(AddressOf(WhiteLevel.header)) == ERROR_SUCCESS;
                    const ULONG Level = Known ? WhiteLevel.SDRWhiteLevel : 1000;

                    Entry.SetWhite(static_cast<Real32>(Level) * 0.08f);
                }
            }

            if (ConstRef<DISPLAYCONFIG_RATIONAL> Rate = Path.targetInfo.refreshRate; Rate.Denominator != 0)
            {
                const UInt64 Total = static_cast<UInt64>(Rate.Numerator) + Rate.Denominator / 2;

                Entry.SetFrequency(static_cast<UInt16>(Total / Rate.Denominator));
            }
        }
    }
}