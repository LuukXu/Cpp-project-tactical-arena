cmake_minimum_required(VERSION 3.16)

project(TacticalArena LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)

find_package(Qt6 REQUIRED COMPONENTS Widgets)

add_executable(TacticalArena
    src/main.cpp
    src/ArenaEntity.cpp
    src/Fighter.cpp
    src/Duelist.cpp
    src/Sentinel.cpp
    src/Sniper.cpp
    src/BattleLog.cpp
    src/GameEngine.cpp
    src/ArenaCanvas.cpp
    src/MainWindow.cpp
    include/ArenaEntity.h
    include/Fighter.h
    include/Duelist.h
    include/Sentinel.h
    include/Sniper.h
    include/BattleLog.h
    include/GameEngine.h
    include/ArenaCanvas.h
    include/MainWindow.h
)

target_include_directories(TacticalArena PRIVATE include)
target_link_libraries(TacticalArena PRIVATE Qt6::Widgets)
set_target_properties(TacticalArena PROPERTIES WIN32_EXECUTABLE TRUE)

# Voegt automatisch aanwezige custom sprites uit assets/ toe aan de .exe
set(GAME_ASSET_FILES)
foreach(asset_file
    assets/duelist.png
    assets/sentinel.png
    assets/sniper.png
    assets/crate.png
    assets/arena_bg.png
)
    if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/${asset_file}")
        list(APPEND GAME_ASSET_FILES "${asset_file}")
    endif()
endforeach()

if(GAME_ASSET_FILES)
    qt_add_resources(TacticalArena "game_assets"
        PREFIX "/"
        FILES ${GAME_ASSET_FILES}
    )
endif()