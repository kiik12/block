# block/mat/CMakeLists.txt
add_library(bmp_core STATIC)

# 明确添加源文件
target_sources(bmp_core PRIVATE
    bmp_core.c
    bmp_core.h
)

# 设置包含目录
target_include_directories(bmp_core PUBLIC
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}>
    $<INSTALL_INTERFACE:include>
)

# 设置目标属性
set_target_properties(bmp_core PROPERTIES
    VERSION ${PROJECT_VERSION}
    SOVERSION 1
    POSITION_INDEPENDENT_CODE ON
    C_VISIBILITY_PRESET hidden
)

# 安装
install(TARGETS bmp_core
    EXPORT ImageProcessingLibTargets
    ARCHIVE DESTINATION ${CMAKE_INSTALL_LIBDIR}
    LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
)

install(FILES bmp_core.h
    DESTINATION ${CMAKE_INSTALL_INCLUDEDIR}/image_processing/mat
)