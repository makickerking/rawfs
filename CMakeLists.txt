cmake_minimum_required(VERSION 3.15)
cmake_policy(SET CMP0179 NEW)

project(rawfs VERSION 0.1 LANGUAGES C CXX)

#list(APPEND CMAKE_PREFIX "/opt/local")
list(APPEND CMAKE_MODULE_PATH "${CMAKE_SOURCE_DIR}/cmake")

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)


find_package(LibExiv2 REQUIRED)
find_package(LibFuseT REQUIRED)
find_package(LibRaw REQUIRED)
find_package(LibMagickWand REQUIRED)

add_library(exiv2wrapper STATIC)

target_sources(exiv2wrapper
  PRIVATE
    src/exiv2/exiv2_wrapper.cpp

  PUBLIC
    FILE_SET HEADERS
    BASE_DIRS
      include
    FILES
      include/exiv2/exiv2_wrapper.h
)

target_compile_definitions(exiv2wrapper PUBLIC USE_C_API)
target_link_libraries(exiv2wrapper PUBLIC LibExiv2::LibExiv2)

#add_compile_options(-D_FILE_OFFSET_BITS=64)

add_executable(rawfs 
  src/rawfs.c
  src/opts.c
  src/log/rxi_log.c
  src/rawdata.c
  src/path.c
  src/imgdata.c
  src/hashmap.c
  src/cache/lru_cache.c
)

target_include_directories(rawfs PUBLIC
  ${CMAKE_CURRENT_SOURCE_DIR}/include 
)
target_compile_options(rawfs PRIVATE -D_FILE_OFFSET_BITS=64 -fsanitize=address -g -O1)
target_link_options(rawfs PRIVATE -fsanitize=address)

target_link_libraries(rawfs 
  PUBLIC exiv2wrapper
  LibExiv2::LibExiv2
  LibRaw::LibRaw
  MagickWand::MagickWand
  LibFuseT::LibFuseT  
)

add_executable(rawextract
  src/rawextract.c
  src/rawdata.c
  src/imgdata.c
  src/log/rxi_log.c
  src/path.c
  src/hashmap.c
  src/cache/lru_cache.c
)

target_link_libraries(rawextract
   PUBLIC exiv2wrapper
  LibExiv2::LibExiv2
  LibRaw::LibRaw
  MagickWand::MagickWand
) 