cmake_minimum_required(VERSION 3.10)

project(GLFWTest LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# assimp 3.1 declares cmake_minimum_required(VERSION 2.x), which
# CMake >= 4 rejects outright. Raise the policy floor instead of editing
# third-party code; subprojects then configure with deprecation warnings
# only. (glfw 3.5 / glm 1.1 use modern minimums and need no workaround.)
set(CMAKE_POLICY_VERSION_MINIMUM 3.5 CACHE STRING "" FORCE)

set(GLFW_BUILD_DOCS OFF CACHE INTERNAL "" FORCE)
set(GLFW_BUILD_EXAMPLES OFF CACHE INTERNAL "" FORCE)
set(GLFW_BUILD_TESTS OFF CACHE INTERNAL "" FORCE)
set(GLFW_INSTALL OFF CACHE INTERNAL "" FORCE)
add_subdirectory(glfw)

add_subdirectory(glad)

set(GLM_BUILD_TESTS OFF CACHE INTERNAL "" FORCE)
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
# GLM 1.0+ gates all glm/gtx/* extensions behind this define
target_compile_definitions(${PROJECT_NAME} PRIVATE GLM_ENABLE_EXPERIMENTAL)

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
