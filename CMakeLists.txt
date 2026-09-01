cmake_minimum_required(VERSION 3.16)

project(Game_tut VERSION 0.2 LANGUAGES CXX)

set(CMAKE_INCLUDE_CURRENT_DIR ON)

set(CMAKE_AUTOUIC ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(QT NAMES Qt6 Qt5 COMPONENTS Widgets Multimedia REQUIRED)
find_package(Qt${QT_VERSION_MAJOR} COMPONENTS Widgets Multimedia REQUIRED)
find_package(Qt6 REQUIRED COMPONENTS Sql)

set(PROJECT_SOURCES
        main.cpp
        mainwindow.cpp
        mainwindow.h
        mainwindow.ui
        constants.h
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
        enemybullet.h
        enemybullet.cpp
        enemy.h
        enemy.cpp
        powerup.h
        powerup.cpp
        explosion.h
        explosion.cpp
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
)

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

set_target_properties(Game_tut PROPERTIES
    MACOSX_BUNDLE_GUI_IDENTIFIER my.example.com
    MACOSX_BUNDLE_BUNDLE_VERSION ${PROJECT_VERSION}
    MACOSX_BUNDLE_SHORT_VERSION_STRING ${PROJECT_VERSION_MAJOR}.${PROJECT_VERSION_MINOR}
    MACOSX_BUNDLE TRUE
    WIN32_EXECUTABLE TRUE
)

if(QT_VERSION_MAJOR EQUAL 6)
    qt_finalize_executable(Game_tut)
endif()
