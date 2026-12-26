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

#include "Loader.hpp"
#include "Mount.hpp"
#include "Scope.hpp"
#include "Zyphryon.Engine/Locator.hpp"
#include "Zyphryon.Engine/Subsystem.hpp"
#include "Zyphryon.Job/Service.hpp"

// -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
// [   CODE   ]
// -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

namespace ZyContent
{
    /// \brief Represents the central coordinator for content I/O, caching, and lifecycle management.
    class ZY_API Service final : public ZyEngine::Subsystem, public ZyEngine::Locator<ZyJob::Service>
    {
    public:

        /// \brief A one-shot delegate invoked when a specific resource finishes loading or fails.
        using Callback = Delegate<void(Ref<Resource>)>;

        /// The delegates invoked when a resource has finished loading and is ready for use.
        MulticastDelegate<void(Ref<Resource>)> OnAssetCompleted;

        /// The delegates invoked when a resource has failed to load.
        MulticastDelegate<void(Ref<Resource>)> OnAssetFailed;

    public:

        /// \brief Constructs the content service.
        ///
        /// \param Host The system context that owns and manages this service.
        explicit Service(Ref<Host> Host);

        /// \brief Called once per frame to finalize any resources that completed loading.
        ///
        /// \param Delta The elapsed time in seconds since the last tick.
        void OnTick(Real64 Delta) override;

        /// \brief Registers a loader for the specified file extensions.
        ///
        /// \param Types  The file extensions this loader handles.
        /// \param Loader The loader instance to associate with the given extensions.
        void AddLoader(ConstSpan<Text> Types, ConstRetainer<Loader> Loader);

        /// \brief Unregisters the loader associated with the specified file extensions.
        ///
        /// \param Types The file extensions to unregister.
        void RemoveLoader(ConstSpan<Text> Types);

        /// \brief Registers a mount point for the given URI schema.
        ///
        /// \param Schema The URI schema to mount.
        /// \param Mount  The mount implementation to handle the schema.
        void AddMount(Text Schema, ConstRetainer<Mount> Mount);

        /// \brief Removes the mount point for the given URI schema.
        ///
        /// \param Schema The URI schema whose mount should be removed.
        void RemoveMount(Text Schema);

        /// \brief Gets the current memory usage of the cache for the specified resource type.
        ///
        /// \tparam Type The resource type whose cache usage to query.
        /// \return The current memory usage in bytes.
        template<typename Type>
        ZY_INLINE UInt64 GetMemoryUsage()
        {
            return Type::GetCache().GetMemoryUsage();
        }

        /// \brief Enumerates the entries at the specified URI path.
        ///
        /// \param Key      The URI key identifying the mount and path to enumerate.
        /// \param Callback The callback invoked once with the result and every entry found.
        void Enumerate(ConstRef<Uri> Key, AnyRef<Mount::OnEnumerate> Callback);

        /// \brief Deletes the file or directory at the specified URI.
        ///
        /// \param Key      The URI key identifying the resource to delete.
        /// \param Callback The callback invoked with the result of the delete operation.
        void Delete(ConstRef<Uri> Key, AnyRef<Mount::OnResult> Callback);

        /// \brief Copies a file from the source URI to the destination URI.
        ///
        /// \param Source      The URI of the file to copy.
        /// \param Destination The URI where the file should be copied to.
        /// \param Callback    The callback invoked with the result of the copy operation.
        void Copy(ConstRef<Uri> Source, ConstRef<Uri> Destination, AnyRef<Mount::OnResult> Callback);

        /// \brief Reads the contents of the file at the specified URI.
        ///
        /// \param Key      The URI key identifying the file to read.
        /// \param Callback The callback invoked with the result and, on success, the file's contents.
        void Read(ConstRef<Uri> Key, AnyRef<Mount::OnRead> Callback);

        /// \brief Reads the contents of the file at the specified URI, delivering them on the given lane.
        ///
        /// \param Key      The URI key identifying the file to read.
        /// \param Lane     The lane the callback runs on.
        /// \param Callback The callback invoked with the result and, on success, the file's contents.
        void Read(ConstRef<Uri> Key, ZyJob::Lane Lane, AnyRef<Mount::OnRead> Callback);

        /// \brief Writes the specified bytes to a file at the given URI, creating or overwriting it as necessary.
        ///
        /// \param Key      The URI key identifying the file to write.
        /// \param Data     The raw binary data to write to the file.
        /// \param Callback The callback invoked with the result of the write operation.
        void Write(ConstRef<Uri> Key, AnyRef<Blob> Data, AnyRef<Mount::OnResult> Callback);

        /// \brief Loads a resource of the specified type from the given URI.
        ///
        /// \tparam Type   The resource type to load.
        /// \param  Key    The URI of the resource to load.
        /// \param  Parent The parent scope for resolving relative URIs, or `nullptr`.
        /// \return The handle to the resource, which finishes loading in the background.
        template<typename Type>
        ZY_INLINE Retainer<Type> Load(ConstRef<Uri> Key, Ptr<Scope> Parent = nullptr)
        {
            Retainer<Type> Asset = Parent
                ? Type::GetCache().GetOrCreate(Uri::Expand(Key, Parent->GetResource()->GetKey()), true)
                : Type::GetCache().GetOrCreate(Key, true);

            OnAssetRequest(Asset, Parent);
            return Asset;
        }

        /// \brief Reloads a previously loaded resource.
        ///
        /// \tparam Type  The resource type to reload.
        /// \param  Asset The resource to reload.
        template<typename Type>
        ZY_INLINE void Reload(ConstRetainer<Type> Asset)
        {
            if (Asset->HasFinished())
            {
                OnAssetReload(Asset);
            }
        }

        /// \brief Unloads a resource, removing it from the cache.
        ///
        /// \tparam Type  The resource type to unload.
        /// \param  Asset The resource to unload.
        template<typename Type>
        ZY_INLINE void Unload(ConstRetainer<Type> Asset)
        {
            if (!Asset->HasFinished())
            {
                Subscribe(Asset->GetKey(), [this, Asset](Ref<Resource>)
                {
                    Unload(Asset);
                });
            }
            else
            {
                if (Type::GetCache().Remove(Asset->GetKey()))
                {
                    OnAssetDelete(* Asset);
                } 
            }
        }

        /// \brief Evicts finished resources from a type's cache, only the unreferenced ones unless forced.
        ///
        /// \tparam Type  The resource type whose cache to prune.
        /// \param  Force `true` to remove every finished asset, `false` to remove only the unreferenced ones.
        template<typename Type>
        ZY_INLINE void Prune(Bool Force)
        {
            Type::GetCache().Prune(Force, [this](Ref<Type> Asset)
            {
                OnAssetDelete(Asset);
            });
        }

        /// \brief Subscribes a callback to be invoked when a resource at the given URI finishes loading.
        ///
        /// \param Key      The URI to subscribe to.
        /// \param Function The callback handed the finished resource.
        void Subscribe(ConstRef<Uri> Key, AnyRef<Callback> Function);

        /// \brief Checks whether a resource has finished loading, and otherwise calls back once it has.
        ///
        /// \param Asset    The resource to wait on, or empty for nothing to wait on.
        /// \param Function The callback to invoke once the resource finishes, never when it already has.
        /// \return `true` when the resource has finished loading, `false` when it is still on its way or absent.
        template<typename Handle>
        ZY_INLINE Bool Await(ConstRef<Handle> Asset, AnyRef<Callback> Function)
        {
            if (Asset == nullptr)
            {
                return false;
            }

            if (Asset->HasFinished())
            {
                return true;
            }

            Subscribe(Asset->GetKey(), Move(Function));
            return false;
        }

        /// \brief Unsubscribes any callback associated with the given URI.
        ///
        /// \param Key The URI to unsubscribe from.
        void Unsubscribe(ConstRef<Uri> Key);

        /// \brief Gets the number of asset loads, lane-delivered reads and writes currently in flight.
        ///
        /// \return The number of assets queued but not yet finalized, plus the reads and writes yet to finish.
        ZY_INLINE UInt32 GetBacklog() const
        {
            return mBacklog.load(std::memory_order_acquire);
        }

    private:

        /// \brief Runs an operation on a mount, inline when the mount is asynchronous and on the IO lane otherwise.
        ///
        /// \param Mount  The mount the operation runs on.
        /// \param Action The operation to run.
        template<typename Function>
        ZY_INLINE void Route(ConstRetainer<Mount> Mount, AnyRef<Function> Action)
        {
            if (Mount->IsAsynchronous())
            {
                Action();
            }
            else
            {
                GetService<ZyJob::Service>().Dispatch(ZyJob::Lane::IO, Forward<Function>(Action));
            }
        }

        /// \brief Hands a finished read to its callback on the given lane.
        ///
        /// \param Lane     The lane the callback runs on.
        /// \param Result   The result of the read.
        /// \param Data     The bytes that were read.
        /// \param Callback The callback handed the result and the bytes.
        void Deliver(ZyJob::Lane Lane, Filesystem::Result Result, AnyRef<Blob> Data, AnyRef<Mount::OnRead> Callback);

        /// \brief Hands the result of a write or a delete to its callback, warning of one that failed.
        ///
        /// \param Key       The URI the operation ran on.
        /// \param Change    The name a warning calls the operation by.
        /// \param Result    The result of the operation.
        /// \param Tolerated The result besides success that is no failure, as deleting a missing file is.
        /// \param Callback  The callback handed the result.
        void Report(
            ConstRef<Uri>             Key,
            Text                      Change,
            Filesystem::Result        Result,
            Filesystem::Result        Tolerated,
            ConstRef<Mount::OnResult> Callback);

        /// \brief Initializes the loading process for a resource, scheduling it for asynchronous loading.
        ///
        /// \param Asset  The resource to load.
        /// \param Parent The parent scope for dependency tracking, or `nullptr`.
        void OnAssetRequest(ConstRetainer<Resource> Asset, Ptr<Scope> Parent);

        /// \brief Releases a resource and schedules it through the loading pipeline again.
        ///
        /// \param Asset The resource to reload.
        void OnAssetReload(ConstRetainer<Resource> Asset);

        /// \brief Called when a resource's raw data has been read from the mount, to parse it.
        ///
        /// \param Result The result of the read operation from the mount.
        /// \param Asset  The resource being parsed.
        /// \param Data   The raw binary data read from the mount.
        void OnAssetParse(Filesystem::Result Result, ConstRetainer<Resource> Asset, AnyRef<Blob> Data);

        /// \brief Called once a parsed resource and its dependencies have finished, to create it and notify listeners.
        ///
        /// \param Asset The resource to create.
        void OnAssetCreate(Ref<Resource> Asset);

        /// \brief Called when a resource is being deleted.
        ///
        /// \param Asset The resource being deleted.
        void OnAssetDelete(Ref<Resource> Asset);

    private:

        // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
        // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

        Table<Digest, Retainer<Loader>>   mLoaders;
        Table<Digest, Retainer<Mount>>    mMounts;
        Table<Digest, Sequence<Callback>> mSubscriptions;
        Atomic<UInt32>                    mBacklog;

        // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
        // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

        Mutex                             mParserMutex;
        Sequence<Scope>                   mParserList;
        Sequence<Scope>                   mParserReady;
    };
}