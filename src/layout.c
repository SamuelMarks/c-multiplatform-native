/* clang-format off */
#include <stddef.h>
#include <string.h>
#include "cmn_internal.h"
#include "layout_internal.h"
#include "cmn/a11y_i18n.h"
#include "cmn/layout.h"
#include "cmn/memory.h"
#include "cmn/widget.h"
#include "cfc/signals.h"
/* clang-format on */

/**
 * @file layout.c
 * @brief Shared layout primitives, window resize responsive integration,
 * and Right-To-Left (RTL) reactive i18n layout bindings.
 */

/**
 * @brief Validates that `ptr` is an initialized widget of kind `expected`.
 * @param ptr Pointer to inspect.
 * @param expected Required `cmn_widget_kind_e`.
 * @return CMN_SUCCESS if valid and matching, CMN_ERR_INVAL otherwise.
 */
cmn_error_e cmn_layout_require_kind(const void *ptr,
                                    cmn_widget_kind_e expected) {
  cmn_widget_kind_e kind = CMN_WIDGET_KIND_NONE;
  cmn_error_e rc;

  rc = cmn_widget_get_kind(ptr, &kind);
  if (rc != CMN_SUCCESS) {
    return rc;
  }
  if (kind != expected) {
    return CMN_ERR_INVAL;
  }
  return CMN_SUCCESS;
}

/**
 * @brief Clamps an integer pixel dimension to `[min_val, max_val]` when
 * constraints are active (`> 0`) and floors at `0`.
 * @param val Input value in pixels.
 * @param min_val Minimum bound (`> 0` to apply).
 * @param max_val Maximum bound (`> 0` to apply).
 * @return Clamped non-negative pixel value.
 */
int cmn_layout_calc_clamp_dimension(int val, int min_val, int max_val) {
  int res = val;
  if (min_val > 0 && res < min_val) {
    res = min_val;
  }
  if (max_val > 0 && res > max_val) {
    res = max_val;
  }
  if (res < 0) {
    res = 0;
  }
  return res;
}

/**
 * @brief Runs `cmn_flex_compute_layout` after `cmn_widget_set_bounds` has
 * completed at a C89 sequence point.
 * @param bounds_rc Status from `cmn_widget_set_bounds`.
 * @param flex Target flex container.
 * @param w Computed width.
 * @param h Computed height.
 * @return Combined layout status.
 */
static cmn_error_e compute_flex_after_bounds(cmn_error_e bounds_rc,
                                             cmn_flex_t *flex, int w, int h) {
  return cmn_error_combine(bounds_rc, cmn_flex_compute_layout(flex, w, h));
}

/**
 * @brief Runs `cmn_grid_compute_layout` after `cmn_widget_set_bounds` has
 * completed at a C89 sequence point.
 * @param bounds_rc Status from `cmn_widget_set_bounds`.
 * @param grid Target grid container.
 * @param w Computed width.
 * @param h Computed height.
 * @return Combined layout status.
 */
static cmn_error_e compute_grid_after_bounds(cmn_error_e bounds_rc,
                                             cmn_grid_t *grid, int w, int h) {
  return cmn_error_combine(bounds_rc, cmn_grid_compute_layout(grid, w, h));
}

/**
 * @brief Propagates a newly computed bounding box to a child widget and
 * recursively triggers layout if the child is itself a `cmn_flex_t` or
 * `cmn_grid_t`.
 * @param child The child widget handle.
 * @param rect The computed bounding rectangle.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_layout_apply_child(void *child, cmn_rect_t rect) {
  cmn_widget_header_t *hdr = (cmn_widget_header_t *)child;

  if (hdr->kind == CMN_WIDGET_KIND_FLEX) {
    return compute_flex_after_bounds(cmn_widget_set_bounds(child, rect),
                                     (cmn_flex_t *)child, rect.width,
                                     rect.height);
  }
  if (hdr->kind == CMN_WIDGET_KIND_GRID) {
    return compute_grid_after_bounds(cmn_widget_set_bounds(child, rect),
                                     (cmn_grid_t *)child, rect.width,
                                     rect.height);
  }
  return cmn_widget_set_bounds(child, rect);
}

/* --- Window Resize & Responsive Layout Integration --- */

/**
 * @brief Recomputes an attached root layout container (`cmn_flex_t *` or
 * `cmn_grid_t *`) when non-NULL.
 * @param layout_root Attached root layout container (may be NULL).
 * @param width Available width in pixels.
 * @param height Available height in pixels.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
static CMN_NO_DISCARD cmn_error_e cmn_layout_recompute_root(void *layout_root,
                                                            int width,
                                                            int height) {
  cmn_widget_header_t *hdr = (cmn_widget_header_t *)layout_root;

  if (layout_root == NULL) {
    return CMN_SUCCESS;
  }
  if (hdr->kind == CMN_WIDGET_KIND_GRID) {
    return cmn_grid_compute_layout((cmn_grid_t *)layout_root, width, height);
  }
  return cmn_flex_compute_layout((cmn_flex_t *)layout_root, width, height);
}

/**
 * @brief Recomputes a root layout container after `cmn_widget_set_parent` has
 * completed at a C89 sequence point.
 * @param parent_rc Status from `cmn_widget_set_parent`.
 * @param layout_container Attached root layout container.
 * @param w Client width.
 * @param h Client height.
 * @return Combined status.
 */
static cmn_error_e recompute_after_parent(cmn_error_e parent_rc,
                                          void *layout_container, int w,
                                          int h) {
  return cmn_error_combine(parent_rc,
                           cmn_layout_recompute_root(layout_container, w, h));
}

/**
 * @brief Invokes a window resize callback after `cmn_layout_recompute_root` has
 * completed at a C89 sequence point.
 * @param layout_rc Status from `cmn_layout_recompute_root`.
 * @param on_resize Non-NULL resize callback.
 * @param window Window handle.
 * @param width New width in pixels.
 * @param height New height in pixels.
 * @param userdata User data for `on_resize`.
 * @return Combined status.
 */
static cmn_error_e notify_resize_after_recompute(cmn_error_e layout_rc,
                                                 cmn_window_resize_fn on_resize,
                                                 cmn_window_t *window,
                                                 int width, int height,
                                                 void *userdata) {
  return cmn_error_combine(layout_rc,
                           on_resize(window, width, height, userdata));
}

/**
 * @brief Attaches a root responsive layout container (`cmn_flex_t *` or
 * `cmn_grid_t *`) to a window and immediately computes its layout for the
 * window's current size. Subsequent window resizes automatically recompute the
 * layout.
 * @param window The target window.
 * @param layout_container The root `cmn_flex_t *` or `cmn_grid_t *` container.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_window_set_layout(cmn_window_t *window,
                                  void *layout_container) {
  cmn_widget_kind_e layout_kind = CMN_WIDGET_KIND_NONE;
  cmn_widget_header_t *win_hdr;
  cmn_error_e rc;

  rc = cmn_layout_require_kind(window, CMN_WIDGET_KIND_WINDOW);
  if (rc != CMN_SUCCESS) {
    return rc;
  }
  rc = cmn_widget_get_kind(layout_container, &layout_kind);
  if (rc != CMN_SUCCESS) {
    return rc;
  }
  if (layout_kind != CMN_WIDGET_KIND_FLEX &&
      layout_kind != CMN_WIDGET_KIND_GRID) {
    return CMN_ERR_INVAL;
  }

  win_hdr = (cmn_widget_header_t *)window;
  win_hdr->layout_root = layout_container;
  return recompute_after_parent(cmn_widget_set_parent(window, layout_container),
                                layout_container, win_hdr->bounds.width,
                                win_hdr->bounds.height);
}

/**
 * @brief Resizes a window and automatically recomputes any attached responsive
 * layout (`cmn_flex_t` or `cmn_grid_t`) and invokes any registered resize
 * callback.
 * @param window The window to resize.
 * @param width New width in pixels (`> 0`).
 * @param height New height in pixels (`> 0`).
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_window_set_size(cmn_window_t *window, int width, int height) {
  cmn_widget_header_t *win_hdr;
  cmn_error_e rc;

  if (width <= 0 || height <= 0) {
    return CMN_ERR_INVAL;
  }
  rc = cmn_layout_require_kind(window, CMN_WIDGET_KIND_WINDOW);
  if (rc != CMN_SUCCESS) {
    return rc;
  }

  win_hdr = (cmn_widget_header_t *)window;
  win_hdr->bounds.width = width;
  win_hdr->bounds.height = height;

  if (win_hdr->on_resize != NULL) {
    return notify_resize_after_recompute(
        cmn_layout_recompute_root(win_hdr->layout_root, width, height),
        win_hdr->on_resize, window, width, height, win_hdr->resize_userdata);
  }
  return cmn_layout_recompute_root(win_hdr->layout_root, width, height);
}

/**
 * @brief Gets the current client dimensions of a window.
 * @param window The window to query.
 * @param out_width Output pointer receiving the width in pixels.
 * @param out_height Output pointer receiving the height in pixels.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_window_get_size(const cmn_window_t *window, int *out_width,
                                int *out_height) {
  const cmn_widget_header_t *win_hdr;
  cmn_error_e rc;
  if (out_width == NULL || out_height == NULL) {
    return CMN_ERR_INVAL;
  }
  rc = cmn_layout_require_kind(window, CMN_WIDGET_KIND_WINDOW);
  if (rc != CMN_SUCCESS) {
    return rc;
  }
  win_hdr = (const cmn_widget_header_t *)window;
  *out_width = win_hdr->bounds.width;
  *out_height = win_hdr->bounds.height;
  return CMN_SUCCESS;
}

/**
 * @brief Registers a callback to be invoked whenever the window is resized.
 * @param window The window to observe.
 * @param on_resize Callback function (or NULL to clear).
 * @param userdata User data pointer passed to `on_resize`.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_window_set_on_resize(cmn_window_t *window,
                                     cmn_window_resize_fn on_resize,
                                     void *userdata) {
  cmn_widget_header_t *win_hdr;
  cmn_error_e rc;
  rc = cmn_layout_require_kind(window, CMN_WIDGET_KIND_WINDOW);
  if (rc != CMN_SUCCESS) {
    return rc;
  }
  win_hdr = (cmn_widget_header_t *)window;
  win_hdr->on_resize = on_resize;
  win_hdr->resize_userdata = userdata;
  return CMN_SUCCESS;
}

/* --- Right-To-Left (RTL) Mirroring & Reactive I18n Binding --- */

/**
 * @brief Internal representation of a reactive RTL layout binding.
 */
struct cmn_layout_rtl_binding_s {
  void *container;       /**< Bound `cmn_flex_t *` or `cmn_grid_t *`. */
  cmn_bool_t is_grid;    /**< `CMN_TRUE` for grid, `CMN_FALSE` for flex. */
  cfc_signal_t *rtl_sig; /**< Borrowed `cfc_i18n_get_rtl_signal` handle. */
  cfc_effect_t *effect;  /**< Owned reactive effect driving RTL reflow. */
};

/**
 * @brief Sets the horizontal Right-To-Left (RTL) mirroring mode on a
 * `cmn_flex_t *` or `cmn_grid_t *` container.
 * @param layout_container Non-NULL `cmn_flex_t *` or `cmn_grid_t *` container.
 * @param is_rtl `CMN_TRUE` to mirror horizontal coordinates for RTL locales,
 * `CMN_FALSE` for standard LTR layout.
 * @return CMN_SUCCESS on success, or CMN_ERR_INVAL if `layout_container` is
 * invalid.
 */
cmn_error_e cmn_layout_set_rtl(void *layout_container, cmn_bool_t is_rtl) {
  cmn_widget_kind_e kind = CMN_WIDGET_KIND_NONE;
  cmn_bool_t flag = (is_rtl != CMN_FALSE) ? CMN_TRUE : CMN_FALSE;
  cmn_error_e rc;

  rc = cmn_widget_get_kind(layout_container, &kind);
  if (rc != CMN_SUCCESS) {
    return rc;
  }
  if (kind == CMN_WIDGET_KIND_FLEX) {
    ((cmn_flex_t *)layout_container)->is_rtl = flag;
    return CMN_SUCCESS;
  }
  if (kind == CMN_WIDGET_KIND_GRID) {
    ((cmn_grid_t *)layout_container)->is_rtl = flag;
    return CMN_SUCCESS;
  }
  return CMN_ERR_INVAL;
}

/**
 * @brief Queries whether horizontal Right-To-Left (RTL) mirroring is enabled on
 * a `cmn_flex_t *` or `cmn_grid_t *` container.
 * @param layout_container Non-NULL `cmn_flex_t *` or `cmn_grid_t *` container.
 * @param out_is_rtl Non-NULL output pointer receiving `CMN_TRUE` or
 * `CMN_FALSE`.
 * @return CMN_SUCCESS on success, or CMN_ERR_INVAL on invalid arguments.
 */
cmn_error_e cmn_layout_get_rtl(const void *layout_container,
                               cmn_bool_t *out_is_rtl) {
  cmn_widget_kind_e kind = CMN_WIDGET_KIND_NONE;
  cmn_error_e rc;

  if (out_is_rtl == NULL) {
    return CMN_ERR_INVAL;
  }
  rc = cmn_widget_get_kind(layout_container, &kind);
  if (rc != CMN_SUCCESS) {
    return rc;
  }
  if (kind == CMN_WIDGET_KIND_FLEX) {
    *out_is_rtl = ((const cmn_flex_t *)layout_container)->is_rtl;
    return CMN_SUCCESS;
  }
  if (kind == CMN_WIDGET_KIND_GRID) {
    *out_is_rtl = ((const cmn_grid_t *)layout_container)->is_rtl;
    return CMN_SUCCESS;
  }
  return CMN_ERR_INVAL;
}

/**
 * @brief Reactive `cfc_effect_fn` syncing `cfc_i18n_get_rtl_signal` onto a
 * bound `cmn_flex_t` or `cmn_grid_t` and recomputing its layout.
 * @param userdata Pointer to `cmn_layout_rtl_binding_t`.
 * @return `CFC_OK` on success, or mapped `cfc_error_e`.
 */
static CFC_NO_DISCARD cfc_error_e cmn_layout_rtl_effect_cb(void *userdata) {
  cmn_layout_rtl_binding_t *b = (cmn_layout_rtl_binding_t *)userdata;
  cfc_bool_e is_rtl = CFC_FALSE;
  cmn_bool_t rtl_flag;
  cmn_widget_header_t *hdr;
  cfc_error_e cfc_rc;

  cfc_rc = cfc_signal_bool_get(b->rtl_sig, &is_rtl);
  if (cfc_rc != CFC_OK) {
    return cfc_rc;
  }
  rtl_flag = (is_rtl != CFC_FALSE) ? CMN_TRUE : CMN_FALSE;
  hdr = (cmn_widget_header_t *)b->container;
  if (b->is_grid != CMN_FALSE) {
    ((cmn_grid_t *)b->container)->is_rtl = rtl_flag;
    return cmn_error_map_to_cfc(cmn_grid_compute_layout(
        (cmn_grid_t *)b->container, hdr->bounds.width, hdr->bounds.height));
  }
  ((cmn_flex_t *)b->container)->is_rtl = rtl_flag;
  return cmn_error_map_to_cfc(cmn_flex_compute_layout(
      (cmn_flex_t *)b->container, hdr->bounds.width, hdr->bounds.height));
}

/**
 * @brief Reactively binds a `cmn_flex_t *` or `cmn_grid_t *` container to the
 * process-wide `cfc_i18n_t` RTL signal (`cfc_i18n_get_rtl_signal`),
 * automatically flipping horizontal layout directionality and recomputing child
 * bounds whenever the active locale switches between LTR and RTL.
 * @param layout_container Non-NULL `cmn_flex_t *` or `cmn_grid_t *` container.
 * @param out_binding Non-NULL output pointer receiving the created binding.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_layout_bind_i18n_rtl(void *layout_container,
                                     cmn_layout_rtl_binding_t **out_binding) {
  cmn_widget_kind_e kind = CMN_WIDGET_KIND_NONE;
  cfc_signal_t *rtl_sig = NULL;
  cmn_layout_rtl_binding_t *b = NULL;
  cmn_error_e rc;
  cfc_error_e cfc_rc;

  if (out_binding == NULL) {
    return CMN_ERR_INVAL;
  }
  rc = cmn_widget_get_kind(layout_container, &kind);
  if (rc != CMN_SUCCESS) {
    return rc;
  }
  if (kind != CMN_WIDGET_KIND_FLEX && kind != CMN_WIDGET_KIND_GRID) {
    return CMN_ERR_INVAL;
  }

  rc = cmn_i18n_get_rtl_signal(&rtl_sig);
  if (rc != CMN_SUCCESS) {
    return rc;
  }

  rc = cmn_calloc(1u, sizeof(cmn_layout_rtl_binding_t), (void **)&b);
  if (rc != CMN_SUCCESS) {
    return rc;
  }
  b->container = layout_container;
  b->is_grid = (kind == CMN_WIDGET_KIND_GRID) ? CMN_TRUE : CMN_FALSE;
  b->rtl_sig = rtl_sig;

  cfc_rc = cfc_effect_create(cmn_layout_rtl_effect_cb, NULL, b, NULL, NULL,
                             &b->effect);
  if (cfc_rc != CFC_OK) {
    return cmn_error_combine(cmn_error_map_cfc(cfc_rc), cmn_free((void **)&b));
  }

  *out_binding = b;
  return CMN_SUCCESS;
}

/**
 * @brief Unbinds and destroys a reactive RTL layout binding created by
 * `cmn_layout_bind_i18n_rtl` and sets `*binding = NULL`.
 * @param binding Non-NULL address of a `cmn_layout_rtl_binding_t *` pointer.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_layout_rtl_binding_destroy(cmn_layout_rtl_binding_t **binding) {
  cmn_layout_rtl_binding_t *b;
  cfc_effect_t *eff;
  cfc_error_e eff_rc;

  if (binding == NULL || *binding == NULL) {
    return CMN_ERR_INVAL;
  }
  b = *binding;
  *binding = NULL;
  eff = b->effect;
  b->effect = NULL;
  eff_rc = cfc_effect_destroy(&eff);
  return cmn_error_combine(cmn_error_map_cfc(eff_rc), cmn_free((void **)&b));
}
