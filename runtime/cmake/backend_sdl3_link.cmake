#copy SDL3 dlls
if(PLATFORM_WINDOWS)
    message(STATUS "Copying SDL3 dlls to output directory")
    foreach(sdl_target IN ITEMS SDL3::SDL3 SDL3_image::SDL3_image SDL3_ttf::SDL3_ttf)
        if(TARGET ${sdl_target})
            add_custom_command(
                TARGET ${RUNTIME_TARGET} POST_BUILD
                COMMAND ${CMAKE_COMMAND} -E copy_if_different
                    $<TARGET_FILE:${sdl_target}>
                    $<TARGET_FILE_DIR:${RUNTIME_TARGET}>
            )
        endif()
    endforeach()
endif()

if(PLATFORM_ANDROID)
    # SDL3 is built from source by the same CMake project, so its include
    # directories come from the target instead of an installed package.
    if(TARGET SDL3::Headers)
        target_link_libraries(${RUNTIME_TARGET} PRIVATE SDL3::Headers)
    endif()
elseif(NOT PLATFORM_WEB)
    target_include_directories(${RUNTIME_TARGET} PRIVATE ${SDL3_INCLUDE_DIRS})
    target_include_directories(${RUNTIME_TARGET} PRIVATE ${SDL3_image_INCLUDE_DIRS})
    target_include_directories(${RUNTIME_TARGET} PRIVATE ${SDL3_ttf_INCLUDE_DIRS})
endif()

if(PLATFORM_ANDROID)
    # SDL3 is built from source for Android. It has to be the shared library: the
    # Java activity loads libSDL3.so and calls SDL_main() in libmain.so, and SDL
    # keeps its state in whichever copy the JNI glue lives in.
    if(TARGET SDL3::SDL3-shared)
        target_link_libraries(${RUNTIME_TARGET} PUBLIC SDL3::SDL3-shared)
    elseif(TARGET SDL3-shared)
        target_link_libraries(${RUNTIME_TARGET} PUBLIC SDL3-shared)
    else()
        target_link_libraries(${RUNTIME_TARGET} PUBLIC SDL3::SDL3)
    endif()

    # SDL_ttf is static here (SDL3_ttf only builds a shared library when
    # BUILD_SHARED_LIBS is on for its own scope, which is turned off below).
    if(TARGET SDL3_ttf::SDL3_ttf)
        target_link_libraries(${RUNTIME_TARGET} PRIVATE SDL3_ttf::SDL3_ttf)
    elseif(TARGET SDL3_ttf)
        target_link_libraries(${RUNTIME_TARGET} PRIVATE SDL3_ttf)
    elseif(TARGET SDL3_ttf-static)
        target_link_libraries(${RUNTIME_TARGET} PRIVATE SDL3_ttf-static)
    endif()

    # Link the NDK's own GLESv2/EGL by absolute path. Passing them by name was
    # not reliably resolved for this target, and the NDK stub libraries are what
    # provide the GLES 3.0 entry points for the API level being built.
    # CMAKE_SYSROOT is not populated yet at this point, so derive the sysroot
    # from the NDK location the toolchain file provides.
    set(_ndk_sysroot "${CMAKE_ANDROID_NDK}/toolchains/llvm/prebuilt/${ANDROID_HOST_TAG}/sysroot")
    if(NOT ANDROID_HOST_TAG)
        set(_ndk_sysroot "${CMAKE_ANDROID_NDK}/toolchains/llvm/prebuilt/linux-x86_64/sysroot")
    endif()

    # The sysroot directories are named by target triple (aarch64-linux-android),
    # not by ABI name (arm64-v8a), so glob for the triple rather than guessing.
    file(GLOB _gles_candidates
        "${_ndk_sysroot}/usr/lib/*-linux-android*/[0-9]*/libGLESv2.so")
    list(SORT _gles_candidates)
    if(_gles_candidates)
        list(GET _gles_candidates 0 _gles_first)
        get_filename_component(_gles_dir "${_gles_first}" DIRECTORY)
    else()
        set(_gles_dir "")
    endif()

    if(NOT _gles_dir)
        message(FATAL_ERROR "Could not find libGLESv2.so under ${_ndk_sysroot}/usr/lib")
    endif()
    message(STATUS "Linking GLESv2/EGL from ${_gles_dir}")
    target_link_libraries(${RUNTIME_TARGET} PRIVATE
        "${_gles_dir}/libGLESv2.so"
        "${_gles_dir}/libEGL.so"
        log android)

    # The NDK links shared objects with -Wl,--no-undefined, which turns the GLES
    # 3.0 entry points (glGenVertexArrays, glBlitFramebuffer, glBindSampler, ...)
    # into link errors. Those come from the platform GL driver at runtime, so
    # --allow-undefined is the correct setting here; it is placed after the
    # toolchain's default so that it wins.
    target_link_options(${RUNTIME_TARGET} PRIVATE "-Wl,--allow-undefined")
    return()
endif()

target_link_libraries(${RUNTIME_TARGET} PUBLIC 
    SDL3::SDL3
    SDL3_image::SDL3_image
    SDL3_ttf::SDL3_ttf
    SDL3::Headers
)

if(PLATFORM_WINDOWS)
    target_link_libraries(${RUNTIME_TARGET} PRIVATE winmm OpenGL::GL libglew_static)
elseif(PLATFORM_LINUX)
    target_link_libraries(${RUNTIME_TARGET} PRIVATE X11 OpenGL::GL libglew_static m pthread)
elseif(PLATFORM_MACOS)
    target_link_libraries(${RUNTIME_TARGET} PRIVATE "-framework OpenGL")
elseif (PLATFORM_IOS)
    target_link_libraries(${RUNTIME_TARGET} PRIVATE ${OPENGLES_FRAMEWORK})
endif()
