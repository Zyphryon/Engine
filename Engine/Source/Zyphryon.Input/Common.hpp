// -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
// Copyright (C) 2021-2026 by Agustin L. Alvarez. All rights reserved.
//
// This work is licensed under the terms of the MIT license.
//
// For a copy, see <https://opensource.org/licenses/MIT>.
// -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

#pragma once

// -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
// [   CODE   ]
// -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

namespace ZyInput
{
    /// \brief Enumerates possible key or button actions.
    enum class Action : UInt8
    {
        Pressed,  ///< Key or button was pressed.
        Held,     ///< Key or button is being held down.
        Released, ///< Key or button was released.
    };

    /// \brief Enumerates mouse buttons.
    enum class Button : UInt8
    {
        Unknown, ///< Unknown or unsupported mouse button.
        Left,    ///< Left mouse button.
        Middle,  ///< Middle mouse button.
        Right,   ///< Right mouse button.
        Back,    ///< Back navigation button on mouse.
        Forward, ///< Forward navigation button on mouse.
    };

    /// \brief Enumerates physical key codes.
    enum class Key : UInt8
    {
        Unknown,        ///< Unknown or unmapped key.
        Space,          ///< Space bar.
        Apostrophe,     ///< Apostrophe (') key.
        Comma,          ///< Comma (,) key.
        Minus,          ///< Minus (-) key.
        Period,         ///< Period (.) key.
        Slash,          ///< Forward slash (/) key.
        Alpha0,         ///< Number key 0.
        Alpha1,         ///< Number key 1.
        Alpha2,         ///< Number key 2.
        Alpha3,         ///< Number key 3.
        Alpha4,         ///< Number key 4.
        Alpha5,         ///< Number key 5.
        Alpha6,         ///< Number key 6.
        Alpha7,         ///< Number key 7.
        Alpha8,         ///< Number key 8.
        Alpha9,         ///< Number key 9.
        Semicolon,      ///< Semicolon (;) key.
        Equal,          ///< Equal sign (=) key.
        A,              ///< Key A.
        B,              ///< Key B.
        C,              ///< Key C.
        D,              ///< Key D.
        E,              ///< Key E.
        F,              ///< Key F.
        G,              ///< Key G.
        H,              ///< Key H.
        I,              ///< Key I.
        J,              ///< Key J.
        K,              ///< Key K.
        L,              ///< Key L.
        M,              ///< Key M.
        N,              ///< Key N.
        O,              ///< Key O.
        P,              ///< Key P.
        Q,              ///< Key Q.
        R,              ///< Key R.
        S,              ///< Key S.
        T,              ///< Key T.
        U,              ///< Key U.
        V,              ///< Key V.
        W,              ///< Key W.
        X,              ///< Key X.
        Y,              ///< Key Y.
        Z,              ///< Key Z.
        Backslash,      ///< Backslash (\) key.
        Grave,          ///< Grave accent (`) key.
        Escape,         ///< Escape key.
        Enter,          ///< Enter/Return key.
        Tab,            ///< Tab key.
        Backspace,      ///< Backspace key.
        Insert,         ///< Insert key.
        Delete,         ///< Delete key.
        Right,          ///< Right arrow key.
        Left,           ///< Left arrow key.
        Down,           ///< Down arrow key.
        Up,             ///< Up arrow key.
        PageUp,         ///< Page Up key.
        PageDown,       ///< Page Down key.
        Home,           ///< Home key.
        End,            ///< End key.
        Capital,        ///< Caps Lock key.
        Scroll,         ///< Scroll Lock key.
        NumLock,        ///< Num Lock key.
        Print,          ///< Print Screen key.
        Pause,          ///< Pause/Break key.
        F1,             ///< F1 function key.
        F2,             ///< F2 function key.
        F3,             ///< F3 function key.
        F4,             ///< F4 function key.
        F5,             ///< F5 function key.
        F6,             ///< F6 function key.
        F7,             ///< F7 function key.
        F8,             ///< F8 function key.
        F9,             ///< F9 function key.
        F10,            ///< F10 function key.
        F11,            ///< F11 function key.
        F12,            ///< F12 function key.
        Keypad0,        ///< Keypad number 0.
        Keypad1,        ///< Keypad number 1.
        Keypad2,        ///< Keypad number 2.
        Keypad3,        ///< Keypad number 3.
        Keypad4,        ///< Keypad number 4.
        Keypad5,        ///< Keypad number 5.
        Keypad6,        ///< Keypad number 6.
        Keypad7,        ///< Keypad number 7.
        Keypad8,        ///< Keypad number 8.
        Keypad9,        ///< Keypad number 9.
        Decimal,        ///< Numpad decimal point.
        Divide,         ///< Numpad division.
        Multiply,       ///< Numpad multiplication.
        Subtract,       ///< Numpad subtraction.
        Add,            ///< Numpad addition.
        LeftBracket,    ///< Left bracket ([) key.
        LeftShift,      ///< Left Shift key.
        LeftCtrl,       ///< Left Control key.
        LeftAlt,        ///< Left Alt key.
        LeftSuper,      ///< Left Super key (Windows/Command).
        Menu,           ///< Menu/Context key.
        RightBracket,   ///< Right bracket (]) key.
        RightShift,     ///< Right Shift key.
        RightCtrl,      ///< Right Control key.
        RightAlt,       ///< Right Alt key.
        RightSuper,     ///< Right Super key (Windows/Command).
    };

    /// \brief Specifies the modifier keys held, either side of each counting.
    enum class Modifier : UInt8
    {
        None    = 0,      ///< No modifier key held.
        Shift   = 1 << 0, ///< Either Shift key held.
        Control = 1 << 1, ///< Either Control key held.
        Alt     = 1 << 2, ///< Either Alt key held.
        Super   = 1 << 3, ///< Either Super key (Windows/Command) held.
    };
    ZY_DEFINE_BITWISE_ENUM(Modifier)

    /// \brief Specifies how far along a touch is in the life it has on screen.
    enum class Phase : UInt8
    {
        Began,     ///< The touch arrived this frame.
        Moved,     ///< The touch was down when the frame opened and is down still.
        Ended,     ///< The touch lifted this frame.
        Cancelled, ///< The touch was taken away this frame by the system rather than by whoever made it.
    };

    /// \brief Represents a single input event and its data.
    struct Event final
    {
        /// \brief Enumerates the type of input event.
        enum class Type : UInt8
        {
            KeyType,       ///< Key type event (text input).
            KeyUp,         ///< Key release event.
            KeyDown,       ///< Key press event.
            KeyRepeat,     ///< Key repeat event.
            MouseMove,     ///< Mouse movement event.
            MouseScroll,   ///< Mouse scroll wheel event.
            MouseUp,       ///< Mouse button release event.
            MouseDown,     ///< Mouse button press event.
            TouchDown,     ///< Touch arrival event.
            TouchMove,     ///< Touch movement event.
            TouchUp,       ///< Touch departure event.
            TouchCancel,   ///< Touch revoked by the system before it was lifted.
            WindowFocus,   ///< Window focus gained or lost.
            WindowResize,  ///< Window size change event.
            WindowScale,   ///< Window display scale change event.
            WindowDisplay, ///< Window display mode change event.
            WindowExit,    ///< Window close request.
            Unknown,       ///< Unknown event.
        };

        /// The kind of event.
        Type Kind;

        /// The data the event carries, read through the member its kind names.
        union
        {
            /// \brief Holds the data for \ref Type::KeyType.
            ///
            /// \note The text is a view into the poller's buffer, not a copy.
            struct
            {
                Text Content; ///< The text typed, as UTF-8.
            } KeyType;

            /// \brief Holds the data for \ref Type::KeyUp, \ref Type::KeyDown and \ref Type::KeyRepeat.
            struct
            {
                Key Key; ///< The physical key.
            } KeyAction;

            /// \brief Holds the data for \ref Type::MouseMove.
            struct
            {
                Real32 X;      ///< The X position of the cursor.
                Real32 Y;      ///< The Y position of the cursor.
                Real32 DeltaX; ///< The distance moved along X since the last event.
                Real32 DeltaY; ///< The distance moved along Y since the last event.
            } MouseAxis;

            /// \brief Holds the data for \ref Type::MouseUp and \ref Type::MouseDown.
            struct
            {
                Button Button; ///< The mouse button.
            } MouseAction;

            /// \brief Holds the data for \ref Type::MouseScroll.
            struct
            {
                Real32 DeltaX; ///< The distance scrolled along X since the last event.
                Real32 DeltaY; ///< The distance scrolled along Y since the last event.
            } MouseScroll;

            /// \brief Holds the data for the touch events, \ref Type::TouchDown through \ref Type::TouchCancel.
            struct
            {
                UInt32 ID;     ///< The identity the platform gave this touch, held until it leaves.
                Real32 X;      ///< The X position of the touch.
                Real32 Y;      ///< The Y position of the touch.
                Real32 DeltaX; ///< The distance moved along X since the last event.
                Real32 DeltaY; ///< The distance moved along Y since the last event.
            } TouchAction;

            /// \brief Holds the data for \ref Type::WindowFocus.
            struct
            {
                Bool State; ///< `true` if focus gained, `false` if lost.
            } WindowFocus;

            /// \brief Holds the data for \ref Type::WindowResize.
            struct
            {
                UInt32 Width;  ///< The new width of the window in pixels.
                UInt32 Height; ///< The new height of the window in pixels.
            } WindowResize;

            /// \brief Holds the data for \ref Type::WindowScale.
            struct
            {
                Real32 Scale; ///< The new display scale, one at the platform's standard density.
            } WindowScale;
        };

        /// \brief Constructs an event with no type information.
        ZY_INLINE Event()
            : Kind { Type::Unknown }
        {
        }

        /// \brief Constructs an event with the specified type.
        ///
        /// \param Kind The kind of event to construct.
        template<typename Type>
        ZY_INLINE Event(Type Kind)
            : Kind { Kind }
        {
        }
    };
}