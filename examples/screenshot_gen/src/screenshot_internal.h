#ifndef CMN_SCREENSHOT_INTERNAL_H
#define CMN_SCREENSHOT_INTERNAL_H

/* clang-format off */
#include "screenshot_gen.h"
/* clang-format on */

#ifdef __cplusplus
extern "C" {
#endif /* __cplusplus */

/**
 * @file screenshot_internal.h
 * @brief Internal shared helpers and modular scene renderers for
 * screenshot_gen.
 */

/**
 * @ingroup cmn_screenshot_gen
 * @{
 */

/**
 * @brief Preserves the first non-success `cmn_error_e` between `prev` and
 * `next`.
 * @param prev Previous error status.
 * @param next New operation error status.
 * @return `prev` if non-success, otherwise `next`.
 */
CMN_NO_DISCARD cmn_error_e
cmn_screenshot_combine_teardown_destroy(cmn_error_e prev, cmn_error_e next);

/**
 * @brief Captures a basic control or numeric widget showcase scene (`1`..`10`)
 * to `filepath`.
 * @param scene_id Scene index (`1`..`10`).
 * @param filepath Destination PNG file path.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
CMN_NO_DISCARD cmn_error_e
cmn_screenshot_capture_control_scene(int scene_id, const char *filepath);

/**
 * @brief Captures a selector, rich view, or container showcase scene
 * (`11`..`20`) to `filepath`.
 * @param scene_id Scene index (`11`..`20`).
 * @param filepath Destination PNG file path.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
CMN_NO_DISCARD cmn_error_e
cmn_screenshot_capture_view_scene(int scene_id, const char *filepath);

/** @} */

#ifdef __cplusplus
}
#endif /* __cplusplus */

#endif /* CMN_SCREENSHOT_INTERNAL_H */
