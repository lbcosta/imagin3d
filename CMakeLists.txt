cmake_minimum_required(VERSION 3.28)
project(imagin3d)

set(CMAKE_CXX_STANDARD 23)

include(FetchContent)

# define a function for adding git dependencies
function(include_dependency libName gitURL gitTag)
    # setup the declare
    FetchContent_Declare(${libName}
            GIT_REPOSITORY ${gitURL}
            GIT_TAG        ${gitTag}
            GIT_SHALLOW    TRUE
            GIT_PROGRESS   TRUE
    )

    FetchContent_MakeAvailable(${libName})
endfunction()

# add raylib support
set(LIB1 raylib)
find_package(${LIB1} QUIET)
if (NOT ${LIB1}_FOUND)
    message(STATUS "Getting ${LIB1} from Github")
    include_dependency(${LIB1} https://github.com/raysan5/raylib.git 5.5)
else()
    message(STATUS "Using local ${LIB1}")
endif()

# Project Files
file(GLOB_RECURSE PROJECT_SOURCES src/*.cpp)
add_executable(imagin3d ${PROJECT_SOURCES})

# set the include directory
target_include_directories(imagin3d PRIVATE ${raylib_INCLUDE_DIRS})

# link all libraries to the project
target_link_libraries(imagin3d PRIVATE ${LIB1})

# tests (no raylib)
enable_testing()
add_executable(camera_test
        tests/camera_test.cpp
        src/lib/Camera/PerspectiveCamera.cpp
        src/lib/VectorRay/VectorRay.cpp
        src/lib/Math/vec3.cpp)
add_test(NAME camera_test COMMAND camera_test)

add_executable(lighting_test
        tests/lighting_test.cpp
        src/lib/Lighting/Reflection.cpp
        src/lib/Math/vec3.cpp)
add_test(NAME lighting_test COMMAND lighting_test)

add_executable(color_test
        tests/color_test.cpp
        src/lib/Lighting/ColorByte.cpp)
add_test(NAME color_test COMMAND color_test)

add_executable(scene_test
        tests/scene_test.cpp
        src/lib/Scene/Scene.cpp
        src/lib/Camera/PerspectiveCamera.cpp
        src/lib/VectorRay/VectorRay.cpp
        src/lib/Lighting/Reflection.cpp
        src/lib/Lighting/ColorByte.cpp
        src/lib/Math/vec3.cpp
        src/lib/Math/vec4.cpp
        src/lib/Math/mat4.cpp)
target_include_directories(scene_test PRIVATE tests/stubs)
add_test(NAME scene_test COMMAND scene_test)
