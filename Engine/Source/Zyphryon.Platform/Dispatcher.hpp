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

#include "Zyphryon.Input/Common.hpp"

// -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
// [   CODE   ]
// -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

namespace ZyPlatform
{
    /// \brief Represents the queue of platform events a frame gathers for the input service.
    class ZY_API Dispatcher final
    {
    public:

        /// \brief Specifies the system changes that need attention after the events are polled.
        enum class Notification : UInt8
        {
            None    = 0,        ///< No notifications.
            Monitor = 1 << 0,   ///< A monitor was added, removed or changed.
        };
        ZY_DEFINE_BITWISE_FRIEND_ENUM(Notification)

    public:

        /// \brief Constructs a new dispatcher instance.
        ZY_INLINE Dispatcher()
            : mNotifications { Notification::None }
        {
        }

        /// \brief Forgets the notifications and the text the drained events pointed into.
        ZY_INLINE void Reset()
        {
            mNotifications = Notification::None;

            mInputText.Clear();
        }

        /// \brief Hands over the events queued so far, leaving the dispatcher with none.
        ///
        /// \param Output Receives the events queued since the last drain.
        ZY_INLINE void Drain(Ref<Sequence<ZyInput::Event> > Output)
        {
            ZyBase::Swap(mInputEvents, Output);
        }

        /// \brief Notifies that a specific notification has occurred.
        ///
        /// \param Notification The system change to flag until the next reset.
        ZY_INLINE void Notify(Notification Notification)
        {
            mNotifications = SetBit(mNotifications, Notification);
        }

        /// \brief Checks whether a specific notification has been notified.
        ///
        /// \param Notification The system change to look for.
        /// \return `true` if the change was flagged since the last reset, `false` otherwise.
        ZY_INLINE Bool IsNotified(Notification Notification) const
        {
            return HasBit(mNotifications, Notification);
        }

        /// \brief Queues a text input event.
        ///
        /// \param Content The text content entered by the user.
        ZY_INLINE void QueueKeyType(Text Content)
        {
            const UInt Offset = mInputText.GetSize();

            if (Offset + Content.GetSize() + 1 > mInputText.GetCapacity())
            {
                LOG_W("Platform: Dropped {0} byte(s) of text input, the frame's buffer is full", Content.GetSize());
                return;
            }

            mInputText.Append(Content);

            Ref<ZyInput::Event> Event = mInputEvents.Append(ZyInput::Event::Type::KeyType);
            Event.KeyType.Content = mInputText.Slice(Offset);
        }

        /// \brief Queues a key release event.
        ///
        /// \param Key The physical key that was released.
        ZY_INLINE void QueueKeyUp(ZyInput::Key Key)
        {
            Ref<ZyInput::Event> Event = mInputEvents.Append(ZyInput::Event::Type::KeyUp);
            Event.KeyAction.Key = Key;
        }

        /// \brief Queues a key press event.
        ///
        /// \param Key The physical key that was pressed.
        ZY_INLINE void QueueKeyDown(ZyInput::Key Key)
        {
            Ref<ZyInput::Event> Event = mInputEvents.Append(ZyInput::Event::Type::KeyDown);
            Event.KeyAction.Key = Key;
        }

        /// \brief Queues a key repeat event, as the system sends while a key is held down.
        ///
        /// \param Key The physical key that is held.
        ZY_INLINE void QueueKeyRepeat(ZyInput::Key Key)
        {
            Ref<ZyInput::Event> Event = mInputEvents.Append(ZyInput::Event::Type::KeyRepeat);
            Event.KeyAction.Key = Key;
        }

        /// \brief Queues a mouse movement event.
        ///
        /// \param X      The absolute X position of the mouse cursor.
        /// \param Y      The absolute Y position of the mouse cursor.
        /// \param DeltaX The relative X movement since the last event.
        /// \param DeltaY The relative Y movement since the last event.
        ZY_INLINE void QueueMouseMove(Real32 X, Real32 Y, Real32 DeltaX, Real32 DeltaY)
        {
            Ref<ZyInput::Event> Event = mInputEvents.Append(ZyInput::Event::Type::MouseMove);
            Event.MouseAxis.X      = X;
            Event.MouseAxis.Y      = Y;
            Event.MouseAxis.DeltaX = DeltaX;
            Event.MouseAxis.DeltaY = DeltaY;
        }

        /// \brief Queues a mouse scroll event.
        ///
        /// \param DeltaX The horizontal scroll delta.
        /// \param DeltaY The vertical scroll delta.
        ZY_INLINE void QueueMouseScroll(Real32 DeltaX, Real32 DeltaY)
        {
            Ref<ZyInput::Event> Event = mInputEvents.Append(ZyInput::Event::Type::MouseScroll);
            Event.MouseScroll.DeltaX = DeltaX;
            Event.MouseScroll.DeltaY = DeltaY;
        }

        /// \brief Queues a mouse button release event.
        ///
        /// \param Button The mouse button that was released.
        ZY_INLINE void QueueMouseButtonUp(ZyInput::Button Button)
        {
            Ref<ZyInput::Event> Event = mInputEvents.Append(ZyInput::Event::Type::MouseUp);
            Event.MouseAction.Button = Button;
        }

        /// \brief Queues a mouse button press event.
        ///
        /// \param Button The mouse button that was pressed.
        ZY_INLINE void QueueMouseButtonDown(ZyInput::Button Button)
        {
            Ref<ZyInput::Event> Event = mInputEvents.Append(ZyInput::Event::Type::MouseDown);
            Event.MouseAction.Button = Button;
        }

        /// \brief Queues a touch arrival event.
        ///
        /// \param ID The identity the platform gave this touch, held until it leaves.
        /// \param X  The X position the touch landed at.
        /// \param Y  The Y position the touch landed at.
        ZY_INLINE void QueueTouchDown(UInt32 ID, Real32 X, Real32 Y)
        {
            Ref<ZyInput::Event> Event = mInputEvents.Append(ZyInput::Event::Type::TouchDown);
            Event.TouchAction.ID = ID;
            Event.TouchAction.X  = X;
            Event.TouchAction.Y  = Y;
        }

        /// \brief Queues a touch movement event.
        ///
        /// \note How far it moved is worked out by the surface, which alone remembers where the touch was.
        ///
        /// \param ID The identity of the touch that moved.
        /// \param X  The absolute X position of the touch.
        /// \param Y  The absolute Y position of the touch.
        ZY_INLINE void QueueTouchMove(UInt32 ID, Real32 X, Real32 Y)
        {
            Ref<ZyInput::Event> Event = mInputEvents.Append(ZyInput::Event::Type::TouchMove);
            Event.TouchAction.ID = ID;
            Event.TouchAction.X  = X;
            Event.TouchAction.Y  = Y;
        }

        /// \brief Queues a touch departure event.
        ///
        /// \param ID The identity of the touch that left.
        /// \param X  The X position the touch left from.
        /// \param Y  The Y position the touch left from.
        ZY_INLINE void QueueTouchUp(UInt32 ID, Real32 X, Real32 Y)
        {
            Ref<ZyInput::Event> Event = mInputEvents.Append(ZyInput::Event::Type::TouchUp);
            Event.TouchAction.ID = ID;
            Event.TouchAction.X  = X;
            Event.TouchAction.Y  = Y;
        }

        /// \brief Queues a touch the system took away before it was lifted.
        ///
        /// \param ID The identity of the touch that was taken away.
        ZY_INLINE void QueueTouchCancel(UInt32 ID)
        {
            Ref<ZyInput::Event> Event = mInputEvents.Append(ZyInput::Event::Type::TouchCancel);
            Event.TouchAction.ID = ID;
        }

        /// \brief Queues a window focus event.
        ///
        /// \param Focused `true` if the window gained focus, `false` if it lost it.
        ZY_INLINE void QueueWindowFocus(Bool Focused)
        {
            Ref<ZyInput::Event> Event = mInputEvents.Append(ZyInput::Event::Type::WindowFocus);
            Event.WindowFocus.State = Focused;
        }

        /// \brief Queues a window resize event.
        ///
        /// \param Width  The new window width in pixels.
        /// \param Height The new window height in pixels.
        ZY_INLINE void QueueWindowResize(UInt16 Width, UInt16 Height)
        {
            Ref<ZyInput::Event> Event = mInputEvents.Append(ZyInput::Event::Type::WindowResize);
            Event.WindowResize.Width  = Width;
            Event.WindowResize.Height = Height;
        }

        /// \brief Queues a window display scale change event.
        ///
        /// \param Scale The new display scale, one at the platform's standard density.
        ZY_INLINE void QueueWindowScale(Real32 Scale)
        {
            Ref<ZyInput::Event> Event = mInputEvents.Append(ZyInput::Event::Type::WindowScale);
            Event.WindowScale.Scale = Scale;
        }

        /// \brief Queues a window display change event.
        ZY_INLINE void QueueWindowDisplay()
        {
            mInputEvents.Append(ZyInput::Event::Type::WindowDisplay);
        }

        /// \brief Queues a window close request event.
        ZY_INLINE void QueueWindowExit()
        {
            mInputEvents.Append(ZyInput::Event::Type::WindowExit);
        }

        /// \brief Gets the queued input events.
        ///
        /// \return The span of collected events from the current frame.
        ZY_INLINE ConstSpan<ZyInput::Event> GetInputEvents() const
        {
            return mInputEvents;
        }

    private:

        // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
        // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

        Notification             mNotifications;
        Sequence<ZyInput::Event> mInputEvents;
        String<512>              mInputText;
    };
}