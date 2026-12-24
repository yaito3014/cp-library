cmake_minimum_required(VERSION 3.25)

project(yk-cp-library LANGUAGES CXX)

add_library(cp-library INTERFACE)
add_library(yk::cp-library ALIAS cp-library)

target_compile_features(cp-library INTERFACE cxx_std_23)

file(GLOB_RECURSE YK_CP_LIBRARY_HEADERS CONFIGURE_DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/include/*.hpp)

target_sources(cp-library INTERFACE FILE_SET yk_cp_library_headers TYPE HEADERS BASE_DIRS ${CMAKE_CURRENT_SOURCE_DIR}/include FILES ${YK_CP_LIBRARY_HEADERS})

include(cmake/CPM.cmake)

CPMAddPackage("gh:yaito3014/cats#main")

target_link_libraries(cp-library INTERFACE yk_cats::yk_cats)

option(YK_CP_LIBRARY_BUILD_TESTING "build tests" ${PROJECT_IS_TOP_LEVEL})

if(YK_CP_LIBRARY_BUILD_TESTING)
  enable_testing()
  add_subdirectory(test)
endif()
