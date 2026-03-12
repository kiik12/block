# block/tool/CMakeLists.txt
#
# 构建命令行工具 bmp_tool，类似 ffmpeg 风格：
#   bmp_tool enhance equalize_hist -i in.bmp -o out.bmp
#

add_executable(bmp_tool
    bmp_tool.c
)

target_link_libraries(bmp_tool
    PRIVATE bmp_algorithm bmp_io bmp_core m
)

target_include_directories(bmp_tool PRIVATE
    ${CMAKE_SOURCE_DIR}/mat
    ${CMAKE_SOURCE_DIR}/bmp_io
    ${CMAKE_SOURCE_DIR}/algorithm/include
)




