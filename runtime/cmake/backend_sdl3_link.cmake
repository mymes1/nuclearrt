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

    # GLESv2/EGL are set by name in backend_sdl3_setup.cmake; -lGLESv2 -lEGL is
    # what the NDK toolchain expects.
    target_link_libraries(${RUNTIME_TARGET} PRIVATE ${OPENGLES_FRAMEWORK} ${EGL_FRAMEWORK} log android)

    # The NDK links shared libraries with --no-undefined, which fails on the
    # GLES 3.0 entry points (glGenVertexArrays, glBlitFramebuffer, ...) that the
    # platform driver provides at runtime rather than any library on the link
    # line. Allow them to stay unresolved.
    target_link_options(${RUNTIME_TARGET} PRIVATE "-Wl,--allow-shlib-undefined")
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
