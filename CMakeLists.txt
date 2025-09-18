cmake_minimum_required(VERSION 3.29)

set(CMAKE_TOOLCHAIN_FILE "i:/vcpkg/scripts/buildsystems/vcpkg.cmake")
set(vcpkg_program "i:/vcpkg/vcpkg.exe")

set(CMAKE_PREFIX_PATH "${VCPKG_INSTALLED_DIR}/${VCPKG_TARGET_TRIPLET}/share")

project(CiBitMemsLidar VERSION 0.1 LANGUAGES CXX)

set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)
set(CMAKE_AUTOUIC ON)
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_FIND_PACKAGE_PREFER_CONFIG TRUE)

find_package(Qt6 REQUIRED COMPONENTS Core Gui Qml Quick QuickControls2 Widgets Concurrent Tools)

find_package(Eigen3 CONFIG REQUIRED)

find_package(PCL CONFIG REQUIRED)

find_package(VTK REQUIRED COMPONENTS
        CommonCore
        ViewsQt
        CommonColor
        RenderingCore
        RenderingOpenGL2
        FiltersSources
        InteractionStyle
        InteractionWidgets
        GUISupportQtQuick
        RenderingAnnotation
)

# Boost
find_package(Boost REQUIRED COMPONENTS filesystem algorithm)

# 添加头文件搜索路径
include_directories(
        ${CMAKE_CURRENT_SOURCE_DIR}/include
        ${VTK_INCLUDE_DIRS}
        ${PCL_INCLUDE_DIRS}
)

find_program(WINDEPLOYQT_EXECUTABLE windeployqt)


# all headers
file(GLOB_RECURSE HEADERS "${CMAKE_CURRENT_SOURCE_DIR}/include/*/*.h*")

# all sources
file(GLOB_RECURSE SOURCES "${CMAKE_CURRENT_SOURCE_DIR}/src/*/*.c*")

qt_add_executable(${PROJECT_NAME}
        ${HEADERS}
        ${SOURCES}
)

set_target_properties(${PROJECT_NAME} PROPERTIES
        WIN32_EXECUTABLE TRUE
        MACOSX_BUNDLE TRUE
)

target_link_libraries(${PROJECT_NAME}
        PRIVATE
        Qt6::Core
        Qt6::Gui
        Qt6::Qml
        Qt6::Quick
        Qt6::QuickControls2
        Qt6::Widgets
        Qt6::Concurrent
        Eigen3::Eigen
        Boost::filesystem
        Boost::algorithm
        # 使用现代VTK目标链接
        VTK::ViewsQt
        VTK::CommonCore
        VTK::CommonColor
        VTK::RenderingCore
        VTK::RenderingOpenGL2
        VTK::FiltersSources
        VTK::InteractionStyle
        VTK::InteractionWidgets
        VTK::GUISupportQtQuick
        VTK::RenderingAnnotation
        ${PCL_LIBRARIES}
)

qt_add_qml_module(${PROJECT_NAME}
        URI MemsLidar
        VERSION 1.0
        QML_FILES
            qml/main.qml
)

include(GNUInstallDirs)
install(TARGETS ${PROJECT_NAME}
        BUNDLE DESTINATION .
        LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
        RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
)

set(QT_QML_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/resources/)
set(QML_IMPORT_PATH ${QT_QML_OUTPUT_DIRECTORY}
        CACHE STRING "Import paths for Qt Creator's code model"
        FORCE
)

# 这段逻辑会根据你的构建类型（Debug或Release）自动选择正确的参数
set(WINDEPLOYQT_CFG_ARGS)
if(CMAKE_BUILD_TYPE MATCHES "Debug|RelWithDebInfo")
 # 如果是Debug模式，就使用 --debug
 list(APPEND WINDEPLOYQT_CFG_ARGS --debug)
 message(STATUS "[Notice] Using debug mode...")
else()
 # 否则，使用 --release
 list(APPEND WINDEPLOYQT_CFG_ARGS --release)
 message(STATUS "[Notice] Using release mode...")
endif()

add_custom_command(TARGET ${PROJECT_NAME} POST_BUILD
        COMMAND ${WINDEPLOYQT_EXECUTABLE}
        ${WINDEPLOYQT_CFG_ARGS} # <-- 使用这个自动化的变量
        --no-translations
        --no-opengl-sw
        "$<TARGET_FILE:${PROJECT_NAME}>"
        COMMENT "Running windeployqt for $<CONFIG> build..."
        VERBATIM
)
