# Distributed under the OSI-approved BSD 3-Clause License.  See accompanying
# file Copyright.txt or https://cmake.org/licensing for details.

cmake_minimum_required(VERSION ${CMAKE_VERSION}) # this file comes with cmake

# If CMAKE_DISABLE_SOURCE_CHANGES is set to true and the source directory is an
# existing directory in our source tree, calling file(MAKE_DIRECTORY) on it
# would cause a fatal error, even though it would be a no-op.
if(NOT EXISTS "D:/kodiDev/visualization.projectm/src/build/visualization.goom")
  file(MAKE_DIRECTORY "D:/kodiDev/visualization.projectm/src/build/visualization.goom")
endif()
file(MAKE_DIRECTORY
  "D:/kodiDev/visualization.projectm/src/visualization.goom-prefix/src/visualization.goom-build"
  "D:/kodiDev/kodi/cmake/addons/output/addons"
  "D:/kodiDev/visualization.projectm/src/visualization.goom-prefix/tmp"
  "D:/kodiDev/visualization.projectm/src/visualization.goom-prefix/src/visualization.goom-stamp"
  "D:/kodiDev/visualization.projectm/src/visualization.goom-prefix/src"
  "D:/kodiDev/visualization.projectm/src/visualization.goom-prefix/src/visualization.goom-stamp"
)

set(configSubDirs Debug;Release;MinSizeRel;RelWithDebInfo)
foreach(subDir IN LISTS configSubDirs)
    file(MAKE_DIRECTORY "D:/kodiDev/visualization.projectm/src/visualization.goom-prefix/src/visualization.goom-stamp/${subDir}")
endforeach()
if(cfgdir)
  file(MAKE_DIRECTORY "D:/kodiDev/visualization.projectm/src/visualization.goom-prefix/src/visualization.goom-stamp${cfgdir}") # cfgdir has leading slash
endif()
