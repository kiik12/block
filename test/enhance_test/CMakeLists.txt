# block/test/enhance_test/CMakeLists.txt
# 启用测试
include(CTest)

# 创建测试可执行文件
add_executable(test_enhance
    equilize_hist_test.c
)

# 链接库
target_link_libraries(test_enhance
    PRIVATE bmp_algorithm bmp_io bmp_core
)

# 包含路径
target_include_directories(test_enhance PRIVATE
    ${CMAKE_SOURCE_DIR}/algorithm/include
    ${CMAKE_SOURCE_DIR}/mat
    ${CMAKE_SOURCE_DIR}/bmp_io
)

# 复制测试数据
if(EXISTS ${CMAKE_SOURCE_DIR}/data)
    add_custom_command(TARGET test_enhance POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E make_directory
            $<TARGET_FILE_DIR:test_enhance>/data
        COMMAND ${CMAKE_COMMAND} -E copy_directory
            ${CMAKE_SOURCE_DIR}/data
            $<TARGET_FILE_DIR:test_enhance>/data
        COMMENT "Copying test data for enhance test"
    )
endif()

# 添加到CTest
add_test(NAME test_enhance
    COMMAND $<TARGET_FILE:test_enhance>
    WORKING_DIRECTORY $<TARGET_FILE_DIR:test_enhance>
)

# 设置测试属性
set_tests_properties(test_enhance PROPERTIES
    TIMEOUT 30
    LABELS "algorithm;enhance"
)