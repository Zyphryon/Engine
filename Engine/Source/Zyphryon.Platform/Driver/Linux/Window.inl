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

#include "X11.hpp"
#include <X11/Xatom.h>
#include <X11/keysym.h>
#include <poll.h>

// -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
// [   CODE   ]
// -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

namespace ZyPlatform
{
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    static ZyInput::Key ConvertKeySymbol(KeySym Symbol)
    {
        switch (Symbol)
        {
        case XK_a:
        case XK_A:
            return ZyInput::Key::A;
        case XK_b:
        case XK_B:
            return ZyInput::Key::B;
        case XK_c:
        case XK_C:
            return ZyInput::Key::C;
        case XK_d:
        case XK_D:
            return ZyInput::Key::D;
        case XK_e:
        case XK_E:
            return ZyInput::Key::E;
        case XK_f:
        case XK_F:
            return ZyInput::Key::F;
        case XK_g:
        case XK_G:
            return ZyInput::Key::G;
        case XK_h:
        case XK_H:
            return ZyInput::Key::H;
        case XK_i:
        case XK_I:
            return ZyInput::Key::I;
        case XK_j:
        case XK_J:
            return ZyInput::Key::J;
        case XK_k:
        case XK_K:
            return ZyInput::Key::K;
        case XK_l:
        case XK_L:
            return ZyInput::Key::L;
        case XK_m:
        case XK_M:
            return ZyInput::Key::M;
        case XK_n:
        case XK_N:
            return ZyInput::Key::N;
        case XK_o:
        case XK_O:
            return ZyInput::Key::O;
        case XK_p:
        case XK_P:
            return ZyInput::Key::P;
        case XK_q:
        case XK_Q:
            return ZyInput::Key::Q;
        case XK_r:
        case XK_R:
            return ZyInput::Key::R;
        case XK_s:
        case XK_S:
            return ZyInput::Key::S;
        case XK_t:
        case XK_T:
            return ZyInput::Key::T;
        case XK_u:
        case XK_U:
            return ZyInput::Key::U;
        case XK_v:
        case XK_V:
            return ZyInput::Key::V;
        case XK_w:
        case XK_W:
            return ZyInput::Key::W;
        case XK_x:
        case XK_X:
            return ZyInput::Key::X;
        case XK_y:
        case XK_Y:
            return ZyInput::Key::Y;
        case XK_z:
        case XK_Z:
            return ZyInput::Key::Z;
        case XK_0:
            return ZyInput::Key::Alpha0;
        case XK_1:
            return ZyInput::Key::Alpha1;
        case XK_2:
            return ZyInput::Key::Alpha2;
        case XK_3:
            return ZyInput::Key::Alpha3;
        case XK_4:
            return ZyInput::Key::Alpha4;
        case XK_5:
            return ZyInput::Key::Alpha5;
        case XK_6:
            return ZyInput::Key::Alpha6;
        case XK_7:
            return ZyInput::Key::Alpha7;
        case XK_8:
            return ZyInput::Key::Alpha8;
        case XK_9:
            return ZyInput::Key::Alpha9;
        case XK_F1:
            return ZyInput::Key::F1;
        case XK_F2:
            return ZyInput::Key::F2;
        case XK_F3:
            return ZyInput::Key::F3;
        case XK_F4:
            return ZyInput::Key::F4;
        case XK_F5:
            return ZyInput::Key::F5;
        case XK_F6:
            return ZyInput::Key::F6;
        case XK_F7:
            return ZyInput::Key::F7;
        case XK_F8:
            return ZyInput::Key::F8;
        case XK_F9:
            return ZyInput::Key::F9;
        case XK_F10:
            return ZyInput::Key::F10;
        case XK_F11:
            return ZyInput::Key::F11;
        case XK_F12:
            return ZyInput::Key::F12;
        case XK_Left:
            return ZyInput::Key::Left;
        case XK_Right:
            return ZyInput::Key::Right;
        case XK_Up:
            return ZyInput::Key::Up;
        case XK_Down:
            return ZyInput::Key::Down;
        case XK_Home:
            return ZyInput::Key::Home;
        case XK_End:
            return ZyInput::Key::End;
        case XK_Prior:
            return ZyInput::Key::PageUp;
        case XK_Next:
            return ZyInput::Key::PageDown;
        case XK_Insert:
            return ZyInput::Key::Insert;
        case XK_Delete:
            return ZyInput::Key::Delete;
        case XK_space:
            return ZyInput::Key::Space;
        case XK_Escape:
            return ZyInput::Key::Escape;
        case XK_Return:
        case XK_KP_Enter:
            return ZyInput::Key::Enter;
        case XK_Tab:
            return ZyInput::Key::Tab;
        case XK_BackSpace:
            return ZyInput::Key::Backspace;
        case XK_Caps_Lock:
            return ZyInput::Key::Capital;
        case XK_Scroll_Lock:
            return ZyInput::Key::Scroll;
        case XK_Num_Lock:
            return ZyInput::Key::NumLock;
        case XK_Print:
            return ZyInput::Key::Print;
        case XK_Pause:
            return ZyInput::Key::Pause;
        case XK_Shift_L:
            return ZyInput::Key::LeftShift;
        case XK_Shift_R:
            return ZyInput::Key::RightShift;
        case XK_Control_L:
            return ZyInput::Key::LeftCtrl;
        case XK_Control_R:
            return ZyInput::Key::RightCtrl;
        case XK_Alt_L:
            return ZyInput::Key::LeftAlt;
        case XK_Alt_R:
            return ZyInput::Key::RightAlt;
        case XK_Super_L:
            return ZyInput::Key::LeftSuper;
        case XK_Super_R:
            return ZyInput::Key::RightSuper;
        case XK_Menu:
            return ZyInput::Key::Menu;
        case XK_semicolon:
            return ZyInput::Key::Semicolon;
        case XK_slash:
            return ZyInput::Key::Slash;
        case XK_grave:
            return ZyInput::Key::Grave;
        case XK_bracketleft:
            return ZyInput::Key::LeftBracket;
        case XK_backslash:
            return ZyInput::Key::Backslash;
        case XK_bracketright:
            return ZyInput::Key::RightBracket;
        case XK_apostrophe:
            return ZyInput::Key::Apostrophe;
        case XK_comma:
            return ZyInput::Key::Comma;
        case XK_minus:
            return ZyInput::Key::Minus;
        case XK_period:
            return ZyInput::Key::Period;
        case XK_equal:
            return ZyInput::Key::Equal;
        case XK_KP_0:
        case XK_KP_Insert:
            return ZyInput::Key::Keypad0;
        case XK_KP_1:
        case XK_KP_End:
            return ZyInput::Key::Keypad1;
        case XK_KP_2:
        case XK_KP_Down:
            return ZyInput::Key::Keypad2;
        case XK_KP_3:
        case XK_KP_Next:
            return ZyInput::Key::Keypad3;
        case XK_KP_4:
        case XK_KP_Left:
            return ZyInput::Key::Keypad4;
        case XK_KP_5:
        case XK_KP_Begin:
            return ZyInput::Key::Keypad5;
        case XK_KP_6:
        case XK_KP_Right:
            return ZyInput::Key::Keypad6;
        case XK_KP_7:
        case XK_KP_Home:
            return ZyInput::Key::Keypad7;
        case XK_KP_8:
        case XK_KP_Up:
            return ZyInput::Key::Keypad8;
        case XK_KP_9:
        case XK_KP_Prior:
            return ZyInput::Key::Keypad9;
        case XK_KP_Decimal:
        case XK_KP_Delete:
            return ZyInput::Key::Decimal;
        case XK_KP_Divide:
            return ZyInput::Key::Divide;
        case XK_KP_Multiply:
            return ZyInput::Key::Multiply;
        case XK_KP_Subtract:
            return ZyInput::Key::Subtract;
        case XK_KP_Add:
            return ZyInput::Key::Add;
        default:
            return ZyInput::Key::Unknown;
        }
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    static ::Cursor ConvertCursor(Ptr<::Display> Connection, ::Window Owner, ConstSpan<Byte> Cursor, Real32 Scale)
    {
        // A cursor file is a count of images, each listed in 16 bytes after the first 6, by side, hotspot and bytes.
        const ConstPtr<Byte> File  = Cursor.GetData();
        const UInt           Size  = Cursor.GetSize();
        const UInt           Count = Size >= 6 ? (File[4] | File[5] << 8) : 0;

        if (Count == 0 || Size < 6 + 16 * Count)
        {
            return None;
        }

        const auto GetSide = [File](UInt Entry)
        {
            return File[6 + 16 * Entry] == 0 ? 256 : static_cast<SInt32>(File[6 + 16 * Entry]);
        };
        const auto GetWord = [](ConstPtr<Byte> Data)
        {
            return Data[0] | Data[1] << 8 | Data[2] << 16 | static_cast<UInt32>(Data[3]) << 24;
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
        const UInt32         Bytes  = GetWord(Row + 8);
        const UInt32         Offset = GetWord(Row + 12);

        // Only a bitmap of 32 bits a pixel is read, its rows of blue, green, red and alpha going from the bottom up.
        if (Offset > Size || Bytes > Size - Offset || Bytes < 40 || GetWord(File + Offset) != 40
            || (File[Offset + 14] | File[Offset + 15] << 8) != 32)
        {
            return None;
        }

        const ConstPtr<Byte> Image  = File + Offset;
        const SInt32         Width  = static_cast<SInt32>(GetWord(Image + 4));
        const SInt32         Height = static_cast<SInt32>(GetWord(Image + 8)) / 2;

        if (Width <= 0 || Height <= 0 || Width > 256 || Height > 256 || Bytes < 40u + Width * Height * 4u)
        {
            return None;
        }

        // The image is resampled to the side made, each pixel weighed by its alpha as the X server expects.
        const auto GetPixel = [Image, Width, Height](SInt32 X, SInt32 Y, UInt Channel)
        {
            const ConstPtr<Byte> Pixel = Image + 40 + ((Height - 1 - Y) * Width + X) * 4;
            return Channel == 3 ? Pixel[3] : Pixel[Channel] * Pixel[3] / 255.0f;
        };

        Sequence<UInt32> Pixels(Side * Side);
        Pixels.Advance(Side * Side);

        for (SInt32 Y = 0; Y < Side; ++Y)
        {
            const Real32 SourceY = Clamp((Y + 0.5f) * Height / Side - 0.5f, 0.0f, Height - 1.0f);
            const SInt32 Top     = static_cast<SInt32>(SourceY);
            const SInt32 Bottom  = Min(Top + 1, Height - 1);
            const Real32 Down    = SourceY - Top;

            for (SInt32 X = 0; X < Side; ++X)
            {
                const Real32 SourceX = Clamp((X + 0.5f) * Width / Side - 0.5f, 0.0f, Width - 1.0f);
                const SInt32 Left    = static_cast<SInt32>(SourceX);
                const SInt32 Right   = Min(Left + 1, Width - 1);
                const Real32 Across  = SourceX - Left;

                const auto GetBlend = [&](SInt32 Line, UInt Channel)
                {
                    return GetPixel(Left, Line, Channel) * (1.0f - Across) + GetPixel(Right, Line, Channel) * Across;
                };

                UInt32 Value = 0;

                for (UInt Channel = 0; Channel < 4; ++Channel)
                {
                    const Real32 Blend = GetBlend(Top, Channel) * (1.0f - Down) + GetBlend(Bottom, Channel) * Down;

                    Value |= static_cast<UInt32>(Round(Blend)) << (8 * Channel);
                }
                Pixels[Y * Side + X] = Value;
            }
        }

        // The X server makes a cursor from a picture of the pixels, the hotspot scaled to the side made.
        const Ptr<XImage> Frame  = ::XCreateImage(
            Connection, nullptr, 32, ZPixmap, 0, reinterpret_cast<Ptr<Char>>(Pixels.GetData()), Side, Side, 32, 0);
        const Pixmap      Canvas = ::XCreatePixmap(Connection, Owner, Side, Side, 32);
        const GC          Pen    = ::XCreateGC(Connection, Canvas, 0, nullptr);

        ::XPutImage(Connection, Canvas, Pen, Frame, 0, 0, 0, 0, Side, Side);
        ::XFreeGC(Connection, Pen);

        // The pixels stay with the sequence, so only the image's own record is let go.
        Frame->data = nullptr;
        ::XFree(Frame);

        const Picture  Source = ::XRenderCreatePicture(
            Connection, Canvas, ::XRenderFindStandardFormat(Connection, PictStandardARGB32), 0, nullptr);
        const ::Cursor Made   = ::XRenderCreateCursor(
            Connection, Source, (Row[4] | Row[5] << 8) * Side / Width, (Row[6] | Row[7] << 8) * Side / Height);

        ::XRenderFreePicture(Connection, Source);
        ::XFreePixmap(Connection, Canvas);
        return Made;
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    struct Window::Backend
    {
        /// The time a read of the clipboard waits for the program holding it to answer, in milliseconds.
        static constexpr SInt32 kTimeout = 500;

        /// The connection to the X server, owned for the lifetime of the window.
        Ptr<::Display> Connection = nullptr;

        /// The native X11 window resource.
        ::Window       Handle     = None;

        /// The input method used to translate key events into text.
        XIM            Method     = nullptr;

        /// The input context bound to this window.
        XIC            Context    = nullptr;

        /// The fully transparent cursor bound while the pointer is locked.
        ::Cursor       Blank      = None;

        /// The pixmap backing \ref Blank.
        Pixmap         Stipple    = None;

        /// The cursor made from the program's drawing, or `None` while the window wears the system's arrow.
        ::Cursor       Shape      = None;

        /// The `WM_DELETE_WINDOW` atom, delivered as a client message when the frame's close button is used.
        Atom           Close      = None;

        /// The horizontal cursor position seen by the previous motion event, which relative motion is measured from.
        SInt32         CursorX    = 0;

        /// The vertical cursor position seen by the previous motion event, which relative motion is measured from.
        SInt32         CursorY    = 0;

        /// The horizontal cursor position when the lock was taken, where the cursor returns when it is let go.
        SInt32         RestoreX   = 0;

        /// The vertical cursor position when the lock was taken, where the cursor returns when it is let go.
        SInt32         RestoreY   = 0;

        /// The `CLIPBOARD` selection atom.
        Atom           Selection  = None;

        /// The `UTF8_STRING` atom, the encoding the clipboard is read and written in.
        Atom           Encoding   = None;

        /// The `TARGETS` atom, which a program asks for to learn which encodings the clipboard offers.
        Atom           Targets    = None;

        /// The text the window offers on the clipboard while it owns it.
        Str            Clipboard;

        /// The key codes held, since X11 sends a repeat as one more press of a held key.
        Bitset<256>    Held;

        // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
        // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

        ZY_INLINE Atom GetAtom(ConstPtr<Char> Name) const
        {
            return ::XInternAtom(Connection, Name, 0);
        }

        // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
        // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

        ZY_INLINE void ApplyState(ConstPtr<Char> Name, Bool Enable)
        {
            XEvent Message { };
            Message.type                 = ClientMessage;
            Message.xclient.window       = Handle;
            Message.xclient.message_type = GetAtom("_NET_WM_STATE");
            Message.xclient.format       = 32;
            Message.xclient.data.l[0]    = Enable ? 1 : 0;  // _NET_WM_STATE_ADD / _NET_WM_STATE_REMOVE
            Message.xclient.data.l[1]    = GetAtom(Name);
            Message.xclient.data.l[2]    = 0;
            Message.xclient.data.l[3]    = 1;

            constexpr SInt Mask = SubstructureNotifyMask | SubstructureRedirectMask;
            ::XSendEvent(Connection, ::XDefaultRootWindow(Connection), 0, Mask, AddressOf(Message));
        }

        // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
        // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

        ZY_INLINE void ApplyCursor()
        {
            if (Shape)
            {
                ::XDefineCursor(Connection, Handle, Shape);
            }
            else
            {
                ::XUndefineCursor(Connection, Handle);
            }
        }

        // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
        // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

        ZY_INLINE void ApplyCursorLock(Bool Lock)
        {
            if (Lock)
            {
                constexpr UInt Mask = ButtonPressMask | ButtonReleaseMask | PointerMotionMask;

                ::XDefineCursor(Connection, Handle, Blank);
                ::XGrabPointer(
                    Connection, Handle, 0, Mask, GrabModeAsync, GrabModeAsync, Handle, Blank, CurrentTime);
            }
            else
            {
                ::XUngrabPointer(Connection, CurrentTime);
                ApplyCursor();

                // Recorded before the warp so the motion it sends carries no delta.
                CursorX = RestoreX;
                CursorY = RestoreY;
                ::XWarpPointer(Connection, 0, Handle, 0, 0, 0, 0, RestoreX, RestoreY);
            }
        }

        // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
        // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

        void Offer(ConstRef<XSelectionRequestEvent> Request)
        {
            XEvent Reply { };
            Reply.xselection.type      = SelectionNotify;
            Reply.xselection.requestor = Request.requestor;
            Reply.xselection.selection = Request.selection;
            Reply.xselection.target    = Request.target;
            Reply.xselection.time      = Request.time;
            Reply.xselection.property  = None;

            // A program asks which encodings are offered, then for the text in one of them.
            if (Request.target == Targets)
            {
                Array<Atom, 2> Offered;
                Offered[0] = Targets;
                Offered[1] = Encoding;

                ::XChangeProperty(
                    Connection, Request.requestor, Request.property, XA_ATOM, 32, PropModeReplace,
                    reinterpret_cast<ConstPtr<Byte>>(Offered.GetData()), static_cast<SInt32>(Offered.GetSize()));
                Reply.xselection.property = Request.property;
            }
            else if (Request.target == Encoding)
            {
                ::XChangeProperty(
                    Connection, Request.requestor, Request.property, Request.target, 8, PropModeReplace,
                    reinterpret_cast<ConstPtr<Byte>>(Clipboard.GetData()), static_cast<SInt32>(Clipboard.GetSize()));
                Reply.xselection.property = Request.property;
            }

            ::XSendEvent(Connection, Request.requestor, 0, 0, AddressOf(Reply));
            ::XFlush(Connection);
        }

        // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
        // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

        void OnWindowEvent(Ptr<Window> Window, Ref<XEvent> Event)
        {
            Ref<Dispatcher> Dispatcher = Window->mDispatcher;

            switch (Event.type)
            {
            case ConfigureNotify:
            {
                // A real event under a window manager's frame is relative to the frame, so the server is asked instead.
                if (Event.xconfigure.send_event)
                {
                    Window->mX = Event.xconfigure.x;
                    Window->mY = Event.xconfigure.y;
                }
                else
                {
                    ::Window Child = None;
                    ::XTranslateCoordinates(
                        Connection, Handle, ::XDefaultRootWindow(Connection), 0, 0,
                        AddressOf(Window->mX), AddressOf(Window->mY), AddressOf(Child));
                }

                const UInt32 Width  = static_cast<UInt32>(Event.xconfigure.width);
                const UInt32 Height = static_cast<UInt32>(Event.xconfigure.height);

                if (Width != Window->mWidth || Height != Window->mHeight)
                {
                    Window->mWidth  = Width;
                    Window->mHeight = Height;

                    Dispatcher.QueueWindowResize(Width, Height);
                }
                break;
            }
            case MapNotify:
            {
                Window->mStates = SetBit(Window->mStates, State::Visible);
                break;
            }
            case UnmapNotify:
            {
                Window->mStates = ClearBit(Window->mStates, State::Visible);
                break;
            }
            case FocusIn:
            {
                Window->mStates = SetBit(Window->mStates, State::Focused);
                Dispatcher.QueueWindowFocus(true);

                if (Context)
                {
                    ::XSetICFocus(Context);
                }

                if (Window->IsCursorLocked())
                {
                    ApplyCursorLock(true);
                }
                break;
            }
            case FocusOut:
            {
                Window->mStates = ClearBit(Window->mStates, State::Focused);
                Dispatcher.QueueWindowFocus(false);

                // Keys let go while another window holds the keyboard send no release here.
                Held.Reset();

                if (Context)
                {
                    ::XUnsetICFocus(Context);
                }

                if (Window->IsCursorLocked())
                {
                    ApplyCursorLock(false);
                }
                break;
            }
            case ClientMessage:
            {
                if (static_cast<Atom>(Event.xclient.data.l[0]) == Close)
                {
                    Dispatcher.QueueWindowExit();
                }
                break;
            }
            case SelectionRequest:
            {
                Offer(Event.xselectionrequest);
                break;
            }
            case SelectionClear:
            {
                Clipboard.Clear();
                break;
            }
            case KeyPress:
            {
                const KeySym Symbol = ::XLookupKeysym(AddressOf(Event.xkey), 0);

                if (const ZyInput::Key Key = ConvertKeySymbol(Symbol); Key != ZyInput::Key::Unknown)
                {
                    if (Held.Test(Event.xkey.keycode))
                    {
                        Dispatcher.QueueKeyRepeat(Key);
                    }
                    else
                    {
                        Dispatcher.QueueKeyDown(Key);
                    }
                }
                Held.Set(Event.xkey.keycode);

                // The input method turns the keystroke into text, which is what composed and dead keys need.
                if (Context)
                {
                    Array<Char, 32> Buffer { };
                    SInt32          Result = 0;

                    const SInt32 Length = ::Xutf8LookupString(
                        Context,
                        AddressOf(Event.xkey),
                        Buffer.GetData(),
                        Buffer.GetSize() - 1,
                        nullptr,
                        AddressOf(Result));

                    // Backspace, Delete, Escape and Ctrl+letter come back as control bytes, which are keys and not text.
                    const Byte First   = static_cast<Byte>(Buffer[0]);
                    const Bool Control = (Length == 1 && (First < 0x20 || First == 0x7F)) && First != '\t' && First != '\r' && First != '\n';

                    if (Length > 0 && !Control && (Result == XLookupChars || Result == XLookupBoth))
                    {
                        Dispatcher.QueueKeyType(Text(Buffer.GetData(), static_cast<UInt>(Length)));
                    }
                }
                break;
            }
            case KeyRelease:
            {
                const KeySym Symbol = ::XLookupKeysym(AddressOf(Event.xkey), 0);

                if (const ZyInput::Key Key = ConvertKeySymbol(Symbol); Key != ZyInput::Key::Unknown)
                {
                    Dispatcher.QueueKeyUp(Key);
                }
                Held.Reset(Event.xkey.keycode);
                break;
            }
            case ButtonPress:
            {
                switch (Event.xbutton.button)
                {
                case Button1:
                    Dispatcher.QueueMouseButtonDown(ZyInput::Button::Left);
                    break;
                case Button2:
                    Dispatcher.QueueMouseButtonDown(ZyInput::Button::Middle);
                    break;
                case Button3:
                    Dispatcher.QueueMouseButtonDown(ZyInput::Button::Right);
                    break;
                case Button4:
                    Dispatcher.QueueMouseScroll(0.0f, 1.0f);
                    break;
                case Button5:
                    Dispatcher.QueueMouseScroll(0.0f, -1.0f);
                    break;
                // X11 has no names for the buttons past the fifth.
                case 6:
                    Dispatcher.QueueMouseScroll(-1.0f, 0.0f);
                    break;
                case 7:
                    Dispatcher.QueueMouseScroll(1.0f, 0.0f);
                    break;
                case 8:
                    Dispatcher.QueueMouseButtonDown(ZyInput::Button::Back);
                    break;
                case 9:
                    Dispatcher.QueueMouseButtonDown(ZyInput::Button::Forward);
                    break;
                default:
                    break;
                }
                break;
            }
            case ButtonRelease:
            {
                switch (Event.xbutton.button)
                {
                case Button1:
                    Dispatcher.QueueMouseButtonUp(ZyInput::Button::Left);
                    break;
                case Button2:
                    Dispatcher.QueueMouseButtonUp(ZyInput::Button::Middle);
                    break;
                case Button3:
                    Dispatcher.QueueMouseButtonUp(ZyInput::Button::Right);
                    break;
                case 8:
                    Dispatcher.QueueMouseButtonUp(ZyInput::Button::Back);
                    break;
                case 9:
                    Dispatcher.QueueMouseButtonUp(ZyInput::Button::Forward);
                    break;
                default:
                    break;
                }
                break;
            }
            case MotionNotify:
            {
                const SInt32 X = Event.xmotion.x;
                const SInt32 Y = Event.xmotion.y;

                const SInt32 DeltaX = X - CursorX;
                const SInt32 DeltaY = Y - CursorY;

                CursorX = X;
                CursorY = Y;

                if (Window->IsCursorLocked())
                {
                    const SInt32 CenterX = static_cast<SInt32>(Window->mWidth / 2);
                    const SInt32 CenterY = static_cast<SInt32>(Window->mHeight / 2);

                    // Landing on the center is the pointer being put back there, not a move of the user's.
                    if (X != CenterX || Y != CenterY)
                    {
                        if (DeltaX != 0 || DeltaY != 0)
                        {
                            Dispatcher.QueueMouseMove(0.0f, 0.0f, DeltaX, DeltaY);
                        }

                        // The grab holds the pointer inside the window, so it goes back to the center to keep moving.
                        if (Window->IsFocused())
                        {
                            ::XWarpPointer(Connection, 0, Handle, 0, 0, 0, 0, CenterX, CenterY);
                        }
                    }
                }
                else
                {
                    Dispatcher.QueueMouseMove(X, Y, DeltaX, DeltaY);
                }
                break;
            }
            default:
                break;
            }
        }
    };

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    Window::~Window()
    {
        if (!mBackend || !mBackend->Connection)
        {
            return;
        }

        if (mBackend->Context)
        {
            ::XDestroyIC(mBackend->Context);
        }
        if (mBackend->Method)
        {
            ::XCloseIM(mBackend->Method);
        }
        if (mBackend->Blank)
        {
            ::XFreeCursor(mBackend->Connection, mBackend->Blank);
        }
        if (mBackend->Stipple)
        {
            ::XFreePixmap(mBackend->Connection, mBackend->Stipple);
        }
        if (mBackend->Shape)
        {
            ::XFreeCursor(mBackend->Connection, mBackend->Shape);
        }
        if (mBackend->Handle)
        {
            ::XDestroyWindow(mBackend->Connection, mBackend->Handle);
        }
        ::XCloseDisplay(mBackend->Connection);
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    Window::Handle Window::GetHandle() const
    {
        return reinterpret_cast<Window::Handle>(mBackend->Handle);
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    void Window::Poll()
    {
        while (::XPending(mBackend->Connection) > 0)
        {
            XEvent Event;
            ::XNextEvent(mBackend->Connection, AddressOf(Event));

            if (::XFilterEvent(AddressOf(Event), None))
            {
                continue;
            }
            mBackend->OnWindowEvent(this, Event);
        }
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    void Window::SetTitle(Text Title)
    {
        mTitle = Title;

        const Atom Property = mBackend->GetAtom("_NET_WM_NAME");
        const Atom Encoding = mBackend->GetAtom("UTF8_STRING");

        ::XChangeProperty(
            mBackend->Connection, mBackend->Handle, Property, Encoding, 8, PropModeReplace,
            reinterpret_cast<ConstPtr<Byte>>(mTitle.GetData()), static_cast<SInt32>(mTitle.GetSize()));

        ::XStoreName(mBackend->Connection, mBackend->Handle, mTitle.GetData());
        ::XFlush(mBackend->Connection);
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    void Window::SetPosition(SInt32 X, SInt32 Y)
    {
        ::XMoveWindow(mBackend->Connection, mBackend->Handle, X, Y);
        ::XFlush(mBackend->Connection);
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    void Window::Drag()
    {
        XEvent Message { };
        Message.type                 = ClientMessage;
        Message.xclient.window       = mBackend->Handle;
        Message.xclient.message_type = mBackend->GetAtom("_NET_WM_MOVERESIZE");
        Message.xclient.format       = 32;
        Message.xclient.data.l[0]    = mX + mBackend->CursorX;
        Message.xclient.data.l[1]    = mY + mBackend->CursorY;
        Message.xclient.data.l[2]    = 8;  // _NET_WM_MOVERESIZE_MOVE
        Message.xclient.data.l[3]    = Button1;
        Message.xclient.data.l[4]    = 1;

        // The window manager takes the pointer to move the window, and keeps the button's release to itself.
        constexpr SInt Mask = SubstructureNotifyMask | SubstructureRedirectMask;
        ::XUngrabPointer(mBackend->Connection, CurrentTime);
        ::XSendEvent(mBackend->Connection, ::XDefaultRootWindow(mBackend->Connection), 0, Mask, AddressOf(Message));
        ::XFlush(mBackend->Connection);

        mDispatcher.QueueMouseButtonUp(ZyInput::Button::Left);
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    void Window::SetClipboard(Text Content)
    {
        mBackend->Clipboard = Content;
        ::XSetSelectionOwner(mBackend->Connection, mBackend->Selection, mBackend->Handle, CurrentTime);
        ::XFlush(mBackend->Connection);
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    Str Window::GetClipboard()
    {
        const ::Window Owner = ::XGetSelectionOwner(mBackend->Connection, mBackend->Selection);

        if (Owner == mBackend->Handle)
        {
            return mBackend->Clipboard;
        }

        // The owner is asked to write its text into a property of this window named as the selection, and answers.
        ::XConvertSelection(
            mBackend->Connection, mBackend->Selection, mBackend->Encoding, mBackend->Selection, mBackend->Handle, CurrentTime);
        ::XFlush(mBackend->Connection);

        XEvent Answer { };
        pollfd Socket { .fd = ::XConnectionNumber(mBackend->Connection), .events = POLLIN, .revents = 0 };

        // Other events stay queued for the next poll, and a program that never answers leaves the clipboard empty.
        while (!::XCheckTypedWindowEvent(mBackend->Connection, mBackend->Handle, SelectionNotify, AddressOf(Answer)))
        {
            if (::poll(AddressOf(Socket), 1, Backend::kTimeout) <= 0)
            {
                return Str();
            }
        }

        if (Answer.xselection.property == None)
        {
            return Str();
        }

        Atom          Type   = None;
        SInt32        Format = 0;
        unsigned long Count  = 0;
        unsigned long Left   = 0;
        Ptr<Byte>     Data   = nullptr;

        ::XGetWindowProperty(
            mBackend->Connection, mBackend->Handle, mBackend->Selection, 0, kMaximum<SInt32> / 4, 1, AnyPropertyType,
            AddressOf(Type), AddressOf(Format), AddressOf(Count), AddressOf(Left), AddressOf(Data));

        // Text too large for one property arrives in parts (INCR), which are not gathered.
        Str Result;

        if (Data && Format == 8 && Type == mBackend->Encoding)
        {
            Result = Text(reinterpret_cast<ConstPtr<Char>>(Data), static_cast<UInt>(Count));
        }

        if (Data)
        {
            ::XFree(Data);
        }
        return Result;
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    void Window::SetIcon(ConstSpan<Byte> Icon)
    {
        // The window manager takes an icon as pixels, and nothing here turns a picture into them.
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    void Window::SetVisible(Bool Visible)
    {
        if (Visible)
        {
            ::XMapRaised(mBackend->Connection, mBackend->Handle);
        }
        else
        {
            ::XUnmapWindow(mBackend->Connection, mBackend->Handle);
        }
        ::XFlush(mBackend->Connection);
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    void Window::Minimize()
    {
        ::XIconifyWindow(mBackend->Connection, mBackend->Handle, ::XDefaultScreen(mBackend->Connection));
        ::XFlush(mBackend->Connection);
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    void Window::Maximize()
    {
        mBackend->ApplyState("_NET_WM_STATE_MAXIMIZED_VERT", true);
        mBackend->ApplyState("_NET_WM_STATE_MAXIMIZED_HORZ", true);
        ::XFlush(mBackend->Connection);
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    void Window::SetFocus()
    {
        ::XRaiseWindow(mBackend->Connection, mBackend->Handle);
        ::XSetInputFocus(mBackend->Connection, mBackend->Handle, RevertToParent, CurrentTime);
        ::XFlush(mBackend->Connection);
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    void Window::SetFullscreen(Bool Fullscreen)
    {
        if (Fullscreen == IsFullscreen())
        {
            return;
        }

        mBackend->ApplyState("_NET_WM_STATE_FULLSCREEN", Fullscreen);
        ::XFlush(mBackend->Connection);

        mStates = SetOrClearBit(mStates, State::Fullscreen, Fullscreen);
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    void Window::SetSize(UInt32 Width, UInt32 Height)
    {
        ::XResizeWindow(mBackend->Connection, mBackend->Handle, Width, Height);
        ::XFlush(mBackend->Connection);
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    void Window::SetCursorPosition(UInt32 X, UInt32 Y)
    {
        ::XWarpPointer(mBackend->Connection, 0, mBackend->Handle, 0, 0, 0, 0, X, Y);
        ::XFlush(mBackend->Connection);

        mBackend->CursorX = X;
        mBackend->CursorY = Y;
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    void Window::SetCursor(ConstSpan<Byte> Cursor, Real32 Scale)
    {
        const ::Cursor Made = Cursor.IsEmpty()
            ? None
            : ConvertCursor(mBackend->Connection, mBackend->Handle, Cursor, Scale);

        if (!Made && !Cursor.IsEmpty())
        {
            LOG_W("Platform: The cursor cannot be made, so the window wears the system's arrow");
        }

        if (mBackend->Shape)
        {
            ::XFreeCursor(mBackend->Connection, mBackend->Shape);
        }
        mBackend->Shape = Made;

        // A locked pointer keeps wearing the blank cursor, and takes this one when it is let go.
        if (!IsCursorLocked() || !IsFocused())
        {
            mBackend->ApplyCursor();
        }
        ::XFlush(mBackend->Connection);
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    void Window::SetCursorLock(Bool Lock)
    {
        ZY_ASSERT(Lock != IsCursorLocked(), "The cursor is already in the requested lock state");

        if (Lock)
        {
            mBackend->RestoreX = mBackend->CursorX;
            mBackend->RestoreY = mBackend->CursorY;
        }

        // Focus changes apply and release the lock themselves, so an unfocused window only records it for later.
        if (IsFocused())
        {
            mBackend->ApplyCursorLock(Lock);
            ::XFlush(mBackend->Connection);
        }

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
        mBackend = Unique<Backend>::Create();

        if (!X11::Open())
        {
            return false;
        }

        mBackend->Connection = ::XOpenDisplay(nullptr);

        if (!mBackend->Connection)
        {
            LOG_E("Platform: Failed to open a connection to the X server (is DISPLAY set?)");
            return false;
        }

        const SInt32   Screen = ::XDefaultScreen(mBackend->Connection);
        const ::Window Root   = ::XRootWindow(mBackend->Connection, Screen);

        XSetWindowAttributes Attributes { };
        Attributes.background_pixel = ::XBlackPixel(mBackend->Connection, Screen);
        Attributes.event_mask       =
            KeyPressMask | KeyReleaseMask | ButtonPressMask | ButtonReleaseMask | PointerMotionMask |
            StructureNotifyMask | FocusChangeMask | ExposureMask;

        mBackend->Handle = ::XCreateWindow(
            mBackend->Connection, Root, X, Y, Width, Height, 0,
            CopyFromParent, InputOutput, CopyFromParent, CWBackPixel | CWEventMask, AddressOf(Attributes));

        if (!mBackend->Handle)
        {
            LOG_E("Platform: Failed to create the X11 window");
            return false;
        }

        // Ask for the close button to arrive as a client message instead of severing the connection.
        mBackend->Close = mBackend->GetAtom("WM_DELETE_WINDOW");
        ::XSetWMProtocols(mBackend->Connection, mBackend->Handle, AddressOf(mBackend->Close), 1);

        // A held key then repeats as presses alone, which Held tells apart, rather than as releases and presses.
        ::XkbSetDetectableAutoRepeat(mBackend->Connection, 1, nullptr);

        mBackend->Selection = mBackend->GetAtom("CLIPBOARD");
        mBackend->Encoding  = mBackend->GetAtom("UTF8_STRING");
        mBackend->Targets   = mBackend->GetAtom("TARGETS");

        XColor Color { };
        mBackend->Stipple = ::XCreatePixmap(mBackend->Connection, mBackend->Handle, 1, 1, 1);
        mBackend->Blank   = ::XCreatePixmapCursor(
            mBackend->Connection, mBackend->Stipple, mBackend->Stipple, AddressOf(Color), AddressOf(Color), 0, 0);

        // Without an input method only the raw key events are reported.
        if (mBackend->Method = ::XOpenIM(mBackend->Connection, nullptr, nullptr, nullptr); mBackend->Method)
        {
            mBackend->Context = ::XCreateIC(
                mBackend->Method,
                XNInputStyle, XIMPreeditNothing | XIMStatusNothing,
                XNClientWindow, mBackend->Handle,
                nullptr);
        }

        if (Borderless)
        {
            Array<UInt, 5> Hints;
            Hints[0] = 1 << 1; // MWM_HINTS_DECORATIONS

            const Atom Property = mBackend->GetAtom("_MOTIF_WM_HINTS");
            ::XChangeProperty(
                mBackend->Connection, mBackend->Handle, Property, Property, 32, PropModeReplace,
                reinterpret_cast<ConstPtr<Byte>>(Hints.GetData()), 5);
        }

        mTitle  = Title;
        mScale  = Scale;
        mX      = X;
        mY      = Y;
        mWidth  = Width;
        mHeight = Height;
        mStates = SetOrClearBit(mStates, State::Borderless, Borderless);

        SetTitle(Title);
        SetVisible(true);

        if (Fullscreen)
        {
            SetFullscreen(true);
        }

        ::XFlush(mBackend->Connection);
        return true;
    }
}