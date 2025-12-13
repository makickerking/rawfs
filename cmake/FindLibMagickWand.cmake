find_package(PkgConfig REQUIRED)
pkg_check_modules(PC_MAGICWAND QUIET MagickWand)

find_path(LibMagickWand_INCLUDE_DIRS NAMES MagickWand/MagickWand.h
    HINTS ${PC_MAGICWAND_INCLUDEDIR}
)

find_library(LibMagickWand_LIBRARIES NAMES MagickWand-7.Q16 libMagickWand-7.Q16
    HINTS ${PC_MAGICWAND_LIBRARY_DIRS}
)

include(FindPackageHandleStandardArgs)

find_package_handle_standard_args(LibMagickWand
    FOUND_VAR LibMagickWand_FOUND
    REQUIRED_VARS  LibMagickWand_LIBRARIES LibMagickWand_INCLUDE_DIRS
)

if(LibMagickWand_FOUND AND NOT TARGET MagickWand::MagickWand)
    add_library(MagickWand::MagickWand UNKNOWN IMPORTED)
    set_target_properties(MagickWand::MagickWand PROPERTIES
        INTERFACE_COMPILE_OPTIONS       "${PC_MAGICWAND_CFLAGS}"
        INTERFACE_INCLUDE_DIRECTORIES   "${LibMagickWand_INCLUDE_DIRS}"
        IMPORTED_LOCATION               "${LibMagickWand_LIBRARIES}"
    )
endif()

MARK_AS_ADVANCED(LibMagickWand_LIBRARIES LibMagickWand_INCLUDE_DIRS)

include(FeatureSummary)