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

#include "Zyphryon.Base/Functional/Delegate.hpp"
#include "Zyphryon.Base/Lexical/String.hpp"

// -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
// [   CODE   ]
// -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

namespace ZyLog
{
    /// \brief Represents the callable handed each logged message, on whichever thread logged it.
    using Receiver = Delegate<void(UInt8 Priority, Text Message)>;

    /// \brief Sets what is handed each message besides the console, one at a time.
    ///
    /// \param Target The receiver, which must not log itself, or an empty one for none.
    ZY_API void SetReceiver(AnyRef<Receiver> Target);

    /// \brief Sets the lowest priority still logged, where a message below it is not even formatted.
    ///
    /// \param Priority The lowest priority, from 0 (debug), which logs everything, to 3 (error).
    ZY_API void SetLevel(UInt8 Priority);

    /// \brief Writes a formatted message to all active log outputs.
    ///
    /// \param Priority The severity of the message, from 0 (debug) to 3 (error), which picks its prefix and color.
    /// \param Message  The fully formatted message text to emit.
    ZY_API void Write(UInt8 Priority, Text Message);

    /// \brief Formats a message and writes it to all active log outputs.
    ///
    /// \param Priority   The severity of the message, from 0 (debug) to 3 (error), which picks its prefix and color.
    /// \param Pattern    The format pattern containing literal text and placeholders.
    /// \param Parameters The arguments by position, where a placeholder past the last one writes nothing.
    ZY_API void Write(UInt8 Priority, Text Pattern, ConstSpan<ZyFormat::Argument> Parameters);

    /// \brief Gathers the arguments of a message for the one body that formats and writes it.
    ///
    /// \param Priority   The severity of the message, from 0 (debug) to 3 (error), which picks its prefix and color.
    /// \param Pattern    The format pattern containing literal text and placeholders.
    /// \param Parameters The arguments to substitute into the pattern.
    template<typename... Arguments>
    ZY_INLINE void Print(UInt8 Priority, Text Pattern, AnyRef<Arguments>... Parameters)
    {
        if constexpr (sizeof...(Arguments) > 0)
        {
            const Array<ZyFormat::Argument, sizeof...(Arguments)> Values { ZyFormat::Argument(Parameters)... };

            Write(Priority, Pattern, Values);
        }
        else
        {
            Write(Priority, Pattern, ConstSpan<ZyFormat::Argument>());
        }
    }

/// \def LOG_D
/// \brief Logs a debug-level message.
#define LOG_D(Message, ...) ::ZyLog::Print(0, Message ## _Text, ##__VA_ARGS__)

/// \def LOG_I
/// \brief Logs an info-level message.
#define LOG_I(Message, ...) ::ZyLog::Print(1, Message ## _Text, ##__VA_ARGS__)

/// \def LOG_W
/// \brief Logs a warning-level message.
#define LOG_W(Message, ...) ::ZyLog::Print(2, Message ## _Text, ##__VA_ARGS__)

/// \def LOG_E
/// \brief Logs an error-level message.
#define LOG_E(Message, ...) ::ZyLog::Print(3, Message ## _Text, ##__VA_ARGS__)
}