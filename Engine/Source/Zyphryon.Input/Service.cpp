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

#include "Service.hpp"

// -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
// [   CODE   ]
// -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

namespace ZyInput
{
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    Service::Service(Ref<Host> Host)
        : Subsystem { Host }
    {
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    void Service::Process(ConstSpan<Event> Frame)
    {
        ZY_PROFILE_SCOPE("Input::Process");

        mMouse.Begin();
        mKeyboard.Begin();
        mTouch.Begin();

        for (ConstRef<Event> Event : Frame)
        {
            switch (Event.Kind)
            {
            case Event::Type::KeyUp:
            case Event::Type::KeyDown:
                mKeyboard.Process(Event);
                break;
            case Event::Type::MouseMove:
            case Event::Type::MouseScroll:
            case Event::Type::MouseUp:
            case Event::Type::MouseDown:
                mMouse.Process(Event);
                break;
            case Event::Type::TouchDown:
            case Event::Type::TouchMove:
            case Event::Type::TouchUp:
            case Event::Type::TouchCancel:
                mTouch.Process(Event);
                break;
            case Event::Type::WindowFocus:
                if (!Event.WindowFocus.State)
                {
                    ResetOnFocusLost();
                }
                break;
            default:
                break;
            }
        }

        mMapping.Update(mKeyboard, mMouse);

        // Handlers run after every device has updated, so they read this frame's state.
        for (ConstRef<Event> Event : Frame)
        {
            Invoke(Event);

            // A focus loss is heard before the releases it brings, so a handler can tell them from the user's own.
            if (Event.Kind == Event::Type::WindowFocus && !Event.WindowFocus.State)
            {
                for (ConstRef<ZyInput::Event> Release : mSynthetic)
                {
                    Invoke(Release);
                }
                mSynthetic.Clear();
            }
        }

        if (!OnAction.IsEmpty())
        {
            mMapping.ForEachChange([this](UInt64 Action, ZyInput::Action State)
            {
                OnAction.Propagate(Action, State);
            });
        }
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    void Service::ResetOnFocusLost()
    {
        mKeyboard.ReleaseAllKeys(mSynthetic);
        mMouse.ReleaseAllButtons(mSynthetic);
        mTouch.CancelAllPoints(mSynthetic);
    }
}