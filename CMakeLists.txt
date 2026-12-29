cmake_minimum_required(VERSION 3.16)

# Build macOS apps as universal (Intel x86_64 + Apple Silicon arm64) unless the caller chose architectures.
# Must be set before project(). iOS builds are left alone.
# (The iOS toolchain is only read at project(), so detect iOS from its path or sysroot here.)
if(CMAKE_HOST_APPLE AND NOT CMAKE_OSX_ARCHITECTURES
   AND NOT CMAKE_SYSTEM_NAME STREQUAL "iOS"
   AND NOT CMAKE_TOOLCHAIN_FILE MATCHES "/ios/"
   AND NOT CMAKE_OSX_SYSROOT MATCHES "iphone")
    set(CMAKE_OSX_ARCHITECTURES "x86_64;arm64" CACHE STRING "Build architectures for macOS")
endif()

project(Game_tut VERSION 0.2 LANGUAGES CXX)

set(CMAKE_INCLUDE_CURRENT_DIR ON)

set(CMAKE_AUTOUIC ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Warnings on by default; the tree compiles clean with these.
if(CMAKE_CXX_COMPILER_ID MATCHES "Clang|GNU")
    add_compile_options(-Wall -Wextra)
endif()

find_package(QT NAMES Qt6 Qt5 COMPONENTS Widgets Multimedia REQUIRED)
find_package(Qt${QT_VERSION_MAJOR} COMPONENTS Widgets Multimedia REQUIRED)
find_package(Qt6 REQUIRED COMPONENTS Sql)
find_package(Qt${QT_VERSION_MAJOR} QUIET COMPONENTS OpenGLWidgets)

set(PROJECT_SOURCES
        main.cpp
        mainwindow.cpp
        mainwindow.h
        mainwindow.ui
        constants.h
        diagnostics.h
        diagnostics.cpp
        audiomanager.h
        audiomanager.cpp
        highscorestore.h
        highscorestore.cpp
        game.h
        game.cpp
        player.h
        player.cpp
        playerbullet.h
        playerbullet.cpp
        missile.h
        missile.cpp
        enemybullet.h
        enemybullet.cpp
        enemy.h
        enemy.cpp
        powerup.h
        powerup.cpp
        explosion.h
        explosion.cpp
        fx.h
        fx.cpp
        meteor.h
        meteor.cpp
        scrollingbackground.h
        scrollingbackground.cpp
        hud.h
        hud.cpp
        introWindow.h
        introWindow.cpp
        pauseoverlay.h
        pauseoverlay.cpp
        gameoveroverlay.h
        gameoveroverlay.cpp
        touchcontrols.h
        touchcontrols.cpp
        haptics.h
)

# Haptics: real feedback generators on iOS (Objective-C++), no-op stub elsewhere.
if(IOS)
    enable_language(OBJCXX)
    list(APPEND PROJECT_SOURCES haptics_ios.mm)
else()
    list(APPEND PROJECT_SOURCES haptics_stub.cpp)
endif()

qt_add_resources(RESOURCES_DIR resources.qrc)

if(${QT_VERSION_MAJOR} GREATER_EQUAL 6)
    qt_add_executable(Game_tut
        MANUAL_FINALIZATION
        ${RESOURCES_DIR}
        ${PROJECT_SOURCES}
    )
else()
    if(ANDROID)
        add_library(Game_tut SHARED
            ${PROJECT_SOURCES}
        )
    else()
        add_executable(Game_tut
            ${PROJECT_SOURCES}
        )
    endif()
endif()

target_link_libraries(Game_tut PRIVATE
    Qt${QT_VERSION_MAJOR}::Widgets
    Qt${QT_VERSION_MAJOR}::Multimedia
    Qt6::Sql
)
if(TARGET Qt${QT_VERSION_MAJOR}::OpenGLWidgets)
    target_link_libraries(Game_tut PRIVATE Qt${QT_VERSION_MAJOR}::OpenGLWidgets)
    target_compile_definitions(Game_tut PRIVATE STAR_BATTLE_GL_VIEW)
endif()

if(IOS)
    target_link_libraries(Game_tut PRIVATE "-framework UIKit")
endif()

set_target_properties(Game_tut PROPERTIES
    MACOSX_BUNDLE_GUI_IDENTIFIER com.starbattle.game
    MACOSX_BUNDLE_BUNDLE_NAME "Star Battle"
    MACOSX_BUNDLE_BUNDLE_VERSION ${PROJECT_VERSION}
    MACOSX_BUNDLE_SHORT_VERSION_STRING ${PROJECT_VERSION_MAJOR}.${PROJECT_VERSION_MINOR}
    MACOSX_BUNDLE TRUE
    WIN32_EXECUTABLE TRUE
)

if(IOS)
    set(asset_catalog_path "${CMAKE_CURRENT_SOURCE_DIR}/ios/Assets.xcassets")
    target_sources(Game_tut PRIVATE "${asset_catalog_path}")
    # Privacy manifest (no tracking, no data collected; required-reason APIs declared). Lives at the bundle root.
    set(privacy_manifest_path "${CMAKE_CURRENT_SOURCE_DIR}/ios/PrivacyInfo.xcprivacy")
    target_sources(Game_tut PRIVATE "${privacy_manifest_path}")
    set_source_files_properties("${privacy_manifest_path}" PROPERTIES MACOSX_PACKAGE_LOCATION "")
    set_source_files_properties("${asset_catalog_path}"
        PROPERTIES MACOSX_PACKAGE_LOCATION Resources)
    set_target_properties(Game_tut PROPERTIES
        XCODE_ATTRIBUTE_PRODUCT_BUNDLE_IDENTIFIER "com.starbattle.game"
        XCODE_ATTRIBUTE_TARGETED_DEVICE_FAMILY "1"
        XCODE_ATTRIBUTE_CODE_SIGN_STYLE Automatic
        XCODE_ATTRIBUTE_CODE_SIGN_IDENTITY "Apple Development"
        XCODE_ATTRIBUTE_DEVELOPMENT_TEAM "QU2995P2YP"
        XCODE_ATTRIBUTE_INFOPLIST_KEY_CFBundleDisplayName "Star Battle"
        XCODE_ATTRIBUTE_INFOPLIST_KEY_UIRequiresFullScreen YES
        XCODE_ATTRIBUTE_ASSETCATALOG_COMPILER_APPICON_NAME AppIcon
    )
    # Qt's FFmpeg multimedia plugin is not shipped with iOS FFmpeg libs.
    # Use Apple's AVFoundation backend for music and SFX.
    qt_import_plugins(Game_tut
        INCLUDE_BY_TYPE multimedia Qt::QDarwinMediaPlugin
    )
endif()

if(QT_VERSION_MAJOR EQUAL 6)
    qt_finalize_executable(Game_tut)
endif()

# Tests: cmake -DBUILD_TESTING=ON ... && ctest --output-on-failure   (desktop only)
option(BUILD_TESTING "Build the unit tests" OFF)
include(CTest)
if(BUILD_TESTING AND NOT IOS)
    find_package(Qt6 REQUIRED COMPONENTS Test)
    add_executable(tst_core
        tests/tst_core.cpp
        highscorestore.cpp
        haptics_stub.cpp
    )
    target_include_directories(tst_core PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})
    target_link_libraries(tst_core PRIVATE Qt6::Test Qt6::Widgets Qt6::Sql)
    set_target_properties(tst_core PROPERTIES AUTOMOC ON MACOSX_BUNDLE OFF)
    add_test(NAME core COMMAND tst_core)
endif()
