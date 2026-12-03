add_executable(dharaninirmana_generation_tests value_noise_generator_tests.cpp)
target_link_libraries(dharaninirmana_generation_tests PRIVATE DharaniNirmana::Generation)
dharaninirmana_configure_compiled_target(dharaninirmana_generation_tests)
add_test(NAME DharaniNirmana.Generation COMMAND dharaninirmana_generation_tests)

add_executable(dharaninirmana_terrain_generator_tests
    terrain_generator_tests.cpp
)
target_link_libraries(dharaninirmana_terrain_generator_tests
    PRIVATE DharaniNirmana::Generation
)
dharaninirmana_configure_compiled_target(
    dharaninirmana_terrain_generator_tests
)
add_test(NAME DharaniNirmana.TerrainGenerators
    COMMAND dharaninirmana_terrain_generator_tests
)

set(DHARANINIRMANA_GENERATOR_TESTS
    diamond_square_generator_tests
    fault_formation_generator_tests
    heightmap_generator_tests
    terrain_generator_contract_tests
)

foreach(test_target IN LISTS DHARANINIRMANA_GENERATOR_TESTS)
    add_executable(${test_target} ${test_target}.cpp)
    target_link_libraries(${test_target}
        PRIVATE DharaniNirmana::Generation
    )
    dharaninirmana_configure_compiled_target(${test_target})
    add_test(NAME DharaniNirmana.${test_target} COMMAND ${test_target})
endforeach()
