cmake_minimum_required(VERSION 3.10)

project(GLFWTest LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

set(GLFW_BUILD_DOCS OFF CACHE INTERNAL "" FORCE)
set(GLFW_BUILD_EXAMPLES OFF CACHE INTERNAL "" FORCE)
set(GLFW_BUILD_TESTS OFF CACHE INTERNAL "" FORCE)
set(GLFW_INSTALL OFF CACHE INTERNAL "" FORCE)
add_subdirectory(glfw)

add_subdirectory(glad)

set(GLM_BUILD_TESTS OFF CACHE INTERNAL "" FORCE)
add_subdirectory(glm)

# Assimp 6 builds its bundled zlib itself (ASSIMP_BUILD_ZLIB defaults ON
# on Windows) and propagates its include dirs via the `assimp` target.
set(BUILD_SHARED_LIBS OFF CACHE INTERNAL "" FORCE)
set(ASSIMP_BUILD_ZLIB ON CACHE INTERNAL "" FORCE)
set(ASSIMP_BUILD_ASSIMP_TOOLS OFF CACHE INTERNAL "" FORCE)
set(ASSIMP_BUILD_SAMPLES OFF CACHE INTERNAL "" FORCE)
set(ASSIMP_BUILD_TESTS OFF CACHE INTERNAL "" FORCE)
set(ASSIMP_BUILD_DOCS OFF CACHE INTERNAL "" FORCE)
add_subdirectory(assimp)

add_executable(${PROJECT_NAME}
    src/main.cpp
    src/game.cpp
    src/shader.cpp
    src/sobject.cpp
    src/texture.cpp
    src/mesh.cpp
    src/particle_field.cpp
    src/utils.cpp
    src/stb_image.cpp
    src/stb_image_write.cpp
)

target_include_directories(${PROJECT_NAME} PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/include
    ${CMAKE_CURRENT_SOURCE_DIR}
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

if(MSVC)
    target_compile_options(${PROJECT_NAME} PRIVATE /WX)
endif()