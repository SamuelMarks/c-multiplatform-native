#ifndef CMN_STRING_SAFE_H
#define CMN_STRING_SAFE_H

/* clang-format off */
#include <stdarg.h>
#include <stddef.h>
#include "cmn/error.h"
/* clang-format on */

#ifdef __cplusplus
extern "C" {
#endif /* __cplusplus */

/**
 * @file string_safe.h
 * @brief Safe string manipulation functions delegating to `cfc/string_safe.h`.
 */

/**
 * @defgroup cmn_string_safe Safe String Primitives
 * @brief Safe String Primitives module.
 * @{
 */

/**
 * @def CMN_NUM_FORMAT
 * @brief Format specifier for 64-bit integers.
 */
#if defined(_MSC_VER) ||                                                       \
    (defined(_WIN32) && !defined(_UCRT) &&                                     \
     (!defined(__USE_MINGW_ANSI_STDIO) || !__USE_MINGW_ANSI_STDIO))
#define CMN_NUM_FORMAT "%I64d"
#elif (defined(__LP64__) || defined(_LP64)) && !defined(__APPLE__)
#define CMN_NUM_FORMAT "%ld"
#else
#define CMN_NUM_FORMAT "%lld"
#endif

/**
 * @brief Safely copies a string to a destination buffer.
 * @param dest Destination buffer.
 * @param dest_size Size of the destination buffer in bytes.
 * @param src Source string.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
CMN_NO_DISCARD cmn_error_e cmn_strcpy_s(char *dest, size_t dest_size,
                                        const char *src);

/**
 * @brief Safely copies at most `max_chars` characters of `src` to `dest`.
 * @param dest Destination buffer.
 * @param dest_size Size of the destination buffer in bytes.
 * @param src Source string.
 * @param max_chars Maximum non-NUL characters to copy.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
CMN_NO_DISCARD cmn_error_e cmn_strncpy_s(char *dest, size_t dest_size,
                                         const char *src, size_t max_chars);

/**
 * @brief Safely appends `src` onto the NUL-terminated string in `dest`.
 * @param dest Destination buffer containing an existing NUL-terminated string.
 * @param dest_size Total capacity of `dest` in bytes.
 * @param src Source string to append.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
CMN_NO_DISCARD cmn_error_e cmn_strcat_s(char *dest, size_t dest_size,
                                        const char *src);

/**
 * @brief Duplicates a NUL-terminated string using the active default allocator.
 * @param src Non-NULL NUL-terminated source string.
 * @param out_str Non-NULL output pointer receiving the newly allocated copy.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
CMN_NO_DISCARD cmn_error_e cmn_strdup(const char *src, char **out_str);

/**
 * @brief Safely formats and writes data to a string buffer.
 * @param dest Destination buffer.
 * @param dest_size Size of the destination buffer in bytes.
 * @param format Format string.
 * @param ... Additional arguments for formatting.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
CMN_NO_DISCARD cmn_error_e cmn_sprintf_s(char *dest, size_t dest_size,
                                         const char *format, ...)
    CMN_PRINTF_ATTR(3, 4);

#if !defined(__DOXYGEN__) && defined(__GNUC__)
#define cmn_sprintf_s __extension__ cmn_sprintf_s
#endif

#ifdef CMN_TESTING
/**
 * @brief Sets mock failure state for vsnprintf in cmn_sprintf_s.
 * @param fail Whether to fail (1) or not (0).
 * @return CMN_SUCCESS on success, error code otherwise.
 */
CMN_NO_DISCARD cmn_error_e cmn_mock_vsnprintf_set(int fail);
#endif

/** @} */

#ifdef __cplusplus
}
#endif /* __cplusplus */

#endif /* CMN_STRING_SAFE_H */
