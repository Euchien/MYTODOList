cmake_minimum_required(VERSION 3.21)

project(MYTODOList VERSION 0.2.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)

find_package(Qt6 REQUIRED COMPONENTS Core Gui Quick QuickControls2 Sql Widgets)

qt_standard_project_setup(REQUIRES 6.10)
# QML 模块资源前缀用 :/qt/qml/<URI>/，单文件 exe 脱离 build 目录后也能找到模块
qt_policy(SET QTP0001 NEW)

# Content of downloaded design from Figma to Qt or similar
if(EXISTS "${CMAKE_CURRENT_LIST_DIR}/importedcontent/CMakeLists.txt")
    add_subdirectory(${CMAKE_CURRENT_LIST_DIR}/importedcontent)
endif()

qt_add_executable(appMYTODOList
    src/main.cpp
    src/api/TodoTypes.h
    src/api/TodoExtension.h
    src/api/DailyTypes.h
    src/core/DailyStore.h
    src/core/DailyStore.cpp
    src/core/TimeParser.h
    src/core/TimeParser.cpp
    src/core/TaskStore.h
    src/core/TaskStore.cpp
    src/core/ReminderService.h
    src/core/ReminderService.cpp
    src/platform/WindowController.h
    src/platform/WindowController.cpp
    src/platform/TrayController.h
    src/platform/TrayController.cpp
    src/platform/StartupManager.h
    src/platform/StartupManager.cpp
    src/app/AppController.h
    src/app/AppController.cpp
    src/app/PluginManager.h
    src/app/PluginManager.cpp
)

foreach(qf Main.qml Theme.qml HaloText.qml ScheduleField.qml TaskRow.qml FilterTab.qml TaskEditor.qml CalendarPopup.qml SettingsDialog.qml TodayView.qml CalendarView.qml DailyRoutineDialog.qml DailyTaskDialog.qml)
    set_source_files_properties(qml/${qf} PROPERTIES QT_RESOURCE_ALIAS ${qf})
endforeach()
set_source_files_properties(qml/Theme.qml PROPERTIES QT_QML_SINGLETON_TYPE TRUE)

qt_add_qml_module(appMYTODOList
    URI MYTODOList
    VERSION 1.0
    QML_FILES
        qml/Main.qml
        qml/Theme.qml
        qml/HaloText.qml
        qml/TaskRow.qml
        qml/FilterTab.qml
        qml/TaskEditor.qml
        qml/ScheduleField.qml
        qml/CalendarPopup.qml
        qml/SettingsDialog.qml
        qml/TodayView.qml
        qml/CalendarView.qml
        qml/DailyRoutineDialog.qml
        qml/DailyTaskDialog.qml
    )

# 内置字体：桌面模式（Apple 风）使用 Noto Sans SC 可变字体，随 exe 资源一起分发，保证跨机器排版一致。
# OFL 许可文本一并放入资源；分发包的 licenses/ 下也会带一份。
qt_add_resources(appMYTODOList "appfonts"
    PREFIX "/"
    FILES
        assets/fonts/NotoSansSC-VF.ttf
        assets/fonts/OFL.txt
)

target_include_directories(appMYTODOList PRIVATE src)

set_target_properties(appMYTODOList PROPERTIES
    MACOSX_BUNDLE_BUNDLE_VERSION ${PROJECT_VERSION}
    MACOSX_BUNDLE_SHORT_VERSION_STRING ${PROJECT_VERSION_MAJOR}.${PROJECT_VERSION_MINOR}
    MACOSX_BUNDLE TRUE
    WIN32_EXECUTABLE TRUE
)

target_link_libraries(appMYTODOList PRIVATE
    Qt6::Core Qt6::Gui Qt6::Quick Qt6::QuickControls2 Qt6::Sql Qt6::Widgets
)
if(WIN32)
    target_link_libraries(appMYTODOList PRIVATE dwmapi)
endif()

# 运行时的数据、设置和日志都写在项目目录里（编译期传入字符串宏）
target_compile_definitions(appMYTODOList PRIVATE
    MYTODO_PROJECT_DIR="${CMAKE_CURRENT_SOURCE_DIR}"
    MYTODO_APP_VERSION="${PROJECT_VERSION}"
)

install(TARGETS appMYTODOList
    BUNDLE DESTINATION .
    LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
)
