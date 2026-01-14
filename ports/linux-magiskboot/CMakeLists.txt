cmake_minimum_required(VERSION 3.22)
project(magiskboot_linux LANGUAGES C CXX)

# GCC rejects binding references to packed struct members used in Magisk's bootimg.hpp,
# causing hard build failures. Clang is compatible (typically warns only).
if(CMAKE_CXX_COMPILER_ID STREQUAL "GNU")
  message(FATAL_ERROR
    "This port currently requires Clang. "
    "Reconfigure with: CC=clang CXX=clang++ cmake -S ports/linux-magiskboot -B build/linux-magiskboot -G Ninja"
  )
endif()

# ----- Cargo target selection -----
# Upstream Magisk is Android-first and may set a default Cargo target
# (e.g., aarch64-linux-android) in .cargo/config*. We override it here
# so the port reliably builds a native Ubuntu binary.
set(MAGISKBOOT_CARGO_TARGET "x86_64-unknown-linux-gnu"
    CACHE STRING "Rust target triple used to build magiskboot for this port")

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Repo root (ports/linux-magiskboot is at <root>/ports/linux-magiskboot)
set(MAGISK_ROOT "${CMAKE_CURRENT_LIST_DIR}/../..")
set(NATIVE_SRC   "${MAGISK_ROOT}/native/src")

# Our Linux compatibility headers (android/log.h, flags.h)
set(PORT_INC "${CMAKE_CURRENT_LIST_DIR}/include")

# ---- Tooling ----
find_program(CARGO cargo REQUIRED)
find_package(Threads REQUIRED)

# Cargo build output directory (kept inside the CMake build dir)
set(CARGO_TARGET_DIR "${CMAKE_BINARY_DIR}/cargo-target")
get_filename_component(CARGO_TARGET_DIR_ABS "${CARGO_TARGET_DIR}" ABSOLUTE)
set(CARGO_TARGET_DIR "${CARGO_TARGET_DIR_ABS}")
set(ENV{CARGO_TARGET_DIR} "${CARGO_TARGET_DIR}")

# ---- Cargo build (magiskboot is a staticlib; generates *-rs.cpp/*.hpp files) ----
set(BASE_RS_CPP "${NATIVE_SRC}/base/base-rs.cpp")
set(BASE_RS_HPP "${NATIVE_SRC}/base/base-rs.hpp")
set(BOOT_RS_CPP "${NATIVE_SRC}/boot/boot-rs.cpp")
set(BOOT_RS_HPP "${NATIVE_SRC}/boot/boot-rs.hpp")

set(MAGISKBOOT_LIB   "${CARGO_TARGET_DIR}/${MAGISKBOOT_CARGO_TARGET}/release/libmagiskboot.a")
set(CARGO_STAMP_FILE "${CMAKE_BINARY_DIR}/cargo_magiskboot.stamp")

add_custom_command(
  OUTPUT "${CARGO_STAMP_FILE}"
  BYPRODUCTS
    "${BASE_RS_CPP}" "${BASE_RS_HPP}"
    "${BOOT_RS_CPP}" "${BOOT_RS_HPP}"
    "${MAGISKBOOT_LIB}"
  COMMAND ${CMAKE_COMMAND} -E env CARGO_TARGET_DIR=${CARGO_TARGET_DIR}
           ${CARGO} +nightly build --release --target ${MAGISKBOOT_CARGO_TARGET} -p magiskboot
  COMMAND ${CMAKE_COMMAND} -E touch "${CARGO_STAMP_FILE}"
  WORKING_DIRECTORY "${NATIVE_SRC}"
  VERBATIM
)

add_custom_target(cargo_magiskboot ALL DEPENDS "${CARGO_STAMP_FILE}")

# Represent Cargo-built static lib as an imported CMake target so the linker
# always receives a fully-qualified path and correct build ordering.
add_library(magiskboot_rs STATIC IMPORTED GLOBAL)
set_target_properties(magiskboot_rs PROPERTIES IMPORTED_LOCATION "${MAGISKBOOT_LIB}")
add_dependencies(magiskboot_rs cargo_magiskboot)

# cxx runtime (provided by submodule native/src/external/cxx-rs)
set(CXX_RUNTIME_CPP "${NATIVE_SRC}/external/cxx-rs/src/cxx.cc")

add_executable(magiskboot
  "${NATIVE_SRC}/base/base.cpp"
  "${BASE_RS_CPP}"
  "${NATIVE_SRC}/boot/bootimg.cpp"
  "${BOOT_RS_CPP}"
  "${CXX_RUNTIME_CPP}"
)

target_compile_options(magiskboot PRIVATE
  "-include" "${PORT_INC}/magisk_linux_prelude.hpp"
)

add_dependencies(magiskboot cargo_magiskboot)
add_dependencies(magiskboot_rs cargo_magiskboot)

# Include order matters: PORT_INC must come first to satisfy <android/log.h> and <flags.h>
target_include_directories(magiskboot PRIVATE
  "${PORT_INC}"
  "${NATIVE_SRC}/base/include"
  "${NATIVE_SRC}/boot"
  "${NATIVE_SRC}/external/cxx-rs/include"
)

target_link_libraries(magiskboot PRIVATE
  magiskboot_rs
  Threads::Threads
  dl
)

install(TARGETS magiskboot RUNTIME DESTINATION bin)
