#ifndef CMN_WIDGET_INTERNAL_H
#define CMN_WIDGET_INTERNAL_H

/* clang-format off */
#include <stddef.h>
#include "cmn_internal.h"
#include "cmn/widget.h"
/* clang-format on */

#ifdef __cplusplus
extern "C" {
#endif /* __cplusplus */

/**
 * @file widget_internal.h
 * @brief Shared internal widget validation, allocation, backend sync, and
 * destruction helpers.
 */

/**
 * @ingroup cmn_internal
 * @{
 */

/**
 * @brief Validates that `ptr` is an initialized widget of any kind.
 * @param ptr Pointer to inspect.
 * @return CMN_SUCCESS if initialized widget handle, CMN_ERR_INVAL otherwise.
 */
CMN_NO_DISCARD cmn_error_e cmn_widget_validate_any(const void *ptr);

/**
 * @brief Validates that `ptr` is a visual layoutable widget (excluding menu,
 * filepicker, and colorpicker dialogs).
 * @param ptr Pointer to inspect.
 * @return CMN_SUCCESS if visual widget handle, CMN_ERR_INVAL otherwise.
 */
CMN_NO_DISCARD cmn_error_e cmn_widget_validate_visual(const void *ptr);

/**
 * @brief Validates that `ptr` is an initialized widget with `expected_kind`.
 * @param ptr Pointer to inspect.
 * @param expected_kind Expected `cmn_widget_kind_e`.
 * @return CMN_SUCCESS on match, CMN_ERR_INVAL otherwise.
 */
CMN_NO_DISCARD cmn_error_e
cmn_widget_validate_kind(const void *ptr, cmn_widget_kind_e expected_kind);

/**
 * @brief Internal helper validating that `ptr` has `expected_kind` and storing
 * `ptr` into `*out_target`.
 * @param ptr The source widget or container handle.
 * @param expected_kind The expected `cmn_widget_kind_e` discriminant.
 * @param out_target Output pointer receiving `ptr`.
 * @return CMN_SUCCESS on success, CMN_ERR_INVAL otherwise.
 */
CMN_NO_DISCARD cmn_error_e cmn_widget_upcast_checked(
    void *ptr, cmn_widget_kind_e expected_kind, void **out_target);

/**
 * @brief Synchronizes a widget's backend state after a preceding string or
 * field mutation has completed at a C89 sequence point.
 * @param op_rc Status from the preceding mutation (e.g., `cmn_strcpy_s`).
 * @param hdr Widget header to synchronize.
 * @return Combined status.
 */
CMN_NO_DISCARD cmn_error_e cmn_widget_sync_after_op(cmn_error_e op_rc,
                                                    cmn_widget_header_t *hdr);

/**
 * @brief Invokes a user widget event callback after `cmn_backend_widget_sync`
 * has completed at a C89 sequence point.
 * @param sync_rc Status from `cmn_backend_widget_sync`.
 * @param cb Non-NULL event callback.
 * @param userdata Opaque user context passed to `cb`.
 * @return Combined status.
 */
CMN_NO_DISCARD cmn_error_e cmn_widget_fire_cb_after_sync(
    cmn_error_e sync_rc, cmn_error_e (*cb)(void *), void *userdata);

/**
 * @brief Allocates, initializes header, and initializes the backend native
 * handle for a widget.
 * @param size Size in bytes of the concrete widget struct.
 * @param kind Concrete `cmn_widget_kind_e` discriminant.
 * @param destroy_fn Polymorphic destructor adapter.
 * @param out_ptr Output pointer receiving the allocated widget.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
CMN_NO_DISCARD cmn_error_e
cmn_widget_alloc_and_init(size_t size, cmn_widget_kind_e kind,
                          cmn_widget_destroy_fn destroy_fn, void **out_ptr);

/**
 * @brief Cleans up the backend native handle and frees an extended widget.
 * @param ptr Address of the widget pointer to destroy.
 * @param expected_kind Expected `cmn_widget_kind_e` discriminant.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
CMN_NO_DISCARD cmn_error_e
cmn_widget_destroy_extended(void **ptr, cmn_widget_kind_e expected_kind);

/** @} */

#ifdef __cplusplus
}
#endif /* __cplusplus */

#endif /* CMN_WIDGET_INTERNAL_H */
