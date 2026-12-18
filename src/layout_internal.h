#ifndef CMN_LAYOUT_INTERNAL_H
#define CMN_LAYOUT_INTERNAL_H

/* clang-format off */
#include "cmn_internal.h"
#include "cmn/layout.h"
/* clang-format on */

#ifdef __cplusplus
extern "C" {
#endif /* __cplusplus */

/**
 * @file layout_internal.h
 * @brief Internal shared validation, clamping, and child layout propagation
 * helpers for the Flexbox and Grid layout solvers.
 */

/**
 * @ingroup cmn_internal
 * @{
 */

/**
 * @brief Validates that `ptr` is an initialized widget of kind `expected`.
 * @param ptr Pointer to inspect.
 * @param expected Required `cmn_widget_kind_e`.
 * @return CMN_SUCCESS if valid and matching, CMN_ERR_INVAL otherwise.
 */
CMN_NO_DISCARD cmn_error_e cmn_layout_require_kind(const void *ptr,
                                                   cmn_widget_kind_e expected);

/**
 * @brief Clamps an integer pixel dimension to `[min_val, max_val]` when
 * constraints are active (`> 0`) and floors at `0`.
 * @param val Input value in pixels.
 * @param min_val Minimum bound (`> 0` to apply).
 * @param max_val Maximum bound (`> 0` to apply).
 * @return Clamped non-negative pixel value.
 */
int cmn_layout_calc_clamp_dimension(int val, int min_val, int max_val);

/**
 * @brief Propagates a newly computed bounding box to a child widget and
 * recursively triggers layout if the child is itself a `cmn_flex_t` or
 * `cmn_grid_t`.
 * @param child The child widget handle.
 * @param rect The computed bounding rectangle.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
CMN_NO_DISCARD cmn_error_e cmn_layout_apply_child(void *child, cmn_rect_t rect);

/** @} */

#ifdef __cplusplus
}
#endif /* __cplusplus */

#endif /* CMN_LAYOUT_INTERNAL_H */
