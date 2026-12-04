cmake_minimum_required(VERSION 3.15)
project(GAM200 LANGUAGES C CXX)

# Enable testing globally at the root level so CTest can find them
enable_testing()

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
list(APPEND CMAKE_MODULE_PATH "${CMAKE_CURRENT_LIST_DIR}/cmake")
set_property(GLOBAL PROPERTY USE_FOLDERS ON)

include(ImportDependencies)
importDependencies()

option(ENABLE_ASAN "Enable AddressSanitizer and LeakSanitizer" OFF)

if(ENABLE_ASAN)
    # Configs that should get ASan. Release / MinSizeRel are left untouched.
    set(ASAN_CONFIGS "$<OR:$<CONFIG:Debug>,$<CONFIG:RelWithDebInfo>>")

    if(MSVC)
        message(STATUS "Enabling MSVC AddressSanitizer (Debug/RelWithDebInfo only)")

        # ASan is incompatible with /RTC* (and /ZI). Strip them from the configs that use ASan.
        foreach(flag_var
                CMAKE_C_FLAGS CMAKE_C_FLAGS
                
                
                CMAKE_C_FLAGS_RELWITHDEBINFO
                CMAKE_CXX_FLAGS CMAKE_CXX_FLAGS_DEBUG CMAKE_CXX_FLAGS_RELWITHDEBINFO)
            string(REGEX REPLACE "/RTC[1csu]+" "" ${flag_var} "${${flag_var}}")
            string(REPLACE "/ZI" "/Zi" ${flag_var} "${${flag_var}}")
        endforeach()

        add_compile_options(
            "$<${ASAN_CONFIGS}:/fsanitize=address>"
            "$<${ASAN_CONFIGS}:/Zi>"
            "$<$<AND:$<CONFIG:Debug>,$<CXX_COMPILER_ID:MSVC>>:/JMC>"
        )
        add_link_options("$<${ASAN_CONFIGS}:/DEBUG>" "$<${ASAN_CONFIGS}:/INCREMENTAL:NO>")
    else()
        message(STATUS "Enabling GCC/Clang AddressSanitizer and LeakSanitizer (Debug/RelWithDebInfo only)")
        add_compile_options(
            "$<${ASAN_CONFIGS}:-fsanitize=address,leak>"
            "$<${ASAN_CONFIGS}:-g>"
            "$<${ASAN_CONFIGS}:-fno-omit-frame-pointer>"
        )
        add_link_options("$<${ASAN_CONFIGS}:-fsanitize=address,leak>")
    endif()
endif()

# if(ENABLE_ASAN)
#     if(MSVC)
#         message(STATUS "Enabling MSVC AddressSanitizer")
#         add_compile_options(/fsanitize=address)
#     else()
#         message(STATUS "Enabling GCC/Clang AddressSanitizer and LeakSanitizer")
#         add_compile_options(-fsanitize=address,leak -g -fno-omit-frame-pointer)
#         add_link_options(-fsanitize=address,leak)
#     endif()
# endif()


add_subdirectory(Extern)
add_subdirectory(Engine)
add_subdirectory(Game)
add_subdirectory(Tests)

set_property(DIRECTORY PROPERTY VS_STARTUP_PROJECT Game)