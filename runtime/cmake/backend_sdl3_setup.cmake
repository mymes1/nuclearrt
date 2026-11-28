add_compile_definitions(NUCLEAR_BACKEND_SDL3)

set(NUCLEAR_SDL3_TAG "release-3.4.8")

if (PLATFORM_WEB)
    set(SDLTTF_VENDORED ON CACHE BOOL "" FORCE)
    set(SDLTTF_HARHBUZZ OFF CACHE BOOL "" FORCE)
    set(SDLTTF_HARFBUZZ OFF CACHE BOOL "" FORCE)
    set(SDLTTF_PLUTOSVG OFF CACHE BOOL "" FORCE)
    set(SDLTTF_INSTALL OFF CACHE BOOL "" FORCE)

    add_link_options(-sMIN_WEBGL_VERSION=2 -sMAX_WEBGL_VERSION=2 -sALLOW_MEMORY_GROWTH=1 -sINITIAL_MEMORY=2gb -sMAXIMUM_MEMORY=4096Mb -sSTACK_SIZE=1048576 -sOFFSCREENCANVAS_SUPPORT=1 -sFORCE_FILESYSTEM=1 -sEXIT_RUNTIME=1 -sASYNCIFY -lidbfs.js)
endif()

if(PLATFORM_IOS)
    set(SDL_SHARED OFF CACHE BOOL "" FORCE)
    set(SDL_STATIC ON CACHE BOOL "" FORCE)
endif()

if(PLATFORM_ANDROID)
    # Android builds SDL as a shared library: the Java activity loads libSDL3.so
    # and its JNI glue lives inside it. The runtime (libmain.so) links against it,
    # so SDL must not also be compiled into libmain.so.
    set(SDL_SHARED ON CACHE BOOL "" FORCE)
    set(SDL_STATIC OFF CACHE BOOL "" FORCE)
    set(BUILD_SHARED_LIBS ON CACHE BOOL "" FORCE)
endif()

if(PLATFORM_ANDROID)
    # The Android build compiles SDL from source with the NDK toolchain. When the
    # SDL sources are vendored next to the project (jni/SDL) they are used
    # directly instead of being downloaded again.
    if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/../SDL/CMakeLists.txt")
        set(SDL3_SOURCE_DIR "${CMAKE_CURRENT_SOURCE_DIR}/../SDL" CACHE PATH "" FORCE)
        message(STATUS "Using vendored SDL3 at ${SDL3_SOURCE_DIR}")
    endif()

    if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/../SDL_ttf/CMakeLists.txt")
        set(SDL3_ttf_SOURCE_DIR "${CMAKE_CURRENT_SOURCE_DIR}/../SDL_ttf" CACHE PATH "" FORCE)
        message(STATUS "Using vendored SDL3_ttf at ${SDL3_ttf_SOURCE_DIR}")
    endif()

    # SDL3 itself needs a few knobs on Android: it must provide the Java glue
    # (SDLActivity) and it is built as part of the Gradle project.
    set(SDL_TEST OFF CACHE BOOL "" FORCE)
    set(SDL_TESTS OFF CACHE BOOL "" FORCE)
    set(SDL_EXAMPLES OFF CACHE BOOL "" FORCE)
    set(SDL_INSTALL OFF CACHE BOOL "" FORCE)
endif()

# find_package(SDL3) only matches an installed SDK, the Android build always
# links the copy configured here so the tests below are skipped.
if(NOT PLATFORM_ANDROID)
    find_package(SDL3 QUIET)
endif()

if (NOT SDL3_FOUND)
    if(PLATFORM_ANDROID AND DEFINED SDL3_SOURCE_DIR)
        message(STATUS "Getting SDL3 from vendored sources")
        add_subdirectory(${SDL3_SOURCE_DIR} ${CMAKE_BINARY_DIR}/SDL3 EXCLUDE_FROM_ALL)
    else()
        message(STATUS "Getting SDL3 from Github")
        include_dependency(SDL3 https://github.com/libsdl-org/SDL.git ${NUCLEAR_SDL3_TAG})
    endif()
else()
    message(STATUS "Using local SDL3")
endif()

set(SDLIMAGE_VENDORED ON)
set(SDLIMAGE_AVIF OFF)
set(SDLIMAGE_BMP OFF)
set(SDLIMAGE_JPEG OFF)
set(SDLIMAGE_WEBP OFF)
set(SDLIMAGE_TIF OFF)
set(PNG_ARM_NEON "off" CACHE STRING "" FORCE)

# SDL3_image is only used for a header include by the renderer right now, so the
# Android build does not pull in its decoders (libpng, libjpeg-turbo, ...).
if(PLATFORM_ANDROID)
    message(STATUS "Skipping SDL3_image on Android")
else()
    find_package(SDL3_image QUIET)
    if (NOT SDL3_image_FOUND)
        message(STATUS "Getting SDL3_image from Github")
        include_dependency(SDL3_image https://github.com/libsdl-org/SDL_image.git release-3.4.4)
    else()
        message(STATUS "Using local SDL3_image")
    endif()
endif()

if(PLATFORM_ANDROID)
    # SDL3_ttf renders the Fusion fonts, so it is linked into libmain.so. It is
    # built from the vendored copy in jni/SDL_ttf when present.
    set(SDLTTF_VENDORED ON CACHE BOOL "" FORCE)
    set(SDLTTF_PLUTOSVG OFF CACHE BOOL "" FORCE)
    set(SDLTTF_HARFBUZZ OFF CACHE BOOL "" FORCE)
    set(SDLTTF_SAMPLES OFF CACHE BOOL "" FORCE)
    set(SDLTTF_TESTS OFF CACHE BOOL "" FORCE)
    set(SDLTTF_INSTALL OFF CACHE BOOL "" FORCE)
    set(SDLTTF_EXAMPLES OFF CACHE BOOL "" FORCE)
    set(SDLTTF_STRICT OFF CACHE BOOL "" FORCE)

    if(DEFINED SDL3_ttf_SOURCE_DIR AND EXISTS "${SDL3_ttf_SOURCE_DIR}/CMakeLists.txt")
        message(STATUS "Using vendored SDL3_ttf")
        add_subdirectory(${SDL3_ttf_SOURCE_DIR} ${CMAKE_BINARY_DIR}/SDL3_ttf EXCLUDE_FROM_ALL)
    else()
        message(STATUS "Getting SDL3_ttf from Github")
        include_dependency(SDL3_ttf https://github.com/libsdl-org/SDL_ttf.git release-3.2.2)
    endif()
elseif(NOT PLATFORM_WEB)
    set(SDLTTF_VENDORED ON)
    find_package(SDL3_ttf QUIET)
    if (NOT SDL3_ttf_FOUND)
        message(STATUS "Getting SDL3_ttf from Github")
        include_dependency(SDL3_ttf https://github.com/libsdl-org/SDL_ttf.git release-3.2.2)
    else()
        message(STATUS "Using local SDL3_ttf")
    endif()
else()
    set(SDLTTF_VENDORED ON CACHE BOOL "" FORCE)
    include_dependency(SDL3_ttf https://github.com/libsdl-org/SDL_ttf.git release-3.2.2)
endif()

if(PLATFORM_WINDOWS OR PLATFORM_LINUX)
    message(STATUS "Getting GLEW from Github")
    set(glew-cmake_BUILD_SHARED OFF CACHE BOOL "" FORCE)
    set(glew-cmake_BUILD_STATIC ON CACHE BOOL "" FORCE)
    set(ONLY_LIBS ON CACHE BOOL "" FORCE)
    include_dependency(glew https://github.com/Perlmint/glew-cmake.git glew-cmake-2.2.0-1)
endif()

if(PLATFORM_ANDROID)
    # OpenGL ES 3 is part of the NDK platform; no loader (GLEW) is needed.
    # point find_library at the NDK's own lib directory. Searching the default
    # paths misses GLESv2/EGL on some NDK layouts and the symbols then fail to
    # resolve at link time.
    find_library(OPENGLES_FRAMEWORK GLESv2
        HINTS "${CMAKE_ANDROID_NDK}/toolchains/llvm/prebuilt/${ANDROID_HOST_TAG}/sysroot/usr/lib/${CMAKE_ANDROID_ARCH_ABI}"
        NO_DEFAULT_PATH)
    find_library(EGL_FRAMEWORK EGL
        HINTS "${CMAKE_ANDROID_NDK}/toolchains/llvm/prebuilt/${ANDROID_HOST_TAG}/sysroot/usr/lib/${CMAKE_ANDROID_ARCH_ABI}"
        NO_DEFAULT_PATH)
    if(NOT OPENGLES_FRAMEWORK OR NOT EGL_FRAMEWORK)
        # Fail here with a clear message rather than at link time with a wall of
        # undefined gl* symbols.
        message(WARNING "GLESv2/EGL not found in the NDK sysroot; linking by name")
        set(OPENGLES_FRAMEWORK GLESv2)
        set(EGL_FRAMEWORK EGL)
    endif()
elseif(PLATFORM_IOS)
    find_library(OPENGLES_FRAMEWORK OpenGLES)
else()
    find_package(OpenGL REQUIRED)
endif()
