cmake_minimum_required(VERSION 3.10)

project(GLFWTest LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# The vendored submodules (glfw 3.2.1, glm 0.9.x, assimp 3.1) declare
# cmake_minimum_required(VERSION 2.x), which CMake >= 4 rejects outright.
# Raise the policy floor instead of editing third-party code; subprojects
# then configure with deprecation warnings only.
set(CMAKE_POLICY_VERSION_MINIMUM 3.5 CACHE STRING "" FORCE)

# ---------------------------------------------------------------------------
# glfw: built manually on Windows. Its CMakeLists calls
# cmake_policy(SET CMP0042 OLD), which CMake >= 4 forbids, so
# add_subdirectory(glfw) cannot configure. This mirrors glfw/src/CMakeLists.txt
# for the Win32/WGL backend (same sources, same generated glfw_config.h).
# Other platforms fall back to add_subdirectory(glfw).
# ---------------------------------------------------------------------------
if(WIN32)
    set(_GLFW_WIN32 1)
    configure_file(
        ${CMAKE_CURRENT_SOURCE_DIR}/glfw/src/glfw_config.h.in
        ${CMAKE_CURRENT_BINARY_DIR}/glfw/src/glfw_config.h
        @ONLY
    )

    add_library(glfw STATIC
        glfw/src/context.c
        glfw/src/egl_context.c
        glfw/src/init.c
        glfw/src/input.c
        glfw/src/monitor.c
        glfw/src/vulkan.c
        glfw/src/window.c
        glfw/src/wgl_context.c
        glfw/src/win32_init.c
        glfw/src/win32_joystick.c
        glfw/src/win32_monitor.c
        glfw/src/win32_time.c
        glfw/src/win32_tls.c
        glfw/src/win32_window.c
    )
    target_compile_definitions(glfw PRIVATE _GLFW_USE_CONFIG_H)
    target_include_directories(glfw
        PUBLIC  ${CMAKE_CURRENT_SOURCE_DIR}/glfw/include
        PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/glfw/src
                ${CMAKE_CURRENT_BINARY_DIR}/glfw/src
    )
    target_link_libraries(glfw PRIVATE gdi32)
    if(MSVC)
        target_compile_definitions(glfw PRIVATE _CRT_SECURE_NO_WARNINGS)
    endif()
else()
    set(GLFW_BUILD_DOCS OFF CACHE INTERNAL "" FORCE)
    set(GLFW_BUILD_EXAMPLES OFF CACHE INTERNAL "" FORCE)
    set(GLFW_BUILD_TESTS OFF CACHE INTERNAL "" FORCE)
    set(GLFW_INSTALL OFF CACHE INTERNAL "" FORCE)
    add_subdirectory(glfw)
endif()

add_subdirectory(glad)

set(GLM_TEST_ENABLE OFF CACHE INTERNAL "" FORCE)
add_subdirectory(glm)

# ---------------------------------------------------------------------------
# zlib (assimp/contrib): also built manually. Its CMakeLists calls
# cmake_policy(SET CMP0048 OLD), forbidden by CMake >= 4. Pre-seed the
# ZLIB_* variables so assimp's CMakeLists takes the "external zlib" path
# instead of add_subdirectory(contrib/zlib). Same sources / generated
# zconf.h as assimp/contrib/zlib/CMakeLists.txt (MSVC build).
# ---------------------------------------------------------------------------
configure_file(
    ${CMAKE_CURRENT_SOURCE_DIR}/assimp/contrib/zlib/zconf.h.cmakein
    ${CMAKE_CURRENT_BINARY_DIR}/zlib/zconf.h
    @ONLY
)

add_library(zlibstatic STATIC
    assimp/contrib/zlib/adler32.c
    assimp/contrib/zlib/compress.c
    assimp/contrib/zlib/crc32.c
    assimp/contrib/zlib/deflate.c
    assimp/contrib/zlib/gzclose.c
    assimp/contrib/zlib/gzlib.c
    assimp/contrib/zlib/gzread.c
    assimp/contrib/zlib/gzwrite.c
    assimp/contrib/zlib/inflate.c
    assimp/contrib/zlib/infback.c
    assimp/contrib/zlib/inftrees.c
    assimp/contrib/zlib/inffast.c
    assimp/contrib/zlib/trees.c
    assimp/contrib/zlib/uncompr.c
    assimp/contrib/zlib/zutil.c
)
target_include_directories(zlibstatic PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/assimp/contrib/zlib
    ${CMAKE_CURRENT_BINARY_DIR}/zlib
)
if(MSVC)
    target_compile_definitions(zlibstatic PRIVATE
        _CRT_SECURE_NO_DEPRECATE _CRT_NONSTDC_NO_DEPRECATE)
endif()

set(BUILD_SHARED_LIBS OFF CACHE INTERNAL "" FORCE)
set(ASSIMP_BUILD_ZLIB ON CACHE INTERNAL "" FORCE)
set(ASSIMP_BUILD_ASSIMP_TOOLS OFF CACHE INTERNAL "" FORCE)
set(ASSIMP_BUILD_SAMPLES OFF CACHE INTERNAL "" FORCE)
set(ASSIMP_BUILD_TESTS OFF CACHE INTERNAL "" FORCE)
set(ZLIB_FOUND TRUE CACHE BOOL "" FORCE)
set(ZLIB_LIBRARIES zlibstatic CACHE STRING "" FORCE)
set(ZLIB_INCLUDE_DIR
    ${CMAKE_CURRENT_BINARY_DIR}/zlib
    ${CMAKE_CURRENT_SOURCE_DIR}/assimp/contrib/zlib
    CACHE PATH "" FORCE
)
add_subdirectory(assimp)

add_executable(${PROJECT_NAME}
    main.cpp
    game.cpp
    shader.cpp
    sobject.cpp
    stb_image.cpp
    stb_image_write.cpp
)

target_include_directories(${PROJECT_NAME} PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}
    # Assimp's old CMakeLists uses directory-scoped INCLUDE_DIRECTORIES, so
    # its include dirs (including the generated config.h) do not propagate
    # to targets outside its subdirectory.
    ${CMAKE_CURRENT_SOURCE_DIR}/assimp/include
    ${CMAKE_CURRENT_BINARY_DIR}/assimp/include
)

# Prevent GLFW from auto-including OpenGL headers; we use glad instead
target_compile_definitions(${PROJECT_NAME} PRIVATE GLFW_INCLUDE_NONE)

target_link_libraries(${PROJECT_NAME} PRIVATE
    glfw
    glad
    glm
    assimp
)

if(WIN32)
    target_link_libraries(${PROJECT_NAME} PRIVATE opengl32)
else()
    find_package(OpenGL REQUIRED)
    target_link_libraries(${PROJECT_NAME} PRIVATE OpenGL::GL)
endif()

# Shaders, models and skybox are loaded by relative path at runtime.
add_custom_command(TARGET ${PROJECT_NAME} POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_directory
        ${CMAKE_CURRENT_SOURCE_DIR}/shaders $<TARGET_FILE_DIR:${PROJECT_NAME}>/shaders
    COMMAND ${CMAKE_COMMAND} -E copy_directory
        ${CMAKE_CURRENT_SOURCE_DIR}/models $<TARGET_FILE_DIR:${PROJECT_NAME}>/models
    COMMAND ${CMAKE_COMMAND} -E copy_directory
        ${CMAKE_CURRENT_SOURCE_DIR}/skybox $<TARGET_FILE_DIR:${PROJECT_NAME}>/skybox
)
