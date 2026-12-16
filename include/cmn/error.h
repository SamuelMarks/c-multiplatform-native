#ifndef CMN_ERROR_H
#define CMN_ERROR_H

/* clang-format off */
#if defined(_MSC_VER) && _MSC_VER >= 1700
#include <sal.h>
#endif
#include "cfc/error.h"
/* clang-format on */

#ifdef __cplusplus
extern "C" {
#endif /* __cplusplus */

/**
 * @file error.h
 * @brief Error codes, compiler warning annotations, and cfc_error_e translation
 * for cmn.
 */

/**
 * @defgroup cmn_error Error Handling
 * @brief Error Handling module.
 * @{
 */

/**
 * @brief Compiler attribute to warn if a function's return value is discarded.
 */
#if defined(__DOXYGEN__)
#define CMN_NO_DISCARD
#elif defined(__clang__) || defined(__GNUC__)
#define CMN_NO_DISCARD __attribute__((warn_unused_result))
#elif defined(_MSC_VER) && _MSC_VER >= 1700
#define CMN_NO_DISCARD _Check_return_
#else
#define CMN_NO_DISCARD
#endif

/**
 * @brief Compiler attribute for printf-style format string checking.
 * @param fmt_idx 1-based index of the format string parameter.
 * @param arg_idx 1-based index of the first variadic argument.
 */
#if defined(__DOXYGEN__)
#define CMN_PRINTF_ATTR(fmt_idx, arg_idx)
#elif defined(__clang__) || defined(__GNUC__)
#if defined(__MINGW_PRINTF_FORMAT)
#define CMN_PRINTF_ATTR(fmt_idx, arg_idx)                                      \
  __attribute__((__format__(__MINGW_PRINTF_FORMAT, fmt_idx, arg_idx)))
#elif (defined(__MINGW32__) || defined(__MINGW64__)) &&                        \
    (defined(_UCRT) ||                                                         \
     (defined(__USE_MINGW_ANSI_STDIO) && __USE_MINGW_ANSI_STDIO))
#define CMN_PRINTF_ATTR(fmt_idx, arg_idx)                                      \
  __attribute__((__format__(__gnu_printf__, fmt_idx, arg_idx)))
#else
#define CMN_PRINTF_ATTR(fmt_idx, arg_idx)                                      \
  __attribute__((__format__(__printf__, fmt_idx, arg_idx)))
#endif
#else
#define CMN_PRINTF_ATTR(fmt_idx, arg_idx)
#endif

/**
 * @brief Error codes returned and percolated by all cmn functions.
 */
typedef enum cmn_error_e {
  /** @brief Operation succeeded. */
  CMN_SUCCESS = 0,
  /** @brief Out of memory. */
  CMN_ERR_NOMEM = 1,
  /** @brief Invalid argument. */
  CMN_ERR_INVAL = 2,
  /** @brief Requested resource was not found. */
  CMN_ERR_NOT_FOUND = 3,
  /** @brief I/O or system operation failed. */
  CMN_ERR_IO = 4,
  /** @brief Database driver, SQL, or transaction failure. */
  CMN_ERR_DB = 5,
  /** @brief Network transport, connection, or timeout failure. */
  CMN_ERR_NETWORK = 6,
  /** @brief Remote server returned an unexpected HTTP error status code. */
  CMN_ERR_HTTP_STATUS = 7,
  /** @brief Authentication or authorization failure (e.g., HTTP 401/403). */
  CMN_ERR_AUTH = 8,
  /** @brief Optimistic concurrency or remote sync conflict (e.g., HTTP
   * 409/412). */
  CMN_ERR_CONFLICT = 9,
  /** @brief Form or entity schema validation constraint failed. */
  CMN_ERR_VALIDATION = 10,
  /** @brief Malformed URI, JSON, catalog, or format syntax error. */
  CMN_ERR_PARSE = 11,
  /** @brief Arithmetic overflow or destination buffer capacity exceeded. */
  CMN_ERR_OVERFLOW = 12,
  /** @brief Navigation or savepoint stack is empty. */
  CMN_ERR_EMPTY_STACK = 13,
  /** @brief Cyclic dependency detected in reactive signal DAG. */
  CMN_ERR_CYCLE = 14,
  /** @brief Navigation blocked by a route activation/deactivation guard. */
  CMN_ERR_GUARD_BLOCKED = 15,
  /** @brief Maximum route guard redirect hop limit exceeded. */
  CMN_ERR_REDIRECT_LOOP = 16,
  /** @brief Asynchronous or cooperative operation was cancelled. */
  CMN_ERR_CANCELLED = 17,
  /** @brief Thread synchronization or UI dispatcher marshaling failure. */
  CMN_ERR_SYNC = 18,
  /** @brief Cryptographic encryption, decryption, or MAC verification failure.
   */
  CMN_ERR_CRYPTO = 19,
  /** @brief Requested operation or backend is unsupported in this
   * configuration. */
  CMN_ERR_UNSUPPORTED = 20
} cmn_error_e;

/**
 * @brief Directly maps a `cfc_error_e` enumerator to `cmn_error_e` for inline
 * percolation.
 * @param cfc_err Status code returned by `c-frontend-core`.
 * @return Corresponding `cmn_error_e` enumerator.
 */
CMN_NO_DISCARD cmn_error_e cmn_error_map_cfc(cfc_error_e cfc_err);

/**
 * @brief Directly maps a `cmn_error_e` enumerator to `cfc_error_e` for adapter
 * callbacks.
 * @param cmn_err Status code from `cmn`.
 * @return Corresponding `cfc_error_e` enumerator.
 */
CMN_NO_DISCARD cfc_error_e cmn_error_map_to_cfc(cmn_error_e cmn_err);

/**
 * @brief Combines a primary operation error and a cleanup error, returning the
 * primary error if non-success or the cleanup error otherwise.
 * @param primary_err Primary operation status code.
 * @param cleanup_err Teardown/cleanup status code.
 * @return First non-success error code, or `CMN_SUCCESS` if both succeeded.
 */
CMN_NO_DISCARD cmn_error_e cmn_error_combine(cmn_error_e primary_err,
                                             cmn_error_e cleanup_err);

/**
 * @brief Translates a `cfc_error_e` status code deterministically into
 * `cmn_error_e`.
 * @param cfc_err Status code returned by `c-frontend-core`.
 * @param out_err Non-NULL pointer receiving the mapped `cmn_error_e`.
 * @return CMN_SUCCESS on successful translation, or CMN_ERR_INVAL if `out_err`
 * is NULL.
 */
CMN_NO_DISCARD cmn_error_e cmn_error_from_cfc(cfc_error_e cfc_err,
                                              cmn_error_e *out_err);

/**
 * @brief Translates a `cmn_error_e` status code deterministically into
 * `cfc_error_e`.
 * @param cmn_err Status code from `cmn`.
 * @param out_cfc_err Non-NULL pointer receiving the mapped `cfc_error_e`.
 * @return CMN_SUCCESS on successful translation, or CMN_ERR_INVAL if
 * `out_cfc_err` is NULL.
 */
CMN_NO_DISCARD cmn_error_e cmn_error_to_cfc(cmn_error_e cmn_err,
                                            cfc_error_e *out_cfc_err);

/**
 * @brief Gets a string representation of an error code.
 * @param error The error code.
 * @param out_str Pointer to store the resulting static string.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
CMN_NO_DISCARD cmn_error_e cmn_error_string(cmn_error_e error,
                                            const char **out_str);

/** @} */

#ifdef __cplusplus
}
#endif /* __cplusplus */

#endif /* CMN_ERROR_H */
