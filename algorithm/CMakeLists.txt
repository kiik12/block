# block/algorithm/CMakeLists.txt
add_library(bmp_algorithm STATIC)

# 收集源文件
file(GLOB_RECURSE ALG_SOURCES CONFIGURE_DEPENDS "src/*.c")
file(GLOB_RECURSE ALG_HEADERS CONFIGURE_DEPENDS "include/*.h")

target_sources(bmp_algorithm PRIVATE
    ${ALG_SOURCES}
    ${ALG_HEADERS}
)

# 依赖关系
target_link_libraries(bmp_algorithm PUBLIC bmp_core bmp_io)

# 包含目录
target_include_directories(bmp_algorithm PUBLIC
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/../mat>
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/../bmp_io>
    $<INSTALL_INTERFACE:include/image_processing>
)

# 数学库
find_package(Threads)
target_link_libraries(bmp_algorithm PRIVATE m Threads::Threads)

# 目标属性
set_target_properties(bmp_algorithm PROPERTIES
    VERSION ${PROJECT_VERSION}
    SOVERSION 1
)

# 安装
install(TARGETS bmp_algorithm
    EXPORT ImageProcessingLibTargets
    ARCHIVE DESTINATION ${CMAKE_INSTALL_LIBDIR}
)

install(DIRECTORY include/
    DESTINATION ${CMAKE_INSTALL_INCLUDEDIR}/image_processing/algorithm
    FILES_MATCHING PATTERN "*.h"
)