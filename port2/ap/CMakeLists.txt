# tombi_ap: the Archipelago client and Solo Randomizer (C++) as a library the game loads on demand
# (runtime/fuzzy_ap.c), with APCpp (LGPL-2.1) as its own shared library beside it.
cmake_minimum_required(VERSION 3.24)
project(tombi_ap CXX C)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(MBEDTLS_FATAL_WARNINGS OFF CACHE BOOL "" FORCE)
# APCpp exports every symbol: keep its static runtime (libgcc_eh, winpthreads) out of that
set(CMAKE_SHARED_LINKER_FLAGS "${CMAKE_SHARED_LINKER_FLAGS} -Wl,--exclude-libs,ALL")
add_subdirectory(${APCPP_DIR} apcpp)
add_library(tombi_ap SHARED src/tombi_ap.cpp src/tomba_archipelago_client.cpp src/tomba_archipelago_game.cpp
            src/tomba_offline_rando.cpp src/tombi_tracker.cpp)
set_target_properties(tombi_ap PROPERTIES CXX_VISIBILITY_PRESET hidden BUILD_WITH_INSTALL_RPATH ON INSTALL_RPATH "$ORIGIN")
if(WIN32)
  set_target_properties(tombi_ap PROPERTIES PREFIX "")
else()   # libtombi_ap.so finds libAPCpp.so beside it; the C++ runtime goes inside (no 32-bit libstdc++ on most desktops)
  target_link_options(tombi_ap PRIVATE -static-libstdc++ -static-libgcc)
  target_link_options(APCpp PRIVATE -static-libstdc++ -static-libgcc)
endif()
target_include_directories(tombi_ap PRIVATE src ${APCPP_DIR})
target_link_libraries(tombi_ap PRIVATE APCpp)
if(MINGW)
  target_link_options(tombi_ap PRIVATE -static -static-libstdc++ -static-libgcc)
endif()
