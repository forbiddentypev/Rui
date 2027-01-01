find_package(Qt6 QUIET COMPONENTS Core Gui Quick QuickControls2)

if(NOT Qt6_FOUND)
    message(WARNING "Qt 6 development packages were not found; WrydenEditor target was not created.")
    return()
endif()

qt_standard_project_setup()

qt_add_executable(WrydenEditor
    Application/Main.cpp
    Bridge/WrydenEditorBridge.cpp
)

WrydenConfigureTarget(WrydenEditor)
target_include_directories(WrydenEditor PRIVATE "${PROJECT_SOURCE_DIR}/Code")
target_link_libraries(WrydenEditor PRIVATE
    Qt6::Core
    Qt6::Gui
    Qt6::Quick
    Qt6::QuickControls2
    WrydenAgent
)

if(ANDROID)
    set_target_properties(WrydenEditor PROPERTIES
        QT_ANDROID_PACKAGE_SOURCE_DIR "${CMAKE_CURRENT_SOURCE_DIR}/Android"
        QT_ANDROID_ABIS "arm64-v8a"
        QT_ANDROID_MIN_SDK_VERSION "28"
        QT_ANDROID_TARGET_SDK_VERSION "35"
        QT_ANDROID_VERSION_NAME "${PROJECT_VERSION}"
        QT_ANDROID_VERSION_CODE "1"
    )
endif()

qt_add_resources(WrydenEditor "WrydenEditorQml"
    PREFIX "/"
    FILES
        Qml/qmldir
        Qml/Theme.qml
        Qml/Main.qml
        Resources/WrydenEmblem.svg
        Resources/WrydenEmblem.png
        Resources/WrydenGlow.svg
        Resources/Menu.svg
        Resources/Close.svg
        Resources/Search.svg
        Resources/Chat.svg
        Resources/Project.svg
        Resources/Memory.svg
        Resources/Tools.svg
        Resources/Skills.svg
        Resources/User.svg
        Resources/Plus.svg
        Resources/Mic.svg
        Resources/Send.svg
        Resources/Stop.svg
)
