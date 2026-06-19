cmake_minimum_required(VERSION 3.16)
project(DS5DongleConfig VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# MSVC + 静态 triplet:让 CRT 也静态链接(/MT),生成完全独立的 exe。
# 依赖 CMP0091(CMake 3.15+,因 cmake_minimum_required(3.16) 默认已为 NEW)。
# 仅当 triplet 含 static 且非 -md(static-md 仍用动态 CRT)时启用,
# 这样用动态 triplet(x64-windows)构建时不会与其 /MD 冲突。
if(MSVC AND VCPKG_TARGET_TRIPLET MATCHES "static" AND NOT VCPKG_TARGET_TRIPLET MATCHES "md")
    set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
endif()

# 查找依赖
find_package(wxWidgets 3.2 REQUIRED COMPONENTS core base)
find_package(nlohmann_json 3.11.0 REQUIRED)

# hidapi:Windows(vcpkg)走 CMake config,其他平台用 pkg-config
if(WIN32)
    find_package(hidapi CONFIG REQUIRED)
    set(HIDAPI_LINK_LIBS hidapi::hidapi)
else()
    find_package(PkgConfig REQUIRED)
    pkg_search_module(HIDAPI REQUIRED hidapi hidapi-hidraw hidapi-libusb)
    set(HIDAPI_LINK_LIBS ${HIDAPI_LIBRARIES})
endif()

include(${wxWidgets_USE_FILE})

# 读取 i18n JSON 文件并在编译时内嵌到头文件
file(READ "${CMAKE_SOURCE_DIR}/i18n/en_US.json" I18N_EN_US)
file(READ "${CMAKE_SOURCE_DIR}/i18n/zh_CN.json" I18N_ZH_CN)
configure_file(
    "${CMAKE_SOURCE_DIR}/cmake/i18n_data.h.in"
    "${CMAKE_BINARY_DIR}/i18n_data.h"
    @ONLY
)
# JSON 文件变更时自动重新 configure
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS
    ${CMAKE_SOURCE_DIR}/i18n/en_US.json
    ${CMAKE_SOURCE_DIR}/i18n/zh_CN.json
)

# 源文件
set(SOURCES
    src/main.cpp
    src/MainFrame.cpp
    src/ConfigPanel.cpp
    src/StatusPanel.cpp
    src/DeviceManager.cpp
    src/ConfigModel.cpp
    src/I18n.cpp
)

set(HEADERS
    include/Config.h
    include/HIDProtocol.h
    include/DeviceInfo.h
    include/I18n.h
    src/MainFrame.h
    src/ConfigPanel.h
    src/StatusPanel.h
    src/DeviceManager.h
    src/ConfigModel.h
)

# 可执行文件
# WIN32:Windows 下作为 GUI 子系统应用(wxWidgets 提供 WinMain,而非 main)
# MACOSX_BUNDLE:macOS 下打包为 .app(详细属性见下方 set_target_properties)
add_executable(ds5dongle-config WIN32 MACOSX_BUNDLE ${SOURCES} ${HEADERS})

target_include_directories(ds5dongle-config PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/include
    ${CMAKE_CURRENT_SOURCE_DIR}/src
    ${CMAKE_BINARY_DIR}
    ${HIDAPI_INCLUDE_DIRS}
)

target_link_libraries(ds5dongle-config
    ${wxWidgets_LIBRARIES}
    ${HIDAPI_LINK_LIBS}
    nlohmann_json::nlohmann_json
)

# 平台特定设置
if(APPLE)
    set_target_properties(ds5dongle-config PROPERTIES
        MACOSX_BUNDLE TRUE
        MACOSX_BUNDLE_GUI_IDENTIFIER "com.awalol.ds5dongle-config"
        MACOSX_BUNDLE_BUNDLE_VERSION ${PROJECT_VERSION}
        MACOSX_BUNDLE_SHORT_VERSION_STRING ${PROJECT_VERSION}
    )
elseif(WIN32)
    target_link_libraries(ds5dongle-config setupapi)
endif()

# 安装规则
install(TARGETS ds5dongle-config
    BUNDLE DESTINATION .
    RUNTIME DESTINATION bin
)

# 安装 i18n 文件
install(DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}/i18n
    DESTINATION ${CMAKE_INSTALL_PREFIX}/share/ds5dongle-config
)
