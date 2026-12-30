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

#include "Selection.hpp"
#include "Directory.hpp"

// -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
// [   CODE   ]
// -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

namespace ZyScene
{
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    Selection::Selection()
        : Declared { nullptr },
          Cost     { 0 },
          Pace     { 0 },
          Links    { 0 },
          Ordered  { false },
          Spread   { false }
    {
        Excluded.Append(IdentifierOf<Prefab>());
        Excluded.Append(IdentifierOf<Asleep>());
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    void Selection::AddField(UInt32 Identifier, Mode Access, Bool Pointer)
    {
        const Bool Singleton = Registry::Get().GetMetatype(Identifier).Has(Trait::Singleton);

        Fields.Append(Identifier);

        if (Pointer)
        {
            if (Ancestors.Contains(Identifier))
            {
                Access = Mode::Ancestor;
            }
            else if (Singleton)
            {
                Access = Mode::Global;
            }
        }
        else if (Singleton)
        {
            Access = Mode::Global;
            Globals.Append(Identifier);
        }
        else
        {
            Insert(Access == Mode::Write ? Owned : Required, Identifier);
        }
        Modes.Append(Access);
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    Bool Selection::Matches(ConstRef<Chunk> Target, ConstRef<Directory> Slots) const
    {
        for (const UInt32 Identifier : Owned)
        {
            if (!Target.Has(Identifier))
            {
                return false;
            }
        }

        for (const UInt32 Identifier : Required)
        {
            if (!Slots.Sees(Target, Identifier))
            {
                return false;
            }
        }

        for (const UInt32 Identifier : Excluded)
        {
            if (Slots.Sees(Target, Identifier))
            {
                return false;
            }
        }

        for (ConstRef<Sequence<UInt32>> Group : Alternatives)
        {
            const Bool Carried = Group.Contains([&Slots, &Target](UInt32 Identifier)
            {
                return Slots.Sees(Target, Identifier);
            });

            if (!Carried)
            {
                return false;
            }
        }
        return true;
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    void Selection::Update(Ptr<Chunk> Target, ConstRef<Directory> Slots)
    {
        // Pending and destroyed chunks are never updated, and the pending one sits past every position.
        if (!Matches(* Target, Slots))
        {
            Remove(Target, false);
            return;
        }

        const UInt32 Index = Target->GetIndex();

        Positions.Expand(Index + 1);

        if (Positions[Index] == 0)
        {
            Chunks.Append(Target);
            Positions[Index] = static_cast<UInt32>(Chunks.GetSize());
            Sources.Advance(Fields.GetSize());

            // A new match holds rows the last sort never saw.
            Versions.Clear();
        }

        // What the chunk does not hold comes from its archetype, the world, an ancestor or nowhere.
        const UInt32 First = (Positions[Index] - 1) * static_cast<UInt32>(Fields.GetSize());

        for (UInt32 Field = 0; Field < Fields.GetSize(); ++Field)
        {
            const SInt16 Column = Target->Find(Fields[Field]);
            UInt16       Source = kMissing;

            switch (Modes[Field])
            {
            case Mode::Global:
                Source = kGlobal;
                break;
            case Mode::Ancestor:
                Source = kAncestor;
                break;
            case Mode::Read:
                if (Column >= 0)
                {
                    Source = static_cast<UInt16>(Column);
                }
                else if (Slots.FindLent(Target->GetBase(), Fields[Field]))
                {
                    Source = kLent;
                }
                break;
            case Mode::Write:
                if (Column >= 0)
                {
                    Source = static_cast<UInt16>(Column);
                }
                break;
            }
            Sources[First + Field] = Source;
        }
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    void Selection::Remove(ConstPtr<Chunk> Target, Bool Gone)
    {
        const UInt32 Place = GetPosition(* Target);

        if (Place == 0)
        {
            return;
        }

        // The matches after it move one place down, keeping the order walks visit them in.
        Chunks.Remove(Place - 1);
        Versions.Clear();

        if (!Fields.IsEmpty())
        {
            Sources.Remove((Place - 1) * Fields.GetSize(), Fields.GetSize());
        }

        for (UInt32 Match = Place - 1; Match < Chunks.GetSize(); ++Match)
        {
            Positions[Chunks[Match]->GetIndex()] = Match + 1;
        }
        Positions[Target->GetIndex()] = Gone ? kGone : 0;
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    UInt Selection::Count() const
    {
        return Accumulate(Chunks.GetData(), Chunks.GetSize(), static_cast<UInt>(0), [](Ptr<Chunk> Target)
        {
            return Target->GetSize();
        });
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    void Selection::Insert(Ref<Sequence<UInt32>> Terms, UInt32 Identifier)
    {
        if (!Terms.Contains(Identifier))
        {
            Terms.Append(Identifier);
        }
    }
}