// -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
// Copyright (C) 2021-2026 by Agustin L. Alvarez. All rights reserved.
//
// This work is licensed under the terms of the MIT license.
//
// For a copy, see <https://opensource.org/licenses/MIT>.
// -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

#pragma once

// -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
// [   CODE   ]
// -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

namespace ZyEngine
{
    /// \brief Represents a system that manages a collection of subsystems and coordinates their lifecycle.
    template<typename Unit>
    class System
    {
    public:

        /// \brief Ticks every registered subsystem with the time since the last tick.
        ///
        /// \param Delta The elapsed time in seconds since the last tick.
        ZY_INLINE void Tick(Real64 Delta)
        {
            mServices.ForEach([Delta](UInt64, ConstRetainer<Unit> Service)
            {
                Service->OnTick(Delta);
            });
        }

        /// \brief Tears down every registered subsystem in the order it was registered, then clears the registry.
        ZY_INLINE void Teardown()
        {
            mServices.ForEach([](UInt64, ConstRetainer<Unit> Service)
            {
                Service->OnTeardown();
            });
            mServices.Clear();
        }

        /// \brief Registers a new service instance with the system.
        ///
        /// \tparam Type       The concrete service type to register.
        /// \param  Parameters The constructor arguments to forward to the service.
        /// \return The registered service instance.
        template<typename Type, typename... Arguments>
        ZY_INLINE Retainer<Type> Register(AnyRef<Arguments>... Parameters)
        {
            ZY_ASSERT(!GetService<Type>(), "Service is already registered in the system");

            const Retainer<Type> Instance = Retainer<Type>::Create(* this, Forward<Arguments>(Parameters)...);
            mServices.Assign(Hash<Type>(), Instance);
            return Instance;
        }

        /// \brief Unregisters a service from the system without tearing it down.
        ///
        /// \tparam Type The service type to unregister.
        template<typename Type>
        ZY_INLINE void Unregister()
        {
            mServices.Erase(Hash<Type>());
        }

        /// \brief Gets the registered service of the given type.
        ///
        /// \tparam Type The service type to look up.
        /// \return The service, or an empty handle when none of that type is registered.
        template<typename Type>
        ZY_INLINE Retainer<Type> GetService() const
        {
            return Retainer<Type>(static_cast<Ptr<Type>>(Find(Hash<Type>())));
        }

    private:

        /// \brief Finds a registered service by the type it was registered as.
        ///
        /// \param Type The hash of the service type.
        /// \return The service, or `nullptr` when none of that type is registered.
        ZY_INLINE Ptr<Unit> Find(UInt64 Type) const
        {
            const ConstPtr<Retainer<Unit>> Found = mServices.Find(Type);
            return Found ? static_cast<Ptr<Unit>>(* Found) : nullptr;
        }

    private:

        // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
        // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

        Table<UInt64, Retainer<Unit>> mServices;
    };
}