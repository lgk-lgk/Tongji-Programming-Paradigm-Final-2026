cmake_minimum_required(VERSION 3.15)

if(CMAKE_SOURCE_DIR STREQUAL CMAKE_CURRENT_SOURCE_DIR)
    project(KitchenRushTests LANGUAGES CXX)
    enable_testing()
    add_subdirectory("${CMAKE_CURRENT_LIST_DIR}/../Classes/Core" "${CMAKE_CURRENT_BINARY_DIR}/Core")
endif()

add_executable(kitchen_contract_test ContractSmoke.cpp)
target_include_directories(kitchen_contract_test PRIVATE "${CMAKE_CURRENT_LIST_DIR}/../Classes")
target_compile_features(kitchen_contract_test PRIVATE cxx_std_17)
add_test(NAME kitchen_contract COMMAND kitchen_contract_test)
