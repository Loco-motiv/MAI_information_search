cmake_minimum_required(VERSION 3.16)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED True)

file(GLOB_RECURSE SOURCES src/*.cpp)

project(lab)
set(CMAKE_CXX_FLAGS "-O2")

find_package(yaml-cpp REQUIRED)
find_package(mongocxx REQUIRED)
find_package(bsoncxx REQUIRED)
find_path(LIBSTEMMER_INCLUDE_DIR NAMES libstemmer.h)
find_package(utf8proc REQUIRED)
find_package(cpp-httplib REQUIRED)

find_library(LIBSTEMMER_LIBRARY NAMES stemmer libstemmer)

add_library(libstemmer::libstemmer UNKNOWN IMPORTED)
set_target_properties(libstemmer::libstemmer PROPERTIES
    INTERFACE_INCLUDE_DIRECTORIES "${LIBSTEMMER_INCLUDE_DIR}"
    IMPORTED_LOCATION "${LIBSTEMMER_LIBRARY}"
)

add_executable(${PROJECT_NAME} ${SOURCES})
target_include_directories(${PROJECT_NAME} PUBLIC include)
target_link_libraries(${PROJECT_NAME}
    PRIVATE
    cpp-httplib::cpp-httplib
    libstemmer::libstemmer
    utf8proc::utf8proc
    yaml-cpp::yaml-cpp
    mongo::mongocxx_shared
    mongo::bsoncxx_shared
)
