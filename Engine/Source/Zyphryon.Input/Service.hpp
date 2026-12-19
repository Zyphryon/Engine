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

#include "Mapping.hpp"
#include "Touch.hpp"
#include "Zyphryon.Engine/Subsystem.hpp"

// -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
// [   CODE   ]
// -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

namespace ZyInput
{
    /// \brief Provides high-level management of the input subsystem.
    class ZY_API Service final : public ZyEngine::Subsystem
    {
    public:

        /// The delegates invoked when a key is pressed down.
        MulticastDelegate<Bool(Key)>                                    OnKeyDown;

        /// The delegates invoked when a key is released.
        MulticastDelegate<Bool(Key)>                                    OnKeyUp;

        /// The delegates invoked when the system repeats a key held down.
        MulticastDelegate<Bool(Key)>                                    OnKeyRepeat;

        /// The delegates invoked when a text input is received.
        MulticastDelegate<Bool(Text)>                                   OnKeyType;

        /// The delegates invoked when a mouse button is pressed down.
        MulticastDelegate<Bool(Button)>                                 OnMouseDown;

        /// The delegates invoked when a mouse button is released.
        MulticastDelegate<Bool(Button)>                                 OnMouseUp;

        /// The delegates invoked when the mouse is moved.
        MulticastDelegate<Bool(Real32, Real32, Real32, Real32)>         OnMouseMove;

        /// The delegates invoked when the mouse wheel is scrolled.
        MulticastDelegate<Bool(Real32, Real32)>                         OnMouseScroll;

        /// The delegates invoked when a touch lands on the surface.
        MulticastDelegate<Bool(UInt32, Real32, Real32)>                 OnTouchDown;

        /// The delegates invoked when a touch moves across the surface.
        MulticastDelegate<Bool(UInt32, Real32, Real32)>                 OnTouchMove;

        /// The delegates invoked when a touch leaves the surface.
        MulticastDelegate<Bool(UInt32, Real32, Real32)>                 OnTouchUp;

        /// The delegates invoked when the system takes a touch away before it was lifted.
        MulticastDelegate<Bool(UInt32)>                                 OnTouchCancel;

        /// The delegates invoked when a bound action is pressed or released, after the frame's other events.
        MulticastDelegate<Bool(UInt64, Action)>                         OnAction;

        /// The delegates invoked when the window gains or loses focus.
        MulticastDelegate<Bool(Bool)>                                   OnWindowFocus;

        /// The delegates invoked when the window is resized.
        MulticastDelegate<Bool(UInt32, UInt32)>                         OnWindowResize;

        /// The delegates invoked when the display scale of the window changes.
        MulticastDelegate<Bool(Real32)>                                 OnWindowScale;

        /// The delegates invoked when the window moves onto another monitor or its monitor changes its mode.
        MulticastDelegate<Bool()>                                       OnWindowDisplay;

        /// The delegates invoked when the window is requested to close or exit.
        MulticastDelegate<Bool()>                                       OnWindowExit;

    public:

        /// \brief Constructs the input service.
        ///
        /// \param Host The system context that owns and manages this service.
        explicit Service(Ref<Host> Host);

        /// \brief Processes the input events of the current frame.
        ///
        /// \param Frame The events of the current frame.
        void Process(ConstSpan<Event> Frame);

        /// \brief Dispatches an event to the delegate its kind names.
        ///
        /// \param Event The event to handle.
        /// \return `true` if the event was handled and should not propagate further, otherwise `false`.
        ZY_INLINE Bool Invoke(ConstRef<Event> Event) const
        {
            switch (Event.Kind)
            {
            case Event::Type::KeyType:
                return OnKeyType.Propagate(Event.KeyType.Content);
            case Event::Type::KeyUp:
                return OnKeyUp.Propagate(Event.KeyAction.Key);
            case Event::Type::KeyDown:
                return OnKeyDown.Propagate(Event.KeyAction.Key);
            case Event::Type::KeyRepeat:
                return OnKeyRepeat.Propagate(Event.KeyAction.Key);
            case Event::Type::MouseMove:
                return OnMouseMove.Propagate(
                    Event.MouseAxis.X,
                    Event.MouseAxis.Y,
                    Event.MouseAxis.DeltaX,
                    Event.MouseAxis.DeltaY);
            case Event::Type::MouseScroll:
                return OnMouseScroll.Propagate(Event.MouseScroll.DeltaX, Event.MouseScroll.DeltaY);
            case Event::Type::MouseUp:
                return OnMouseUp.Propagate(Event.MouseAction.Button);
            case Event::Type::MouseDown:
                return OnMouseDown.Propagate(Event.MouseAction.Button);
            case Event::Type::TouchDown:
                return OnTouchDown.Propagate(Event.TouchAction.ID, Event.TouchAction.X, Event.TouchAction.Y);
            case Event::Type::TouchMove:
                return OnTouchMove.Propagate(Event.TouchAction.ID, Event.TouchAction.X, Event.TouchAction.Y);
            case Event::Type::TouchUp:
                return OnTouchUp.Propagate(Event.TouchAction.ID, Event.TouchAction.X, Event.TouchAction.Y);
            case Event::Type::TouchCancel:
                return OnTouchCancel.Propagate(Event.TouchAction.ID);
            case Event::Type::WindowFocus:
                return OnWindowFocus.Propagate(Event.WindowFocus.State);
            case Event::Type::WindowResize:
                return OnWindowResize.Propagate(Event.WindowResize.Width, Event.WindowResize.Height);
            case Event::Type::WindowScale:
                return OnWindowScale.Propagate(Event.WindowScale.Scale);
            case Event::Type::WindowDisplay:
                return OnWindowDisplay.Propagate();
            case Event::Type::WindowExit:
                return OnWindowExit.Propagate();
            default:
                return false;
            }
        }

        /// \brief Checks whether a key was pressed in the current frame.
        ///
        /// \param Key The key to check.
        /// \return `true` if the key transitioned from released to pressed this frame, otherwise `false`.
        ZY_INLINE Bool IsKeyPressed(Key Key) const
        {
            return mKeyboard.IsKeyPressed(Key);
        }

        /// \brief Checks whether a key is currently held down.
        ///
        /// \param Key The key to check.
        /// \return `true` if the key is currently pressed, otherwise `false`.
        ZY_INLINE Bool IsKeyHeld(Key Key) const
        {
            return mKeyboard.IsKeyHeld(Key);
        }

        /// \brief Checks whether a key was released in the current frame.
        ///
        /// \param Key The key to check.
        /// \return `true` if the key transitioned from pressed to released this frame, otherwise `false`.
        ZY_INLINE Bool IsKeyReleased(Key Key) const
        {
            return mKeyboard.IsKeyReleased(Key);
        }

        /// \brief Gets the modifier keys currently held, either side of each counting.
        ///
        /// \return The modifier keys held.
        ZY_INLINE Modifier GetModifiers() const
        {
            return mKeyboard.GetModifiers();
        }

        /// \brief Gets the current X position of the mouse cursor.
        ///
        /// \return The X coordinate of the mouse cursor.
        ZY_INLINE Real32 GetMouseX() const
        {
            return mMouse.GetX();
        }

        /// \brief Gets the current Y position of the mouse cursor.
        ///
        /// \return The Y coordinate of the mouse cursor.
        ZY_INLINE Real32 GetMouseY() const
        {
            return mMouse.GetY();
        }

        /// \brief Gets how far the wheel scrolled along the X axis during the current frame.
        ///
        /// \return The sum of every scroll along the X axis since the frame began.
        ZY_INLINE Real32 GetMouseScrollX() const
        {
            return mMouse.GetScrollX();
        }

        /// \brief Gets how far the wheel scrolled along the Y axis during the current frame.
        ///
        /// \return The sum of every scroll along the Y axis since the frame began.
        ZY_INLINE Real32 GetMouseScrollY() const
        {
            return mMouse.GetScrollY();
        }

        /// \brief Checks whether a mouse button was pressed in the current frame.
        ///
        /// \param Button The mouse button to check.
        /// \return `true` if the button transitioned from released to pressed this frame, otherwise `false`.
        ZY_INLINE Bool IsMouseButtonPressed(Button Button) const
        {
            return mMouse.IsButtonPressed(Button);
        }

        /// \brief Checks whether a mouse button is currently held down.
        ///
        /// \param Button The mouse button to check.
        /// \return `true` if the button is currently pressed, otherwise `false`.
        ZY_INLINE Bool IsMouseButtonHeld(Button Button) const
        {
            return mMouse.IsButtonHeld(Button);
        }

        /// \brief Checks whether a mouse button was released in the current frame.
        ///
        /// \param Button The mouse button to check.
        /// \return `true` if the button transitioned from pressed to released this frame, otherwise `false`.
        ZY_INLINE Bool IsMouseButtonReleased(Button Button) const
        {
            return mMouse.IsButtonReleased(Button);
        }

        /// \brief Gets the touch points resting on the surface this frame.
        ///
        /// \note A point that landed and left inside one frame is still listed, so a quick tap is never missed.
        ///
        /// \return The points, in no particular order.
        ZY_INLINE ConstSpan<Touch::Point> GetTouchPoints() const
        {
            return mTouch.GetPoints();
        }

        /// \brief Gets how many touch points are resting on the surface this frame.
        ///
        /// \return The number of points.
        ZY_INLINE UInt GetTouchCount() const
        {
            return mTouch.GetCount();
        }

        /// \brief Finds the touch point carrying the given identity.
        ///
        /// \param ID The identity to look for.
        /// \return The point, or `nullptr` when no point carries that identity.
        ZY_INLINE ConstPtr<Touch::Point> FindTouch(UInt32 ID) const
        {
            return mTouch.Find(ID);
        }

        /// \brief Gets the actions and the bindings that drive them.
        ///
        /// \return The mapping, read every frame after the devices update.
        ZY_INLINE Ref<Mapping> GetMapping()
        {
            return mMapping;
        }

        /// \brief Checks whether an action was pressed in the current frame.
        ///
        /// \param Action The identifier of the action, from \ref Mapping::Identify.
        /// \return `true` if the action went from released to held this frame, otherwise `false`.
        ZY_INLINE Bool IsActionPressed(UInt64 Action) const
        {
            return mMapping.IsPressed(Action);
        }

        /// \brief Checks whether an action is being held down.
        ///
        /// \param Action The identifier of the action, from \ref Mapping::Identify.
        /// \return `true` if the action is held this frame, otherwise `false`.
        ZY_INLINE Bool IsActionHeld(UInt64 Action) const
        {
            return mMapping.IsHeld(Action);
        }

        /// \brief Checks whether an action was released in the current frame.
        ///
        /// \param Action The identifier of the action, from \ref Mapping::Identify.
        /// \return `true` if the action went from held to released this frame, otherwise `false`.
        ZY_INLINE Bool IsActionReleased(UInt64 Action) const
        {
            return mMapping.IsReleased(Action);
        }

        /// \brief Gets the value an action reads in the current frame.
        ///
        /// \param Action The identifier of the action, from \ref Mapping::Identify.
        /// \return The action's value, zero when nothing bound to it is active.
        ZY_INLINE Real32 GetActionValue(UInt64 Action) const
        {
            return mMapping.GetValue(Action);
        }

    private:

        /// \brief Resets the input state when the application window loses focus.
        void ResetOnFocusLost();

    private:

        // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
        // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

        Sequence<Event> mSynthetic;
        Mouse           mMouse;
        Keyboard        mKeyboard;
        Touch           mTouch;
        Mapping         mMapping;
    };
}