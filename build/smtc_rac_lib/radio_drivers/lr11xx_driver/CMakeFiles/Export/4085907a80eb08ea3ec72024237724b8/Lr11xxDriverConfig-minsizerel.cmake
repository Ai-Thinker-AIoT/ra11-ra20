#----------------------------------------------------------------
# Generated CMake target import file for configuration "MinSizeRel".
#----------------------------------------------------------------

# Commands may need to know the format version.
set(CMAKE_IMPORT_FILE_VERSION 1)

# Import target "lr11xx_driver::lr11xx_driver" for configuration "MinSizeRel"
set_property(TARGET lr11xx_driver::lr11xx_driver APPEND PROPERTY IMPORTED_CONFIGURATIONS MINSIZEREL)
set_target_properties(lr11xx_driver::lr11xx_driver PROPERTIES
  IMPORTED_LINK_INTERFACE_LANGUAGES_MINSIZEREL "C"
  IMPORTED_LOCATION_MINSIZEREL "${_IMPORT_PREFIX}/lib/liblr11xx_driver.a"
  )

list(APPEND _cmake_import_check_targets lr11xx_driver::lr11xx_driver )
list(APPEND _cmake_import_check_files_for_lr11xx_driver::lr11xx_driver "${_IMPORT_PREFIX}/lib/liblr11xx_driver.a" )

# Commands beyond this point should not need to know the version.
set(CMAKE_IMPORT_FILE_VERSION)
