/* clang-format off */
#include <stdarg.h>
#include <stdio.h>
#if !defined(_MSC_VER) || (_MSC_VER < 1400)
#include "c89stringutils_string_extras.h"
#endif
#include "cfc/string_safe.h"
#include "cmn/string_safe.h"
/* clang-format on */

/**
 * @file string_safe.c
 * @brief Implementation of safe string wrappers delegating directly to
 * `cfc/string_safe.h`.
 */

#ifdef CMN_TESTING
/**
 * @brief Flag to mock vsnprintf failure.
 */
static int g_cmn_mock_vsnprintf_fail = 0;

/**
 * @brief Sets mock failure state for vsnprintf in cmn_sprintf_s.
 * @param fail Whether to fail (1) or not (0).
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_mock_vsnprintf_set(int fail) {
  g_cmn_mock_vsnprintf_fail = fail;
  return CMN_SUCCESS;
}
#endif

/**
 * @brief Translates `cfc_string_safe` overflow codes to `CMN_ERR_IO` for
 * `cmn` backwards compatibility.
 * @param cfc_rc Status code returned by a `cfc_*_s` primitive.
 * @return Mapped `cmn_error_e` status code.
 */
static CMN_NO_DISCARD cmn_error_e cmn_string_map_cfc(cfc_error_e cfc_rc) {
  if (cfc_rc == CFC_ERR_OVERFLOW) {
    return CMN_ERR_IO;
  }
  return cmn_error_map_cfc(cfc_rc);
}

/**
 * @brief Safely copies a string to a destination buffer.
 * @param dest Destination buffer.
 * @param dest_size Size of the destination buffer in bytes.
 * @param src Source string.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_strcpy_s(char *dest, size_t dest_size, const char *src) {
  return cmn_string_map_cfc(cfc_strcpy_s(dest, dest_size, src));
}

/**
 * @brief Safely copies at most `max_chars` characters of `src` to `dest`.
 * @param dest Destination buffer.
 * @param dest_size Size of the destination buffer in bytes.
 * @param src Source string.
 * @param max_chars Maximum non-NUL characters to copy.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_strncpy_s(char *dest, size_t dest_size, const char *src,
                          size_t max_chars) {
  return cmn_string_map_cfc(cfc_strncpy_s(dest, dest_size, src, max_chars));
}

/**
 * @brief Safely appends `src` onto the NUL-terminated string in `dest`.
 * @param dest Destination buffer containing an existing NUL-terminated string.
 * @param dest_size Total capacity of `dest` in bytes.
 * @param src Source string to append.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_strcat_s(char *dest, size_t dest_size, const char *src) {
  return cmn_string_map_cfc(cfc_strcat_s(dest, dest_size, src));
}

/**
 * @brief Duplicates a NUL-terminated string using the active default allocator.
 * @param src Non-NULL NUL-terminated source string.
 * @param out_str Non-NULL output pointer receiving the newly allocated copy.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_strdup(const char *src, char **out_str) {
  return cmn_error_map_cfc(cfc_strdup(NULL, src, out_str));
}

#ifdef cmn_sprintf_s
#undef cmn_sprintf_s
#endif

/**
 * @brief Safely formats and writes data to a string buffer.
 * @param dest Destination buffer.
 * @param dest_size Size of the destination buffer in bytes.
 * @param format Format string.
 * @param ... Additional arguments for formatting.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_sprintf_s(char *dest, size_t dest_size, const char *format,
                          ...) {
  int written;
  va_list args;

  if (dest == NULL || format == NULL || dest_size == 0) {
    return CMN_ERR_INVAL;
  }

  va_start(args, format);
#if defined(_MSC_VER) && (_MSC_VER >= 1400)
  written = _vsnprintf_s(dest, dest_size, _TRUNCATE, format, args);
#else
  written = c89stringutils_vsnprintf(dest, dest_size, format, args);
#endif
  va_end(args);

#ifdef CMN_TESTING
  if (g_cmn_mock_vsnprintf_fail != 0) {
    written = -1;
  }
#endif

  if (written < 0 || (size_t)written >= dest_size) {
    dest[0] = '\0';
    return CMN_ERR_IO;
  }

  return CMN_SUCCESS;
}
