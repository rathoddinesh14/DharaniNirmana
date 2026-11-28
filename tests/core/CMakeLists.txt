add_executable(dharaninirmana_core_tests
    test_main.cpp
)

target_link_libraries(dharaninirmana_core_tests
    PRIVATE DharaniNirmana::Core
)

dharaninirmana_configure_compiled_target(dharaninirmana_core_tests)
add_test(NAME Dharaninirmana.Core COMMAND dharaninirmana_core_tests)
