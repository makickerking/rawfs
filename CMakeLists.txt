cmake_minimum_required(VERSION 3.15)
# cmake_policy(SET CMP0179 NEW)

project(rawfs VERSION 0.1 LANGUAGES C CXX)

#list(APPEND CMAKE_PREFIX "/opt/local")
list(APPEND CMAKE_MODULE_PATH "${CMAKE_SOURCE_DIR}/cmake")

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)


find_package(PkgConfig REQUIRED)

pkg_check_modules(EXIV2 REQUIRED IMPORTED_TARGET exiv2)
pkg_check_modules(EXIF REQUIRED IMPORTED_TARGET libexif)

if(APPLE)
pkg_check_modules(FUSE REQUIRED IMPORTED_TARGET fuse-t)
else()
pkg_check_modules(FUSE REQUIRED IMPORTED_TARGET fuse)
endif()
pkg_check_modules(LIBRAW REQUIRED IMPORTED_TARGET libraw)
pkg_check_modules(MAGICKWAND REQUIRED IMPORTED_TARGET MagickWand)

add_library(exiv2wrapper STATIC)

target_link_libraries(exiv2wrapper
  PUBLIC PkgConfig::EXIV2
)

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

target_include_directories(rawfs PRIVATE
  ${CMAKE_CURRENT_SOURCE_DIR}/include 
  ${MAGICWAND_INCLUDE_DIRS}
)
target_compile_options(rawfs PRIVATE -D_FILE_OFFSET_BITS=64 -fsanitize=address -g -O1 ${MAGICKWAND_CFLAGS_OTHER})
target_link_options(rawfs PRIVATE -fsanitize=address)

set_property(TARGET rawfs PROPERTY LINKER_LANGUAGE CXX)

target_link_libraries(rawfs PRIVATE
  exiv2wrapper
  PkgConfig::EXIV2
  PkgConfig::EXIF
  PkgConfig::LIBRAW
  PkgConfig::MAGICKWAND
  PkgConfig::FUSE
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

target_link_libraries(rawextract PRIVATE
  exiv2wrapper
  PkgConfig::EXIV2
  PkgConfig::EXIF
  PkgConfig::LIBRAW
  PkgConfig::LIBRAW
  PkgConfig::MAGICKWAND
)
