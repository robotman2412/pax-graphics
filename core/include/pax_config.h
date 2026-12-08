
// SPDX-License-Identifier: MIT

#ifndef PAX_CONFIG_H
#define PAX_CONFIG_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

// These let you ignore certain warnings on PAX headers in warning-heavy projects.
#ifndef PAX_IGNORED_WARNINGS
    #ifdef __clang__
        #define PAX_IGNORED_WARNINGS                                                                                   \
            _Pragma("GCC diagnostic ignored \"-Wfloat-equal\"");                                                       \
            _Pragma("GCC diagnostic ignored \"-Wimplicit-float-conversion\"");                                         \
            _Pragma("GCC diagnostic ignored \"-Wdouble-promotion\"");                                                  \
            _Pragma("GCC diagnostic ignored \"-Wconversion\"");
    #else
        #define PAX_IGNORED_WARNINGS                                                                                   \
            _Pragma("GCC diagnostic ignored \"-Wfloat-equal\"");                                                       \
            _Pragma("GCC diagnostic ignored \"-Wfloat-conversion\"");                                                  \
            _Pragma("GCC diagnostic ignored \"-Wdouble-promotion\"");                                                  \
            _Pragma("GCC diagnostic ignored \"-Wconversion\"");
    #endif
#endif
#ifndef PAX_HEADER_BEGIN
    #define PAX_HEADER_BEGIN _Pragma("GCC diagnostic push") PAX_IGNORED_WARNINGS
#endif
#ifndef PAX_HEADER_END
    #define PAX_HEADER_END _Pragma("GCC diagnostic pop")
#endif

PAX_HEADER_BEGIN

#ifndef PAX_ENDIAN
    #ifndef __has_include
        #define __has_include(...) 0
    #endif
    #if __has_include(<endian.h>)
        #include <endian.h>
        #define PAX_ENDIAN        BYTE_ORDER
        #define PAX_LITTLE_ENDIAN LITTLE_ENDIAN
        #define PAX_BIG_ENDIAN    BIG_ENDIAN
    #elif defined __BYTE_ORDER__ && defined __ORDER_LITTLE_ENDIAN__ && defined __ORDER_BIG_ENDIAN__
        #define PAX_ENDIAN        __BYTE_ORDER__
        #define PAX_LITTLE_ENDIAN __ORDER_LITTLE_ENDIAN__
        #define PAX_BIG_ENDIAN    __ORDER_BIG_ENDIAN__
    #elif defined __BYTE_ORDER && defined __ORDER_LITTLE_ENDIAN && defined __ORDER_BIG_ENDIAN
        #define PAX_ENDIAN        __BYTE_ORDER
        #define PAX_LITTLE_ENDIAN __ORDER_LITTLE_ENDIAN
        #define PAX_BIG_ENDIAN    __ORDER_BIG_ENDIAN
    #else
        #warning                                                                                                       \
            "Cannot determine endiannes; guessing little-endian. Override by defining PAX_ENDIAN, PAX_LITTLE_ENDIAN and PAX_BIG_ENDIAN."
        #define PAX_LITTLE_ENDIAN 1234
        #define PAX_BIG_ENDIAN    4321
        #define PAX_ENDIAN        PAX_LITTLE_ENDIAN
    #endif
#else
    #ifndef PAX_LITTLE_ENDIAN
        #error "Please define PAX_LITTLE_ENDIAN if you've also defined PAX_ENDIAN."
    #endif
    #ifndef PAX_BIG_ENDIAN
        #error "Please define PAX_BIG_ENDIAN if you've also defined PAX_ENDIAN."
    #endif
#endif

#ifdef ESP_PLATFORM
    #include <sdkconfig.h>
    #define CONFIG_PAX_USE_FREERTOS true
#endif

#ifndef CONFIG_PAX_USE_FREERTOS
    // Use FreeRTOS in async renderer instead of pthreads.
    #define CONFIG_PAX_USE_FREERTOS false
#endif

#ifndef CONFIG_PAX_BOUNDS_CHECK
    // Add array index out of bounds checks to all PAX framebuffer access.
    // WARNING: Enabling may significantly degrade performance.
    #define CONFIG_PAX_BOUNDS_CHECK false
#endif

#ifndef CONFIG_PAX_DO_BICUBIC
    // Perform bicubic interpolation in text and images.
    #define CONFIG_PAX_DO_BICUBIC false
#endif

#ifndef CONFIG_PAX_COMPILE_BEZIER
    // Compile in bezier curves support.
    #define CONFIG_PAX_COMPILE_BEZIER true
#endif

#ifndef CONFIG_PAX_USE_EXPENSIVE_BEZIER
    // Use the more expensive, but more accurate algorithm in pax_draw_bezier.
    #define CONFIG_PAX_USE_EXPENSIVE_BEZIER false
#endif

#ifndef CONFIG_PAX_COMPILE_TRIANGULATE
    // Compile in triangulation (filling the outline of a shape).
    #define CONFIG_PAX_COMPILE_TRIANGULATE true
#endif

#ifndef CONFIG_PAX_COMPILE_FONT_INDEX
    // Compile in all fonts and the fonts index.
    #define CONFIG_PAX_COMPILE_FONT_INDEX false
#endif

#ifndef CONFIG_PAX_COMPILE_ESP32P4_PPA_RENDERER
    #ifdef CONFIG_IDF_TARGET_ESP32P4
        // Compile in the ESP32-P4 hybrid renderer.
        #define CONFIG_PAX_COMPILE_ESP32P4_PPA_RENDERER true
    #else
        // Compile in the ESP32-P4 hybrid renderer.
        #define CONFIG_PAX_COMPILE_ESP32P4_PPA_RENDERER false
    #endif
#endif

#ifndef CONFIG_PAX_COMPILE_ASYNC_RENDERER
    #ifdef PAX_COMPILE_ASYNC_RENDERER_NONE
        // Compile in async renderer.
        // Set to 0 to disable, 1 for async single-threaded only, 2 for async single- or multi-threaded.
        #define CONFIG_PAX_COMPILE_ASYNC_RENDERER 0
    #elif defined PAX_COMPILE_ASYNC_RENDERER_SINGLETHREAD
        // Compile in async renderer.
        // Set to 0 to disable, 1 for async single-threaded only, 2 for async single- or multi-threaded.
        #define CONFIG_PAX_COMPILE_ASYNC_RENDERER 1
    #else
        // Compile in async renderer.
        // Set to 0 to disable, 1 for async single-threaded only, 2 for async single- or multi-threaded.
        #define CONFIG_PAX_COMPILE_ASYNC_RENDERER 2
    #endif
#endif

#ifndef CONFIG_PAX_RANGE_SETTER
    // Compile in the range setter for faster opaque drawing.
    #define CONFIG_PAX_RANGE_SETTER true
#endif

#ifndef CONFIG_PAX_RANGE_MERGER
    // Compile in the range merger for faster alpha blending.
    // Creates a function per color format, trading memory for more speed.
    #define CONFIG_PAX_RANGE_MERGER true
#endif

#ifndef CONFIG_PAX_COMPILE_ORIENTATION
    // Compile in buffer orientation settings.
    #define CONFIG_PAX_COMPILE_ORIENTATION true
#endif

#ifndef CONFIG_PAX_QUEUE_SIZE
    // Queue size to use for multi-core rendering.
    #define CONFIG_PAX_QUEUE_SIZE 32
#endif

#ifndef CONFIG_PAX_USE_FIXED_POINT
    // Whether to use fixed-point arithmetic internally.
    #define CONFIG_PAX_USE_FIXED_POINT true
#endif

#if CONFIG_PAX_USE_FIXED_POINT
    #ifndef CONFIG_PAX_USE_LONG_FIXED_POINT
        // Whether to use 64-bit instead of 32-bit fixed-point arithmetic.
        #define CONFIG_PAX_USE_LONG_FIXED_POINT true
    #endif
#endif

#ifndef CONFIG_PAX_TEXT_BUCKET_SIZE
    // How many glyphs can be rendered at once before `pax_join()` is implicitly called.
    // Low numbers may significantly hamper text performance if using asynchronous rendering.
    // Uses 8 or 16 bytes of stack space per glyph for 32-bit and 64-bit systems respectively.
    #define CONFIG_PAX_TEXT_BUCKET_SIZE 32
#endif

PAX_HEADER_END

#endif // PAX_CONFIG_H
