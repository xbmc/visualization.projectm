# Distributed under the OSI-approved BSD 3-Clause License.  See accompanying
# file Copyright.txt or https://cmake.org/licensing for details.

cmake_minimum_required(VERSION ${CMAKE_VERSION}) # this file comes with cmake

# If CMAKE_DISABLE_SOURCE_CHANGES is set to true and the source directory is an
# existing directory in our source tree, calling file(MAKE_DIRECTORY) on it
# would cause a fatal error, even though it would be a no-op.
if(NOT EXISTS "D:/kodiDev/visualization.projectm/src/build/visualization.spectrum")
  file(MAKE_DIRECTORY "D:/kodiDev/visualization.projectm/src/build/visualization.spectrum")
endif()
file(MAKE_DIRECTORY
  "D:/kodiDev/visualization.projectm/src/visualization.spectrum-prefix/src/visualization.spectrum-build"
  "D:/kodiDev/kodi/cmake/addons/output/addons"
  "D:/kodiDev/visualization.projectm/src/visualization.spectrum-prefix/tmp"
  "D:/kodiDev/visualization.projectm/src/visualization.spectrum-prefix/src/visualization.spectrum-stamp"
  "D:/kodiDev/visualization.projectm/src/visualization.spectrum-prefix/src"
  "D:/kodiDev/visualization.projectm/src/visualization.spectrum-prefix/src/visualization.spectrum-stamp"
)

set(configSubDirs Debug;Release;MinSizeRel;RelWithDebInfo)
foreach(subDir IN LISTS configSubDirs)
    file(MAKE_DIRECTORY "D:/kodiDev/visualization.projectm/src/visualization.spectrum-prefix/src/visualization.spectrum-stamp/${subDir}")
endforeach()
if(cfgdir)
  file(MAKE_DIRECTORY "D:/kodiDev/visualization.projectm/src/visualization.spectrum-prefix/src/visualization.spectrum-stamp${cfgdir}") # cfgdir has leading slash
endif()
