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

#include "MDLLoader.hpp"
#include "Zyphryon.Content/Service.hpp"
#include "Zyphryon.Graphic/Loader/MTLLoader.hpp"

// -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
// [   CODE   ]
// -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

namespace ZyRender
{
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    Bool MDLLoader::Load(Ref<ZyContent::Service> Service, Ref<ZyContent::Scope> Scope, AnyRef<Blob> Data)
    {
        const Retainer<Model3D> Asset = Retainer<Model3D>::Cast(Scope.GetResource());

        JsonValue Document;

        if (!Interpret(Data, Asset->GetKey(), "model manifest", Document))
        {
            return false;
        }

        const JsonObject Root(Document);

        // Resolve the referenced binary mesh, which the content system tracks as a dependency of this model.
        if (const Text Path = Root.GetString("Mesh"); !Path.IsEmpty())
        {
            Asset->SetMesh(Service.Load<ZyGraphic::Mesh>(Path, AddressOf(Scope)));
        }
        else
        {
            LOG_W("'{0}' model manifest has no mesh", Asset->GetKey());
            return false;
        }

        // Resolve the bone hierarchy when the model deforms, since a model without one is static geometry.
        if (const Text Path = Root.GetString("Skeleton"); !Path.IsEmpty())
        {
            Asset->SetSkeleton(Service.Load<Skeleton3D>(Path, AddressOf(Scope)));
        }
        else
        {
            Asset->SetSkeleton(Retainer<Skeleton3D>());
        }

        // Resolve the material table, in the slot order primitives reference by index.
        const JsonArray Materials = Root.GetArray("Materials");

        Sequence<Retainer<ZyGraphic::Material>> Table;
        Table.Reserve(Materials.GetSize());

        for (UInt Slot = 0; Slot < Materials.GetSize(); ++Slot)
        {
            Retainer<ZyGraphic::Material> Object;

            if (const JsonObject Definition = Materials.GetObject(Slot); Definition.IsValid())
            {
                Object = Retainer<ZyGraphic::Material>::Create(ZyContent::Uri(Asset->GetKey()));
                Object->SetPolicy(ZyContent::Resource::Policy::Exclusive);

                ZyGraphic::MTLLoader::Parse(Service, Scope, Definition, * Object);
            }
            else
            {
                Object = Service.Load<ZyGraphic::Material>(Materials.GetString(Slot), AddressOf(Scope));
            }
            Table.Append(Move(Object));
        }
        Asset->SetMaterials(Move(Table));

        const JsonArray List = Root.GetArray("Clips");

        Sequence<Model3D::Clip> Clips;
        Clips.Reserve(List.GetSize());

        for (UInt Index = 0; Index < List.GetSize(); ++Index)
        {
            const JsonObject Definition = List.GetObject(Index);
            const Text       Name       = Definition.GetString("Name");

            Ref<Model3D::Clip> Clip = Clips.Append();
            Clip.Name   = Hash(Name);
            Clip.Label  = Name;
            Clip.Motion = Service.Load<Animation3D>(Definition.GetString("Path"), AddressOf(Scope));
            Clip.Mode   = Definition.GetEnum("Repeat", Repeat::Loop);
            Clip.Rate   = Max(Definition.GetNumber("Rate", 1.0f), 0.0f);
        }

        // A model with no graph, or a graph that cannot be read, loops its first looping clip over the whole rig.
        Sequence<UInt64>         Slots;
        Sequence<Model3D::Node>  Graph;

        if (const JsonArray Nodes = Root.GetArray("Graph"); Nodes.GetSize() == 0 || !Wire(Nodes, Slots, Graph))
        {
            const SInt Loop = Clips.Find([](ConstRef<Model3D::Clip> Entry)
            {
                return Entry.Mode == Repeat::Loop;
            });

            Slots.Clear();
            Slots.Append("Default"_Hash);

            Graph.Clear();
            Graph.Append().Clip = (Loop < 0 ? 0 : Clips[Loop].Name);
        }
        Asset->SetGraph(Move(Slots), Move(Graph));
        Asset->SetClips(Move(Clips));
        return true;
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    Bool MDLLoader::Wire(ConstRef<JsonArray> List, Ref<Sequence<UInt64>> Slots, Ref<Sequence<Model3D::Node>> Graph)
    {
        using Kind = Model3D::Node::Kind;

        Sequence<UInt64> Names;
        Bool             Valid = List.GetSize() <= kMaximum<UInt8>;

        // An input names a node read before it, so the graph runs front to back in one pass.
        const auto Find = [&](Text Name)
        {
            const SInt Found = Names.Find(Hash(Name));
            Valid = Valid && Found >= 0;
            return static_cast<UInt8>(Max<SInt>(Found, 0));
        };

        for (UInt Index = 0; Valid && Index < List.GetSize(); ++Index)
        {
            const JsonObject Definition = List.GetObject(Index);
            const Text       Name       = Definition.GetString("Name");

            Ref<Model3D::Node> Node = Graph.Append();
            Node.Type = Definition.GetEnum("Node", Kind::Slot);

            switch (Node.Type)
            {
            case Kind::Slot:
            {
                // A slot node plays the slot it names, or the one of its own name.
                const UInt64 Slot  = Hash(Definition.GetString("Slot", Name));
                const SInt   Found = Slots.Find(Slot);

                Node.Slot = static_cast<UInt8>(Found >= 0 ? Found : Slots.GetSize());

                if (Found < 0)
                {
                    Slots.Append(Slot);
                }

                // A slot node may loop a clip of its own while nothing is played in its slot.
                const Text Clip = Definition.GetString("Clip");
                Node.Clip = Clip.IsEmpty() ? 0 : Hash(Clip);
                break;
            }
            case Kind::Layered:
            {
                Node.First = Find(Definition.GetString("Base"));

                const JsonArray Branches = Definition.GetArray("Branches");

                for (UInt Part = 0; Part < Branches.GetSize(); ++Part)
                {
                    const JsonObject Entry = Branches.GetObject(Part);

                    Ref<Model3D::Branch> Branch = Node.Branches.Append();
                    Branch.Input = Find(Entry.GetString("Input"));
                    Branch.Root  = Entry.GetString("Root").IsEmpty() ? 0 : Hash(Entry.GetString("Root"));
                    Branch.Depth = static_cast<UInt8>(Clamp(Entry.GetNumber("Depth", 1.0f), 1.0f, 255.0f));
                }
                break;
            }
            case Kind::Blend:
            {
                const JsonArray Range = Definition.GetArray("Range");

                Node.First     = Find(Definition.GetString("From"));
                Node.Second    = Find(Definition.GetString("To"));
                Node.Parameter = Hash(Definition.GetString("Parameter"));
                Node.Range     = Vector2(Range.GetNumber(0, 0.0f), Range.GetNumber(1, 1.0f));
                break;
            }
            }
            Names.Append(Hash(Name));
        }

        // A node writes over its first input's pose when it alone reads it, which spares a copy every frame.
        Array<UInt16, kMaximum<UInt8> + 1> Readers;

        for (ConstRef<Model3D::Node> Node : Graph)
        {
            if (Node.Type != Kind::Slot)
            {
                ++Readers[Node.First];
            }

            if (Node.Type == Kind::Blend)
            {
                ++Readers[Node.Second];
            }

            for (ConstRef<Model3D::Branch> Part : Node.Branches)
            {
                ++Readers[Part.Input];
            }
        }

        for (UInt Index = 0; Index < Graph.GetSize(); ++Index)
        {
            Ref<Model3D::Node> Node = Graph[Index];
            
            if (Node.Type != Kind::Slot && Readers[Node.First] == 1)
            {
                Node.Register = Graph[Node.First].Register;
            }
            else
            {
                Node.Register = static_cast<UInt8>(Index);
            }
        }

        if (!Valid)
        {
            LOG_W("Model: an animation graph names a node it has not read yet, and plays one slot instead");
        }
        return Valid;
    }
}