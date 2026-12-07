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

#include <fcntl.h>
#include <unistd.h>

// -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
// [   CODE   ]
// -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

namespace ZyPlatform
{
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    void Service::Prepare()
    {
        // X11 has no per-process scaling to opt out of, and always reports real pixels.
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    Str Service::GetLocale() const
    {
        // The kernel lists the environment the process started with, each entry ending in a zero, and reports no size.
        const SInt32 File = open("/proc/self/environ", O_RDONLY | O_CLOEXEC);

        if (File < 0)
        {
            return Str();
        }

        Str  Content;
        Char Chunk[4096];

        for (ssize_t Read = read(File, Chunk, sizeof(Chunk)); Read > 0; Read = read(File, Chunk, sizeof(Chunk)))
        {
            Content.Append(Text(Chunk, static_cast<UInt>(Read)));
        }
        close(File);

        // The first one set wins, written like `es_AR.UTF-8`, so the tag stops at the dot and takes a dash.
        for (const Text Variable : Array<Text, 3>("LC_ALL=", "LC_MESSAGES=", "LANG="))
        {
            Text Value;

            StrSplit(Content, '\0', [&](Text Entry)
            {
                if (StrStartsWith(Entry, Variable))
                {
                    Value = Entry.Slice(Variable.GetSize());
                }
            });

            if (Value.IsEmpty() || Value == "C" || Value == "POSIX")
            {
                continue;
            }

            Str Tag;

            for (UInt Index = 0; Index < Value.GetSize() && Value[Index] != '.' && Value[Index] != '@'; ++Index)
            {
                Tag.Append(Value[Index] == '_' ? '-' : Value[Index]);
            }
            return Tag;
        }
        return Str();
    }
}