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

#include "Kernel.hpp"
#include "Zyphryon.Content/Service.hpp"
#include "Zyphryon.Job/Service.hpp"
#include "Zyphryon.Network/Service.hpp"
#include "Zyphryon.Replication/Service.hpp"
#include "Zyphryon.Scene/Service.hpp"

#if !defined(ZY_MODE_HEADLESS)
#include "Zyphryon.Audio/Service.hpp"
#include "Zyphryon.Graphic/Service.hpp"
#include "Zyphryon.Input/Service.hpp"
#include "Zyphryon.Platform/Service.hpp"
#include "Zyphryon.Render/Service.hpp"
#endif

#if   defined(ZY_PLATFORM_WEB)
#include <emscripten.h>
#endif

// -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
// [   CODE   ]
// -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

namespace ZyRuntime
{
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    Kernel::Kernel()
        : mAlive { false },
          mDue   { 0.0 }
    {
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    void Kernel::Save(JsonObject Root)
    {
#if !defined(ZY_MODE_HEADLESS)

        if (ConstRetainer<ZyPlatform::Service> Platform = GetService<ZyPlatform::Service>())
        {
            ConstRef<ZyPlatform::Window>  Window  = Platform->GetWindow();
            ConstRef<ZyPlatform::Display> Display = Platform->GetDisplay();

            Startup::Window Settings = mStartup.GetWindow();

            if (const ConstPtr<ZyPlatform::Monitor> Monitor = Display.GetMonitor(Window))
            {
                Settings.Monitor = Monitor->GetName();
            }

            // A window covering its monitor has no size of its own, so the one it had before is left as it was.
            if (!Window.IsFullscreen())
            {
                Settings.Width  = static_cast<UInt32>(Round(Window.GetWidth() / Window.GetScale()));
                Settings.Height = static_cast<UInt32>(Round(Window.GetHeight() / Window.GetScale()));
            }
            Settings.Fullscreen = Window.IsFullscreen();
            mStartup.SetWindow(Settings);
        }

        if (ConstRetainer<ZyGraphic::Service> Graphic = GetService<ZyGraphic::Service>())
        {
            Startup::Graphic Settings = mStartup.GetGraphic();
            Settings.Tearless = Graphic->IsTearless();
            mStartup.SetGraphic(Settings);
        }

#endif

        mStartup.Save(Root);
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    void Kernel::Run(UInt Count, ConstPtr<ConstPtr<Char>> Arguments, AnyRef<ZyEngine::Modules> Modules)
    {
        ZY_PROFILE_THREAD("Main Thread");

        // Parse the command line first, so the application can consult it while it configures itself.
        mEnvironment.Parse(Count, Arguments);

        // Let the application overwrite the defaults before any service reads them.
        OnConfigure(mStartup);

        // A service the application needs failed, so the application never started and is not told to stop.
        if (!Initialize(Move(Modules)))
        {
            Shutdown();
            return;
        }

        // Start the frame clock now, so the first delta leaves out the time spent starting up.
        mTimer.Reset();

#if !defined(ZY_PLATFORM_WEB)

        // An application that failed to initialize is terminated without ever being ticked.
        while (mAlive && Tick())
        {
            // Every frame runs inside Tick.
        }

#else

        // The browser owns the loop from here, and never returns to this frame.
        if (mAlive)
        {
            emscripten_set_main_loop_arg(& Kernel::OnFrame, this, 0, true);
        }

#endif

        Terminate();
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    void Kernel::Quit()
    {
        mAlive = false;
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    Bool Kernel::Initialize(AnyRef<ZyEngine::Modules> Modules)
    {
#if !defined(ZY_MODE_HEADLESS)

        // A headless start, as a server makes, opens no window and so brings up nothing that draws, plays or listens.
        const Bool Shown = !mStartup.IsHeadless();

        Retainer<ZyPlatform::Service> Platform;

        if (Shown)
        {
            LOG_I("Kernel: Creating platform service");
            Platform = Register<ZyPlatform::Service>();
            if (!Platform->Initialize(
                mStartup.GetWindow().Monitor,
                mStartup.GetWindow().Title,
                mStartup.GetWindow().Width,
                mStartup.GetWindow().Height,
                mStartup.GetWindow().Borderless,
                mStartup.GetWindow().Fullscreen))
            {
                LOG_E("Kernel: Failed to initialize platform service");
                return false;
            }

            LOG_I("Kernel: Creating input service");
            ConstRetainer<ZyInput::Service> Input = Register<ZyInput::Service>();
            Input->OnWindowExit.AddMethod<& Kernel::OnWindowExit>(this);
            Input->OnWindowFocus.AddMethod<& Kernel::OnWindowFocus>(this);
            Input->OnWindowResize.AddMethod<& Kernel::OnWindowResize>(this);
            Input->OnWindowDisplay.AddMethod<& Kernel::OnWindowDisplay>(this);
        }

#endif

        LOG_I("Kernel: Creating job service");
        Register<ZyJob::Service>();

        LOG_I("Kernel: Creating network service");
        if (ConstRetainer<ZyNetwork::Service> Network = Register<ZyNetwork::Service>(); !Network->Initialize())
        {
            Unregister<ZyNetwork::Service>();

            LOG_W("Kernel: Failed to initialize network service");
        }

        LOG_I("Kernel: Creating content service");
        Register<ZyContent::Service>();

        LOG_I("Kernel: Creating scene service");
        Register<ZyScene::Service>();

        LOG_I("Kernel: Creating replication service");
        Register<ZyReplication::Service>();

#if !defined(ZY_MODE_HEADLESS)

        Retainer<ZyGraphic::Service>  Graphic;
        Retainer<ZyAudio::Service>    Audio;
        
        if (Shown)
        {
            LOG_I("Kernel: Creating graphic service");
            Graphic = Register<ZyGraphic::Service>();

            LOG_I("Kernel: Creating audio service");
            Audio = Register<ZyAudio::Service>();

            LOG_I("Kernel: Creating render service");
            Register<ZyRender::Service>();
        }

#endif

        // Attaches external modules to the engine, allowing them to register their own services and systems.
        for (Ref<Unique<ZyEngine::Module>> Module : Modules)
        {
            LOG_I("Kernel: Attaching module '{0}' v.{1}", Module->GetName(), Module->GetVersion());
            Module->OnAttach(* this);
        }

        // Only attached modules are kept, so a startup that fails before this point has none to detach.
        mModules = Move(Modules);

#if !defined(ZY_MODE_HEADLESS)

        if (Shown)
        {
            Ref<ZyPlatform::Window> Window = Platform->GetWindow();

            LOG_I("Kernel: Initializing graphic service");
            ZyGraphic::Configuration Config;
            Config.Tearless    = mStartup.GetGraphic().Tearless;
            Config.Width       = Window.GetWidth();
            Config.Height      = Window.GetHeight();
            Config.ColorFormat = mStartup.GetGraphic().ColorFormat;
            Config.DepthFormat = mStartup.GetGraphic().DepthFormat;

            // A surface the kernel picks starts without HDR, which the display check after startup turns on when the display has it.
            if (Config.ColorFormat == ZyGraphic::TextureFormat::Unspecified)
            {
                Config.ColorFormat = ZyGraphic::TextureFormat::RGBA8UIntNorm_sRGB;
            }

            if (!Graphic->Initialize(mStartup.GetGraphic().Driver, Window.GetHandle(), Config))
            {
                LOG_E("Kernel: Failed to initialize graphic service");
                return false;
            }

            LOG_I("Kernel: Initializing audio service");

            // Plenty of machines have no output device, and a game without sound still plays.
            if (!Audio->Initialize(mStartup.GetAudio().Adapter))
            {
                LOG_W("Kernel: Failed to initialize audio service, continuing without sound");
            }
        }

#endif

        mAlive = OnInitialize();

#if !defined(ZY_MODE_HEADLESS)

        // Show the window only once the application has started, unless it asked to show the window itself.
        if (Shown)
        {
            Platform->GetWindow().SetVisible(mAlive && mStartup.GetWindow().Visible);

            // The display the window starts on is followed as any later one is.
            OnWindowDisplay();
        }

#endif

        return true;
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    Bool Kernel::Tick()
    {
        const Real64 Elapsed = mTimer.Step();
        mMeter.Record(Elapsed);

        const Real64 Delta = (mStartup.GetStep() > 0.0 ? mStartup.GetStep() : Elapsed);

        OnTick(Delta);

        ZyEngine::Subsystem::Host::Tick(Delta);

#if !defined(ZY_PLATFORM_WEB)

        if (const UInt32 Rate = mStartup.GetRate(); Rate > 0)
        {
            // Each tick is due a share of the second after the one before, so a wait that ran long is made up next.
            mDue += 1.0 / Rate;

            if (const Real64 Now = mTimer.GetSeconds(); mDue > Now)
            {
                ZyPlatform::Timer::Wait(mDue - Now);
            }
            else
            {
                mDue = Now;
            }
        }

#endif

        ZY_PROFILE_FRAME;
        return mAlive;
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    void Kernel::Terminate()
    {
        OnTerminate();

        Shutdown();
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    void Kernel::Shutdown()
    {
        // Modules detach while the services they registered with are still alive.
        for (Ref<Unique<ZyEngine::Module>> Module : mModules)
        {
            Module->OnDetach(* this);
        }

        Teardown();

        // The application no longer owns `main`, so this is the last place its log tail can be written out.
        ZyLog::Flush();

#if defined(ZY_PLATFORM_WEB)

        // Unregister the main loop callback to stop the engine from ticking after shutdown.
        emscripten_cancel_main_loop();

#endif
    }

#if defined(ZY_PLATFORM_WEB)

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    void Kernel::OnFrame(Ptr<void> Instance)
    {
        const Ptr<Kernel> Executor = static_cast<Ptr<Kernel>>(Instance);

        if (!Executor->Tick())
        {
            Executor->Terminate();
        }
    }

#endif

#if !defined(ZY_MODE_HEADLESS)

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    Bool Kernel::OnWindowExit()
    {
        Quit();
        return false;
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    Bool Kernel::OnWindowResize(UInt32 Width, UInt32 Height)
    {
        if (ConstRetainer<ZyGraphic::Service> Graphic = GetService<ZyGraphic::Service>())
        {
            Graphic->Resize(Width, Height);
        }
        return false;
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    Bool Kernel::OnWindowFocus(Bool Focused)
    {
        ConstRetainer<ZyAudio::Service> Audio = GetService<ZyAudio::Service>();

        if (Audio && mStartup.GetAudio().Pause)
        {
            if (Focused)
            {
                Audio->Restore();
            }
            else
            {
                Audio->Suspend();
            }
        }
        return false;
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    Bool Kernel::OnWindowDisplay()
    {
        ConstRetainer<ZyPlatform::Service> Platform = GetService<ZyPlatform::Service>();
        ConstRetainer<ZyGraphic::Service>  Graphic  = GetService<ZyGraphic::Service>();

        // A format the application chose is its own, so the kernel follows the display only with one it picks.
        if (!Platform || !Graphic || mStartup.GetGraphic().ColorFormat != ZyGraphic::TextureFormat::Unspecified)
        {
            return false;
        }

        ConstRef<ZyPlatform::Window>        Window  = Platform->GetWindow();
        const ConstPtr<ZyPlatform::Monitor> Monitor = Platform->GetDisplay().GetMonitor(Window);

        // A driver that cannot show HDR shows every display as one without it.
        const Bool   Capable = Graphic->GetDescription().Capabilities.SupportsDisplayHDR;
        const Real32 White   = (Monitor && Capable) ? Monitor->GetWhite() : 0.0f;

        const ZyGraphic::TextureFormat Format = (White > 0.0f)
            ? ZyGraphic::TextureFormat::RGBA16Float
            : ZyGraphic::TextureFormat::RGBA8UIntNorm_sRGB;

        Graphic->SetFormat(Format);

        OnDisplay(White);
        return false;
    }

#endif
}