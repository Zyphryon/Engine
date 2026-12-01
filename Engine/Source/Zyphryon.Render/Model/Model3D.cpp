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

#include "Model3D.hpp"
#include "Zyphryon.Content/Service.hpp"

// -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
// [   CODE   ]
// -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

namespace ZyRender
{
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    Model3D::Model3D(AnyRef<ZyContent::Uri> Key)
        : AbstractResource { Move(Key) }
    {
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    Bool Model3D::Upload(Ref<ZyGraphic::Service> Service)
    {
        Bool Result = true;

        if (mMesh && mMesh->GetPolicy() == Policy::Exclusive)
        {
            Result = mMesh->Upload(Service);
        }

        for (ConstRetainer<ZyGraphic::Material> Material : mMaterials)
        {
            if (Material && Material->GetPolicy() == Policy::Exclusive)
            {
                Result = Material->Upload(Service) && Result;
            }
        }
        return Result;
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    void Model3D::Unload(Ref<ZyGraphic::Service> Service)
    {
        if (mMesh && mMesh->GetPolicy() == Policy::Exclusive)
        {
            mMesh->Unload(Service);
        }

        for (ConstRetainer<ZyGraphic::Material> Material : mMaterials)
        {
            if (Material && Material->GetPolicy() == Policy::Exclusive)
            {
                Material->Unload(Service);
            }
        }
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    void Model3D::OnReload(Ref<ZyEngine::Subsystem::Host> Host)
    {
        Ref<ZyContent::Service> Service = * Host.GetService<ZyContent::Service>();

        if (mMesh && mMesh->GetPolicy() != Policy::Exclusive)
        {
            Service.Reload(mMesh);
        }

        if (mSkeleton)
        {
            Service.Reload(mSkeleton);
        }

        for (ConstRef<Clip> Entry : mClips)
        {
            Service.Reload(Entry.Motion);
        }

        for (ConstRetainer<ZyGraphic::Material> Material : mMaterials)
        {
            if (Material)
            {
                if (Material->GetPolicy() == Policy::Exclusive)
                {
                    Material->OnReload(Host);
                }
                else
                {
                    Service.Reload(Material);
                }
            }
        }
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    void Model3D::Lay()
    {
        const ConstSpan<Skeleton3D::Bone> Rig = mSkeleton->GetBones();
        Sequence<UInt8>                   Steps;

        for (Ref<Node> Entry : mGraph)
        {
            for (Ref<Branch> Part : Entry.Branches)
            {
                // A branch naming no bone takes every bone of the rig whole.
                if (Part.Root == 0)
                {
                    for (UInt Index = 0; Index < Rig.GetSize(); ++Index)
                    {
                        Part.Bones.Append(static_cast<UInt16>(Index));
                        Part.Shares.Append(1.0f);
                    }
                    continue;
                }

                const SInt32 Head = mSkeleton->Find(Part.Root);

                if (Head == Skeleton3D::kMissing)
                {
                    continue;
                }

                Steps.Clear();
                Steps.Fill(0, Rig.GetSize());
                Steps[Head] = 1;

                Part.Bones.Append(static_cast<UInt16>(Head));
                Part.Shares.Append(1.0f / static_cast<Real32>(Part.Depth));

                // A parent precedes its children, so one pass hangs each bone a step under a parent already taken.
                for (UInt Index = static_cast<UInt>(Head) + 1; Index < Rig.GetSize(); ++Index)
                {
                    const SInt16 Owner = Rig[Index].Parent;

                    if (Owner == Skeleton3D::kRoot || Steps[Owner] == 0)
                    {
                        continue;
                    }

                    // A bone's share grows with how far under the root it hangs, settling the branch in over its depth.
                    Steps[Index] = static_cast<UInt8>(Min<UInt>(Steps[Owner] + 1, Part.Depth));

                    Part.Bones.Append(static_cast<UInt16>(Index));
                    Part.Shares.Append(static_cast<Real32>(Steps[Index]) / static_cast<Real32>(Part.Depth));
                }
            }
        }
    }
}