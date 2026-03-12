# block/test/CMakeLists.txt
#
# 统一管理所有自测程序子目录：
#   - io_test        : BMP 读写自测
#   - enhance_test   : 增强算法自测
#   - filter_test    : 滤波算法自测
#   - edge_test      : 边缘检测自测
#   - morphology_test: 形态学自测
#   - transform_test : 几何变换自测
#

include(CTest)

add_subdirectory(io_test)
add_subdirectory(enhance_test)

if(EXISTS ${CMAKE_CURRENT_SOURCE_DIR}/filter_test)
    add_subdirectory(filter_test)
endif()

if(EXISTS ${CMAKE_CURRENT_SOURCE_DIR}/edge_test)
    add_subdirectory(edge_test)
endif()

if(EXISTS ${CMAKE_CURRENT_SOURCE_DIR}/morphology_test)
    add_subdirectory(morphology_test)
endif()

if(EXISTS ${CMAKE_CURRENT_SOURCE_DIR}/transform_test)
    add_subdirectory(transform_test)
endif()




