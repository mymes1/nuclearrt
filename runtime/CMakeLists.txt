cmake_minimum_required(VERSION 3.14)
project(nuclearrt-runtime C CXX)
set(FRIENDLY_NAME "NuclearRT-Runtime")
set(DOMAIN_NAME "com.nuclearrt.runtime")

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# CMAKE_CURRENT_SOURCE_DIR (not CMAKE_SOURCE_DIR) so the runtime can be added as a
# subdirectory, which is how the Android Gradle project builds it.
set(CMAKE_MODULE_PATH ${CMAKE_MODULE_PATH} "${CMAKE_CURRENT_SOURCE_DIR}/cmake")

set(BACKEND_OPTIONS "SDL3" "SDL2")
set(DEFAULT_PLATFORM_BACKEND "SDL3")

#switch only supports SDL2
if(NINTENDO_SWITCH)
    set(DEFAULT_PLATFORM_BACKEND "SDL2")
endif()

# Android always uses the SDL3 backend (it is the only one with a GLES3 renderer).
if(ANDROID)
    set(DEFAULT_PLATFORM_BACKEND "SDL3")
endif()

set(PLATFORM_BACKEND "${DEFAULT_PLATFORM_BACKEND}" CACHE STRING "Select the platform backend")

set_property(CACHE PLATFORM_BACKEND PROPERTY STRINGS ${BACKEND_OPTIONS})

if(NOT PLATFORM_BACKEND IN_LIST BACKEND_OPTIONS)
    message(FATAL_ERROR "Invalid backend '${PLATFORM_BACKEND}'. Choose from: ${BACKEND_OPTIONS}")
endif()

include(cmake/platform_setup.cmake)

include(FetchContent)
function(include_dependency libName gitURL gitTag)
    # setup the declare
    FetchContent_Declare(${libName}
            GIT_REPOSITORY ${gitURL}
            GIT_TAG        ${gitTag}
            GIT_SHALLOW    FALSE
            GIT_PROGRESS   TRUE
    )

    FetchContent_MakeAvailable(${libName})
endfunction()

if(PLATFORM_BACKEND STREQUAL "SDL3")
    include(cmake/backend_sdl3_setup.cmake)
elseif(PLATFORM_BACKEND STREQUAL "SDL2")
    include(cmake/backend_sdl2_setup.cmake)
endif()

include(cmake/debug.cmake)

include_directories(${CMAKE_CURRENT_SOURCE_DIR}/include)
# *.template.cpp / *.template.h are the exporter's stencils: they contain {{ }}
# placeholders and are filled in per game, so they must never be compiled here.
file(GLOB_RECURSE SOURCES "${CMAKE_CURRENT_SOURCE_DIR}/source/*.cpp")
list(FILTER SOURCES EXCLUDE REGEX "\\.template\\.cpp$")
file(GLOB_RECURSE HEADERS "${CMAKE_CURRENT_SOURCE_DIR}/include/*.h")
list(FILTER HEADERS EXCLUDE REGEX "\\.template\\.h$")

# Create executable
if(PLATFORM_MACOS OR PLATFORM_IOS)

    add_executable(${PROJECT_NAME} MACOSX_BUNDLE ${SOURCES} ${HEADERS} ${IMGUI_SOURCES})
    
    set_target_properties(${PROJECT_NAME} PROPERTIES
        PRODUCT_NAME "${FRIENDLY_NAME}"
        MACOSX_BUNDLE_EXECUTABLE_NAME "${PROJECT_NAME}"
        MACOSX_BUNDLE_BUNDLE_NAME "${FRIENDLY_NAME}"
        MACOSX_BUNDLE_BUNDLE_VERSION "1.0.0"
        MACOSX_BUNDLE_SHORT_VERSION_STRING "1.0"
        MACOSX_BUNDLE_GUI_IDENTIFIER "${DOMAIN_NAME}"
        XCODE_ATTRIBUTE_PRODUCT_BUNDLE_IDENTIFIER "${DOMAIN_NAME}"
        XCODE_ATTRIBUTE_CODE_SIGNING_ALLOWED "YES"
        XCODE_ATTRIBUTE_ONLY_ACTIVE_ARCH "YES"
    )
elseif(PLATFORM_ANDROID)
    # Android loads a shared library through SDLActivity, it cannot start an
    # executable. The library is called "main" because that is the name the SDL
    # Java activity loads and calls SDL_main() from.
    add_library(main SHARED ${SOURCES} ${HEADERS} ${IMGUI_SOURCES})
    set_target_properties(main PROPERTIES OUTPUT_NAME "main")
    set(NUCLEAR_ANDROID_TARGET "main")
elseif(PLATFORM_WINDOWS)
    add_executable(${PROJECT_NAME} ${SOURCES} ${HEADERS} ${IMGUI_SOURCES} resources.rc)
else()
    add_executable(${PROJECT_NAME} ${SOURCES} ${HEADERS} ${IMGUI_SOURCES})
endif()

# Everything below operates on whichever target was created above. On Android the
# target is the "main" shared library instead of the runtime executable. The
# project name is kept in a separate variable so the target can be renamed.
set(RUNTIME_TARGET ${PROJECT_NAME})
if(PLATFORM_ANDROID)
    set(RUNTIME_TARGET ${NUCLEAR_ANDROID_TARGET})
endif()

# Set output directory
if(PLATFORM_ANDROID)
    # Gradle picks the shared library up from the externalNativeBuild output and
    # packages it into the APK; assets are handled by the android exporter.
    set_target_properties(${RUNTIME_TARGET} PROPERTIES
        LIBRARY_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin"
    )
elseif(PLATFORM_WEB)
    set_target_properties(${PROJECT_NAME} PROPERTIES
        OUTPUT_NAME "index"
        RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/output"
        SUFFIX ".html"
    )
    target_link_options(${PROJECT_NAME} PRIVATE "SHELL:--shell-file \"${CMAKE_CURRENT_SOURCE_DIR}/web_shell.html\"")
elseif(PLATFORM_MACOS OR PLATFORM_IOS)
    set_target_properties(${PROJECT_NAME} PROPERTIES
        MACOSX_BUNDLE TRUE
        RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin"
    )
else()
    set_target_properties(${PROJECT_NAME} PROPERTIES
        RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin"
    )
endif()

include(cmake/assets.cmake)

if(PLATFORM_BACKEND STREQUAL "SDL3")
    include(cmake/backend_sdl3_link.cmake)
elseif(PLATFORM_BACKEND STREQUAL "SDL2")
    include(cmake/backend_sdl2_link.cmake)
endif()

include(cmake/lz4.cmake)

if(PLATFORM_SWITCH)
    nx_generate_nacp(
        OUTPUT ${CMAKE_BINARY_DIR}/${PROJECT_NAME}.nacp
        NAME "NuclearRT Runtime"
        AUTHOR "shishkabob"
        VERSION "1.0.0"
    )

    file(MAKE_DIRECTORY ${CMAKE_BINARY_DIR}/romfs)

    nx_create_nro(${PROJECT_NAME}
        OUTPUT ${CMAKE_BINARY_DIR}/bin/${PROJECT_NAME}.nro
        NACP ${CMAKE_BINARY_DIR}/${PROJECT_NAME}.nacp
        ROMFS ${CMAKE_BINARY_DIR}/romfs
    )
endif()

# Install target
if(PLATFORM_ANDROID)
    # The APK is the installable artifact, nothing to install from CMake.
elseif(PLATFORM_MACOS)
    install(TARGETS ${PROJECT_NAME}
        BUNDLE DESTINATION .
        RUNTIME DESTINATION bin
    )
else()
    install(TARGETS ${PROJECT_NAME}
        RUNTIME DESTINATION bin
    )
endif()