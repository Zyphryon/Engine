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

#include "MTLLoader.hpp"
#include "Parser.hpp"
#include "Zyphryon.Content/Service.hpp"
#include "Zyphryon.Graphic/Technique.hpp"

// -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
// [   CODE   ]
// -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

namespace ZyGraphic
{
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    Bool MTLLoader::Load(Ref<ZyContent::Service> Service, Ref<ZyContent::Scope> Scope, AnyRef<Blob> Data)
    {
        const Retainer<Material> Asset = Retainer<Material>::Cast(Scope.GetResource());

        JsonValue Document;

        if (!Interpret(Data, Asset->GetKey(), "material document", Document))
        {
            return false;
        }

        const JsonObject JsonRoot(Document);

        Parse(Service, Scope, JsonRoot, * Asset);
        return true;
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    void MTLLoader::Parse(
        Ref<ZyContent::Service> Service,
        Ref<ZyContent::Scope>   Scope,
        ConstRef<JsonObject>    Root,
        Ref<Material>           Asset)
    {
        if (const JsonObject JsonTechniques = Root.GetObject("Technique"); JsonTechniques.IsValid())
        {
            JsonTechniques.ForEach([&](ConstRef<Str> Key, Ref<JsonValue> Node)
            {
                if (Node.IsString())
                {
                    Asset.SetTechnique(
                        Hash(Key), Service.Load<Technique>(Text(Node.GetString()), AddressOf(Scope)));
                }
            });
        }

        if (const JsonObject JsonImages = Root.GetObject("Images"); JsonImages.IsValid())
        {
            JsonImages.ForEach([&](ConstRef<Str> Key, Ref<JsonValue> Node)
            {
                if (Node.IsObject())
                {
                    const JsonObject JsonImage(Node);
                    const Text       Path(JsonImage.GetString("Path"));

                    Asset.SetImage(Hash(Key), Service.Load<Image>(Path, AddressOf(Scope)));
                }
            });
        }

        if (const JsonObject JsonSamplers = Root.GetObject("Samplers"); JsonSamplers.IsValid())
        {
            JsonSamplers.ForEach([&](ConstRef<Str> Key, Ref<JsonValue> Node)
            {
                if (Node.IsObject())
                {
                    Sampler Defaults;
                    Defaults.Filter = TextureFilter::Point;

                    Asset.SetSampler(Hash(Key), ParseSampler(JsonObject(Node), Defaults));
                }
            });
        }

        if (const JsonObject JsonParameters = Root.GetObject("Parameters"); JsonParameters.IsValid())
        {
            JsonParameters.ForEach([&](ConstRef<Str> Key, Ref<JsonValue> Node)
            {
                if (Node.IsObject())
                {
                    Asset.SetParameter(Hash(Key), ParseParameter(JsonObject(Node)));
                }
            });
        }
    }
}