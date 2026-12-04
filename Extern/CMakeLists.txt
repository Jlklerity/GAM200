
# FMOD SDK include directory
set(FMOD_INCLUDE_DIR
    "${CMAKE_CURRENT_SOURCE_DIR}/FMOD/inc"
)

if(WIN32)

    # ==========================================
    # Windows FMOD Core
    # ==========================================

    add_library(FMOD_Core SHARED IMPORTED GLOBAL)

    set_target_properties(FMOD_Core PROPERTIES
        IMPORTED_IMPLIB
            "${CMAKE_CURRENT_SOURCE_DIR}/FMOD/Lib/fmod_vc.lib"
        IMPORTED_LOCATION
            "${CMAKE_CURRENT_SOURCE_DIR}/FMOD/Lib/fmod.dll"
        INTERFACE_INCLUDE_DIRECTORIES
            "${FMOD_INCLUDE_DIR}"
    )

    # ==========================================
    # Windows FMOD Studio
    # ==========================================

    add_library(FMOD_Studio SHARED IMPORTED GLOBAL)

    set_target_properties(FMOD_Studio PROPERTIES
        IMPORTED_IMPLIB
            "${CMAKE_CURRENT_SOURCE_DIR}/FMOD/Lib/fmodstudio_vc.lib"
        IMPORTED_LOCATION
            "${CMAKE_CURRENT_SOURCE_DIR}/FMOD/Lib/fmodstudio.dll"
        INTERFACE_INCLUDE_DIRECTORIES
            "${FMOD_INCLUDE_DIR}"
    )

elseif(CMAKE_SYSTEM_NAME STREQUAL "Linux")

    # ==========================================
    # Linux FMOD Core
    # ==========================================

    add_library(FMOD_Core SHARED IMPORTED GLOBAL)

    set_target_properties(FMOD_Core PROPERTIES
        IMPORTED_LOCATION
            "${CMAKE_CURRENT_SOURCE_DIR}/FMOD/Lib/libfmod.so"
        INTERFACE_INCLUDE_DIRECTORIES
            "${FMOD_INCLUDE_DIR}"
    )

    # ==========================================
    # Linux FMOD Studio
    # ==========================================

    add_library(FMOD_Studio SHARED IMPORTED GLOBAL)

    set_target_properties(FMOD_Studio PROPERTIES
        IMPORTED_LOCATION
            "${CMAKE_CURRENT_SOURCE_DIR}/FMOD/Lib/libfmodstudio.so"
        INTERFACE_INCLUDE_DIRECTORIES
            "${FMOD_INCLUDE_DIR}"
    )

else()

    message(FATAL_ERROR
        "FMOD is not configured for this platform: ${CMAKE_SYSTEM_NAME}"
    )

endif()

# FMOD Studio depends on FMOD Core
target_link_libraries(FMOD_Studio INTERFACE FMOD_Core)
