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

#include "D3D11Compiler.hpp"

// -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
// [   CODE   ]
// -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

namespace ZyGraphic::D3D11
{
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    Compiler::Compiler()
        : mModule  { nullptr },
          mCompile { nullptr },
          mReflect { nullptr },
          mCreate  { nullptr }
    {
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    Compiler::~Compiler()
    {
        if (mModule)
        {
            ::FreeLibrary(mModule);
        }
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    Bool Compiler::Initialize()
    {
        if (mModule = LoadSystemLibrary(L"D3DCompiler_47.dll"); mModule)
        {
            mCompile = reinterpret_cast<pD3DCompile>(::GetProcAddress(mModule, "D3DCompile"));
            mReflect = reinterpret_cast<decltype(& D3DReflect)>(::GetProcAddress(mModule, "D3DReflect"));
            mCreate  = reinterpret_cast<decltype(& D3DCreateBlob)>(::GetProcAddress(mModule, "D3DCreateBlob"));
        }

        if (mCompile == nullptr || mReflect == nullptr || mCreate == nullptr)
        {
            LOG_E("Graphics: Failed to load D3DCompiler_47.dll");
            return false;
        }

        if (mFolder = Filesystem::GetDataFolder("Zyphryon", "Cache"); !mFolder.IsEmpty())
        {
            Filesystem::MakeAll(mFolder);
        }
        return true;
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    ComPtr<ID3DBlob> Compiler::Compile(
        ConstSpan<Byte>            Code,
        Tier                       Tier,
        ShaderStage                Stage,
        ConstPtr<D3D_SHADER_MACRO> Macros) const
    {
        ZY_ASSERT(mCompile, "The compiler was used before it was initialized");

        const LPCSTR Profile = kProfiles[ZyEnum::Cast(Tier)][ZyEnum::Cast(Stage)];

        if (Profile == nullptr)
        {
            LOG_E("Graphics: Failed to compile shader: '{0}' carries no profile", ZyEnum::GetName(Tier));
            return nullptr;
        }

        const UInt64 Key = Fingerprint(Code, Profile, Macros);

        if (ComPtr<ID3DBlob> Kept = Load(Key))
        {
            return Kept;
        }

        ComPtr<ID3DBlob> Error;
        ComPtr<ID3DBlob> Bytecode;

        const HRESULT Result = mCompile(
            Code.GetData(),
            Code.GetSize(),
            nullptr,
            Macros,
            nullptr,
            "main",
            Profile,
            D3DCOMPILE_OPTIMIZATION_LEVEL3,
            0,
            Bytecode.GetAddressOf(),
            Error.GetAddressOf());

        if (FAILED(Result))
        {
            const ConstPtr<Char> Data   = (Error ? static_cast<ConstPtr<Char>>(Error->GetBufferPointer()) : nullptr);
            UInt                 Length = (Error ? Error->GetBufferSize() : 0);

            while (Length > 0 && (Data[Length - 1] == '\0' || Data[Length - 1] == '\n' || Data[Length - 1] == '\r'))
            {
                --Length;
            }

            LOG_E("Graphics: Failed to compile {0} shader: {1}", ZyEnum::GetName(Stage), Text(Data, Length));
            return nullptr;
        }

        Save(Key, Bytecode.Get());
        return Bytecode;
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    ComPtr<ID3D11ShaderReflection> Compiler::Reflect(Ptr<ID3DBlob> Bytecode) const
    {
        ZY_ASSERT(mReflect, "The compiler was used before it was initialized");

        ComPtr<ID3D11ShaderReflection> Output;

        const HRESULT Result = mReflect(
            Bytecode->GetBufferPointer(), Bytecode->GetBufferSize(), IID_PPV_ARGS(Output.GetAddressOf()));

        if (!Check(Result))
        {
            return nullptr;
        }
        return Output;
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    ComPtr<ID3DBlob> Compiler::Load(UInt64 Key) const
    {
        const Filesystem::Path Path = Filesystem::Path::Print("{0}/{1}.dxbc", mFolder, Key);
        Blob                   File;

        if (mFolder.IsEmpty() || Filesystem::Read(Path, File) != Filesystem::Result::Success)
        {
            return nullptr;
        }

        Reader               Input(File.GetData(), File.GetSize());
        const UInt64         Digest = Input.Read<UInt64>();
        const UInt32         Length = Input.GetAvailable();
        const ConstPtr<Char> Data   = Input.Read<ConstPtr<Char>>(Length);

        // A file cut short or damaged no longer matches the hash written ahead of its bytecode.
        if (Length == 0 || Digest != Hash(Data, Length))
        {
            return nullptr;
        }

        ComPtr<ID3DBlob> Bytecode;

        if (FAILED(mCreate(Length, Bytecode.GetAddressOf())))
        {
            return nullptr;
        }

        Blit(Bytecode->GetBufferPointer(), Length, Data);
        return Bytecode;
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    void Compiler::Save(UInt64 Key, Ptr<ID3DBlob> Bytecode) const
    {
        if (mFolder.IsEmpty())
        {
            return;
        }

        const Filesystem::Path Path   = Filesystem::Path::Print("{0}/{1}.dxbc", mFolder, Key);
        const ConstPtr<Char>   Data   = static_cast<ConstPtr<Char>>(Bytecode->GetBufferPointer());
        const UInt32           Length = static_cast<UInt32>(Bytecode->GetBufferSize());

        Writer Output(static_cast<UInt32>(sizeof(UInt64)) + Length);
        Output.Write(Hash(Data, Length));
        Output.Write(Data, Length);

        // A write that fails, as when another pipeline writes the same shader at once, costs only a later compile.
        Filesystem::Write(Path, Output);
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    UInt64 Compiler::Fingerprint(ConstSpan<Byte> Code, LPCSTR Profile, ConstPtr<D3D_SHADER_MACRO> Macros)
    {
        const Text Source(reinterpret_cast<ConstPtr<Char>>(Code.GetData()), Code.GetSize());
        UInt64     Key = HashCombine(Source, StrConvert(Profile));

        for (ConstPtr<D3D_SHADER_MACRO> Macro = Macros; Macro->Name; ++Macro)
        {
            Key = HashCombine(Key, StrConvert(Macro->Name), StrConvert(Macro->Definition ? Macro->Definition : ""));
        }
        return Key;
    }
}