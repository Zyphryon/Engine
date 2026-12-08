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

#include "Cursor.hpp"
#include "Dispatcher.hpp"

// -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
// [   CODE   ]
// -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

namespace ZyPlatform
{
    /// \brief Represents the platform window, the surface frames are presented to and input arrives through.
    class ZY_API Window final : public Retainable<Window>
    {
        friend class Service;

    public:

        /// \brief The native handle the platform knows the window by.
        using Handle = Ptr<void>;

    public:

        /// \brief Constructs a new window.
        ///
        /// \param Dispatcher The dispatcher the window queues its events into.
        ZY_INLINE Window(Ref<Dispatcher> Dispatcher)
            : mDispatcher { Dispatcher },
              mX          { 0 },
              mY          { 0 },
              mWidth      { 0 },
              mHeight     { 0 },
              mScale      { 1.0f },
              mStates     { State::None }
        {
        }

        /// \brief Destroys the window and releases its resources.
        ~Window();

        /// \brief Gets the native platform handle for graphics API interop.
        ///
        /// \return The opaque native handle, cast to the platform's own type by the caller.
        Handle GetHandle() const;

        /// \brief Sets the title of the window.
        ///
        /// \param Title The new window title.
        void SetTitle(Text Title);

        /// \brief Gets the current title of the window.
        ///
        /// \return The current window title.
        ZY_INLINE Text GetTitle() const
        {
            return mTitle;
        }

        /// \brief Sets the icon the platform shows for the window, in its frame, its taskbar or the tab of its page.
        ///
        /// \param Data   The pixels row by row from the top, each red, green, blue and alpha bytes, or empty for the default.
        /// \param Width  The width of the icon in pixels.
        /// \param Height The height of the icon in pixels.
        void SetIcon(ConstSpan<Byte> Data, UInt32 Width, UInt32 Height);

        /// \brief Sets the position of the window on the screen.
        ///
        /// \param X The X coordinate for the window position.
        /// \param Y The Y coordinate for the window position.
        void SetPosition(SInt32 X, SInt32 Y);

        /// \brief Gets the current X coordinate of the window position.
        ///
        /// \return The X coordinate of the window.
        ZY_INLINE SInt32 GetX() const
        {
            return mX;
        }

        /// \brief Gets the current Y coordinate of the window position.
        ///
        /// \return The Y coordinate of the window.
        ZY_INLINE SInt32 GetY() const
        {
            return mY;
        }

        /// \brief Moves the window with the pointer as a frame's title would, from a left press until its release.
        void Drag();

        /// \brief Sets the visibility of the window.
        ///
        /// \param Visible `true` to make the window visible, otherwise `false`.
        void SetVisible(Bool Visible);

        /// \brief Checks whether the window is currently visible.
        ///
        /// \return `true` if visible, otherwise `false`.
        ZY_INLINE Bool IsVisible() const
        {
            return HasBit(mStates, State::Visible);
        }

        /// \brief Minimizes the window, which stays open for the user to bring back from the platform's own bar.
        void Minimize();

        /// \brief Maximizes the window over the work area of the monitor it stands on.
        void Maximize();

        /// \brief Brings the window to the foreground and focuses it.
        void SetFocus();

        /// \brief Checks whether the window has input focus.
        ///
        /// \return `true` if focused, otherwise `false`.
        ZY_INLINE Bool IsFocused() const
        {
            return HasBit(mStates, State::Focused);
        }

        /// \brief Checks whether the window is in borderless mode.
        ///
        /// \return `true` if the window has no border or title bar, `false` otherwise.
        ZY_INLINE Bool IsBorderless() const
        {
            return HasBit(mStates, State::Borderless);
        }

        /// \brief Sets the fullscreen state of the window.
        ///
        /// \param Fullscreen `true` to set the window to fullscreen mode, otherwise `false`.
        void SetFullscreen(Bool Fullscreen);

        /// \brief Checks whether the window is in fullscreen mode.
        ///
        /// \return `true` if fullscreen, otherwise `false`.
        ZY_INLINE Bool IsFullscreen() const
        {
            return HasBit(mStates, State::Fullscreen);
        }

        /// \brief Checks whether the window is in windowed mode.
        ///
        /// \return `true` if the window is not fullscreen, `false` otherwise.
        ZY_INLINE Bool IsWindowed() const
        {
            return !IsFullscreen();
        }

        /// \brief Sets the size of the window.
        ///
        /// \param Width  The new width of the window.
        /// \param Height The new height of the window.
        void SetSize(UInt32 Width, UInt32 Height);

        /// \brief Gets the current width of the window.
        ///
        /// \return The current window width.
        ZY_INLINE UInt32 GetWidth() const
        {
            return mWidth;
        }

        /// \brief Gets the current height of the window.
        ///
        /// \return The current window height.
        ZY_INLINE UInt32 GetHeight() const
        {
            return mHeight;
        }

        /// \brief Gets the scale of the monitor the window stands on.
        ///
        /// \return The number of pixels one unit of a standard density display takes, `1.0` at 96 DPI.
        ZY_INLINE Real32 GetScale() const
        {
            return mScale;
        }

        /// \brief Sets the cursor the pointer wears over the window, in place of the system's arrow.
        ///
        /// \param Cursor The cursor to wear, or `nullptr` to wear the system's arrow again.
        void SetCursor(ConstPtr<Cursor> Cursor);

        /// \brief Sets the cursor position relative to the window.
        ///
        /// \param X The new X position of the cursor.
        /// \param Y The new Y position of the cursor.
        void SetCursorPosition(UInt32 X, UInt32 Y);

        /// \brief Sets the cursor lock state.
        ///
        /// \param Lock `true` to lock the cursor, otherwise `false`.
        void SetCursorLock(Bool Lock);

        /// \brief Checks whether the cursor is locked.
        ///
        /// \return `true` if the cursor is locked, otherwise `false`.
        ZY_INLINE Bool IsCursorLocked() const
        {
            return HasBit(mStates, State::Locked);
        }

        /// \brief Puts text on the system clipboard, in place of what it held.
        ///
        /// \param Content The text, in UTF-8.
        void SetClipboard(Text Content);

        /// \brief Gets the text the system clipboard holds.
        ///
        /// \return The text, in UTF-8, or empty when the clipboard holds none.
        Str GetClipboard();

    private:

        /// \brief Specifies the state of the window.
        enum class State : UInt8
        {
            None       = 0,        ///< The window has no state set.
            Visible    = 1 << 0,   ///< The window is visible.
            Focused    = 1 << 1,   ///< The window is focused.
            Locked     = 1 << 2,   ///< The cursor is locked.
            Held       = 1 << 3,   ///< The frame is being resized by hand, so resizes wait until it is let go.
            Borderless = 1 << 4,   ///< The window is borderless.
            Fullscreen = 1 << 5,   ///< The window is fullscreen.
        };
        ZY_DEFINE_BITWISE_FRIEND_ENUM(State)

        /// \brief Initializes the platform-specific implementation of the window.
        ///
        /// \param Title      The title of the window.
        /// \param X          The initial X position of the window.
        /// \param Y          The initial Y position of the window.
        /// \param Width      The initial width of the window.
        /// \param Height     The initial height of the window.
        /// \param Scale      The scale of the monitor the window opens on.
        /// \param Borderless `true` to create a borderless window, otherwise `false`.
        /// \param Fullscreen `true` to create a fullscreen window, otherwise `false`.
        /// \return `true` if the window was successfully initialized, otherwise `false`.
        Bool Initialize(
            Text   Title,
            SInt32 X,
            SInt32 Y,
            UInt32 Width,
            UInt32 Height,
            Real32 Scale,
            Bool   Borderless,
            Bool   Fullscreen);

        /// \brief Drains the platform's event queue, translating each event into a dispatcher event.
        void Poll();

    private:

        // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
        // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

        struct Backend;
        Unique<Backend> mBackend;

        // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
        // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

        Ref<Dispatcher> mDispatcher;
        Str             mTitle;
        SInt32          mX;
        SInt32          mY;
        UInt32          mWidth;
        UInt32          mHeight;
        Real32          mScale;
        State           mStates;
    };
}