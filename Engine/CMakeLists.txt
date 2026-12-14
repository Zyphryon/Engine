## -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
## Copyright (C) 2021-2026 by Agustin L. Alvarez. All rights reserved.
##
## This work is licensed under the terms of the MIT license.
##
## For a copy, see <https://opensource.org/licenses/MIT>.
## -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

CMAKE_MINIMUM_REQUIRED(VERSION 3.26)

## -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
## Project
## -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

PROJECT(ZyEngine VERSION 1.0.0 LANGUAGES CXX)

## -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
## Code
## -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

IF    (ZY_MODE_HEADLESS)

    ZyAddTarget(${PROJECT_NAME} STATIC PCH "Source/Zyphryon.Base/Base.hpp"
            EXCLUDE "/Zyphryon\\.(Audio|Graphic|Input|Render)/"
                    "/Zyphryon\\.Platform/(Cursor|Dispatcher|Display|Monitor|Service|Window)\\.cpp$")

    TARGET_COMPILE_DEFINITIONS(${PROJECT_NAME} PUBLIC "ZY_MODE_HEADLESS")

ELSE  ()

    ZyAddTarget(${PROJECT_NAME} STATIC PCH "Source/Zyphryon.Base/Base.hpp")

ENDIF ()

IF    (WIN32)

    TARGET_LINK_LIBRARIES(${PROJECT_NAME} PUBLIC "shcore" "avrt" "ole32" "ws2_32" "bcrypt" "secur32" "crypt32")

ELSEIF (EMSCRIPTEN)

    TARGET_LINK_LIBRARIES(${PROJECT_NAME} PUBLIC "websocket.js")

ELSEIF (UNIX AND NOT APPLE)

    TARGET_LINK_LIBRARIES(${PROJECT_NAME} PUBLIC ${CMAKE_DL_LIBS})

    IF    (NOT ANDROID)

        FIND_PACKAGE(OpenSSL REQUIRED)

        TARGET_LINK_LIBRARIES(${PROJECT_NAME} PUBLIC OpenSSL::SSL OpenSSL::Crypto)

    ENDIF ()

    IF    (NOT ZY_MODE_HEADLESS)

        FIND_PACKAGE(X11 REQUIRED)

        IF    (NOT X11_Xrandr_FOUND)

            MESSAGE(FATAL_ERROR "Zyphryon needs the RandR extension for monitor enumeration (install libxrandr-dev)")

        ENDIF ()

        FIND_PACKAGE(ALSA REQUIRED)

        TARGET_INCLUDE_DIRECTORIES(${PROJECT_NAME} PUBLIC ${ALSA_INCLUDE_DIRS} ${X11_INCLUDE_DIR} ${X11_Xrandr_INCLUDE_PATH})

    ENDIF ()

ENDIF ()

## -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
## Dependency (Tracy) (BSD-3-Clause)
## -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

OPTION(ZY_PROFILE_BACKEND_TRACY "Use Tracy profiler"                               OFF)
OPTION(ZY_PROFILE_MEMORY        "Report every allocation and free to the profiler" OFF)

IF    (ZY_PROFILE_BACKEND_TRACY)

    SET(TRACY_ENABLE     ON  CACHE BOOL "" FORCE)
    SET(TRACY_ON_DEMAND  ON  CACHE BOOL "" FORCE)

    FetchContent_Declare(External_Tracy
            GIT_REPOSITORY https://github.com/wolfpld/tracy
            GIT_SHALLOW    TRUE
            GIT_TAG        v0.13.1)
    FetchContent_MakeAvailable(External_Tracy)

    ZyApplyOptions("TracyClient")

    TARGET_COMPILE_DEFINITIONS("TracyClient" PRIVATE "DEFAULT_SPAN_MAP_COUNT=4")

    TARGET_COMPILE_DEFINITIONS(${PROJECT_NAME} PUBLIC "ZY_PROFILE_BACKEND_TRACY")
    TARGET_LINK_LIBRARIES(${PROJECT_NAME}      PUBLIC "TracyClient")

    IF    (ZY_PROFILE_MEMORY)

        TARGET_COMPILE_DEFINITIONS(${PROJECT_NAME} PRIVATE "ZY_PROFILE_MEMORY")

    ENDIF ()

ENDIF ()

## -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
## Dependency (Opus) (BSD-3-Clause) TODO: Remove
## -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

IF    (NOT ZY_MODE_HEADLESS)

    SET(OPUS_BUILD_SHARED_LIBRARY        OFF CACHE BOOL "" FORCE)
    SET(OPUS_BUILD_PROGRAMS              OFF CACHE BOOL "" FORCE)
    SET(OPUS_BUILD_TESTING               OFF CACHE BOOL "" FORCE)
    SET(OPUS_INSTALL_PKG_CONFIG_MODULE   OFF CACHE BOOL "" FORCE)
    SET(OPUS_INSTALL_CMAKE_CONFIG_MODULE OFF CACHE BOOL "" FORCE)

    ## Opus selects its own runtime even when the application has already chosen one.
    IF    (MSVC AND DEFINED CMAKE_MSVC_RUNTIME_LIBRARY)

        IF    (CMAKE_MSVC_RUNTIME_LIBRARY MATCHES "DLL")

            SET(OPUS_STATIC_RUNTIME OFF CACHE BOOL "" FORCE)

        ELSE  ()

            SET(OPUS_STATIC_RUNTIME ON CACHE BOOL "" FORCE)

        ENDIF ()

    ENDIF ()

    FetchContent_Declare(External_Opus
            GIT_REPOSITORY https://github.com/xiph/opus
            GIT_SHALLOW    TRUE
            GIT_TAG        v1.5.2)
    FetchContent_MakeAvailable(External_Opus)

    ZyApplyOptions("opus")

    TARGET_LINK_LIBRARIES(${PROJECT_NAME} PRIVATE "opus")

ENDIF ()

## -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
## Resources
## -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

ZyRegisterResources(TARGET ${PROJECT_NAME} DIRECTORY "Resources")