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

#include "Zyphryon.Platform/Driver/Linux/X11.hpp"

// -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
// [   CODE   ]
// -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

namespace ZyGraphic::OGL
{
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    template<typename Type>
    static Type Resolve(ConstRef<Loader> Loader, Text Name)
    {
        return reinterpret_cast<Type>(Loader.Find(Name));
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    static EGLContext CreateContext(ConstRef<EGLInterface> Interface, EGLDisplay Display, EGLConfig Config, UInt8 Version)
    {
        const SInt32 Attributes[] =
        {
            EGL_CONTEXT_MAJOR_VERSION,       Version / 10,
            EGL_CONTEXT_MINOR_VERSION,       Version % 10,
            EGL_CONTEXT_OPENGL_PROFILE_MASK, EGL_CONTEXT_OPENGL_CORE_PROFILE_BIT,
#if !defined(NDEBUG)
            EGL_CONTEXT_OPENGL_DEBUG,        1,
#endif
            EGL_NONE
        };
        return Interface.CreateContext(Display, Config, nullptr, Attributes);
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    static void ResolveDepthBits(TextureFormat Format, Ref<SInt32> Depth, Ref<SInt32> Stencil)
    {
        switch (Format)
        {
        case TextureFormat::D16UIntNorm:
            Depth   = 16;
            Stencil = 0;
            break;
        case TextureFormat::D32Float:
            Depth   = 32;
            Stencil = 0;
            break;
        case TextureFormat::D24S8UIntNorm:
            Depth   = 24;
            Stencil = 8;
            break;
        case TextureFormat::D32S8UIntNorm:
            Depth   = 32;
            Stencil = 8;
            break;
        default:
            Depth   = 0;
            Stencil = 0;
            break;
        }
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    static SInt32 GetConfigAttribute(
        ConstRef<EGLInterface> Interface,
        EGLDisplay             Display,
        EGLConfig              Config,
        SInt32                 Attribute)
    {
        SInt32 Value = 0;
        Interface.GetConfigAttrib(Display, Config, Attribute, AddressOf(Value));
        return Value;
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    static EGLConfig SelectConfig(
        ConstRef<EGLInterface> Interface,
        EGLDisplay             Display,
        SInt32                 Visual,
        SInt32                 Depth,
        SInt32                 Stencil)
    {
        const SInt32 Attributes[] =
        {
            EGL_SURFACE_TYPE,    EGL_WINDOW_BIT,
            EGL_RENDERABLE_TYPE, EGL_OPENGL_BIT,
            EGL_RED_SIZE,        8,
            EGL_GREEN_SIZE,      8,
            EGL_BLUE_SIZE,       8,
            EGL_DEPTH_SIZE,      Depth,
            EGL_STENCIL_SIZE,    Stencil,
            EGL_NONE
        };

        SInt32 Count = 0;
        Interface.ChooseConfig(Display, Attributes, nullptr, 0, AddressOf(Count));

        Sequence<EGLConfig> Configs;
        Configs.Resize(Count);
        Interface.ChooseConfig(Display, Attributes, Configs.GetData(), Count, AddressOf(Count));

        // EGL lists the least over-provisioned depth first, so the first one with the window's visual is the best.
        for (const EGLConfig Config : Configs)
        {
            if (GetConfigAttribute(Interface, Display, Config, EGL_NATIVE_VISUAL_ID) == Visual)
            {
                return Config;
            }
        }
        return nullptr;
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    Context::Context()
        : mLoader     { nullptr },
          mConfig     { },
          mWindow     { 0 },
          mConnection { nullptr },
          mDisplay    { nullptr },
          mSurface    { nullptr },
          mHandle     { nullptr },
          mSwap       { nullptr },
          mInterval   { nullptr }
    {
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    Context::~Context()
    {
        if (mDisplay)
        {
            Resolve<EGLMakeCurrent>(* mLoader, "eglMakeCurrent")(mDisplay, nullptr, nullptr, nullptr);

            if (mHandle)
            {
                Resolve<EGLDestroyContext>(* mLoader, "eglDestroyContext")(mDisplay, mHandle);
            }
            if (mSurface)
            {
                Resolve<EGLDestroySurface>(* mLoader, "eglDestroySurface")(mDisplay, mSurface);
            }
            Resolve<EGLTerminate>(* mLoader, "eglTerminate")(mDisplay);
        }

        if (mConnection)
        {
            ::XCloseDisplay(static_cast<Ptr<::Display>>(mConnection));
        }
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    void Context::Present()
    {
        ZY_PROFILE_SCOPE("Driver::Present");

        reinterpret_cast<EGLSwapBuffers>(mSwap)(mDisplay, mSurface);
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    void Context::SetTearless(Bool Tearless)
    {
        reinterpret_cast<EGLSwapInterval>(mInterval)(mDisplay, Tearless ? 1 : 0);
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    Bool Context::Acquire()
    {
        if (!mHandle)
        {
            return false;
        }
        return Resolve<EGLMakeCurrent>(* mLoader, "eglMakeCurrent")(mDisplay, mSurface, mSurface, mHandle);
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    Bool Context::Create(Ptr<void> Output, Ref<Device>)
    {
        ZY_ASSERT(Output, "The driver needs a window to present into");

        EGLInterface Interface;
        Interface.GetPlatformDisplay  = Resolve<EGLGetPlatformDisplay>(* mLoader, "eglGetPlatformDisplay");
        Interface.Initialize          = Resolve<EGLInitialize>(* mLoader, "eglInitialize");
        Interface.BindAPI             = Resolve<EGLBindAPI>(* mLoader, "eglBindAPI");
        Interface.ChooseConfig        = Resolve<EGLChooseConfig>(* mLoader, "eglChooseConfig");
        Interface.GetConfigAttrib     = Resolve<EGLGetConfigAttrib>(* mLoader, "eglGetConfigAttrib");
        Interface.CreateContext       = Resolve<EGLCreateContext>(* mLoader, "eglCreateContext");
        Interface.CreateWindowSurface = Resolve<EGLCreateWindowSurface>(* mLoader, "eglCreateWindowSurface");
        Interface.MakeCurrent         = Resolve<EGLMakeCurrent>(* mLoader, "eglMakeCurrent");
        mSwap                         = mLoader->Find("eglSwapBuffers");
        mInterval                     = mLoader->Find("eglSwapInterval");

        const Bool Complete = Interface.GetPlatformDisplay && Interface.Initialize && Interface.BindAPI
                           && Interface.ChooseConfig && Interface.GetConfigAttrib && Interface.CreateContext
                           && Interface.CreateWindowSurface && Interface.MakeCurrent && mSwap && mInterval;

        if (!Complete)
        {
            LOG_E("Graphics: Failed to resolve EGL 1.5 entry points (is a GPU driver installed?)");
            return false;
        }

        const Ptr<::Display> Connection = ::XOpenDisplay(nullptr);

        if (!Connection)
        {
            LOG_E("Graphics: Failed to open a connection to the X server (is DISPLAY set?)");
            return false;
        }

        mConnection = Connection;
        mWindow     = reinterpret_cast<UInt>(Output);
        mDisplay    = Interface.GetPlatformDisplay(EGL_PLATFORM_X11_KHR, Connection, nullptr);

        if (!mDisplay || !Interface.Initialize(mDisplay, nullptr, nullptr) || !Interface.BindAPI(EGL_OPENGL_API))
        {
            LOG_E("Graphics: The driver offers no OpenGL through EGL");
            return false;
        }

        XWindowAttributes Attributes { };

        if (!::XGetWindowAttributes(Connection, static_cast<::Window>(mWindow), AddressOf(Attributes)))
        {
            LOG_E("Graphics: Failed to query the window's visual");
            return false;
        }

        SInt32 DepthBits;
        SInt32 StencilBits;
        ResolveDepthBits(mConfig.DepthFormat, DepthBits, StencilBits);

        const SInt32    Visual    = static_cast<SInt32>(::XVisualIDFromVisual(Attributes.visual));
        const EGLConfig Selection = SelectConfig(Interface, mDisplay, Visual, DepthBits, StencilBits);

        if (!Selection)
        {
            LOG_E("Graphics: No framebuffer configuration matches with {0}-bit depth and {1}-bit stencil", DepthBits, StencilBits);
            return false;
        }

        // Writes to the window are gamma-encoded only when it can carry an sRGB back-buffer.
        if (mConfig.ColorFormat == TextureFormat::RGBA8UIntNorm_sRGB)
        {
            static constexpr SInt32 kGamma[] = { EGL_GL_COLORSPACE, EGL_GL_COLORSPACE_SRGB, EGL_NONE };

            mSurface = Interface.CreateWindowSurface(mDisplay, Selection, mWindow, kGamma);

            if (!mSurface)
            {
                LOG_W("Graphics: The window cannot present an sRGB back-buffer");

                mConfig.ColorFormat = TextureFormat::RGBA8UIntNorm;
            }
        }

        if (!mSurface)
        {
            mSurface = Interface.CreateWindowSurface(mDisplay, Selection, mWindow, nullptr);
        }

        if (!mSurface)
        {
            LOG_E("Graphics: Failed to create the surface the window is presented through");
            return false;
        }

        // The newest version the driver grants wins, and a refused one only costs the attempt.
        for (const UInt8 Version : Context::kLadder)
        {
            mHandle = CreateContext(Interface, mDisplay, Selection, Version);

            if (mHandle)
            {
                break;
            }
        }

        if (mHandle == nullptr)
        {
            LOG_E("Graphics: Failed to create an OpenGL core context of any version from 4.6 down to 3.3");
            return false;
        }

        if (!Interface.MakeCurrent(mDisplay, mSurface, mSurface, mHandle))
        {
            LOG_E("Graphics: Failed to make the OpenGL context current");

            Resolve<EGLDestroyContext>(* mLoader, "eglDestroyContext")(mDisplay, mHandle);
            mHandle = nullptr;
            return false;
        }

        SetTearless(mConfig.Tearless);
        return true;
    }
}