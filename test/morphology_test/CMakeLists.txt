# block/test/morphology_test/CMakeLists.txt

add_executable(test_morphology
    morphology_test.c
)

target_link_libraries(test_morphology
    PRIVATE bmp_algorithm bmp_io bmp_core m
)

target_include_directories(test_morphology PRIVATE
    ${CMAKE_SOURCE_DIR}/mat
    ${CMAKE_SOURCE_DIR}/bmp_io
    ${CMAKE_SOURCE_DIR}/algorithm/include
)

if(EXISTS ${CMAKE_SOURCE_DIR}/data)
    add_custom_command(TARGET test_morphology POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E make_directory
            $<TARGET_FILE_DIR:test_morphology>/data
        COMMAND ${CMAKE_COMMAND} -E copy_directory
            ${CMAKE_SOURCE_DIR}/data
            $<TARGET_FILE_DIR:test_morphology>/data
        COMMENT "Copying test data for morphology test"
    )
endif()

add_test(NAME test_morphology
    COMMAND $<TARGET_FILE:test_morphology>
    WORKING_DIRECTORY $<TARGET_FILE_DIR:test_morphology>
)

set_tests_properties(test_morphology PROPERTIES
    TIMEOUT 30
    LABELS "algorithm;morphology"
)




