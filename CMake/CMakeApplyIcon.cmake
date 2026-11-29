## -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
## Copyright (C) 2021-2026 by Agustin L. Alvarez. All rights reserved.
##
## This work is licensed under the terms of the MIT license.
##
## For a copy, see <https://opensource.org/licenses/MIT>.
## -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

# Compiles an icon into an executable, which its file wears and its window wears until it is given another.
# Only Windows carries an icon inside an executable, so the call does nothing elsewhere.
#
# Usage:
#   ZyApplyIcon(<target> <icon.ico>)
FUNCTION(ZyApplyIcon TARGET ICON)

    IF(NOT WIN32)

        RETURN()

    ENDIF()

    GET_FILENAME_COMPONENT(SOURCE "${ICON}" ABSOLUTE)

    SET(GENERATED_FOLDER "${CMAKE_CURRENT_BINARY_DIR}/_Generated")
    SET(GENERATED_SOURCE "${GENERATED_FOLDER}/${TARGET}.Icon.rc")

    FILE(MAKE_DIRECTORY "${GENERATED_FOLDER}")

    # The window looks the icon up by this identifier.
    FILE(WRITE "${GENERATED_SOURCE}" "1 ICON \"${SOURCE}\"\n")

    SET_SOURCE_FILES_PROPERTIES("${GENERATED_SOURCE}" PROPERTIES OBJECT_DEPENDS "${SOURCE}")

    TARGET_SOURCES(${TARGET} PRIVATE "${GENERATED_SOURCE}")

ENDFUNCTION()