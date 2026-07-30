cmake_minimum_required(VERSION 3.16)

project(viscalib
    VERSION 1.0.0
    DESCRIPTION "Cross-platform C++ library for controlling PTZ cameras via the Sony VISCA protocol over serial and IP (Boost.Asio)"
    HOMEPAGE_URL "https://github.com/YOUR_GITHUB_USER/viscalib"
    LANGUAGES CXX
)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_POSITION_INDEPENDENT_CODE ON)

# ---------------------------------------------------------------------------
# Options
# ---------------------------------------------------------------------------
option(BUILD_SHARED_LIBS        "Build viscalib as a shared library (.dll / .so)" ON)
option(VISCALIB_BUILD_EXAMPLES  "Build example programs" ON)
option(VISCALIB_SET_ENV_VARS    "During 'install', also set VISCALIB_ROOT and update PATH/LD_LIBRARY_PATH" OFF)

# Default to a local, user-writable install prefix unless the user overrides
# it. This avoids needing admin/sudo just to try the library out. Override
# with -DCMAKE_INSTALL_PREFIX=... as usual.
if (CMAKE_INSTALL_PREFIX_INITIALIZED_TO_DEFAULT)
    if (WIN32)
        set(CMAKE_INSTALL_PREFIX "$ENV{LOCALAPPDATA}/viscalib" CACHE PATH "Install prefix" FORCE)
    else()
        set(CMAKE_INSTALL_PREFIX "$ENV{HOME}/.local/viscalib" CACHE PATH "Install prefix" FORCE)
    endif()
endif()

list(APPEND CMAKE_MODULE_PATH "${CMAKE_CURRENT_SOURCE_DIR}/cmake")

# ---------------------------------------------------------------------------
# Dependencies
# ---------------------------------------------------------------------------
find_package(Boost 1.71 REQUIRED COMPONENTS system)
find_package(Threads REQUIRED)

# ---------------------------------------------------------------------------
# Library target
# ---------------------------------------------------------------------------
add_library(viscalib
    src/visca_types.cpp
    src/visca_message.cpp
    src/serial_transport.cpp
    src/ip_transport.cpp
    src/visca_camera.cpp
)
add_library(viscalib::viscalib ALIAS viscalib)

target_compile_features(viscalib PUBLIC cxx_std_17)

target_include_directories(viscalib PUBLIC
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
    $<INSTALL_INTERFACE:include>
)

target_link_libraries(viscalib PUBLIC
    Boost::system
    Boost::boost
    Threads::Threads
)

if (WIN32)
    target_link_libraries(viscalib PUBLIC ws2_32 wsock32)
    target_compile_definitions(viscalib PUBLIC $<$<PLATFORM_ID:Windows>:_WIN32_WINNT=0x0601>)
endif()

target_compile_definitions(viscalib
    PRIVATE VISCALIB_EXPORTS
    PUBLIC  $<$<NOT:$<BOOL:${BUILD_SHARED_LIBS}>>:VISCALIB_STATIC>
    PUBLIC  BOOST_ASIO_NO_DEPRECATED
)

set_target_properties(viscalib PROPERTIES
    VERSION ${PROJECT_VERSION}
    SOVERSION ${PROJECT_VERSION_MAJOR}
    CXX_VISIBILITY_PRESET hidden
    VISIBILITY_INLINES_HIDDEN ON
    OUTPUT_NAME viscalib
)

# ---------------------------------------------------------------------------
# Install: binaries + headers
# ---------------------------------------------------------------------------
include(GNUInstallDirs)
include(CMakePackageConfigHelpers)

install(TARGETS viscalib
    EXPORT viscalibTargets
    LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
    ARCHIVE DESTINATION ${CMAKE_INSTALL_LIBDIR}
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
    INCLUDES DESTINATION ${CMAKE_INSTALL_INCLUDEDIR}
)

install(DIRECTORY include/visca
    DESTINATION ${CMAKE_INSTALL_INCLUDEDIR}
    FILES_MATCHING PATTERN "*.hpp"
)

# ---------------------------------------------------------------------------
# Install: CMake package config (so `find_package(viscalib)` works downstream)
# ---------------------------------------------------------------------------
write_basic_package_version_file(
    "${CMAKE_CURRENT_BINARY_DIR}/viscalibConfigVersion.cmake"
    VERSION ${PROJECT_VERSION}
    COMPATIBILITY SameMajorVersion
)

configure_package_config_file(
    "${CMAKE_CURRENT_SOURCE_DIR}/cmake/viscalibConfig.cmake.in"
    "${CMAKE_CURRENT_BINARY_DIR}/viscalibConfig.cmake"
    INSTALL_DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/viscalib
)

install(EXPORT viscalibTargets
    FILE viscalibTargets.cmake
    NAMESPACE viscalib::
    DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/viscalib
)

install(FILES
    "${CMAKE_CURRENT_BINARY_DIR}/viscalibConfig.cmake"
    "${CMAKE_CURRENT_BINARY_DIR}/viscalibConfigVersion.cmake"
    DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/viscalib
)

# ---------------------------------------------------------------------------
# Examples
# ---------------------------------------------------------------------------
if (VISCALIB_BUILD_EXAMPLES)
    add_subdirectory(examples)
endif()

# ---------------------------------------------------------------------------
# Optional: set persistent environment variables as part of `cmake --install`
#   Windows -> VISCALIB_ROOT + PATH via the registry (current user scope)
#   Linux   -> VISCALIB_ROOT + PATH + LD_LIBRARY_PATH via ~/.viscalib_env.sh
# ---------------------------------------------------------------------------
if (VISCALIB_SET_ENV_VARS)
    if (WIN32)
        install(CODE "
            message(STATUS \"viscalib: setting VISCALIB_ROOT and PATH (current user)\")
            execute_process(
                COMMAND powershell -NoProfile -ExecutionPolicy Bypass -File \"${CMAKE_CURRENT_SOURCE_DIR}/scripts/set_env_windows.ps1\" -InstallPrefix \"${CMAKE_INSTALL_PREFIX}\"
                RESULT_VARIABLE _viscalib_env_result
            )
            if (NOT _viscalib_env_result EQUAL 0)
                message(WARNING \"viscalib: failed to set environment variables automatically. Run scripts/set_env_windows.ps1 manually.\")
            endif()
        ")
    else()
        install(CODE "
            message(STATUS \"viscalib: setting VISCALIB_ROOT and LD_LIBRARY_PATH\")
            execute_process(
                COMMAND bash \"${CMAKE_CURRENT_SOURCE_DIR}/scripts/set_env_linux.sh\" \"${CMAKE_INSTALL_PREFIX}\"
                RESULT_VARIABLE _viscalib_env_result
            )
            if (NOT _viscalib_env_result EQUAL 0)
                message(WARNING \"viscalib: failed to set environment variables automatically. Run scripts/set_env_linux.sh manually.\")
            endif()
        ")
    endif()
endif()

message(STATUS "viscalib ${PROJECT_VERSION}: BUILD_SHARED_LIBS=${BUILD_SHARED_LIBS}, install prefix=${CMAKE_INSTALL_PREFIX}")