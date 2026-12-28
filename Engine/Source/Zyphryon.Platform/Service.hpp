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

#include "Display.hpp"
#include "Window.hpp"
#include "Zyphryon.Engine/Subsystem.hpp"

// -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
// [   CODE   ]
// -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

namespace ZyPlatform
{
    /// \brief Represents the platform layer, owning the window and the display and pumping the OS events each frame.
    class ZY_API Service : public ZyEngine::Subsystem
    {
    public:

        /// \brief Constructs the platform service.
        ///
        /// \param Host The system context that owns and manages this service.
        explicit Service(Ref<Host> Host);

        /// \brief Processes platform events and updates window state each frame.
        ///
        /// \param Delta The elapsed time in seconds since the last tick.
        void OnTick(Real64 Delta) override;

        /// \brief Initializes the platform window with the specified configuration.
        ///
        /// \param Target     The name of the monitor to open the window on, or empty for the primary one.
        /// \param Title      The title to display in the window's title bar.
        /// \param Width      The width of the window at standard density, scaled to the monitor and clamped to it.
        /// \param Height     The height of the window at standard density, scaled to the monitor and clamped to it.
        /// \param Borderless `true` to create the window without borders or title bar, `false` to give it both.
        /// \param Fullscreen `true` to create the window in fullscreen mode, `false` to open it windowed.
        /// \return `true` if the window was successfully initialized, otherwise `false`.
        Bool Initialize(Text Target, Text Title, UInt32 Width, UInt32 Height, Bool Borderless, Bool Fullscreen);

        /// \brief Gets the language the user reads the system in.
        ///
        /// \return The language tag such as `es-AR`, or empty when the platform reports none.
        Str GetLocale() const;

        /// \brief Gets the display managed by the platform service.
        ///
        /// \return The reference to the display.
        ZY_INLINE Ref<Display> GetDisplay()
        {
            return mDisplay;
        }

        /// \brief Gets the primary window managed by the platform service.
        ///
        /// \return The reference to the primary window.
        ZY_INLINE Ref<Window> GetWindow()
        {
            return mWindow;
        }

    private:

        /// \brief Readies the process for the platform before any monitor or window is read, such as how it is scaled.
        void Prepare();

    private:

        // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
        // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

        Dispatcher               mDispatcher;
        Sequence<ZyInput::Event> mEvents;
        Window                   mWindow;
        Display                  mDisplay;
    };
}