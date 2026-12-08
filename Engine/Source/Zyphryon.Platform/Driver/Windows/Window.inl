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
#include <dbt.h>
#include <windowsx.h>
#include <shellscalingapi.h>

// -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
// [   CODE   ]
// -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

namespace ZyPlatform
{
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    static ZyInput::Key ConvertVirtualKey(UInt32 Key, LPARAM Flags)
    {
        const UINT Scancode = (Flags >> 16) & 0xFF;
        const Bool Extended = (HIWORD(Flags) & KF_EXTENDED) != 0;

        switch (Key)
        {
        case 'A':
            return ZyInput::Key::A;
        case 'B':
            return ZyInput::Key::B;
        case 'C':
            return ZyInput::Key::C;
        case 'D':
            return ZyInput::Key::D;
        case 'E':
            return ZyInput::Key::E;
        case 'F':
            return ZyInput::Key::F;
        case 'G':
            return ZyInput::Key::G;
        case 'H':
            return ZyInput::Key::H;
        case 'I':
            return ZyInput::Key::I;
        case 'J':
            return ZyInput::Key::J;
        case 'K':
            return ZyInput::Key::K;
        case 'L':
            return ZyInput::Key::L;
        case 'M':
            return ZyInput::Key::M;
        case 'N':
            return ZyInput::Key::N;
        case 'O':
            return ZyInput::Key::O;
        case 'P':
            return ZyInput::Key::P;
        case 'Q':
            return ZyInput::Key::Q;
        case 'R':
            return ZyInput::Key::R;
        case 'S':
            return ZyInput::Key::S;
        case 'T':
            return ZyInput::Key::T;
        case 'U':
            return ZyInput::Key::U;
        case 'V':
            return ZyInput::Key::V;
        case 'W':
            return ZyInput::Key::W;
        case 'X':
            return ZyInput::Key::X;
        case 'Y':
            return ZyInput::Key::Y;
        case 'Z':
            return ZyInput::Key::Z;
        case '0':
            return ZyInput::Key::Alpha0;
        case '1':
            return ZyInput::Key::Alpha1;
        case '2':
            return ZyInput::Key::Alpha2;
        case '3':
            return ZyInput::Key::Alpha3;
        case '4':
            return ZyInput::Key::Alpha4;
        case '5':
            return ZyInput::Key::Alpha5;
        case '6':
            return ZyInput::Key::Alpha6;
        case '7':
            return ZyInput::Key::Alpha7;
        case '8':
            return ZyInput::Key::Alpha8;
        case '9':
            return ZyInput::Key::Alpha9;
        case VK_F1:
            return ZyInput::Key::F1;
        case VK_F2:
            return ZyInput::Key::F2;
        case VK_F3:
            return ZyInput::Key::F3;
        case VK_F4:
            return ZyInput::Key::F4;
        case VK_F5:
            return ZyInput::Key::F5;
        case VK_F6:
            return ZyInput::Key::F6;
        case VK_F7:
            return ZyInput::Key::F7;
        case VK_F8:
            return ZyInput::Key::F8;
        case VK_F9:
            return ZyInput::Key::F9;
        case VK_F10:
            return ZyInput::Key::F10;
        case VK_F11:
            return ZyInput::Key::F11;
        case VK_F12:
            return ZyInput::Key::F12;
        case VK_LEFT:
            return ZyInput::Key::Left;
        case VK_RIGHT:
            return ZyInput::Key::Right;
        case VK_UP:
            return ZyInput::Key::Up;
        case VK_DOWN:
            return ZyInput::Key::Down;
        case VK_HOME:
            return ZyInput::Key::Home;
        case VK_END:
            return ZyInput::Key::End;
        case VK_PRIOR:
            return ZyInput::Key::PageUp;
        case VK_NEXT:
            return ZyInput::Key::PageDown;
        case VK_INSERT:
            return ZyInput::Key::Insert;
        case VK_DELETE:
            return ZyInput::Key::Delete;
        case VK_SPACE:
            return ZyInput::Key::Space;
        case VK_ESCAPE:
            return ZyInput::Key::Escape;
        case VK_RETURN:
            return ZyInput::Key::Enter;
        case VK_TAB:
            return ZyInput::Key::Tab;
        case VK_BACK:
            return ZyInput::Key::Backspace;
        case VK_CAPITAL:
            return ZyInput::Key::Capital;
        case VK_SCROLL:
            return ZyInput::Key::Scroll;
        case VK_NUMLOCK:
            return ZyInput::Key::NumLock;
        case VK_SNAPSHOT:
            return ZyInput::Key::Print;
        case VK_PAUSE:
            return ZyInput::Key::Pause;
        case VK_SHIFT:
            return (::MapVirtualKeyW(Scancode, MAPVK_VSC_TO_VK_EX) == VK_RSHIFT)
                ? ZyInput::Key::RightShift
                : ZyInput::Key::LeftShift;
        case VK_CONTROL:
            return Extended ? ZyInput::Key::RightCtrl : ZyInput::Key::LeftCtrl;
        case VK_MENU:
            return Extended ? ZyInput::Key::RightAlt : ZyInput::Key::LeftAlt;
        case VK_LWIN:
            return ZyInput::Key::LeftSuper;
        case VK_RWIN:
            return ZyInput::Key::RightSuper;
        case VK_APPS:
            return ZyInput::Key::Menu;
        case VK_OEM_1:
            return ZyInput::Key::Semicolon;
        case VK_OEM_2:
            return ZyInput::Key::Slash;
        case VK_OEM_3:
            return ZyInput::Key::Grave;
        case VK_OEM_4:
            return ZyInput::Key::LeftBracket;
        case VK_OEM_5:
            return ZyInput::Key::Backslash;
        case VK_OEM_6:
            return ZyInput::Key::RightBracket;
        case VK_OEM_7:
            return ZyInput::Key::Apostrophe;
        case VK_OEM_COMMA:
            return ZyInput::Key::Comma;
        case VK_OEM_MINUS:
            return ZyInput::Key::Minus;
        case VK_OEM_PERIOD:
            return ZyInput::Key::Period;
        case VK_OEM_PLUS:
            return ZyInput::Key::Equal;
        case VK_NUMPAD0:
            return ZyInput::Key::Keypad0;
        case VK_NUMPAD1:
            return ZyInput::Key::Keypad1;
        case VK_NUMPAD2:
            return ZyInput::Key::Keypad2;
        case VK_NUMPAD3:
            return ZyInput::Key::Keypad3;
        case VK_NUMPAD4:
            return ZyInput::Key::Keypad4;
        case VK_NUMPAD5:
            return ZyInput::Key::Keypad5;
        case VK_NUMPAD6:
            return ZyInput::Key::Keypad6;
        case VK_NUMPAD7:
            return ZyInput::Key::Keypad7;
        case VK_NUMPAD8:
            return ZyInput::Key::Keypad8;
        case VK_NUMPAD9:
            return ZyInput::Key::Keypad9;
        case VK_DECIMAL:
            return ZyInput::Key::Decimal;
        case VK_DIVIDE:
            return ZyInput::Key::Divide;
        case VK_MULTIPLY:
            return ZyInput::Key::Multiply;
        case VK_SUBTRACT:
            return ZyInput::Key::Subtract;
        case VK_ADD:
            return ZyInput::Key::Add;
        default:
            return ZyInput::Key::Unknown;
        }
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    static DWORD ConvertStyle(Bool Borderless, Bool Fullscreen)
    {
        DWORD Style = WS_CLIPSIBLINGS | WS_CLIPCHILDREN;

        if (Fullscreen)
        {
            Style |= WS_POPUP;
        }
        else
        {
            Style |= WS_SYSMENU | WS_MINIMIZEBOX;

            if (Borderless)
            {
                Style |= WS_POPUP;
            }
            else
            {
                Style |= WS_CAPTION | WS_MAXIMIZEBOX | WS_THICKFRAME;
            }
        }
        return Style;
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    static RECT Measure(HMONITOR Monitor, Bool Whole)
    {
        MONITORINFO Info { .cbSize = sizeof(MONITORINFO) };
        ::GetMonitorInfoW(Monitor, AddressOf(Info));
        return Whole ? Info.rcMonitor : Info.rcWork;
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    static HICON ConvertIcon(ConstSpan<Byte> Icon, SInt32 Size)
    {
        const PBYTE Data   = const_cast<PBYTE>(Icon.GetData());
        const DWORD Length = static_cast<DWORD>(Icon.GetSize());

        return ::CreateIconFromResourceEx(Data, Length, TRUE, 0x00030000, Size, Size, LR_DEFAULTCOLOR);
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    static HCURSOR ConvertCursor(ConstSpan<Byte> Cursor, Real32 Scale)
    {
        // A cursor file is a count of images, each listed in 16 bytes after the first 6, by side, hotspot and bytes.
        const ConstPtr<Byte> File  = Cursor.GetData();
        const UInt           Size  = Cursor.GetSize();
        const UInt           Count = Size >= 6 ? (File[4] | File[5] << 8) : 0;

        if (Count == 0 || Size < 6 + 16 * Count)
        {
            return nullptr;
        }

        const auto GetSide = [File](UInt Entry)
        {
            return File[6 + 16 * Entry] == 0 ? 256 : static_cast<SInt32>(File[6 + 16 * Entry]);
        };
        const SInt32 Side = Clamp(static_cast<SInt32>(Round(GetSide(0) * Scale)), 16, 256);

        // The image closest in size is drawn, the larger of two as close, so it is shrunk rather than stretched.
        UInt Best = 0;

        for (UInt Entry = 1; Entry < Count; ++Entry)
        {
            const SInt32 Gap  = Abs(GetSide(Entry) - Side);
            const SInt32 Kept = Abs(GetSide(Best) - Side);

            if (Gap < Kept || (Gap == Kept && GetSide(Entry) > GetSide(Best)))
            {
                Best = Entry;
            }
        }

        const ConstPtr<Byte> Row    = File + 6 + 16 * Best;
        const UInt32         Bytes  = Row[8] | Row[9] << 8 | Row[10] << 16 | static_cast<UInt32>(Row[11]) << 24;
        const UInt32         Offset = Row[12] | Row[13] << 8 | Row[14] << 16 | static_cast<UInt32>(Row[15]) << 24;

        if (Offset > Size || Bytes > Size - Offset)
        {
            return nullptr;
        }

        // The system makes a cursor from its hotspot followed by its bitmap, the hotspot scaled to the side made.
        const SInt32 Drawn = GetSide(Best);
        const SInt32 SpotX = (Row[4] | Row[5] << 8) * Side / Drawn;
        const SInt32 SpotY = (Row[6] | Row[7] << 8) * Side / Drawn;

        Sequence<Byte> Buffer(4 + Bytes);
        Buffer.Advance(4 + Bytes);
        Buffer[0] = static_cast<Byte>(SpotX);
        Buffer[1] = static_cast<Byte>(SpotX >> 8);
        Buffer[2] = static_cast<Byte>(SpotY);
        Buffer[3] = static_cast<Byte>(SpotY >> 8);
        Copy(Buffer.GetData() + 4, Bytes, File + Offset);

        return ::CreateIconFromResourceEx(Buffer.GetData(), 4 + Bytes, FALSE, 0x00030000, Side, Side, LR_DEFAULTCOLOR);
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    struct Window::Backend
    {
        /// The name the window class is registered under.
        static constexpr ConstPtr<Wide> kClass = L"ZyWindowClass";

        /// The identifier of the icon `ZyApplyIcon` compiles into an executable, which its window wears at first.
        static constexpr WORD           kIcon  = 1;

        /// The native Win32 window handle (HWND) associated with the window.
        HWND  Handle    = nullptr;

        /// The cursor position seen by the last motion message, which is also where the cursor returns when unlocked.
        POINT Cursor    = { };

        /// The cursor made from the program's drawing, or `nullptr` while the window wears the system's arrow.
        HCURSOR Shape   = nullptr;

        /// The window area (position and size) before entering fullscreen.
        RECT  Region    = { };

        /// The high half of a surrogate pair, held until its low half arrives in the next `WM_CHAR`.
        WCHAR Surrogate = L'\0';

        // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
        // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

        void ApplyCursorLock(Bool Lock)
        {
            if (Lock)
            {
                Confine();
                
                ::ShowCursor(FALSE);
            }
            else
            {
                POINT Point = Cursor;
                ::ClientToScreen(Handle, AddressOf(Point));
                ::SetCursorPos(Point.x, Point.y);

                ::ClipCursor(nullptr);
                ::ShowCursor(TRUE);
            }
        }

        // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
        // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

        void Confine()
        {
            RECT Rect;
            ::GetClientRect(Handle, AddressOf(Rect));
            ::ClientToScreen(Handle, reinterpret_cast<Ptr<POINT>>(AddressOf(Rect.left)));
            ::ClientToScreen(Handle, reinterpret_cast<Ptr<POINT>>(AddressOf(Rect.right)));
            ::ClipCursor(AddressOf(Rect));
        }

        // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
        // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

        void Hold(WPARAM Buttons)
        {
            // A button held keeps the mouse with the window, so its release is heard wherever the cursor went.
            if (GET_KEYSTATE_WPARAM(Buttons) & (MK_LBUTTON | MK_MBUTTON | MK_RBUTTON | MK_XBUTTON1 | MK_XBUTTON2))
            {
                ::SetCapture(Handle);
            }
            else
            {
                ::ReleaseCapture();
            }
        }

        // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
        // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

        ZY_INLINE LRESULT OnWindowMessage(Ptr<Window> Window, UINT Message, WPARAM Arg0, LPARAM Arg1)
        {
            Ref<Dispatcher> Dispatcher = Window->mDispatcher;

            switch (Message)
            {
            case WM_DISPLAYCHANGE:
            {
                Dispatcher.Notify(ZyPlatform::Dispatcher::Notification::Monitor);
                break;
            }
            case WM_DEVICECHANGE:
            {
                switch (Arg0)
                {
                case DBT_DEVICEARRIVAL:
                case DBT_DEVICEREMOVECOMPLETE:
                    Dispatcher.Notify(ZyPlatform::Dispatcher::Notification::Monitor);
                    break;
                default:
                    break;
                }
                return TRUE;
            }
            case WM_WINDOWPOSCHANGED:
            {
                const ConstPtr<WINDOWPOS> Parameter = reinterpret_cast<ConstPtr<WINDOWPOS>>(Arg1);

                Window->mX = Parameter->x;
                Window->mY = Parameter->y;

                if (Window->IsCursorLocked() && Window->IsFocused())
                {
                    Confine();
                }
                return ::DefWindowProcW(Handle, Message, Arg0, Arg1);
            }
            case WM_SETFOCUS:
            {
                Window->mStates = SetBit(Window->mStates, State::Focused);
                Dispatcher.QueueWindowFocus(true);

                if (Window->IsCursorLocked())
                {
                    ApplyCursorLock(true);
                }
                break;
            }
            case WM_KILLFOCUS:
            {
                Window->mStates = ClearBit(Window->mStates, State::Focused);
                Dispatcher.QueueWindowFocus(false);

                if (Window->IsCursorLocked())
                {
                    ApplyCursorLock(false);
                }
                break;
            }
            case WM_SIZE:
            {
                // A minimized window reports no size at all, so the one it had is kept for when it comes back.
                if (Arg0 == SIZE_MINIMIZED)
                {
                    Window->mStates = ClearBit(Window->mStates, State::Visible);
                }
                else if (Arg0 == SIZE_MAXIMIZED || Arg0 == SIZE_RESTORED)
                {
                    Window->mWidth  = LOWORD(Arg1);
                    Window->mHeight = HIWORD(Arg1);
                    Window->mStates = SetBit(Window->mStates, State::Visible);

                    if (!HasBit(Window->mStates, State::Held))
                    {
                        Dispatcher.QueueWindowResize(Window->mWidth, Window->mHeight);
                    }
                }
                break;
            }
            case WM_EXITSIZEMOVE:
            {
                if (HasBit(Window->mStates, State::Held))
                {
                    Window->mStates = ClearBit(Window->mStates, State::Held);

                    Dispatcher.QueueWindowResize(Window->mWidth, Window->mHeight);
                }
                break;
            }
            case WM_SYSCOMMAND:
            {
                // A lone Alt or F10 would open the window menu, whose modal loop holds the frame until the next key.
                if ((Arg0 & 0xFFF0) == SC_KEYMENU)
                {
                    return 0;
                }

                if ((Arg0 & 0xFFF0) == SC_SIZE)
                {
                    Window->mStates = SetBit(Window->mStates, State::Held);
                }
                return ::DefWindowProcW(Handle, Message, Arg0, Arg1);
            }
            case WM_SHOWWINDOW:
            {
                Window->mStates = SetOrClearBit(Window->mStates, State::Visible, static_cast<BOOL>(Arg0) == TRUE);
                break;
            }
            case WM_DPICHANGED:
            {
                const auto [Left, Top, Right, Bottom] = *reinterpret_cast<ConstPtr<RECT>>(Arg1);
                ::SetWindowPos(Handle, nullptr, Left, Top, Right - Left, Bottom - Top, SWP_NOZORDER | SWP_NOACTIVATE);

                // The window moved to a monitor of another scale, or the user changed it, so the new one is told.
                Window->mScale = static_cast<Real32>(HIWORD(Arg0)) / USER_DEFAULT_SCREEN_DPI;
                Dispatcher.QueueWindowScale(Window->mScale);
                break;
            }
            case WM_CLOSE:
            {
                Dispatcher.QueueWindowExit();
                break;
            }
            case WM_KEYDOWN:
            case WM_SYSKEYDOWN:
            {
                const ZyInput::Key Key = ConvertVirtualKey(static_cast<UInt32>(Arg0), Arg1);

                if (Key != ZyInput::Key::Unknown)
                {
                    if ((HIWORD(Arg1) & KF_REPEAT) == 0)
                    {
                        Dispatcher.QueueKeyDown(Key);
                    }
                    else
                    {
                        Dispatcher.QueueKeyRepeat(Key);
                    }
                }
                return ::DefWindowProcW(Handle, Message, Arg0, Arg1);
            }
            case WM_KEYUP:
            case WM_SYSKEYUP:
            {
                const ZyInput::Key Key = ConvertVirtualKey(static_cast<UInt32>(Arg0), Arg1);

                if (Key != ZyInput::Key::Unknown)
                {
                    Dispatcher.QueueKeyUp(Key);
                }
                return ::DefWindowProcW(Handle, Message, Arg0, Arg1);
            }
            case WM_SYSCHAR:
            {
                return 0;
            }
            case WM_LBUTTONDOWN:
            {
                Hold(Arg0);
                Dispatcher.QueueMouseButtonDown(ZyInput::Button::Left);
                break;
            }
            case WM_LBUTTONUP:
            {
                Hold(Arg0);
                Dispatcher.QueueMouseButtonUp(ZyInput::Button::Left);
                break;
            }
            case WM_MBUTTONDOWN:
            {
                Hold(Arg0);
                Dispatcher.QueueMouseButtonDown(ZyInput::Button::Middle);
                break;
            }
            case WM_MBUTTONUP:
            {
                Hold(Arg0);
                Dispatcher.QueueMouseButtonUp(ZyInput::Button::Middle);
                break;
            }
            case WM_RBUTTONDOWN:
            {
                Hold(Arg0);
                Dispatcher.QueueMouseButtonDown(ZyInput::Button::Right);
                break;
            }
            case WM_RBUTTONUP:
            {
                Hold(Arg0);
                Dispatcher.QueueMouseButtonUp(ZyInput::Button::Right);
                break;
            }
            case WM_XBUTTONDOWN:
            {
                const ZyInput::Button Button = (GET_XBUTTON_WPARAM(Arg0) == XBUTTON1)
                    ? ZyInput::Button::Back
                    : ZyInput::Button::Forward;

                Hold(Arg0);
                Dispatcher.QueueMouseButtonDown(Button);
                break;
            }
            case WM_XBUTTONUP:
            {
                const ZyInput::Button Button = (GET_XBUTTON_WPARAM(Arg0) == XBUTTON1)
                    ? ZyInput::Button::Back
                    : ZyInput::Button::Forward;

                Hold(Arg0);
                Dispatcher.QueueMouseButtonUp(Button);
                break;
            }
            case WM_MOUSEWHEEL:
            {
                const Real32 Delta = static_cast<Real32>(GET_WHEEL_DELTA_WPARAM(Arg0)) / WHEEL_DELTA;
                Dispatcher.QueueMouseScroll(0.0f, Delta);
                break;
            }
            case WM_MOUSEHWHEEL:
            {
                const Real32 Delta = static_cast<Real32>(GET_WHEEL_DELTA_WPARAM(Arg0)) / WHEEL_DELTA;
                Dispatcher.QueueMouseScroll(Delta, 0.0f);
                break;
            }
            case WM_ERASEBKGND:
            {
                return TRUE;
            }
            case WM_MOUSEMOVE:
            {
                if (!Window->IsCursorLocked())
                {
                    const SInt32 X      = GET_X_LPARAM(Arg1);
                    const SInt32 Y      = GET_Y_LPARAM(Arg1);
                    const SInt32 DeltaX = X - Cursor.x;
                    const SInt32 DeltaY = Y - Cursor.y;

                    Cursor.x = X;
                    Cursor.y = Y;
                    Dispatcher.QueueMouseMove(X, Y, DeltaX, DeltaY);
                }
                break;
            }
            case WM_INPUT:
            {
                UINT Size = sizeof(RAWINPUT);

                RAWINPUT Data;
                const UINT Read = ::GetRawInputData(
                    reinterpret_cast<HRAWINPUT>(Arg1),
                    RID_INPUT,
                    AddressOf(Data),
                    AddressOf(Size),
                    sizeof(RAWINPUTHEADER));

                if (Read != static_cast<UINT>(-1) && Data.header.dwType == RIM_TYPEMOUSE && Window->IsCursorLocked())
                {
                    const Real32 DeltaX = static_cast<Real32>(Data.data.mouse.lLastX);
                    const Real32 DeltaY = static_cast<Real32>(Data.data.mouse.lLastY);

                    if (DeltaX != 0 || DeltaY != 0)
                    {
                        Dispatcher.QueueMouseMove(0.0f, 0.0f, DeltaX, DeltaY);
                    }
                }
                break;
            }
            case WM_CHAR:
            {
                if (IS_HIGH_SURROGATE(Arg0))
                {
                    Surrogate = static_cast<WCHAR>(Arg0);
                }
                else
                {
                    const WCHAR High = Exchange(Surrogate, 0);

                    Str16 Buffer;

                    if (IS_LOW_SURROGATE(Arg0) && High)
                    {
                        Buffer.AppendCodepoint(((High - 0xD800) << 10) + (Arg0 - 0xDC00) + 0x10000);
                    }
                    else if (Arg0 >= 0x20 || Arg0 == '\t' || Arg0 == '\r' || Arg0 == '\n')
                    {
                        Buffer.AppendCodepoint(Arg0);
                    }
                    else
                    {
                        break;
                    }
                    Dispatcher.QueueKeyType(Buffer);
                }
                break;
            }
            default:
                return ::DefWindowProcW(Handle, Message, Arg0, Arg1);
            }
            return 0;
        }

        // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
        // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

        static LRESULT CALLBACK OnWindowDispatcher(HWND Handle, UINT Message, WPARAM Arg0, LPARAM Arg1)
        {
            Ptr<Window> Instance = nullptr;

            if (Message == WM_NCCREATE)
            {
                const ConstPtr<CREATESTRUCTW> Creation = reinterpret_cast<ConstPtr<CREATESTRUCTW>>(Arg1);

                Instance = static_cast<Ptr<Window>>(Creation->lpCreateParams);
                Instance->mBackend->Handle = Handle;

                ::SetWindowLongPtrW(Handle, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(Instance));

                // Per-monitor v1 leaves the title bar and borders at their first scale unless the window asks here.
                ::EnableNonClientDpiScaling(Handle);
            }
            else
            {
                Instance = reinterpret_cast<Ptr<Window>>(::GetWindowLongPtrW(Handle, GWLP_USERDATA));
            }
            if (Instance)
            {
                return Instance->mBackend->OnWindowMessage(Instance, Message, Arg0, Arg1);
            }
            return ::DefWindowProcW(Handle, Message, Arg0, Arg1);
        }
    };

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    Window::~Window()
    {
        if (!mBackend)
        {
            return;
        }

        if (mBackend->Handle)
        {
            ::DestroyWindow(mBackend->Handle);
        }

        if (mBackend->Shape)
        {
            ::DestroyCursor(mBackend->Shape);
        }
        ::UnregisterClassW(Backend::kClass, ::GetModuleHandleW(nullptr));
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    Window::Handle Window::GetHandle() const
    {
        return mBackend->Handle;
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    void Window::Poll()
    {
        MSG Event = { };

        while (::PeekMessageW(AddressOf(Event), nullptr, 0, 0, PM_REMOVE))
        {
            ::TranslateMessage(AddressOf(Event));
            ::DispatchMessageW(AddressOf(Event));

            if (Event.message == WM_QUIT)
            {
                break;
            }
        }
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    void Window::SetTitle(Text Title)
    {
        mTitle = Title;

        Sequence<Wide, MAX_PATH> Caption = Unicode::Widen<MAX_PATH>(mTitle);
        ::SetWindowTextW(mBackend->Handle, Caption.GetData());
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    void Window::SetIcon(ConstSpan<Byte> Icon)
    {
        const HICON Large = ConvertIcon(Icon, ::GetSystemMetrics(SM_CXICON));
        const HICON Small = ConvertIcon(Icon, ::GetSystemMetrics(SM_CXSMICON));

        // The window hands back the icons it wore, which are let go, and wears its executable's when given none.
        ::DestroyIcon(reinterpret_cast<HICON>(
            ::SendMessageW(mBackend->Handle, WM_SETICON, ICON_BIG,   reinterpret_cast<LPARAM>(Large))));
        ::DestroyIcon(reinterpret_cast<HICON>(
            ::SendMessageW(mBackend->Handle, WM_SETICON, ICON_SMALL, reinterpret_cast<LPARAM>(Small))));
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    void Window::SetPosition(SInt32 X, SInt32 Y)
    {
        ::SetWindowPos(mBackend->Handle, nullptr, X, Y, 0, 0, SWP_NOSIZE | SWP_NOZORDER);
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    void Window::Drag()
    {
        // The system moves the window as it does one held by its title, and returns once the button comes up.
        ::ReleaseCapture();
        ::SendMessageW(mBackend->Handle, WM_NCLBUTTONDOWN, HTCAPTION, 0);

        // The system kept the release to itself.
        mDispatcher.QueueMouseButtonUp(ZyInput::Button::Left);
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    void Window::SetVisible(Bool Visible)
    {
        ::ShowWindow(mBackend->Handle, Visible ? SW_SHOW : SW_HIDE);
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    void Window::Minimize()
    {
        ::ShowWindow(mBackend->Handle, SW_MINIMIZE);
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    void Window::Maximize()
    {
        ::ShowWindow(mBackend->Handle, SW_MAXIMIZE);
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    void Window::SetFocus()
    {
        ::SetForegroundWindow(mBackend->Handle);
        ::SetFocus(mBackend->Handle);
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    void Window::SetFullscreen(Bool Fullscreen)
    {
        if (Fullscreen == IsFullscreen())
        {
            return;
        }

        RECT Bounds = mBackend->Region;

        if (Fullscreen)
        {
            ::GetWindowRect(mBackend->Handle, AddressOf(mBackend->Region));
            Bounds = Measure(::MonitorFromWindow(mBackend->Handle, MONITOR_DEFAULTTONEAREST), true);
        }

        ::SetWindowLongPtrW(mBackend->Handle, GWL_STYLE, ConvertStyle(IsBorderless(), Fullscreen));
        ::SetWindowLongPtrW(mBackend->Handle, GWL_EXSTYLE, WS_EX_APPWINDOW);

        ::SetWindowPos(
            mBackend->Handle,
            HWND_NOTOPMOST,
            Bounds.left,
            Bounds.top,
            Bounds.right - Bounds.left,
            Bounds.bottom - Bounds.top,
            SWP_FRAMECHANGED | SWP_SHOWWINDOW | SWP_NOCOPYBITS);

        mStates = SetOrClearBit(mStates, State::Fullscreen, Fullscreen);
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    void Window::SetSize(UInt32 Width, UInt32 Height)
    {
        RECT Rect = {
            .left   = 0,
            .top    = 0,
            .right  = static_cast<LONG>(Width),
            .bottom = static_cast<LONG>(Height)
        };

        const DWORD  Style = ::GetWindowLongW(mBackend->Handle, GWL_STYLE);
        const UInt32 Dpi   = ::GetDpiForWindow(mBackend->Handle);

        ::AdjustWindowRectExForDpi(AddressOf(Rect), Style, FALSE, 0, Dpi);
        ::SetWindowPos(
            mBackend->Handle,
            nullptr,
            0,
            0,
            Rect.right - Rect.left,
            Rect.bottom - Rect.top,
            SWP_NOMOVE | SWP_NOZORDER);
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    void Window::SetClipboard(Text Content)
    {
        if (!::OpenClipboard(mBackend->Handle))
        {
            return;
        }

        ::EmptyClipboard();

        // The text goes with the terminator the conversion leaves past its end.
        const Sequence<Wide> Units = Unicode::Widen(Content);
        const UInt           Count = Units.GetSize() + 1;

        if (const HGLOBAL Memory = ::GlobalAlloc(GMEM_MOVEABLE, Count * sizeof(Wide)))
        {
            if (const Ptr<Wide> Target = static_cast<Ptr<Wide>>(::GlobalLock(Memory)))
            {
                Copy(Target, Count, Units.GetData());
                ::GlobalUnlock(Memory);
            }

            // The clipboard owns the memory only once it takes it.
            if (!::SetClipboardData(CF_UNICODETEXT, Memory))
            {
                ::GlobalFree(Memory);
            }
        }
        ::CloseClipboard();
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    Str Window::GetClipboard()
    {
        Str Result;

        if (!::OpenClipboard(mBackend->Handle))
        {
            return Result;
        }

        if (const HANDLE Memory = ::GetClipboardData(CF_UNICODETEXT))
        {
            if (const ConstPtr<Wide> Source = static_cast<ConstPtr<Wide>>(::GlobalLock(Memory)))
            {
                Result = Str::ConvertFromUTF16(StrConvert(Source));
                ::GlobalUnlock(Memory);
            }
        }
        ::CloseClipboard();
        return Result;
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    void Window::SetCursorPosition(UInt32 X, UInt32 Y)
    {
        POINT Point = { .x = static_cast<LONG>(X), .y = static_cast<LONG>(Y) };
        ::ClientToScreen(mBackend->Handle, AddressOf(Point));
        ::SetCursorPos(Point.x, Point.y);
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    void Window::SetCursor(ConstSpan<Byte> Cursor, Real32 Scale)
    {
        const HCURSOR Made  = Cursor.IsEmpty() ? nullptr : ConvertCursor(Cursor, Scale);
        const HCURSOR Shown = Made ? Made : ::LoadCursorW(nullptr, IDC_ARROW);

        if (!Made && !Cursor.IsEmpty())
        {
            LOG_W("Platform: The cursor cannot be made, so the window wears the system's arrow");
        }

        // The window's class names the cursor it wears, which the system puts back each time the pointer moves.
        ::SetClassLongPtrW(mBackend->Handle, GCLP_HCURSOR, reinterpret_cast<LONG_PTR>(Shown));

        // A pointer already standing over the window changes at once, not at its next move.
        if (POINT Point; ::GetCursorPos(AddressOf(Point)) && ::WindowFromPoint(Point) == mBackend->Handle)
        {
            ::SetCursor(Shown);
        }

        if (mBackend->Shape)
        {
            ::DestroyCursor(mBackend->Shape);
        }
        mBackend->Shape = Made;
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    void Window::SetCursorLock(Bool Lock)
    {
        ZY_ASSERT(Lock != IsCursorLocked(), "The cursor is already in the requested lock state");

        // Focus changes apply and release the lock themselves, so an unfocused window only records it for later.
        if (IsFocused())
        {
            mBackend->ApplyCursorLock(Lock);
        }

        const RAWINPUTDEVICE Device {
            .usUsagePage = 0x01,
            .usUsage     = 0x02,
            .dwFlags     = Lock ? 0u : RIDEV_REMOVE,
            .hwndTarget  = Lock ? mBackend->Handle : nullptr
        };
        ::RegisterRawInputDevices(AddressOf(Device), 1, sizeof(RAWINPUTDEVICE));

        mStates = SetOrClearBit(mStates, State::Locked, Lock);
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    Bool Window::Initialize(
        Text   Title,
        SInt32 X,
        SInt32 Y,
        UInt32 Width,
        UInt32 Height,
        Real32 Scale,
        Bool   Borderless,
        Bool   Fullscreen)
    {
        WNDCLASSEXW Win32Class   = { };
        Win32Class.cbSize        = sizeof(WNDCLASSEXW);
        Win32Class.style         = CS_HREDRAW | CS_VREDRAW | CS_OWNDC;
        Win32Class.lpfnWndProc   = Backend::OnWindowDispatcher;
        Win32Class.hInstance     = ::GetModuleHandleW(nullptr);
        Win32Class.hIcon         = ::LoadIconW(Win32Class.hInstance, MAKEINTRESOURCEW(Backend::kIcon));
        Win32Class.hCursor       = ::LoadCursorW(nullptr, IDC_ARROW);
        Win32Class.hbrBackground = nullptr;
        Win32Class.lpszClassName = Backend::kClass;
        ::RegisterClassExW(AddressOf(Win32Class));

        Sequence<Wide, MAX_PATH> Caption = Unicode::Widen<MAX_PATH>(Title);

        mBackend = Unique<Backend>::Create();

        // The frame is sized at the DPI of the monitor the window opens on.
        const HMONITOR Monitor = ::MonitorFromPoint(POINT { .x = X, .y = Y }, MONITOR_DEFAULTTONEAREST);
        UINT           DpiX    = USER_DEFAULT_SCREEN_DPI;
        UINT           DpiY    = USER_DEFAULT_SCREEN_DPI;
        ::GetDpiForMonitor(Monitor, MDT_EFFECTIVE_DPI, AddressOf(DpiX), AddressOf(DpiY));

        // Leaving fullscreen restores the windowed frame, so it is worked out even when the window opens fullscreen.
        RECT Frame {
            .left   = 0,
            .top    = 0,
            .right  = static_cast<LONG>(Width),
            .bottom = static_cast<LONG>(Height)
        };
        ::AdjustWindowRectExForDpi(AddressOf(Frame), ConvertStyle(Borderless, false), FALSE, WS_EX_APPWINDOW, DpiX);

        // A window taller than the work area is cut down to it, so the taskbar never covers its bottom edge.
        const RECT Work = Measure(Monitor, false);
        const LONG Room = Work.bottom - Work.top;

        if (!Fullscreen && Frame.bottom - Frame.top > Room)
        {
            Height       = static_cast<UInt32>(Room - (Frame.bottom - Frame.top - static_cast<LONG>(Height)));
            Frame.bottom = Frame.top + Room;
        }

        mBackend->Region = {
            .left   = X,
            .top    = Y,
            .right  = X + (Frame.right - Frame.left),
            .bottom = Y + (Frame.bottom - Frame.top)
        };

        // A window centred low on its monitor is lifted onto the work area, so the taskbar never covers it.
        const LONG Lift = mBackend->Region.bottom > Work.bottom ? mBackend->Region.bottom - Work.bottom : 0;

        mBackend->Region.top    -= Lift;
        mBackend->Region.bottom -= Lift;

        const RECT Bounds = Fullscreen ? Measure(Monitor, true) : mBackend->Region;

        mTitle  = Title;
        mX      = Bounds.left;
        mY      = Bounds.top;
        mWidth  = Fullscreen ? static_cast<UInt32>(Bounds.right - Bounds.left) : Width;
        mHeight = Fullscreen ? static_cast<UInt32>(Bounds.bottom - Bounds.top) : Height;
        mScale  = Scale;
        mStates = SetOrClearBit(mStates, State::Borderless, Borderless);
        mStates = SetOrClearBit(mStates, State::Fullscreen, Fullscreen);

        mBackend->Handle = ::CreateWindowExW(
            WS_EX_APPWINDOW,
            Backend::kClass,
            Caption.GetData(),
            ConvertStyle(Borderless, Fullscreen),
            Bounds.left,
            Bounds.top,
            Bounds.right - Bounds.left,
            Bounds.bottom - Bounds.top,
            nullptr,
            nullptr,
            Win32Class.hInstance,
            this);

        if (!mBackend->Handle)
        {
            LOG_E("Platform: Failed to create the Win32 window ({0})", ::GetLastError());
            return false;
        }
        return true;
    }
}