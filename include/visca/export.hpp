/// \file export.hpp
/// \brief Cross-platform DLL export/import macro.
#pragma once

/// \def VISCALIB_API
/// Expands to the correct symbol-visibility attribute for the current
/// platform and build configuration:
///  - On Windows, `__declspec(dllexport)` when building viscalib itself
///    (`VISCALIB_EXPORTS`, set automatically by CMake on the `viscalib`
///    target) and `__declspec(dllimport)` when consuming it.
///  - On Linux/macOS, `__attribute__((visibility("default")))`.
///  - On any platform, expands to nothing when `VISCALIB_STATIC` is
///    defined (set automatically by CMake when `BUILD_SHARED_LIBS=OFF`).
#if defined(_WIN32) || defined(_WIN64)
    #if defined(VISCALIB_STATIC)
        #define VISCALIB_API
    #else
        #if defined(VISCALIB_EXPORTS)
            #define VISCALIB_API __declspec(dllexport)
        #else
            #define VISCALIB_API __declspec(dllimport)
        #endif
    #endif
#else
    #if defined(VISCALIB_STATIC)
        #define VISCALIB_API
    #else
        #define VISCALIB_API __attribute__((visibility("default")))
    #endif
#endif
