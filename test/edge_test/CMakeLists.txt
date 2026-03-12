# block/test/edge_test/CMakeLists.txt

add_executable(test_edge
    edge_test.c
)

target_link_libraries(test_edge
    PRIVATE bmp_algorithm bmp_io bmp_core m
)

target_include_directories(test_edge PRIVATE
    ${CMAKE_SOURCE_DIR}/mat
    ${CMAKE_SOURCE_DIR}/bmp_io
    ${CMAKE_SOURCE_DIR}/algorithm/include
)

if(EXISTS ${CMAKE_SOURCE_DIR}/data)
    add_custom_command(TARGET test_edge POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E make_directory
            $<TARGET_FILE_DIR:test_edge>/data
        COMMAND ${CMAKE_COMMAND} -E copy_directory
            ${CMAKE_SOURCE_DIR}/data
            $<TARGET_FILE_DIR:test_edge>/data
        COMMENT "Copying test data for edge test"
    )
endif()

add_test(NAME test_edge
    COMMAND $<TARGET_FILE:test_edge>
    WORKING_DIRECTORY $<TARGET_FILE_DIR:test_edge>
)

set_tests_properties(test_edge PROPERTIES
    TIMEOUT 30
    LABELS "algorithm;edge"
)




