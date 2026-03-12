# block/test/transform_test/CMakeLists.txt

add_executable(test_transform
    transform_test.c
)

target_link_libraries(test_transform
    PRIVATE bmp_algorithm bmp_io bmp_core m
)

target_include_directories(test_transform PRIVATE
    ${CMAKE_SOURCE_DIR}/mat
    ${CMAKE_SOURCE_DIR}/bmp_io
    ${CMAKE_SOURCE_DIR}/algorithm/include
)

if(EXISTS ${CMAKE_SOURCE_DIR}/data)
    add_custom_command(TARGET test_transform POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E make_directory
            $<TARGET_FILE_DIR:test_transform>/data
        COMMAND ${CMAKE_COMMAND} -E copy_directory
            ${CMAKE_SOURCE_DIR}/data
            $<TARGET_FILE_DIR:test_transform>/data
        COMMENT "Copying test data for transform test"
    )
endif()

add_test(NAME test_transform
    COMMAND $<TARGET_FILE:test_transform>
    WORKING_DIRECTORY $<TARGET_FILE_DIR:test_transform>
)

set_tests_properties(test_transform PROPERTIES
    TIMEOUT 30
    LABELS "algorithm;transform"
)




