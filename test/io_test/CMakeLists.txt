# block/test/io_test/CMakeLists.txt
add_executable(test_io
    io_test.c
)

target_link_libraries(test_io
    PRIVATE bmp_io bmp_core
)

target_include_directories(test_io PRIVATE
    ${CMAKE_SOURCE_DIR}/mat
    ${CMAKE_SOURCE_DIR}/bmp_io
)

# 复制测试数据
if(EXISTS ${CMAKE_CURRENT_SOURCE_DIR}/test)
    add_custom_command(TARGET test_io POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_directory
            ${CMAKE_CURRENT_SOURCE_DIR}/test
            $<TARGET_FILE_DIR:test_io>/test
    )
endif()

add_test(NAME test_io
    COMMAND $<TARGET_FILE:test_io>
    WORKING_DIRECTORY $<TARGET_FILE_DIR:test_io>
)

set_tests_properties(test_io PROPERTIES
    TIMEOUT 30
    LABELS "io"
)78 