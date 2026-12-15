cmake_minimum_required(VERSION 3.15)
project(CocosEnvironmentTest LANGUAGES C CXX)

if(NOT WIN32 OR NOT MSVC OR NOT CMAKE_SIZEOF_VOID_P EQUAL 4)
    message(FATAL_ERROR "Configure with MSVC targeting Win32 (x86).")
endif()

set(COCOS2DX_ROOT_PATH "" CACHE PATH "Root of the complete Cocos2d-x 3.17.2 distribution")
if(NOT EXISTS "${COCOS2DX_ROOT_PATH}/cmake/Modules/CocosBuildSet.cmake"
   OR NOT EXISTS "${COCOS2DX_ROOT_PATH}/cocos/CMakeLists.txt"
   OR NOT EXISTS "${COCOS2DX_ROOT_PATH}/tests/cpp-tests/CMakeLists.txt")
    message(FATAL_ERROR "Set COCOS2DX_ROOT_PATH to the unpacked Cocos2d-x 3.17.2 distribution.")
endif()

# Follow the Cocos2d-x 3.x CMake template's engine and Windows DLL setup.
list(PREPEND CMAKE_MODULE_PATH "${COCOS2DX_ROOT_PATH}/cmake/Modules")
include(CocosBuildSet)
add_subdirectory("${COCOS2DX_ROOT_PATH}/cocos" "${ENGINE_BINARY_PATH}/cocos/core")

add_executable(CocosEnvironmentTest WIN32
    src/AppDelegate.cpp
    src/AppDelegate.h
    src/Counter.cpp
    src/Counter.h
    src/CounterScene.cpp
    src/CounterScene.h
    src/WinMain.cpp
)
target_link_libraries(CocosEnvironmentTest PRIVATE cocos2d user32)
set_target_properties(CocosEnvironmentTest PROPERTIES
    CXX_STANDARD 17
    CXX_STANDARD_REQUIRED YES
    CXX_EXTENSIONS NO
)

setup_cocos_app_config(CocosEnvironmentTest)
set(runtime_dir "${CMAKE_CURRENT_BINARY_DIR}/run/$<CONFIG>")
set_target_properties(CocosEnvironmentTest PROPERTIES RUNTIME_OUTPUT_DIRECTORY "${runtime_dir}")
cocos_copy_target_dll(CocosEnvironmentTest)

add_custom_target(copy_environment_resources
    COMMAND "${CMAKE_COMMAND}" -E make_directory "${runtime_dir}/Resources"
    COMMAND "${CMAKE_COMMAND}" -E copy_if_different
            "${CMAKE_CURRENT_SOURCE_DIR}/Resources/heading.txt"
            "${runtime_dir}/Resources/heading.txt"
    VERBATIM
)
add_dependencies(CocosEnvironmentTest copy_environment_resources)

# Each contributor maintains their own explicit source manifest.
add_subdirectory(Classes/Core)
set(KITCHEN_LEVEL_SOURCES)
set(KITCHEN_UI_SOURCES)
include("${CMAKE_CURRENT_SOURCE_DIR}/Classes/Levels/levels_sources.cmake" OPTIONAL)
include("${CMAKE_CURRENT_SOURCE_DIR}/Classes/UI/ui_sources.cmake" OPTIONAL)

if(KITCHEN_LEVEL_SOURCES AND KITCHEN_UI_SOURCES)
    if(NOT TARGET KitchenRushCore)
        message(FATAL_ERROR "The KitchenRush target requires the real KitchenRushCore library.")
    endif()
    add_library(KitchenRushView STATIC ${KITCHEN_LEVEL_SOURCES} ${KITCHEN_UI_SOURCES})
    target_include_directories(KitchenRushView PUBLIC
        "${CMAKE_CURRENT_SOURCE_DIR}/Classes"
        "${CMAKE_CURRENT_SOURCE_DIR}/Classes/Shared"
    )
    target_link_libraries(KitchenRushView PUBLIC cocos2d)
    target_compile_features(KitchenRushView PUBLIC cxx_std_17)
    if(MSVC)
        target_compile_options(KitchenRushView PRIVATE /utf-8)
    endif()
    add_executable(KitchenRush WIN32 Classes/UI/KitchenMain.cpp)
    target_link_libraries(KitchenRush PRIVATE KitchenRushCore KitchenRushView user32)
    setup_cocos_app_config(KitchenRush)
    set(game_runtime_dir "${CMAKE_CURRENT_BINARY_DIR}/game/$<CONFIG>")
    set_target_properties(KitchenRush PROPERTIES RUNTIME_OUTPUT_DIRECTORY "${game_runtime_dir}")
    cocos_copy_target_dll(KitchenRush)
    add_custom_target(copy_kitchen_resources
        COMMAND "${CMAKE_COMMAND}" -E copy_directory
                "${CMAKE_CURRENT_SOURCE_DIR}/Resources" "${game_runtime_dir}/Resources"
        VERBATIM
    )
    add_dependencies(KitchenRush copy_kitchen_resources)
endif()

include(CTest)
if(BUILD_TESTING)
    add_subdirectory(Tests)
    option(KITCHEN_ENABLE_GUI_TESTS "Enable windowed acceptance checks for the real game" OFF)
    if(KITCHEN_ENABLE_GUI_TESTS AND TARGET KitchenRush)
        add_executable(KitchenRushGuiAcceptance Tests/GuiAcceptance.cpp)
        target_link_libraries(KitchenRushGuiAcceptance PRIVATE KitchenRushCore KitchenRushView user32)
        target_compile_options(KitchenRushGuiAcceptance PRIVATE /utf-8)
        set_target_properties(KitchenRushGuiAcceptance PROPERTIES RUNTIME_OUTPUT_DIRECTORY "${game_runtime_dir}")
        add_dependencies(KitchenRushGuiAcceptance copy_kitchen_resources)
        cocos_copy_target_dll(KitchenRushGuiAcceptance)
        add_test(NAME kitchen_gui_acceptance COMMAND KitchenRushGuiAcceptance)
        set_tests_properties(kitchen_gui_acceptance PROPERTIES
            WORKING_DIRECTORY "$<TARGET_FILE_DIR:KitchenRushGuiAcceptance>" TIMEOUT 90
        )
    endif()
endif()
