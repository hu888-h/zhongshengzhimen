cmake_minimum_required(VERSION 3.24)

project(zhongshengzhimen
    VERSION 0.9.0
    DESCRIPTION "《众生之门》—— 罗小黑战记同人 2D 动作冒险游戏"
    LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
    set(CMAKE_BUILD_TYPE Release CACHE STRING "Build type" FORCE)
endif()

set(CMAKE_RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin")

# ---------------- raylib 5.5（源码内置，静态链接） ----------------
set(BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
set(BUILD_GAMES OFF CACHE BOOL "" FORCE)
set(BUILD_SHARED_LIBS OFF CACHE BOOL "" FORCE)
add_subdirectory(third_party/raylib EXCLUDE_FROM_ALL)

# ---------------- 游戏核心静态库（可执行文件与单元测试共用） ----------------
add_library(zsm_game STATIC
    src/app/Game.cpp
    src/app/SceneStack.cpp
    src/core/Assets.cpp
    src/core/Fonts.cpp
    src/core/Input.cpp
    src/core/Paths.cpp
    src/core/Settings.cpp
    src/core/Utf8.cpp
    src/combat/Combat.cpp
    src/combat/Effects.cpp
    src/entity/Animator.cpp
    src/entity/Companion.cpp
    src/entity/Enemy.cpp
    src/entity/Entity.cpp
    src/entity/Player.cpp
    src/world/CameraController.cpp
    src/world/Collision.cpp
    src/world/TileMap.cpp
    src/world/Tileset.cpp
    src/scene/DeathScene.cpp
    src/scene/DialogueScene.cpp
    src/scene/EndingScene.cpp
    src/scene/LoadScene.cpp
    src/scene/PauseScene.cpp
    src/scene/SceneTexts.cpp
    src/scene/SettingsScene.cpp
    src/scene/ShopScene.cpp
    src/scene/TitleScene.cpp
    src/scene/WorldScene.cpp
    src/scene/WorldSceneHud.cpp
    src/scene/WorldSceneM5.cpp
    src/scene/WorldSceneM5Draw.cpp
    src/system/Inventory.cpp
    src/system/Progression.cpp
    src/system/Quest.cpp
    src/system/SaveSystem.cpp
    src/system/Story.cpp
)

target_include_directories(zsm_game PUBLIC src)
target_include_directories(zsm_game SYSTEM PUBLIC third_party)
target_link_libraries(zsm_game PUBLIC raylib)

# ---------------- M8：Release 构建优化（LTO + 段回收 + strip） ----------------
option(ZSM_ENABLE_LTO "Release 构建启用链接时优化 (LTO)" ON)
if(ZSM_ENABLE_LTO AND CMAKE_BUILD_TYPE STREQUAL "Release" AND NOT MSVC)
    include(CheckIPOSupported)
    check_ipo_supported(RESULT ZSM_IPO_OK OUTPUT ZSM_IPO_ERR LANGUAGES C CXX)
    if(ZSM_IPO_OK)
        message(STATUS "ZSM: LTO enabled for Release")
        set(ZSM_IPO_ON TRUE)
    else()
        message(STATUS "ZSM: LTO unavailable (${ZSM_IPO_ERR})")
    endif()
else()
    set(ZSM_IPO_ON FALSE)
endif()
if(ZSM_IPO_ON)
    set_property(TARGET zsm_game PROPERTY INTERPROCEDURAL_OPTIMIZATION_RELEASE TRUE)
endif()

if(MINGW)
    target_compile_options(zsm_game PRIVATE -Wall -Wextra -Wpedantic
        $<$<CONFIG:Release>:-ffunction-sections -fdata-sections>)
endif()

# ---------------- 游戏可执行文件 ----------------
add_executable(zhongshengzhimen src/main.cpp)
target_link_libraries(zhongshengzhimen PRIVATE zsm_game)
if(ZSM_IPO_ON)
    set_property(TARGET zhongshengzhimen PROPERTY INTERPROCEDURAL_OPTIMIZATION_RELEASE TRUE)
endif()
if(MINGW)
    target_compile_options(zhongshengzhimen PRIVATE -Wall -Wextra -Wpedantic)
    # M7-4：静态链接 MinGW 运行时，发布包不依赖 libstdc++ / libgcc DLL
    # M8：Release 启用 --gc-sections 丢弃未引用段，-s 在链接时 strip 符号/调试信息
    target_link_options(zhongshengzhimen PRIVATE -static -static-libgcc -static-libstdc++
        $<$<CONFIG:Release>:-Wl,--gc-sections -s>)
endif()

# 构建后复制资源到 exe 同级目录，保证 build/bin 自包含
add_custom_command(TARGET zhongshengzhimen POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_directory
        "${CMAKE_SOURCE_DIR}/assets"
        "$<TARGET_FILE_DIR:zhongshengzhimen>/assets"
    COMMENT "Copying assets to output directory"
)

# ---------------- 单元测试（M7-1，CTest） ----------------
include(CTest)
if(BUILD_TESTING)
    add_executable(zsm_tests tests/test_main.cpp)
    target_link_libraries(zsm_tests PRIVATE zsm_game)
    if(MINGW)
        target_compile_options(zsm_tests PRIVATE -Wall -Wextra -Wpedantic)
    endif()
    add_test(NAME zsm_tests COMMAND $<TARGET_FILE:zsm_tests>)
endif()