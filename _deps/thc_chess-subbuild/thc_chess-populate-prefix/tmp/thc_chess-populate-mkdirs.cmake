# Distributed under the OSI-approved BSD 3-Clause License.  See accompanying
# file LICENSE.rst or https://cmake.org/licensing for details.

cmake_minimum_required(VERSION ${CMAKE_VERSION}) # this file comes with cmake

# If CMAKE_DISABLE_SOURCE_CHANGES is set to true and the source directory is an
# existing directory in our source tree, calling file(MAKE_DIRECTORY) on it
# would cause a fatal error, even though it would be a no-op.
if(NOT EXISTS "C:/Users/Oliver/Downloads/jules_session_6384482071948845549/_deps/thc_chess-src")
  file(MAKE_DIRECTORY "C:/Users/Oliver/Downloads/jules_session_6384482071948845549/_deps/thc_chess-src")
endif()
file(MAKE_DIRECTORY
  "C:/Users/Oliver/Downloads/jules_session_6384482071948845549/_deps/thc_chess-build"
  "C:/Users/Oliver/Downloads/jules_session_6384482071948845549/_deps/thc_chess-subbuild/thc_chess-populate-prefix"
  "C:/Users/Oliver/Downloads/jules_session_6384482071948845549/_deps/thc_chess-subbuild/thc_chess-populate-prefix/tmp"
  "C:/Users/Oliver/Downloads/jules_session_6384482071948845549/_deps/thc_chess-subbuild/thc_chess-populate-prefix/src/thc_chess-populate-stamp"
  "C:/Users/Oliver/Downloads/jules_session_6384482071948845549/_deps/thc_chess-subbuild/thc_chess-populate-prefix/src"
  "C:/Users/Oliver/Downloads/jules_session_6384482071948845549/_deps/thc_chess-subbuild/thc_chess-populate-prefix/src/thc_chess-populate-stamp"
)

set(configSubDirs Debug)
foreach(subDir IN LISTS configSubDirs)
    file(MAKE_DIRECTORY "C:/Users/Oliver/Downloads/jules_session_6384482071948845549/_deps/thc_chess-subbuild/thc_chess-populate-prefix/src/thc_chess-populate-stamp/${subDir}")
endforeach()
if(cfgdir)
  file(MAKE_DIRECTORY "C:/Users/Oliver/Downloads/jules_session_6384482071948845549/_deps/thc_chess-subbuild/thc_chess-populate-prefix/src/thc_chess-populate-stamp${cfgdir}") # cfgdir has leading slash
endif()
