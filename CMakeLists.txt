cmake_minimum_required(VERSION 3.20)
project(Megacraft3D VERSION 0.1.0 LANGUAGES C)
include(FetchContent)
include(CTest)
set(BENNO111_BUILD_EXAMPLE OFF CACHE BOOL "Disable framework demo" FORCE)
set(BENNO111_SHARED_ENGINE OFF CACHE BOOL "Link engine statically for portable desktop builds" FORCE)
set(MEGACRAFT_ENGINE_SOURCE_DIR "" CACHE PATH "Optional checkout of the public Benno111 engine")
if(MEGACRAFT_ENGINE_SOURCE_DIR)
    add_subdirectory("${MEGACRAFT_ENGINE_SOURCE_DIR}" "${CMAKE_BINARY_DIR}/benno111-engine")
else()
    FetchContent_Declare(benno111_engine
        GIT_REPOSITORY https://github.com/Benno111-Internal-Projects/Benno111Engene.git
        GIT_TAG 8262a5d8d842dcefacc792dd81e1ff8b5bdfcecd)
    FetchContent_MakeAvailable(benno111_engine)
endif()
set(game_sources src/main.c src/wide_coord.c src/world.c src/meshes.c src/blocks.c src/player_stats.c src/teleport.c)
if(ANDROID)
    add_library(megacraft SHARED ${game_sources} src/mobile.c)
    set_target_properties(megacraft PROPERTIES OUTPUT_NAME megacraft)
    target_compile_definitions(megacraft PRIVATE MEGACRAFT_MOBILE MEGACRAFT_ANDROID)
    target_link_options(megacraft PRIVATE "LINKER:-u,ANativeActivity_onCreate")
elseif(CMAKE_SYSTEM_NAME STREQUAL "iOS")
    add_executable(megacraft MACOSX_BUNDLE ${game_sources} src/mobile.c)
    target_compile_definitions(megacraft PRIVATE MEGACRAFT_MOBILE MEGACRAFT_IOS)
    target_link_libraries(megacraft PRIVATE SDL2::SDL2main SDL2::SDL2)
    target_link_options(megacraft PRIVATE "LINKER:-ObjC")
    set_target_properties(megacraft PROPERTIES
        MACOSX_BUNDLE_GUI_IDENTIFIER "com.benno111.megacraft3d"
        MACOSX_BUNDLE_BUNDLE_NAME "Megacraft 3D"
        MACOSX_BUNDLE_SHORT_VERSION_STRING "${PROJECT_VERSION}"
        MACOSX_BUNDLE_BUNDLE_VERSION "1"
        MACOSX_BUNDLE_INFO_PLIST "${CMAKE_CURRENT_SOURCE_DIR}/ios/Info.plist"
        XCODE_ATTRIBUTE_TARGETED_DEVICE_FAMILY "1,2"
        XCODE_ATTRIBUTE_PRODUCT_BUNDLE_IDENTIFIER "com.benno111.megacraft3d")
else()
    add_executable(megacraft ${game_sources})
endif()
target_compile_features(megacraft PRIVATE c_std_11)
target_link_libraries(megacraft PRIVATE render-framework)
if(UNIX)
    target_link_libraries(megacraft PRIVATE m)
endif()
if(CMAKE_SYSTEM_NAME STREQUAL "iOS")
    # Put data in the flat iPhoneOS application bundle itself (not an
    # intermediate Xcode product directory).
    add_custom_command(TARGET megacraft POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E make_directory "$<TARGET_BUNDLE_DIR:megacraft>/assets"
        COMMAND ${CMAKE_COMMAND} -E copy_if_different "${CMAKE_CURRENT_SOURCE_DIR}/assets/blocks.png" "$<TARGET_BUNDLE_DIR:megacraft>/assets/blocks.png"
        VERBATIM)
elseif(NOT ANDROID)
    add_custom_command(TARGET megacraft POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E make_directory "$<TARGET_FILE_DIR:megacraft>/assets"
    COMMAND ${CMAKE_COMMAND} -E copy_if_different "${CMAKE_CURRENT_SOURCE_DIR}/assets/blocks.png" "$<TARGET_FILE_DIR:megacraft>/assets/blocks.png"
    VERBATIM)
endif()
if(BUILD_TESTING AND NOT CMAKE_CROSSCOMPILING)
    add_executable(megacraft-world-test tests/world_test.c src/world.c src/wide_coord.c)
    target_include_directories(megacraft-world-test PRIVATE src)
    target_link_libraries(megacraft-world-test PRIVATE render-framework)
    if(UNIX)
        target_link_libraries(megacraft-world-test PRIVATE m)
    endif()
    add_test(NAME voxel-world COMMAND megacraft-world-test)
    add_executable(megacraft-nav-test tests/nav_test.c)
    target_link_libraries(megacraft-nav-test PRIVATE render-framework)
    add_test(NAME engine-navigation COMMAND megacraft-nav-test)
    add_executable(megacraft-player-stats-test tests/player_stats_test.c src/player_stats.c src/wide_coord.c)
    target_include_directories(megacraft-player-stats-test PRIVATE src)
    target_compile_features(megacraft-player-stats-test PRIVATE c_std_11)
    target_link_libraries(megacraft-player-stats-test PRIVATE render-framework)
    if(UNIX)
        target_link_libraries(megacraft-player-stats-test PRIVATE m)
    endif()
    add_test(NAME player-stats COMMAND megacraft-player-stats-test)
endif()
