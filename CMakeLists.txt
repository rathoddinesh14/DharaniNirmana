cmake_minimum_required(VERSION 3.25)

project(DharaniNirmana
    VERSION 0.2.0
    DESCRIPTION "A modular C++20 terrain generation engine"
    LANGUAGES CXX
)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

option(DHARANINIRMANA_BUILD_TESTS "Build DharaniNirmana unit tests" ON)
option(DHARANINIRMANA_BUILD_RENDERING "Build optional Vishwakarma rendering integration" OFF)
option(DHARANINIRMANA_BUILD_RENDERING_EXAMPLE "Build the optional terrain viewer example" OFF)
set(DHARANINIRMANA_VISHWAKARMA_SOURCE_DIR "" CACHE PATH
    "Existing Vishwakarma source tree (empty means fetch the pinned revision)")
option(DHARANINIRMANA_FETCH_ARYABHATTA
    "Fetch the pinned Aryabhatta revision when no installed package is available" ON)
option(DHARANINIRMANA_ENABLE_WARNINGS "Enable the project's recommended compiler warnings" ON)
option(DHARANINIRMANA_WARNINGS_AS_ERRORS "Treat project compiler warnings as errors" OFF)

include(cmake/DharaniNirmanaBuildOptions.cmake)
dharaninirmana_validate_build_type()

# Aryabhatta is the approved public mathematical dependency of Core.
find_package(Aryabhatta CONFIG QUIET)
if(NOT Aryabhatta_FOUND)
    if(NOT DHARANINIRMANA_FETCH_ARYABHATTA)
        message(FATAL_ERROR
            "Aryabhatta was not found. Install Aryabhatta or enable DHARANINIRMANA_FETCH_ARYABHATTA.")
    endif()
    include(FetchContent)
    FetchContent_Declare(
        aryabhatta
        GIT_REPOSITORY https://github.com/rathoddinesh14/Aryabhatta.git
        GIT_TAG 04408d3f001c037364f98807a2dca097b693c012
        GIT_SHALLOW FALSE
    )
    FetchContent_MakeAvailable(aryabhatta)
endif()
if(NOT TARGET Aryabhatta::Math)
    message(FATAL_ERROR "Aryabhatta must provide the Aryabhatta::Math target.")
endif()

# Vishwakarma is an optional leaf dependency. No terrain-domain target links it.
if(DHARANINIRMANA_BUILD_RENDERING)
    # Vishwakarma's GLFW dependency may compile C sources.
    enable_language(C)
    include(FetchContent)
    set(VISHWAKARMA_BUILD_SAMPLES OFF CACHE BOOL "" FORCE)
    set(VISHWAKARMA_BUILD_TESTS OFF CACHE BOOL "" FORCE)

    if(DHARANINIRMANA_VISHWAKARMA_SOURCE_DIR)
        if(NOT EXISTS "${DHARANINIRMANA_VISHWAKARMA_SOURCE_DIR}/CMakeLists.txt")
            message(FATAL_ERROR "DHARANINIRMANA_VISHWAKARMA_SOURCE_DIR must contain Vishwakarma's CMakeLists.txt")
        endif()
        add_subdirectory("${DHARANINIRMANA_VISHWAKARMA_SOURCE_DIR}"
                         "${CMAKE_BINARY_DIR}/_deps/vishwakarma-build" EXCLUDE_FROM_ALL)
    else()
        FetchContent_Declare(vishwakarma
            GIT_REPOSITORY https://github.com/rathoddinesh14/vishwakarma.git
            GIT_TAG 3614384d1d7594392798eb384ccc12c56922f0ac
            GIT_SHALLOW FALSE)
        FetchContent_MakeAvailable(vishwakarma)
    endif()

    if(NOT TARGET Vishwakarma::Graphics)
        message(FATAL_ERROR "Vishwakarma source must provide the Vishwakarma::Graphics target")
    endif()
endif()

function(dharaninirmana_add_compiled_module module_name)
    set(options)
    set(oneValueArgs)
    set(multiValueArgs SOURCES PUBLIC_DEPENDENCIES)
    cmake_parse_arguments(MODULE "${options}" "${oneValueArgs}" "${multiValueArgs}" ${ARGN})
    add_library(DharaniNirmana_${module_name} ${MODULE_SOURCES})
    add_library(DharaniNirmana::${module_name} ALIAS DharaniNirmana_${module_name})
    target_compile_features(DharaniNirmana_${module_name} PUBLIC cxx_std_20)
    target_include_directories(DharaniNirmana_${module_name}
        PUBLIC
            $<BUILD_INTERFACE:${PROJECT_SOURCE_DIR}/include>
            $<INSTALL_INTERFACE:include>)
    if(MODULE_PUBLIC_DEPENDENCIES)
        target_link_libraries(DharaniNirmana_${module_name} PUBLIC ${MODULE_PUBLIC_DEPENDENCIES})
    endif()
    dharaninirmana_configure_compiled_target(DharaniNirmana_${module_name})
endfunction()

add_library(DharaniNirmana_Core INTERFACE)
add_library(DharaniNirmana::Core ALIAS DharaniNirmana_Core)
target_compile_features(DharaniNirmana_Core INTERFACE cxx_std_20)
target_include_directories(DharaniNirmana_Core
    INTERFACE $<BUILD_INTERFACE:${PROJECT_SOURCE_DIR}/include>
              $<INSTALL_INTERFACE:include>)
target_link_libraries(DharaniNirmana_Core INTERFACE Aryabhatta::Math)

dharaninirmana_add_compiled_module(Terrain
    SOURCES src/terrain/height_field.cpp
    PUBLIC_DEPENDENCIES DharaniNirmana::Core)
dharaninirmana_add_compiled_module(Generation
    SOURCES
        src/generation/value_noise_generator.cpp
        src/generation/fractal_generator.cpp
        src/generation/heightmap_generator.cpp
        src/generation/diamond_square_generator.cpp
        src/generation/fault_formation_generator.cpp
    PUBLIC_DEPENDENCIES DharaniNirmana::Core DharaniNirmana::Terrain)
dharaninirmana_add_compiled_module(Processing
    SOURCES src/processing/smoothing.cpp src/processing/normalize.cpp
    PUBLIC_DEPENDENCIES DharaniNirmana::Core DharaniNirmana::Terrain)
dharaninirmana_add_compiled_module(Geometry
    SOURCES src/geometry/mesh.cpp src/geometry/mesh_builder.cpp
    PUBLIC_DEPENDENCIES DharaniNirmana::Core DharaniNirmana::Terrain)

if(DHARANINIRMANA_BUILD_RENDERING)
    dharaninirmana_add_compiled_module(Rendering
        SOURCES src/rendering/mesh_renderer.cpp src/rendering/mesh_conversion.cpp
        PUBLIC_DEPENDENCIES DharaniNirmana::Geometry Vishwakarma::Graphics)

    if(DHARANINIRMANA_BUILD_RENDERING_EXAMPLE)
        add_executable(dharaninirmana_terrain_viewer examples/rendering/terrain_viewer.cpp)
        target_link_libraries(dharaninirmana_terrain_viewer PRIVATE
            DharaniNirmana::Rendering)
        dharaninirmana_configure_compiled_target(dharaninirmana_terrain_viewer)

        foreach(example IN ITEMS
                diamond_square_viewer
                fault_formation_viewer
                heightmap_viewer)
            add_executable(dharaninirmana_${example}
                examples/rendering/${example}.cpp)
            target_link_libraries(dharaninirmana_${example}
                PRIVATE DharaniNirmana::Rendering
                        DharaniNirmana::Generation)
            target_include_directories(dharaninirmana_${example}
                PRIVATE ${PROJECT_SOURCE_DIR}/examples/rendering)
            dharaninirmana_configure_compiled_target(
                dharaninirmana_${example})
        endforeach()
    endif()
elseif(DHARANINIRMANA_BUILD_RENDERING_EXAMPLE)
    message(FATAL_ERROR "DHARANINIRMANA_BUILD_RENDERING_EXAMPLE requires DHARANINIRMANA_BUILD_RENDERING=ON")
endif()

include(${PROJECT_SOURCE_DIR}/tools/terrain_editor/CMakeLists.integration.txt)

if(DHARANINIRMANA_BUILD_TESTS)
    include(CTest)
    if(BUILD_TESTING)
        add_subdirectory(tests/core)
        add_subdirectory(tests/terrain)
        add_subdirectory(tests/generation)
        add_subdirectory(tests/processing)
        add_subdirectory(tests/geometry)
        if(DHARANINIRMANA_BUILD_RENDERING)
            add_subdirectory(tests/rendering)
        endif()
    endif()
endif()
