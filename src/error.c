/* clang-format off */
#include "cmn/error.h"
#include "cmn/app.h"
#include "cmn_internal.h"
#include "cfc/memory.h"
#include <stddef.h>
/* clang-format on */

/**
 * @file error.c
 * @brief Implementation of error handling, cfc_error_e translation, and UI
 * thread dispatcher bridging.
 */

/** @brief Lookup table mapping `cfc_error_e` (`0..20`) to `cmn_error_e`. */
static const cmn_error_e k_cfc_to_cmn_map[] = {CMN_SUCCESS,
                                               CMN_ERR_NOMEM,
                                               CMN_ERR_INVAL,
                                               CMN_ERR_NOT_FOUND,
                                               CMN_ERR_IO,
                                               CMN_ERR_DB,
                                               CMN_ERR_NETWORK,
                                               CMN_ERR_HTTP_STATUS,
                                               CMN_ERR_AUTH,
                                               CMN_ERR_CONFLICT,
                                               CMN_ERR_VALIDATION,
                                               CMN_ERR_PARSE,
                                               CMN_ERR_OVERFLOW,
                                               CMN_ERR_EMPTY_STACK,
                                               CMN_ERR_CYCLE,
                                               CMN_ERR_GUARD_BLOCKED,
                                               CMN_ERR_REDIRECT_LOOP,
                                               CMN_ERR_CANCELLED,
                                               CMN_ERR_SYNC,
                                               CMN_ERR_CRYPTO,
                                               CMN_ERR_UNSUPPORTED};

/** @brief Lookup table mapping `cmn_error_e` (`0..20`) to `cfc_error_e`. */
static const cfc_error_e k_cmn_to_cfc_map[] = {CFC_OK,
                                               CFC_ERR_NOMEM,
                                               CFC_ERR_INVAL,
                                               CFC_ERR_NOT_FOUND,
                                               CFC_ERR_IO,
                                               CFC_ERR_DB,
                                               CFC_ERR_NETWORK,
                                               CFC_ERR_HTTP_STATUS,
                                               CFC_ERR_AUTH,
                                               CFC_ERR_CONFLICT,
                                               CFC_ERR_VALIDATION,
                                               CFC_ERR_PARSE,
                                               CFC_ERR_OVERFLOW,
                                               CFC_ERR_EMPTY_STACK,
                                               CFC_ERR_CYCLE,
                                               CFC_ERR_GUARD_BLOCKED,
                                               CFC_ERR_REDIRECT_LOOP,
                                               CFC_ERR_CANCELLED,
                                               CFC_ERR_SYNC,
                                               CFC_ERR_CRYPTO,
                                               CFC_ERR_UNSUPPORTED};

/**
 * @brief Directly maps a `cfc_error_e` enumerator to `cmn_error_e` for inline
 * percolation.
 * @param cfc_err Status code returned by `c-frontend-core`.
 * @return Corresponding `cmn_error_e` enumerator.
 */
cmn_error_e cmn_error_map_cfc(cfc_error_e cfc_err) {
  int idx = (int)cfc_err;
  if (idx < 0 ||
      (size_t)idx >= (sizeof(k_cfc_to_cmn_map) / sizeof(k_cfc_to_cmn_map[0]))) {
    return CMN_ERR_IO;
  }
  return k_cfc_to_cmn_map[idx];
}

/**
 * @brief Directly maps a `cmn_error_e` enumerator to `cfc_error_e` for adapter
 * callbacks.
 * @param cmn_err Status code from `cmn`.
 * @return Corresponding `cfc_error_e` enumerator.
 */
cfc_error_e cmn_error_map_to_cfc(cmn_error_e cmn_err) {
  int idx = (int)cmn_err;
  if (idx < 0 ||
      (size_t)idx >= (sizeof(k_cmn_to_cfc_map) / sizeof(k_cmn_to_cfc_map[0]))) {
    return CFC_ERR_IO;
  }
  return k_cmn_to_cfc_map[idx];
}

/**
 * @brief Combines a primary operation error and a cleanup error, returning the
 * primary error if non-success or the cleanup error otherwise.
 * @param primary_err Primary operation status code.
 * @param cleanup_err Teardown/cleanup status code.
 * @return First non-success error code, or `CMN_SUCCESS` if both succeeded.
 */
cmn_error_e cmn_error_combine(cmn_error_e primary_err,
                              cmn_error_e cleanup_err) {
  return (primary_err != CMN_SUCCESS) ? primary_err : cleanup_err;
}

/**
 * @brief Translates a `cfc_error_e` status code deterministically into
 * `cmn_error_e`.
 * @param cfc_err Status code returned by `c-frontend-core`.
 * @param out_err Non-NULL pointer receiving the mapped `cmn_error_e`.
 * @return CMN_SUCCESS on successful translation, or CMN_ERR_INVAL if `out_err`
 * is NULL.
 */
cmn_error_e cmn_error_from_cfc(cfc_error_e cfc_err, cmn_error_e *out_err) {
  int idx = (int)cfc_err;
  if (out_err == NULL) {
    return CMN_ERR_INVAL;
  }

  *out_err = (idx >= 0 && (size_t)idx < (sizeof(k_cfc_to_cmn_map) /
                                         sizeof(k_cfc_to_cmn_map[0])))
                 ? k_cfc_to_cmn_map[idx]
                 : CMN_ERR_IO;
  return CMN_SUCCESS;
}

/**
 * @brief Translates a `cmn_error_e` status code deterministically into
 * `cfc_error_e`.
 * @param cmn_err Status code from `cmn`.
 * @param out_cfc_err Non-NULL pointer receiving the mapped `cfc_error_e`.
 * @return CMN_SUCCESS on successful translation, or CMN_ERR_INVAL if
 * `out_cfc_err` is NULL.
 */
cmn_error_e cmn_error_to_cfc(cmn_error_e cmn_err, cfc_error_e *out_cfc_err) {
  int idx = (int)cmn_err;
  if (out_cfc_err == NULL) {
    return CMN_ERR_INVAL;
  }

  *out_cfc_err = (idx >= 0 && (size_t)idx < (sizeof(k_cmn_to_cfc_map) /
                                             sizeof(k_cmn_to_cfc_map[0])))
                     ? k_cmn_to_cfc_map[idx]
                     : CFC_ERR_IO;
  return CMN_SUCCESS;
}

/**
 * @brief Gets a string representation of an error code.
 * @param error The error code.
 * @param out_str Pointer to store the resulting static string.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_error_string(cmn_error_e error, const char **out_str) {
  if (out_str == NULL) {
    return CMN_ERR_INVAL;
  }

  switch (error) {
  case CMN_SUCCESS:
    *out_str = "Success";
    return CMN_SUCCESS;
  case CMN_ERR_NOMEM:
    *out_str = "Out of memory";
    return CMN_SUCCESS;
  case CMN_ERR_INVAL:
    *out_str = "Invalid argument";
    return CMN_SUCCESS;
  case CMN_ERR_NOT_FOUND:
    *out_str = "Not found";
    return CMN_SUCCESS;
  case CMN_ERR_IO:
    *out_str = "I/O error";
    return CMN_SUCCESS;
  case CMN_ERR_DB:
  case CMN_ERR_NETWORK:
  case CMN_ERR_HTTP_STATUS:
  case CMN_ERR_AUTH:
  case CMN_ERR_CONFLICT:
  case CMN_ERR_VALIDATION:
  case CMN_ERR_PARSE:
  case CMN_ERR_OVERFLOW:
  case CMN_ERR_EMPTY_STACK:
  case CMN_ERR_CYCLE:
  case CMN_ERR_GUARD_BLOCKED:
  case CMN_ERR_REDIRECT_LOOP:
  case CMN_ERR_CANCELLED:
  case CMN_ERR_SYNC:
  case CMN_ERR_CRYPTO:
  case CMN_ERR_UNSUPPORTED: {
    return cmn_error_map_cfc(cfc_error_string((cfc_error_e)error, out_str));
  }
  default:
    *out_str = "Unknown error";
    return CMN_SUCCESS;
  }
}

/**
 * @brief Heap-allocated task trampoline marshaling a `cfc_dispatch_task_fn`
 * onto `cmn_app_post_task`.
 */
typedef struct cmn_cfc_dispatch_trampoline_s {
  cfc_dispatch_task_fn task; /**< Target cfc task callback. */
  void *task_arg;            /**< Opaque argument forwarded to task. */
} cmn_cfc_dispatch_trampoline_t;

/**
 * @brief Executes a marshaled `cfc_dispatch_task_fn` on the native UI thread.
 * @param userdata Heap-allocated `cmn_cfc_dispatch_trampoline_t *`.
 * @return CMN_SUCCESS on success, or translated task error code.
 */
static CMN_NO_DISCARD cmn_error_e cmn_cfc_dispatch_task_runner(void *userdata) {
  cmn_cfc_dispatch_trampoline_t *tramp =
      (cmn_cfc_dispatch_trampoline_t *)userdata;
  cfc_dispatch_task_fn fn = tramp->task;
  void *arg = tramp->task_arg;
  cfc_error_e free_rc;

  free_rc = cfc_free((void **)&tramp);
  if (free_rc != CFC_OK) {
    return cmn_error_map_cfc(free_rc);
  }

  return cmn_error_map_cfc(fn(arg));
}

/**
 * @brief `cfc_dispatch_fn` callback forwarding tasks into `cmn_app_post_task`.
 * @param task Non-NULL task callback to execute on the UI thread.
 * @param task_arg Opaque argument forwarded to `task`.
 * @param ui_ctx Non-NULL `cmn_app_t *` application handle.
 * @return CFC_OK on success, or translated error code.
 */
static CFC_NO_DISCARD cfc_error_e cmn_app_cfc_dispatch_cb(
    cfc_dispatch_task_fn task, void *task_arg, void *ui_ctx) {
  void *tramp_raw = NULL;
  cmn_cfc_dispatch_trampoline_t *tramp;
  cfc_error_e cfc_rc;
  cmn_error_e post_rc;

  if (task == NULL || ui_ctx == NULL) {
    return CFC_ERR_INVAL;
  }

  cfc_rc = cfc_malloc(sizeof(cmn_cfc_dispatch_trampoline_t), &tramp_raw);
  if (cfc_rc != CFC_OK) {
    return cfc_rc;
  }
  tramp = (cmn_cfc_dispatch_trampoline_t *)tramp_raw;
  tramp->task = task;
  tramp->task_arg = task_arg;

  post_rc = cmn_backend_post_task_owned(
      (cmn_app_t *)ui_ctx, cmn_cfc_dispatch_task_runner, &tramp_raw);
  if (post_rc != CMN_SUCCESS) {
    goto cleanup;
  }

  return CFC_OK;

cleanup: {
  return cmn_error_map_to_cfc(
      cmn_error_combine(post_rc, cmn_error_map_cfc(cfc_free(&tramp_raw))));
}
}

/**
 * @brief Builds a `cfc_ui_dispatcher_t` bound to `app`'s native main-thread
 * dispatch queue (`cmn_app_post_task`) so `cfc_effect_t`,
 * `cfc_room_dao_observe_*`, `cfc_room_sync_t`, and async form validators
 * marshal UI updates onto the native widget thread automatically.
 * @param app Non-NULL application instance.
 * @param out_dispatcher Non-NULL output receiving the configured dispatcher.
 * @return CMN_SUCCESS on success, or CMN_ERR_INVAL if `app` or `out_dispatcher`
 * is NULL.
 */
cmn_error_e cmn_app_get_cfc_dispatcher(cmn_app_t *app,
                                       cfc_ui_dispatcher_t *out_dispatcher) {
  if (app == NULL || out_dispatcher == NULL) {
    return CMN_ERR_INVAL;
  }

  out_dispatcher->dispatch_fn = cmn_app_cfc_dispatch_cb;
  out_dispatcher->ui_ctx = (void *)app;
  return CMN_SUCCESS;
}
