# Setup defines
#
# Android is checked first and by CMAKE_SYSTEM_NAME rather than the ANDROID
# variable alone: the NDK toolchain also reports UNIX, so an elseif chain that
# reaches the generic UNIX branch first would define PLATFORM_LINUX for an
# Android build and pull in desktop only code paths (GLEW, X11, ...).
if(WIN32)
    add_compile_definitions(PLATFORM_WINDOWS)
    set(PLATFORM_WINDOWS ON)
elseif(ANDROID OR CMAKE_SYSTEM_NAME STREQUAL "Android")
    add_compile_definitions(PLATFORM_ANDROID)
    set(PLATFORM_ANDROID ON)
elseif(APPLE AND NOT EMSCRIPTEN AND NOT IOS)
    add_compile_definitions(PLATFORM_MACOS)
    set(PLATFORM_MACOS ON)
elseif(NINTENDO_SWITCH)
    add_compile_definitions(PLATFORM_SWITCH)
    set(PLATFORM_SWITCH ON)
elseif(APPLE AND IOS)
    add_compile_definitions(PLATFORM_IOS)
    set(PLATFORM_IOS ON)
elseif(EMSCRIPTEN)
    add_compile_definitions(PLATFORM_WEB)
    set(PLATFORM_WEB ON)
elseif(UNIX AND NOT APPLE)
    add_compile_definitions(PLATFORM_LINUX)
    set(PLATFORM_LINUX ON)
endif()

# Only one platform can be active; a stale cache entry from a different
# toolchain must not leak a second one in.
foreach(platform WINDOWS ANDROID MACOS SWITCH IOS WEB LINUX)
    if(DEFINED PLATFORM_${platform} AND NOT PLATFORM_${platform})
        unset(PLATFORM_${platform})
        unset(PLATFORM_${platform} CACHE)
    endif()
endforeach()

if(MSVC)
    add_compile_options(/bigobj /wd4102)
elseif(PLATFORM_MACOS OR PLATFORM_IOS)
    enable_language(OBJC)
    enable_language(OBJCXX)
else()
    add_compile_options(-Wno-unused-label)
endif()

if (PLATFORM_IOS)
    set(BUILD_SHARED_LIBS OFF CACHE BOOL "" FORCE)
endif()

# Android is the opposite: SDL3 becomes libSDL3.so (loaded from Java) and the
# runtime becomes libmain.so, so BUILD_SHARED_LIBS is turned on in
# cmake/backend_sdl3_setup.cmake instead of here.
