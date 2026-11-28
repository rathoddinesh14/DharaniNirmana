include_guard(GLOBAL)

set(_DHARANINIRMANA_SUPPORTED_BUILD_TYPES
    Debug Release RelWithDebInfo MinSizeRel)

function(dharaninirmana_validate_build_type)
    if(CMAKE_CONFIGURATION_TYPES)
        # Multi-configuration generators select the configuration at build time.
        message(STATUS
            "Multi-configuration generator detected; supported configurations: "
            "${_DHARANINIRMANA_SUPPORTED_BUILD_TYPES}")
        return()
    endif()

    if(NOT CMAKE_BUILD_TYPE)
        set(CMAKE_BUILD_TYPE Debug CACHE STRING
            "Build configuration (${_DHARANINIRMANA_SUPPORTED_BUILD_TYPES})" FORCE)
        message(STATUS "No build type selected; defaulting to Debug")
    endif()

    list(FIND _DHARANINIRMANA_SUPPORTED_BUILD_TYPES
        "${CMAKE_BUILD_TYPE}" _build_type_index)
    if(_build_type_index EQUAL -1)
        message(FATAL_ERROR
            "Unsupported CMAKE_BUILD_TYPE='${CMAKE_BUILD_TYPE}'. Choose one of: "
            "${_DHARANINIRMANA_SUPPORTED_BUILD_TYPES}.")
    endif()
endfunction()

# Apply warnings only to targets built by this repository. Warning flags are
# PRIVATE and therefore never leak into downstream consumers of the library.
function(dharaninirmana_configure_compiled_target target_name)
    if(NOT TARGET "${target_name}")
        message(FATAL_ERROR
            "dharaninirmana_configure_compiled_target: '${target_name}' does not exist")
    endif()

    set_target_properties(${target_name} PROPERTIES
        CXX_STANDARD 20
        CXX_STANDARD_REQUIRED YES
        CXX_EXTENSIONS NO
    )

    if(NOT DHARANINIRMANA_ENABLE_WARNINGS)
        return()
    endif()

    if(MSVC)
        target_compile_options(${target_name} PRIVATE /W4)
        if(DHARANINIRMANA_WARNINGS_AS_ERRORS)
            target_compile_options(${target_name} PRIVATE /WX)
        endif()
    elseif(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang|AppleClang")
        target_compile_options(${target_name} PRIVATE
            -Wall -Wextra -Wpedantic -Wconversion -Wsign-conversion
        )
        if(DHARANINIRMANA_WARNINGS_AS_ERRORS)
            target_compile_options(${target_name} PRIVATE -Werror)
        endif()
    else()
        message(STATUS
            "No recommended warning profile is defined for "
            "${CMAKE_CXX_COMPILER_ID}; using compiler defaults")
    endif()
endfunction()
