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

#include "Log.hpp"
#include "Zyphryon.Base/Thread/Atomic.hpp"
#include "Zyphryon.Base/Thread/Mutex.hpp"

#if   defined(ZY_PLATFORM_WINDOWS)
#include <windows.h>
#elif defined(ZY_PLATFORM_LINUX) || defined(ZY_PLATFORM_MACOS)
#include <sys/stat.h>
#include <unistd.h>
#elif defined(ZY_PLATFORM_ANDROID)
#include <android/log.h>
#elif defined(ZY_PLATFORM_WEB)
#include <emscripten/emscripten.h>
#endif

// -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
// [   CODE   ]
// -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

namespace ZyLog
{
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    struct Backend final
    {
        /// The lowest priority still logged.
        Atomic<UInt8> Level   = 0;

        /// The lock held while the receiver is set or called, so it is handed one message at a time.
        Mutex         Access;

        /// The receiver handed each message besides the console, or an empty one for none.
        Receiver      Target;

        /// `true` to write the console with colors, `false` when its output is a file.
        Bool          Colored = Initialize();

        // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
        // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

        static Ref<Backend> Get()
        {
            static Backend Instance;
            return Instance;
        }

        // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
        // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

        static Bool Initialize()
        {
#if   defined(ZY_PLATFORM_WINDOWS)

            const HANDLE Console = GetStdHandle(STD_OUTPUT_HANDLE);
            DWORD        Mode    = 0;
            GetConsoleMode(Console, AddressOf(Mode));
            SetConsoleMode(Console, Mode | ENABLE_VIRTUAL_TERMINAL_PROCESSING);

            // Only a file is left without colors, since the run window of an editor is a pipe that shows them.
            return GetFileType(Console) != FILE_TYPE_DISK;

#elif defined(ZY_PLATFORM_LINUX) || defined(ZY_PLATFORM_MACOS)

            struct stat Output;
            return fstat(STDOUT_FILENO, AddressOf(Output)) != 0 || !S_ISREG(Output.st_mode);

#else

            return false;

#endif
        }

        // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
        // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

        static void Emit(Text Message)
        {
#if   defined(ZY_PLATFORM_WINDOWS)

            DWORD Written = 0;
            WriteFile(GetStdHandle(STD_OUTPUT_HANDLE), Message.GetData(), Message.GetSize(), AddressOf(Written), nullptr);

#elif defined(ZY_PLATFORM_LINUX) || defined(ZY_PLATFORM_MACOS)

            [[maybe_unused]] const ssize_t Written = ::write(STDOUT_FILENO, Message.GetData(), Message.GetSize());

#endif
        }
    };

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    void SetReceiver(AnyRef<Receiver> Target)
    {
        Ref<Backend> Instance = Backend::Get();
        const Guard  Lock(Instance.Access);

        Instance.Target = Move(Target);
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    void SetLevel(UInt8 Priority)
    {
        Backend::Get().Level.store(Priority, std::memory_order_relaxed);
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    void Write(UInt8 Priority, Text Message)
    {
        Ref<Backend> Instance = Backend::Get();

        if (Priority < Instance.Level.load(std::memory_order_relaxed))
        {
            return;
        }

#if   defined(ZY_PLATFORM_WINDOWS) || defined(ZY_PLATFORM_LINUX) || defined(ZY_PLATFORM_MACOS)

        static constexpr Array<Text, 4> kColors   = { "\033[36m", "\033[37m", "\033[33m", "\033[31m" };
        static constexpr Array<Text, 4> kPrefixes = { "[DEBUG] ", "[INFO] ", "[WARNING] ", "[ERROR] " };

        const Text Suffix = Instance.Colored ? Text("\033[0m\n") : Text("\n");

        String<4096> Output;

        if (Instance.Colored)
        {
            Output.Append(kColors[Priority]);
        }
        Output.Append(kPrefixes[Priority]);

        const UInt Room = Output.GetCapacity() - Output.GetSize() - Suffix.GetSize();
        Output.Append(Message.Slice(0, Min(Message.GetSize(), Room)));
        Output.Append(Suffix);

        Backend::Emit(Output);

#elif defined(ZY_PLATFORM_ANDROID)

        static constexpr Array kPriorities(ANDROID_LOG_DEBUG, ANDROID_LOG_INFO, ANDROID_LOG_WARN, ANDROID_LOG_ERROR);
        __android_log_write(kPriorities[static_cast<UInt8>(Priority)], "Zyphryon", Message.GetData());

#elif defined(ZY_PLATFORM_WEB)

        MAIN_THREAD_EM_ASM(
        {
            const jsMessage = UTF8ToString($0, $1);
            const jsMethod  = (["debug", "info", "warn", "error"])[$2] || "log";
            console[jsMethod](jsMessage);
        }, Message.GetData(), Message.GetSize(), static_cast<UInt32>(Priority));

#endif

        const Guard Lock(Instance.Access);
        Instance.Target(Priority, Message);
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    void Write(UInt8 Priority, Text Pattern, ConstSpan<ZyFormat::Argument> Parameters)
    {
        if (Priority < Backend::Get().Level.load(std::memory_order_relaxed))
        {
            return;
        }

        String<4096> Buffer;
        ZyFormat::Processor::Write(Buffer, Pattern, Parameters);

        Write(Priority, Buffer);
    }
}