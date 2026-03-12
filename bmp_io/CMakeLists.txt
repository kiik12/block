# block/bmp_io/CMakeLists.txt
add_library(bmp_io STATIC)

# 假设bmp_io.h在同一目录
target_sources(bmp_io PRIVATE
    bmp_io.c
    bmp_io.h
)

# 依赖mat模块
target_link_libraries(bmp_io PUBLIC bmp_core)

# 包含目录
target_include_directories(bmp_io PUBLIC
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}>
    $<INSTALL_INTERFACE:include>
)

set_target_properties(bmp_io PROPERTIES
    VERSION ${PROJECT_VERSION}
    SOVERSION 1
)

install(TARGETS bmp_io
    EXPORT ImageProcessingLibTargets
    ARCHIVE DESTINATION ${CMAKE_INSTALL_LIBDIR}
)

install(FILES bmp_io.h
    DESTINATION ${CMAKE_INSTALL_INCLUDEDIR}/image_processing/io
)