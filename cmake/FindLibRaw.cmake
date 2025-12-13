find_package(PkgConfig REQUIRED)
pkg_check_modules(PC_RAW QUIET libraw)

find_path(LibRaw_INCLUDE_DIRS NAMES libraw/libraw.h
    HINTS ${PC_RAW_INCLUDEDIR}
)

find_library(LibRaw_LIBRARIES NAMES raw libraw
    HINTS ${PC_RAW_LIBRARY_DIRS}
)

include(FindPackageHandleStandardArgs)

find_package_handle_standard_args(LibRaw
    FOUND_VAR LibRaw_FOUND
    REQUIRED_VARS  LibRaw_LIBRARIES LibRaw_INCLUDE_DIRS
)

MARK_AS_ADVANCED(LibRaw_LIBRARIES LibRaw_INCLUDE_DIRS)

if(LibRaw_FOUND AND NOT TARGET LibFuse::LibFuse)
    add_library(LibRaw::LibRaw UNKNOWN IMPORTED)
    set_target_properties(LibRaw::LibRaw PROPERTIES
        INTERFACE_INCLUDE_DIRECTORIES "${LibRaw_INCLUDE_DIRS}"
        IMPORTED_LOCATION      "${LibRaw_LIBRARIES}"
        INTERFACE_COMPILE_OPTIONS     "${PC_RAW_CFLAGS_OTHER}"
    )
endif()

include(FeatureSummary)