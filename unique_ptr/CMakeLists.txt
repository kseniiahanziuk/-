cmake_minimum_required(VERSION 3.23)

project(UniquePtr LANGUAGES CXX)

add_library(unique_ptr_lib INTERFACE)

target_sources(unique_ptr_lib
    INTERFACE
        FILE_SET HEADERS
        BASE_DIRS include
        FILES include/unique_ptr.hpp
)

target_compile_features(unique_ptr_lib INTERFACE cxx_std_23)

add_executable(unique_ptr_app)

target_sources(unique_ptr_app
    PRIVATE
        src/main.cpp
)

target_link_libraries(unique_ptr_app PRIVATE unique_ptr_lib)

target_compile_features(unique_ptr_app PRIVATE cxx_std_23)
set_target_properties(unique_ptr_app PROPERTIES CXX_EXTENSIONS OFF)
