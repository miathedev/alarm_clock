# Cross-compile toolchain for the Raspberry Pi 3B (aarch64, trixie).
# Used by the "rpi" configure preset in CMakePresets.json.
#
# Requirements on the build host:
#   sudo apt install gcc-aarch64-linux-gnu g++-aarch64-linux-gnu ninja-build
#   ./scripts/fetch-sysroot.sh          # pulls headers/libs/Qt6-cmake from the Pi
#   qt6-base-dev qt6-declarative-dev    # HOST Qt6 - provides moc/rcc/qmlcachegen
#                                       # (auto-detected below as QT_HOST_PATH)
# If no host Qt6 is found, the target Qt6 tools would be executed at build
# time, on an amd64 host that needs qemu-user-static + binfmt instead:
#   sudo apt install qemu-user-static && sudo systemctl restart systemd-binfmt

# Sysroot check FIRST (before CMAKE_SYSTEM_NAME): otherwise cmake prints a
# confusing secondary "unable to find a build program" error after the real one.
# Sysroot fetched from the Pi (see scripts/fetch-sysroot.sh). Override with
# -DRPI_SYSROOT=/path or the RPI_SYSROOT env var.
if(DEFINED ENV{RPI_SYSROOT})
    set(RPI_SYSROOT "$ENV{RPI_SYSROOT}")
elseif(NOT DEFINED RPI_SYSROOT)
    set(RPI_SYSROOT "${CMAKE_CURRENT_LIST_DIR}/../sysroot")
endif()

if(NOT EXISTS "${RPI_SYSROOT}/usr/include")
    message(FATAL_ERROR
        "Sysroot not found at '${RPI_SYSROOT}'.\n"
        "Run ./scripts/fetch-sysroot.sh first (after scripts/pi-setup-dev.sh on the Pi), "
        "or point RPI_SYSROOT at an existing arm64 sysroot.")
endif()

set(CMAKE_SYSTEM_NAME Linux)
set(CMAKE_SYSTEM_PROCESSOR aarch64)

set(CMAKE_C_COMPILER aarch64-linux-gnu-gcc)
set(CMAKE_CXX_COMPILER aarch64-linux-gnu-g++)

set(CMAKE_SYSROOT "${RPI_SYSROOT}")
set(CMAKE_FIND_ROOT_PATH "${CMAKE_SYSROOT}")
set(CMAKE_FIND_ROOT_PATH_MODE_PROGRAM NEVER)
set(CMAKE_FIND_ROOT_PATH_MODE_LIBRARY ONLY)
set(CMAKE_FIND_ROOT_PATH_MODE_INCLUDE ONLY)
set(CMAKE_FIND_ROOT_PATH_MODE_PACKAGE ONLY)

# Host Qt6 installation, used for the *build tools* (moc, rcc, qmlcachegen,
# qmlformat) which must run on the build host, not on the target.
if(NOT DEFINED QT_HOST_PATH AND NOT DEFINED ENV{QT_HOST_PATH})
    find_program(QMAKE6_EXECUTABLE NAMES qmake6 qmake)
    if(QMAKE6_EXECUTABLE)
        execute_process(
            COMMAND "${QMAKE6_EXECUTABLE}" -query QT_INSTALL_PREFIX
            OUTPUT_VARIABLE QT_HOST_PATH_CANDIDATE
            OUTPUT_STRIP_TRAILING_WHITESPACE)
        execute_process(
            COMMAND "${QMAKE6_EXECUTABLE}" -query QT_INSTALL_LIBS
            OUTPUT_VARIABLE QT_HOST_LIBS
            OUTPUT_STRIP_TRAILING_WHITESPACE)
        # amd64 Debian: lib/x86_64-linux-gnu/cmake/Qt6, arm64 host: lib/aarch64-linux-gnu/cmake/Qt6
        if(EXISTS "${QT_HOST_PATH_CANDIDATE}/lib/cmake/Qt6"
           OR EXISTS "${QT_HOST_PATH_CANDIDATE}/lib/x86_64-linux-gnu/cmake/Qt6"
           OR EXISTS "${QT_HOST_LIBS}/cmake/Qt6")
            set(QT_HOST_PATH "${QT_HOST_PATH_CANDIDATE}" CACHE PATH "Host Qt6 prefix (build tools)")
        endif()
    endif()
endif()

if(NOT DEFINED QT_HOST_PATH AND NOT DEFINED ENV{QT_HOST_PATH})
    message(WARNING
        "No host Qt6 detected (qmake6). The build will try to run the target's "
        "Qt tools (moc/qmlcachegen) - on amd64 that requires qemu-user-static + binfmt, "
        "or install qt6-base-dev/qt6-declarative-dev on the host, or set -DQT_HOST_PATH=...")
endif()
