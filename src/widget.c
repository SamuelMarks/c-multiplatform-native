/* clang-format off */
#include <stddef.h>
#include <string.h>
#include "cmn_internal.h"
#include "widget_internal.h"
#include "cmn/widget.h"
#include "cmn/memory.h"
#include "cmn/string_safe.h"
/* clang-format on */

/**
 * @file widget.c
 * @brief Polymorphic widget tagged-header, shared validation/lifecycle helpers,
 * type-safe upcasts, and cell-level widget controls.
 */

/**
 * @brief Initializes a `cmn_widget_header_t` for a newly allocated object.
 * @param header Pointer to the header to initialize.
 * @param kind Concrete widget kind.
 * @param destroy_fn Destructor callback for this widget kind.
 * @return CMN_SUCCESS on success, CMN_ERR_INVAL if header is NULL or kind is
 * invalid.
 */
cmn_error_e cmn_widget_header_init(cmn_widget_header_t *header,
                                   cmn_widget_kind_e kind,
                                   cmn_widget_destroy_fn destroy_fn) {
  if (header == NULL || kind == CMN_WIDGET_KIND_NONE || destroy_fn == NULL) {
    return CMN_ERR_INVAL;
  }
  header->magic = CMN_WIDGET_MAGIC;
  header->kind = kind;
  header->destroy_fn = destroy_fn;
  header->bounds.x = 0;
  header->bounds.y = 0;
  header->layout_root = NULL;
  header->on_resize = NULL;
  header->resize_userdata = NULL;
  header->native_handle = NULL;
  header->dom_id = 0;
  header->enabled = CMN_TRUE;
  header->visible = CMN_TRUE;
  header->padding.top = 0;
  header->padding.right = 0;
  header->padding.bottom = 0;
  header->padding.left = 0;
  header->default_button = NULL;
  header->cursor = CMN_CURSOR_ARROW;
  header->on_close = NULL;
  header->close_userdata = NULL;
  header->on_moved = NULL;
  header->moved_userdata = NULL;
  header->on_activate = NULL;
  header->activate_userdata = NULL;
  header->menu_ext_count = 0;
  header->fp_mode = CMN_FILEPICKER_OPEN_FILE;
  header->fp_filetype_count = 0;
  header->tooltip[0] = '\0';
  header->icon_path[0] = '\0';
  header->multiline = CMN_FALSE;
  header->text_align = CMN_TEXT_ALIGN_LEFT;
  header->fg_rgba = 0x000000FFu;
  header->bg_rgba = 0xFFFFFFFFu;
  header->editable = CMN_TRUE;
  header->autoselect = CMN_FALSE;
  header->sel_start = 0;
  header->sel_end = 0;
  header->font_family[0] = '\0';
  header->font_size = 12.0;
  header->font_style_mask = CMN_FONT_STYLE_NORMAL;
  header->text_wrap = CMN_TRUE;
  switch (kind) {
  case CMN_WIDGET_KIND_WINDOW:
  case CMN_WIDGET_KIND_VBOX:
  case CMN_WIDGET_KIND_HBOX:
  case CMN_WIDGET_KIND_FLEX:
  case CMN_WIDGET_KIND_GRID:
  case CMN_WIDGET_KIND_PANEL:
  case CMN_WIDGET_KIND_TABS:
  case CMN_WIDGET_KIND_SPLITVIEW:
    header->bounds.width = 480;
    header->bounds.height = 360;
    break;
  case CMN_WIDGET_KIND_TEXTVIEW:
  case CMN_WIDGET_KIND_LISTBOX:
  case CMN_WIDGET_KIND_TABLEVIEW:
  case CMN_WIDGET_KIND_VIEW:
  case CMN_WIDGET_KIND_WEBVIEW:
  case CMN_WIDGET_KIND_IMAGEVIEW:
    header->bounds.width = 360;
    header->bounds.height = 140;
    break;
  case CMN_WIDGET_KIND_TEXTBOX:
  case CMN_WIDGET_KIND_SLIDER:
  case CMN_WIDGET_KIND_PROGRESS:
  case CMN_WIDGET_KIND_POPUP:
  case CMN_WIDGET_KIND_COMBO:
    header->bounds.width = 240;
    header->bounds.height = 32;
    break;
  default:
    header->bounds.width = 120;
    header->bounds.height = 32;
    break;
  }
  return CMN_SUCCESS;
}

/**
 * @brief Validates a raw pointer as an initialized `cmn_widget_header_t` and
 * retrieves its kind.
 * @param ptr Pointer to inspect.
 * @param out_kind Output pointer receiving the widget kind.
 * @return CMN_SUCCESS on success, CMN_ERR_INVAL if ptr is NULL or
 * uninitialized.
 */
cmn_error_e cmn_widget_get_kind(const void *ptr, cmn_widget_kind_e *out_kind) {
  const cmn_widget_header_t *hdr;
  if (ptr == NULL || out_kind == NULL) {
    return CMN_ERR_INVAL;
  }
  hdr = (const cmn_widget_header_t *)ptr;
  if (hdr->magic != CMN_WIDGET_MAGIC || hdr->kind == CMN_WIDGET_KIND_NONE) {
    return CMN_ERR_INVAL;
  }
  *out_kind = hdr->kind;
  return CMN_SUCCESS;
}

/**
 * @brief Validates that `ptr` is an initialized widget of any kind.
 * @param ptr Pointer to inspect.
 * @return CMN_SUCCESS if initialized widget handle, CMN_ERR_INVAL otherwise.
 */
cmn_error_e cmn_widget_validate_any(const void *ptr) {
  const cmn_widget_header_t *hdr = (const cmn_widget_header_t *)ptr;
  return (hdr != NULL && hdr->magic == CMN_WIDGET_MAGIC) ? CMN_SUCCESS
                                                         : CMN_ERR_INVAL;
}

/**
 * @brief Validates that `ptr` is a visual layoutable widget (excluding menu,
 * filepicker, and colorpicker dialogs).
 * @param ptr Pointer to inspect.
 * @return CMN_SUCCESS if visual widget handle, CMN_ERR_INVAL otherwise.
 */
cmn_error_e cmn_widget_validate_visual(const void *ptr) {
  const cmn_widget_header_t *hdr = (const cmn_widget_header_t *)ptr;
  return (hdr != NULL && hdr->magic == CMN_WIDGET_MAGIC &&
          hdr->kind != CMN_WIDGET_KIND_MENU &&
          hdr->kind != CMN_WIDGET_KIND_FILEPICKER &&
          hdr->kind != CMN_WIDGET_KIND_COLORPICKER)
             ? CMN_SUCCESS
             : CMN_ERR_INVAL;
}

/**
 * @brief Validates that `ptr` is an initialized widget with `expected_kind`.
 * @param ptr Pointer to inspect.
 * @param expected_kind Expected `cmn_widget_kind_e`.
 * @return CMN_SUCCESS on match, CMN_ERR_INVAL otherwise.
 */
cmn_error_e cmn_widget_validate_kind(const void *ptr,
                                     cmn_widget_kind_e expected_kind) {
  const cmn_widget_header_t *hdr = (const cmn_widget_header_t *)ptr;
  return (hdr != NULL && hdr->magic == CMN_WIDGET_MAGIC &&
          hdr->kind == expected_kind)
             ? CMN_SUCCESS
             : CMN_ERR_INVAL;
}

/**
 * @brief Internal helper validating that `ptr` has `expected_kind` and storing
 * `ptr` into `*out_target`.
 * @param ptr The source widget or container handle.
 * @param expected_kind The expected `cmn_widget_kind_e` discriminant.
 * @param out_target Output pointer receiving `ptr`.
 * @return CMN_SUCCESS on success, CMN_ERR_INVAL otherwise.
 */
cmn_error_e cmn_widget_upcast_checked(void *ptr,
                                      cmn_widget_kind_e expected_kind,
                                      void **out_target) {
  cmn_error_e rc;
  if (out_target == NULL) {
    return CMN_ERR_INVAL;
  }
  rc = cmn_widget_validate_kind(ptr, expected_kind);
  if (rc != CMN_SUCCESS) {
    return rc;
  }
  *out_target = ptr;
  return CMN_SUCCESS;
}

/**
 * @brief Initializes a widget's backend handle after `cmn_widget_header_init`
 * has completed at a C89 sequence point.
 * @param hdr_rc Status from `cmn_widget_header_init`.
 * @param hdr Allocated widget header.
 * @return Combined initialization status.
 */
static cmn_error_e backend_init_after_hdr(cmn_error_e hdr_rc,
                                          cmn_widget_header_t *hdr) {
  return cmn_error_combine(hdr_rc, cmn_backend_widget_init(hdr));
}

/**
 * @brief Frees a widget box after `cmn_backend_widget_cleanup` has completed at
 * a C89 sequence point.
 * @param cleanup_rc Status from `cmn_backend_widget_cleanup`.
 * @param ptr Address of the widget pointer to free and null out.
 * @return Combined teardown status.
 */
static cmn_error_e free_after_backend_cleanup(cmn_error_e cleanup_rc,
                                              void **ptr) {
  return cmn_error_combine(cleanup_rc, cmn_free(ptr));
}

/**
 * @brief Synchronizes a widget's backend state after a preceding string or
 * field mutation has completed at a C89 sequence point.
 * @param op_rc Status from the preceding mutation (e.g., `cmn_strcpy_s`).
 * @param hdr Widget header to synchronize.
 * @return Combined status.
 */
cmn_error_e cmn_widget_sync_after_op(cmn_error_e op_rc,
                                     cmn_widget_header_t *hdr) {
  return cmn_error_combine(op_rc, cmn_backend_widget_sync(hdr));
}

/**
 * @brief Invokes a user widget event callback after `cmn_backend_widget_sync`
 * has completed at a C89 sequence point.
 * @param sync_rc Status from `cmn_backend_widget_sync`.
 * @param cb Non-NULL event callback.
 * @param userdata Opaque user context passed to `cb`.
 * @return Combined status.
 */
cmn_error_e cmn_widget_fire_cb_after_sync(cmn_error_e sync_rc,
                                          cmn_error_e (*cb)(void *),
                                          void *userdata) {
  return cmn_error_combine(sync_rc, cb(userdata));
}

/**
 * @brief Allocates, initializes header, and initializes the backend native
 * handle for a widget.
 * @param size Size in bytes of the concrete widget struct.
 * @param kind Concrete `cmn_widget_kind_e` discriminant.
 * @param destroy_fn Polymorphic destructor adapter.
 * @param out_ptr Output pointer receiving the allocated widget.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_widget_alloc_and_init(size_t size, cmn_widget_kind_e kind,
                                      cmn_widget_destroy_fn destroy_fn,
                                      void **out_ptr) {
  cmn_error_e rc;
  cmn_widget_header_t *hdr = NULL;
  if (out_ptr == NULL) {
    return CMN_ERR_INVAL;
  }
  rc = cmn_calloc(1, size, (void **)&hdr);
  if (rc != CMN_SUCCESS) {
    return rc;
  }
  *out_ptr = hdr;
  return backend_init_after_hdr(cmn_widget_header_init(hdr, kind, destroy_fn),
                                hdr);
}

/**
 * @brief Cleans up the backend native handle and frees an extended widget.
 * @param ptr Address of the widget pointer to destroy.
 * @param expected_kind Expected `cmn_widget_kind_e` discriminant.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_widget_destroy_extended(void **ptr,
                                        cmn_widget_kind_e expected_kind) {
  cmn_error_e rc;
  cmn_widget_header_t *hdr;
  if (ptr == NULL) {
    return CMN_ERR_INVAL;
  }
  rc = cmn_widget_validate_kind(*ptr, expected_kind);
  if (rc != CMN_SUCCESS) {
    return rc;
  }
  hdr = (cmn_widget_header_t *)*ptr;
  if (hdr->bound_widget_ref != NULL) {
    *hdr->bound_widget_ref = NULL;
    hdr->bound_widget_ref = NULL;
  }
  return free_after_backend_cleanup(cmn_backend_widget_cleanup(hdr), ptr);
}

/**
 * @brief Upcasts a `cmn_window_t` to a `cmn_container_t`.
 * @param window The window instance.
 * @param out_container Output pointer receiving the container handle.
 * @return CMN_SUCCESS on success, CMN_ERR_INVAL if arguments are NULL.
 */
cmn_error_e cmn_window_as_container(cmn_window_t *window,
                                    cmn_container_t **out_container) {
  return cmn_widget_upcast_checked(window, CMN_WIDGET_KIND_WINDOW,
                                   (void **)out_container);
}

/**
 * @brief Upcasts a `cmn_vbox_t` to a `cmn_container_t`.
 * @param vbox The vertical box instance.
 * @param out_container Output pointer receiving the container handle.
 * @return CMN_SUCCESS on success, CMN_ERR_INVAL if arguments are NULL.
 */
cmn_error_e cmn_vbox_as_container(cmn_vbox_t *vbox,
                                  cmn_container_t **out_container) {
  return cmn_widget_upcast_checked(vbox, CMN_WIDGET_KIND_VBOX,
                                   (void **)out_container);
}

/**
 * @brief Upcasts a `cmn_hbox_t` to a `cmn_container_t`.
 * @param hbox The horizontal box instance.
 * @param out_container Output pointer receiving the container handle.
 * @return CMN_SUCCESS on success, CMN_ERR_INVAL if arguments are NULL.
 */
cmn_error_e cmn_hbox_as_container(cmn_hbox_t *hbox,
                                  cmn_container_t **out_container) {
  return cmn_widget_upcast_checked(hbox, CMN_WIDGET_KIND_HBOX,
                                   (void **)out_container);
}

/**
 * @brief Upcasts a `cmn_vbox_t` to a `cmn_widget_t`.
 * @param vbox The vertical box instance.
 * @param out_widget Output pointer receiving the widget handle.
 * @return CMN_SUCCESS on success, CMN_ERR_INVAL if arguments are NULL.
 */
cmn_error_e cmn_vbox_as_widget(cmn_vbox_t *vbox, cmn_widget_t **out_widget) {
  return cmn_widget_upcast_checked(vbox, CMN_WIDGET_KIND_VBOX,
                                   (void **)out_widget);
}

/**
 * @brief Upcasts a `cmn_hbox_t` to a `cmn_widget_t`.
 * @param hbox The horizontal box instance.
 * @param out_widget Output pointer receiving the widget handle.
 * @return CMN_SUCCESS on success, CMN_ERR_INVAL if arguments are NULL.
 */
cmn_error_e cmn_hbox_as_widget(cmn_hbox_t *hbox, cmn_widget_t **out_widget) {
  return cmn_widget_upcast_checked(hbox, CMN_WIDGET_KIND_HBOX,
                                   (void **)out_widget);
}

/**
 * @brief Upcasts a `cmn_button_t` to a `cmn_widget_t`.
 * @param button The button instance.
 * @param out_widget Output pointer receiving the widget handle.
 * @return CMN_SUCCESS on success, CMN_ERR_INVAL if arguments are NULL.
 */
cmn_error_e cmn_button_as_widget(cmn_button_t *button,
                                 cmn_widget_t **out_widget) {
  return cmn_widget_upcast_checked(button, CMN_WIDGET_KIND_BUTTON,
                                   (void **)out_widget);
}

/**
 * @brief Upcasts a `cmn_label_t` to a `cmn_widget_t`.
 * @param label The label instance.
 * @param out_widget Output pointer receiving the widget handle.
 * @return CMN_SUCCESS on success, CMN_ERR_INVAL if arguments are NULL.
 */
cmn_error_e cmn_label_as_widget(cmn_label_t *label, cmn_widget_t **out_widget) {
  return cmn_widget_upcast_checked(label, CMN_WIDGET_KIND_LABEL,
                                   (void **)out_widget);
}

/**
 * @brief Upcasts a `cmn_textbox_t` to a `cmn_widget_t`.
 * @param textbox The textbox instance.
 * @param out_widget Output pointer receiving the widget handle.
 * @return CMN_SUCCESS on success, CMN_ERR_INVAL if arguments are NULL.
 */
cmn_error_e cmn_textbox_as_widget(cmn_textbox_t *textbox,
                                  cmn_widget_t **out_widget) {
  return cmn_widget_upcast_checked(textbox, CMN_WIDGET_KIND_TEXTBOX,
                                   (void **)out_widget);
}

/**
 * @brief Upcasts a `cmn_textview_t` to a `cmn_widget_t`.
 * @param textview The textview instance.
 * @param out_widget Output pointer receiving the widget handle.
 * @return CMN_SUCCESS on success, CMN_ERR_INVAL if arguments are NULL.
 */
cmn_error_e cmn_textview_as_widget(cmn_textview_t *textview,
                                   cmn_widget_t **out_widget) {
  return cmn_widget_upcast_checked(textview, CMN_WIDGET_KIND_TEXTVIEW,
                                   (void **)out_widget);
}

/**
 * @brief Upcasts a `cmn_flex_t` to a `cmn_container_t`.
 * @param flex The flex container instance.
 * @param out_container Output pointer receiving the container handle.
 * @return CMN_SUCCESS on success, CMN_ERR_INVAL if arguments are NULL.
 */
cmn_error_e cmn_flex_as_container(cmn_flex_t *flex,
                                  cmn_container_t **out_container) {
  return cmn_widget_upcast_checked(flex, CMN_WIDGET_KIND_FLEX,
                                   (void **)out_container);
}

/**
 * @brief Upcasts a `cmn_flex_t` to a `cmn_widget_t`.
 * @param flex The flex container instance.
 * @param out_widget Output pointer receiving the widget handle.
 * @return CMN_SUCCESS on success, CMN_ERR_INVAL if arguments are NULL.
 */
cmn_error_e cmn_flex_as_widget(cmn_flex_t *flex, cmn_widget_t **out_widget) {
  return cmn_widget_upcast_checked(flex, CMN_WIDGET_KIND_FLEX,
                                   (void **)out_widget);
}

/**
 * @brief Upcasts a `cmn_grid_t` to a `cmn_container_t`.
 * @param grid The grid container instance.
 * @param out_container Output pointer receiving the container handle.
 * @return CMN_SUCCESS on success, CMN_ERR_INVAL if arguments are NULL.
 */
cmn_error_e cmn_grid_as_container(cmn_grid_t *grid,
                                  cmn_container_t **out_container) {
  return cmn_widget_upcast_checked(grid, CMN_WIDGET_KIND_GRID,
                                   (void **)out_container);
}

/**
 * @brief Upcasts a `cmn_grid_t` to a `cmn_widget_t`.
 * @param grid The grid container instance.
 * @param out_widget Output pointer receiving the widget handle.
 * @return CMN_SUCCESS on success, CMN_ERR_INVAL if arguments are NULL.
 */
cmn_error_e cmn_grid_as_widget(cmn_grid_t *grid, cmn_widget_t **out_widget) {
  return cmn_widget_upcast_checked(grid, CMN_WIDGET_KIND_GRID,
                                   (void **)out_widget);
}

/**
 * @brief Sets the explicit or intrinsic bounding rectangle of any widget.
 * @param widget The widget to update.
 * @param bounds The bounding rectangle (`width >= 0`, `height >= 0`).
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_widget_set_bounds(void *widget, cmn_rect_t bounds) {
  cmn_error_e rc;
  if (bounds.width < 0 || bounds.height < 0) {
    return CMN_ERR_INVAL;
  }
  rc = cmn_widget_validate_visual(widget);
  if (rc != CMN_SUCCESS) {
    return rc;
  }
  ((cmn_widget_header_t *)widget)->bounds = bounds;
  return CMN_SUCCESS;
}

/**
 * @brief Gets the current computed or configured bounding rectangle of any
 * widget.
 * @param widget The widget to query.
 * @param out_bounds Output pointer receiving the `cmn_rect_t`.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_widget_get_bounds(const void *widget, cmn_rect_t *out_bounds) {
  cmn_error_e rc;
  if (out_bounds == NULL) {
    return CMN_ERR_INVAL;
  }
  rc = cmn_widget_validate_visual(widget);
  if (rc != CMN_SUCCESS) {
    return rc;
  }
  *out_bounds = ((const cmn_widget_header_t *)widget)->bounds;
  return CMN_SUCCESS;
}

/**
 * @brief Polymorphically destroys any widget handle created by cmn.
 * @param widget Pointer to the widget pointer to destroy and set to NULL.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_widget_destroy(cmn_widget_t **widget) {
  cmn_widget_header_t *hdr;
  if (widget == NULL || *widget == NULL) {
    return CMN_ERR_INVAL;
  }
  hdr = (cmn_widget_header_t *)*widget;
  if (hdr->magic != CMN_WIDGET_MAGIC || hdr->destroy_fn == NULL) {
    return CMN_ERR_INVAL;
  }
  return hdr->destroy_fn((void **)widget);
}

/* --- Cell-Level Widget Controls --- */

/**
 * @brief Sets whether any widget is interactive/enabled.
 * @param widget The widget to modify.
 * @param enabled `CMN_TRUE` to enable, `CMN_FALSE` to disable.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_widget_set_enabled(void *widget, cmn_bool_t enabled) {
  cmn_error_e rc;
  rc = cmn_widget_validate_visual(widget);
  if (rc != CMN_SUCCESS) {
    return rc;
  }
  if ((enabled != CMN_FALSE && enabled != CMN_TRUE)) {
    return CMN_ERR_INVAL;
  }
  ((cmn_widget_header_t *)widget)->enabled = enabled;
  return CMN_SUCCESS;
}

/**
 * @brief Queries whether any widget is interactive/enabled.
 * @param widget The widget to query.
 * @param out_enabled Pointer receiving `CMN_TRUE` if enabled.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_widget_get_enabled(const void *widget,
                                   cmn_bool_t *out_enabled) {
  cmn_error_e rc;
  rc = cmn_widget_validate_visual(widget);
  if (rc != CMN_SUCCESS) {
    return rc;
  }
  if (out_enabled == NULL) {
    return CMN_ERR_INVAL;
  }
  *out_enabled = ((const cmn_widget_header_t *)widget)->enabled;
  return CMN_SUCCESS;
}

/**
 * @brief Sets whether any widget is visible in its layout cell.
 * @param widget The widget to modify.
 * @param visible `CMN_TRUE` to show, `CMN_FALSE` to hide.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_widget_set_visible(void *widget, cmn_bool_t visible) {
  cmn_error_e rc;
  rc = cmn_widget_validate_visual(widget);
  if (rc != CMN_SUCCESS) {
    return rc;
  }
  if ((visible != CMN_FALSE && visible != CMN_TRUE)) {
    return CMN_ERR_INVAL;
  }
  ((cmn_widget_header_t *)widget)->visible = visible;
  return CMN_SUCCESS;
}

/**
 * @brief Queries whether any widget is visible in its layout cell.
 * @param widget The widget to query.
 * @param out_visible Pointer receiving `CMN_TRUE` if visible.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_widget_get_visible(const void *widget,
                                   cmn_bool_t *out_visible) {
  cmn_error_e rc;
  rc = cmn_widget_validate_visual(widget);
  if (rc != CMN_SUCCESS) {
    return rc;
  }
  if (out_visible == NULL) {
    return CMN_ERR_INVAL;
  }
  *out_visible = ((const cmn_widget_header_t *)widget)->visible;
  return CMN_SUCCESS;
}

/**
 * @brief Sets the cell padding edges around any widget.
 * @param widget The widget to modify.
 * @param padding Padding edges (`top >= 0`, `right >= 0`, `bottom >= 0`,
 * `left >= 0`).
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_widget_set_padding(void *widget, cmn_edges_t padding) {
  cmn_error_e rc;
  rc = cmn_widget_validate_visual(widget);
  if (rc != CMN_SUCCESS) {
    return rc;
  }
  if (padding.top < 0 || padding.right < 0 || padding.bottom < 0 ||
      padding.left < 0) {
    return CMN_ERR_INVAL;
  }
  ((cmn_widget_header_t *)widget)->padding = padding;
  return CMN_SUCCESS;
}

/**
 * @brief Gets the cell padding edges around any widget.
 * @param widget The widget to query.
 * @param out_padding Pointer receiving the `cmn_edges_t` padding.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_widget_get_padding(const void *widget,
                                   cmn_edges_t *out_padding) {
  cmn_error_e rc;
  rc = cmn_widget_validate_visual(widget);
  if (rc != CMN_SUCCESS) {
    return rc;
  }
  if (out_padding == NULL) {
    return CMN_ERR_INVAL;
  }
  *out_padding = ((const cmn_widget_header_t *)widget)->padding;
  return CMN_SUCCESS;
}
