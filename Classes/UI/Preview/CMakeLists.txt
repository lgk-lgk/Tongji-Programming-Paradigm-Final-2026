cmake_minimum_required(VERSION 3.15)
project(KitchenRushPreview LANGUAGES C CXX)

set(KITCHEN_CONTRACT_DIR "${CMAKE_CURRENT_SOURCE_DIR}/../../Shared" CACHE PATH
    "Directory containing the team's unmodified GameContract.h")
if(NOT EXISTS "${KITCHEN_CONTRACT_DIR}/GameContract.h")
    message(FATAL_ERROR "Set KITCHEN_CONTRACT_DIR to the directory containing GameContract.h.")
endif()

if(NOT WIN32 OR NOT MSVC OR NOT CMAKE_SIZEOF_VOID_P EQUAL 4)
    message(FATAL_ERROR "Configure the preview for Win32 with MSVC.")
endif()

set(COCOS2DX_ROOT_PATH "" CACHE PATH "Complete Cocos2d-x 3.17.2 release")
if(NOT EXISTS "${COCOS2DX_ROOT_PATH}/cocos/cocos2d.h")
    message(FATAL_ERROR "Set COCOS2DX_ROOT_PATH to the complete Cocos2d-x 3.17.2 release.")
endif()
file(STRINGS "${COCOS2DX_ROOT_PATH}/cocos/cocos2d.h" engine_version
     REGEX "^#define[ \t]+COCOS2D_VERSION[ \t]+0x00031702")
if(NOT engine_version)
    message(FATAL_ERROR "This preview uses Cocos2d-x 3.17.2.")
endif()

list(PREPEND CMAKE_MODULE_PATH "${COCOS2DX_ROOT_PATH}/cmake/Modules")
include(CocosBuildSet)
add_subdirectory("${COCOS2DX_ROOT_PATH}/cocos" "${ENGINE_BINARY_PATH}/cocos/core")

set(preview_sources ../../Levels/LevelCatalog.cpp ../InputController.cpp ../KitchenText.cpp MockGameSession.cpp)
add_executable(KitchenRushPreview WIN32 ${preview_sources} ../KitchenArt.cpp ../KitchenScene.cpp PreviewMain.cpp)
target_include_directories(KitchenRushPreview PRIVATE "${KITCHEN_CONTRACT_DIR}")
target_link_libraries(KitchenRushPreview PRIVATE cocos2d user32)
target_compile_features(KitchenRushPreview PRIVATE cxx_std_17)
target_compile_options(KitchenRushPreview PRIVATE /utf-8)
setup_cocos_app_config(KitchenRushPreview)
set_target_properties(KitchenRushPreview PROPERTIES
    RUNTIME_OUTPUT_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/run/$<CONFIG>"
)
cocos_copy_target_dll(KitchenRushPreview)

enable_testing()
add_executable(KitchenRushPreviewChecks ${preview_sources} PreviewChecks.cpp)
target_include_directories(KitchenRushPreviewChecks PRIVATE "${KITCHEN_CONTRACT_DIR}")
target_compile_features(KitchenRushPreviewChecks PRIVATE cxx_std_17)
target_compile_options(KitchenRushPreviewChecks PRIVATE /utf-8)
add_test(NAME KitchenRushPreviewChecks COMMAND KitchenRushPreviewChecks)
