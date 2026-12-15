# Distributed under the OSI-approved BSD 3-Clause License.  See accompanying
# file LICENSE.rst or https://cmake.org/licensing for details.

cmake_minimum_required(VERSION ${CMAKE_VERSION}) # this file comes with cmake

# If CMAKE_DISABLE_SOURCE_CHANGES is set to true and the source directory is an
# existing directory in our source tree, calling file(MAKE_DIRECTORY) on it
# would cause a fatal error, even though it would be a no-op.
if(NOT EXISTS "/Volumes/Lore - M5/Work/Trinity/projects/ring-1797353655/dd975cd0-8bde-482c-a55b-e6ea85fbc3e6/ring/build22/_deps/catch2-src")
  file(MAKE_DIRECTORY "/Volumes/Lore - M5/Work/Trinity/projects/ring-1797353655/dd975cd0-8bde-482c-a55b-e6ea85fbc3e6/ring/build22/_deps/catch2-src")
endif()
file(MAKE_DIRECTORY
  "/Volumes/Lore - M5/Work/Trinity/projects/ring-1797353655/dd975cd0-8bde-482c-a55b-e6ea85fbc3e6/ring/build22/_deps/catch2-build"
  "/Volumes/Lore - M5/Work/Trinity/projects/ring-1797353655/dd975cd0-8bde-482c-a55b-e6ea85fbc3e6/ring/build22/_deps/catch2-subbuild/catch2-populate-prefix"
  "/Volumes/Lore - M5/Work/Trinity/projects/ring-1797353655/dd975cd0-8bde-482c-a55b-e6ea85fbc3e6/ring/build22/_deps/catch2-subbuild/catch2-populate-prefix/tmp"
  "/Volumes/Lore - M5/Work/Trinity/projects/ring-1797353655/dd975cd0-8bde-482c-a55b-e6ea85fbc3e6/ring/build22/_deps/catch2-subbuild/catch2-populate-prefix/src/catch2-populate-stamp"
  "/Volumes/Lore - M5/Work/Trinity/projects/ring-1797353655/dd975cd0-8bde-482c-a55b-e6ea85fbc3e6/ring/build22/_deps/catch2-subbuild/catch2-populate-prefix/src"
  "/Volumes/Lore - M5/Work/Trinity/projects/ring-1797353655/dd975cd0-8bde-482c-a55b-e6ea85fbc3e6/ring/build22/_deps/catch2-subbuild/catch2-populate-prefix/src/catch2-populate-stamp"
)

set(configSubDirs )
foreach(subDir IN LISTS configSubDirs)
    file(MAKE_DIRECTORY "/Volumes/Lore - M5/Work/Trinity/projects/ring-1797353655/dd975cd0-8bde-482c-a55b-e6ea85fbc3e6/ring/build22/_deps/catch2-subbuild/catch2-populate-prefix/src/catch2-populate-stamp/${subDir}")
endforeach()
if(cfgdir)
  file(MAKE_DIRECTORY "/Volumes/Lore - M5/Work/Trinity/projects/ring-1797353655/dd975cd0-8bde-482c-a55b-e6ea85fbc3e6/ring/build22/_deps/catch2-subbuild/catch2-populate-prefix/src/catch2-populate-stamp${cfgdir}") # cfgdir has leading slash
endif()
