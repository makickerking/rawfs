find_package(PkgConfig REQUIRED)
pkg_check_modules(PC_FUSE QUIET fuse-t)

find_path(LibFuseT_INCLUDE_DIRS NAMES fuse/fuse_commpat.h fuse/fuse.h
    HINTS ${PC_FUSE_INCLUDEDIR}
)

find_library(LibFuseT_LIBRARIES NAMES fuse-t libfuse-t
    HINTS ${PC_FUSE_LIBRARY_DIRS}
)

include(FindPackageHandleStandardArgs)

find_package_handle_standard_args(LibFuseT
    FOUND_VAR LibFuseT_FOUND
    REQUIRED_VARS  LibFuseT_LIBRARIES LibFuseT_INCLUDE_DIRS
)

MARK_AS_ADVANCED(LibFuseT_LIBRARIES LibFuseT_INCLUDE_DIRS)

if(LibFuseT_FOUND AND NOT TARGET LibFuseT::LibFuseT)
    add_library(LibFuseT::LibFuseT UNKNOWN IMPORTED)
    set_target_properties(LibFuseT::LibFuseT PROPERTIES
        INTERFACE_INCLUDE_DIRECTORIES "${LibFuseT_INCLUDE_DIRS}"
        IMPORTED_LOCATION      "${LibFuseT_LIBRARIES}"
        INTERFACE_COMPILE_OPTIONS     "${PC_FUSE_CFLAGS_OTHER}"
    )
endif()

include(FeatureSummary)