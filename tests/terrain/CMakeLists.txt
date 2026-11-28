add_executable(dharaninirmana_terrain_tests
    height_field_tests.cpp
)

target_link_libraries(dharaninirmana_terrain_tests
    PRIVATE DharaniNirmana::Terrain
)

dharaninirmana_configure_compiled_target(dharaninirmana_terrain_tests)
add_test(NAME DharaniNirmana.Terrain COMMAND dharaninirmana_terrain_tests)
