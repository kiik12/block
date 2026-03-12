# block/test/filter_test/CMakeLists.txt

add_executable(test_filter
    filter_test.c
)

target_link_libraries(test_filter
    PRIVATE bmp_algorithm bmp_io bmp_core m
)

target_include_directories(test_filter PRIVATE
    ${CMAKE_SOURCE_DIR}/mat
    ${CMAKE_SOURCE_DIR}/bmp_io
    ${CMAKE_SOURCE_DIR}/algorithm/include
)

if(EXISTS ${CMAKE_SOURCE_DIR}/data)
    add_custom_command(TARGET test_filter POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E make_directory
            $<TARGET_FILE_DIR:test_filter>/data
        COMMAND ${CMAKE_COMMAND} -E copy_directory
            ${CMAKE_SOURCE_DIR}/data
            $<TARGET_FILE_DIR:test_filter>/data
        COMMENT "Copying test data for filter test"
    )
endif()

add_test(NAME test_filter
    COMMAND $<TARGET_FILE:test_filter>
    WORKING_DIRECTORY $<TARGET_FILE_DIR:test_filter>
)

set_tests_properties(test_filter PROPERTIES
    TIMEOUT 30
    LABELS "algorithm;filter"
)




