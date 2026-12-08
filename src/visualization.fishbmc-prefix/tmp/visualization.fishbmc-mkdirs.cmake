# Distributed under the OSI-approved BSD 3-Clause License.  See accompanying
# file Copyright.txt or https://cmake.org/licensing for details.

cmake_minimum_required(VERSION ${CMAKE_VERSION}) # this file comes with cmake

# If CMAKE_DISABLE_SOURCE_CHANGES is set to true and the source directory is an
# existing directory in our source tree, calling file(MAKE_DIRECTORY) on it
# would cause a fatal error, even though it would be a no-op.
if(NOT EXISTS "D:/kodiDev/visualization.projectm/src/build/visualization.fishbmc")
  file(MAKE_DIRECTORY "D:/kodiDev/visualization.projectm/src/build/visualization.fishbmc")
endif()
file(MAKE_DIRECTORY
  "D:/kodiDev/visualization.projectm/src/visualization.fishbmc-prefix/src/visualization.fishbmc-build"
  "D:/kodiDev/kodi/cmake/addons/output/addons"
  "D:/kodiDev/visualization.projectm/src/visualization.fishbmc-prefix/tmp"
  "D:/kodiDev/visualization.projectm/src/visualization.fishbmc-prefix/src/visualization.fishbmc-stamp"
  "D:/kodiDev/visualization.projectm/src/visualization.fishbmc-prefix/src"
  "D:/kodiDev/visualization.projectm/src/visualization.fishbmc-prefix/src/visualization.fishbmc-stamp"
)

set(configSubDirs Debug;Release;MinSizeRel;RelWithDebInfo)
foreach(subDir IN LISTS configSubDirs)
    file(MAKE_DIRECTORY "D:/kodiDev/visualization.projectm/src/visualization.fishbmc-prefix/src/visualization.fishbmc-stamp/${subDir}")
endforeach()
if(cfgdir)
  file(MAKE_DIRECTORY "D:/kodiDev/visualization.projectm/src/visualization.fishbmc-prefix/src/visualization.fishbmc-stamp${cfgdir}") # cfgdir has leading slash
endif()
