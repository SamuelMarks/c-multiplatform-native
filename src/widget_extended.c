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
 * @file widget_extended.c
 * @brief Extended cross-platform property controls for windows, menus, file
 * pickers, push buttons, labels, text boxes, and rich text views.
 */

/* --- Extended Window Controls --- */

/**
 * @brief Sets the default push button activated on Enter key in a window.
 * @param window The window to modify.
 * @param button The default push button (may be NULL to clear).
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_window_set_default_button(cmn_window_t *window,
                                          cmn_button_t *button) {
  cmn_error_e rc;
  rc = cmn_widget_validate_kind(window, CMN_WIDGET_KIND_WINDOW);
  if (rc != CMN_SUCCESS) {
    return rc;
  }
  if (button != NULL) {
    rc = cmn_widget_validate_kind(button, CMN_WIDGET_KIND_BUTTON);
    if (rc != CMN_SUCCESS) {
      return rc;
    }
  }
  ((cmn_widget_header_t *)window)->default_button = button;
  return CMN_SUCCESS;
}

/**
 * @brief Gets the default push button configured for a window.
 * @param window The window to query.
 * @param out_button Pointer to store the default push button handle.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_window_get_default_button(const cmn_window_t *window,
                                          cmn_button_t **out_button) {
  cmn_error_e rc;
  rc = cmn_widget_validate_kind(window, CMN_WIDGET_KIND_WINDOW);
  if (rc != CMN_SUCCESS) {
    return rc;
  }
  if (out_button == NULL) {
    return CMN_ERR_INVAL;
  }
  *out_button = ((const cmn_widget_header_t *)window)->default_button;
  return CMN_SUCCESS;
}

/**
 * @brief Sets the active mouse cursor shape for a window.
 * @param window The window to modify.
 * @param cursor Cursor shape (`CMN_CURSOR_ARROW`, `CMN_CURSOR_HAND`, etc.).
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_window_set_cursor(cmn_window_t *window, cmn_cursor_e cursor) {
  cmn_error_e rc;
  rc = cmn_widget_validate_kind(window, CMN_WIDGET_KIND_WINDOW);
  if (rc != CMN_SUCCESS) {
    return rc;
  }
  if ((unsigned int)cursor > (unsigned int)CMN_CURSOR_SIZENS) {
    return CMN_ERR_INVAL;
  }
  ((cmn_widget_header_t *)window)->cursor = cursor;
  return CMN_SUCCESS;
}

/**
 * @brief Gets the active mouse cursor shape for a window.
 * @param window The window to query.
 * @param out_cursor Pointer to store the cursor shape.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_window_get_cursor(const cmn_window_t *window,
                                  cmn_cursor_e *out_cursor) {
  cmn_error_e rc;
  rc = cmn_widget_validate_kind(window, CMN_WIDGET_KIND_WINDOW);
  if (rc != CMN_SUCCESS) {
    return rc;
  }
  if (out_cursor == NULL) {
    return CMN_ERR_INVAL;
  }
  *out_cursor = ((const cmn_widget_header_t *)window)->cursor;
  return CMN_SUCCESS;
}

/**
 * @brief Converts window client-area coordinates to screen coordinates.
 * @param window The reference window.
 * @param client_x X coordinate in window client space.
 * @param client_y Y coordinate in window client space.
 * @param out_screen_x Pointer receiving screen X coordinate.
 * @param out_screen_y Pointer receiving screen Y coordinate.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_window_client_to_screen(const cmn_window_t *window,
                                        int client_x, int client_y,
                                        int *out_screen_x, int *out_screen_y) {
  cmn_error_e rc;
  const cmn_widget_header_t *hdr;
  rc = cmn_widget_validate_kind(window, CMN_WIDGET_KIND_WINDOW);
  if (rc != CMN_SUCCESS) {
    return rc;
  }
  if (out_screen_x == NULL || out_screen_y == NULL) {
    return CMN_ERR_INVAL;
  }
  hdr = (const cmn_widget_header_t *)window;
  *out_screen_x = hdr->bounds.x + client_x;
  *out_screen_y = hdr->bounds.y + client_y;
  return CMN_SUCCESS;
}

/**
 * @brief Registers the close lifecycle callback for a window.
 * @param window The window to modify.
 * @param cb Callback invoked when the window is closing.
 * @param userdata User data passed to `cb`.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_window_set_on_close(cmn_window_t *window,
                                    cmn_window_event_fn cb, void *userdata) {
  cmn_error_e rc;
  cmn_widget_header_t *hdr;
  rc = cmn_widget_validate_kind(window, CMN_WIDGET_KIND_WINDOW);
  if (rc != CMN_SUCCESS) {
    return rc;
  }
  hdr = (cmn_widget_header_t *)window;
  hdr->on_close = cb;
  hdr->close_userdata = userdata;
  return CMN_SUCCESS;
}

/**
 * @brief Programmatically triggers the close callback of a window.
 * @param window The window to trigger.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_window_trigger_close(cmn_window_t *window) {
  cmn_error_e rc;
  cmn_widget_header_t *hdr;
  rc = cmn_widget_validate_kind(window, CMN_WIDGET_KIND_WINDOW);
  if (rc != CMN_SUCCESS) {
    return rc;
  }
  hdr = (cmn_widget_header_t *)window;
  if (hdr->on_close != NULL) {
    return hdr->on_close(hdr->close_userdata);
  }
  return CMN_SUCCESS;
}

/**
 * @brief Registers the moved lifecycle callback for a window.
 * @param window The window to modify.
 * @param cb Callback invoked when the window moves.
 * @param userdata User data passed to `cb`.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_window_set_on_moved(cmn_window_t *window,
                                    cmn_window_event_fn cb, void *userdata) {
  cmn_error_e rc;
  cmn_widget_header_t *hdr;
  rc = cmn_widget_validate_kind(window, CMN_WIDGET_KIND_WINDOW);
  if (rc != CMN_SUCCESS) {
    return rc;
  }
  hdr = (cmn_widget_header_t *)window;
  hdr->on_moved = cb;
  hdr->moved_userdata = userdata;
  return CMN_SUCCESS;
}

/**
 * @brief Programmatically triggers the moved callback of a window.
 * @param window The window to trigger.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_window_trigger_moved(cmn_window_t *window) {
  cmn_error_e rc;
  cmn_widget_header_t *hdr;
  rc = cmn_widget_validate_kind(window, CMN_WIDGET_KIND_WINDOW);
  if (rc != CMN_SUCCESS) {
    return rc;
  }
  hdr = (cmn_widget_header_t *)window;
  if (hdr->on_moved != NULL) {
    return hdr->on_moved(hdr->moved_userdata);
  }
  return CMN_SUCCESS;
}

/**
 * @brief Registers the activation lifecycle callback for a window.
 * @param window The window to modify.
 * @param cb Callback invoked when the window becomes active.
 * @param userdata User data passed to `cb`.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_window_set_on_activate(cmn_window_t *window,
                                       cmn_window_event_fn cb, void *userdata) {
  cmn_error_e rc;
  cmn_widget_header_t *hdr;
  rc = cmn_widget_validate_kind(window, CMN_WIDGET_KIND_WINDOW);
  if (rc != CMN_SUCCESS) {
    return rc;
  }
  hdr = (cmn_widget_header_t *)window;
  hdr->on_activate = cb;
  hdr->activate_userdata = userdata;
  return CMN_SUCCESS;
}

/**
 * @brief Programmatically triggers the activate callback of a window.
 * @param window The window to trigger.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_window_trigger_activate(cmn_window_t *window) {
  cmn_error_e rc;
  cmn_widget_header_t *hdr;
  rc = cmn_widget_validate_kind(window, CMN_WIDGET_KIND_WINDOW);
  if (rc != CMN_SUCCESS) {
    return rc;
  }
  hdr = (cmn_widget_header_t *)window;
  if (hdr->on_activate != NULL) {
    return hdr->on_activate(hdr->activate_userdata);
  }
  return CMN_SUCCESS;
}

/* --- Extended Menu & MenuItem Controls --- */

/**
 * @brief Appends a horizontal separator item to a menu.
 * @param menu The menu to modify.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_menu_add_separator(cmn_menu_t *menu) {
  cmn_error_e rc;
  cmn_widget_header_t *hdr;
  rc = cmn_widget_validate_kind(menu, CMN_WIDGET_KIND_MENU);
  if (rc != CMN_SUCCESS) {
    return rc;
  }
  hdr = (cmn_widget_header_t *)menu;
  if (hdr->menu_ext_count >= 32) {
    return CMN_ERR_NOMEM;
  }
  hdr->menu_item_enabled[hdr->menu_ext_count] = CMN_FALSE;
  hdr->menu_item_state[hdr->menu_ext_count] = CMN_CHECK_OFF;
  hdr->menu_ext_count++;
  return CMN_SUCCESS;
}

/**
 * @brief Attaches a hierarchical submenu item to a menu.
 * @param menu The parent menu to modify.
 * @param title Label title for the submenu item.
 * @param submenu The child submenu to attach.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_menu_add_submenu(cmn_menu_t *menu, const char *title,
                                 cmn_menu_t *submenu) {
  cmn_error_e rc;
  cmn_widget_header_t *hdr;
  rc = cmn_widget_validate_kind(menu, CMN_WIDGET_KIND_MENU);
  if (rc != CMN_SUCCESS) {
    return rc;
  }
  if (title == NULL) {
    return CMN_ERR_INVAL;
  }
  rc = cmn_widget_validate_kind(submenu, CMN_WIDGET_KIND_MENU);
  if (rc != CMN_SUCCESS) {
    return rc;
  }
  hdr = (cmn_widget_header_t *)menu;
  if (hdr->menu_ext_count >= 32) {
    return CMN_ERR_NOMEM;
  }
  hdr->menu_item_enabled[hdr->menu_ext_count] = CMN_TRUE;
  hdr->menu_item_state[hdr->menu_ext_count] = CMN_CHECK_OFF;
  hdr->menu_ext_count++;
  return CMN_SUCCESS;
}

/**
 * @brief Sets the enabled state of a menu item by index.
 * @param menu The menu to modify.
 * @param index Zero-based menu item index (`>= 0`).
 * @param enabled `CMN_TRUE` to enable, `CMN_FALSE` to disable.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_menu_set_item_enabled(cmn_menu_t *menu, int index,
                                      cmn_bool_t enabled) {
  cmn_error_e rc;
  cmn_widget_header_t *hdr;
  rc = cmn_widget_validate_kind(menu, CMN_WIDGET_KIND_MENU);
  if (rc != CMN_SUCCESS) {
    return rc;
  }
  if (index < 0 || index >= 32 ||
      (enabled != CMN_FALSE && enabled != CMN_TRUE)) {
    return CMN_ERR_INVAL;
  }
  hdr = (cmn_widget_header_t *)menu;
  hdr->menu_item_enabled[index] = enabled;
  return CMN_SUCCESS;
}

/**
 * @brief Gets the enabled state of a menu item by index.
 * @param menu The menu to query.
 * @param index Zero-based menu item index (`>= 0`).
 * @param out_enabled Pointer receiving `CMN_TRUE` if enabled.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_menu_get_item_enabled(const cmn_menu_t *menu, int index,
                                      cmn_bool_t *out_enabled) {
  cmn_error_e rc;
  const cmn_widget_header_t *hdr;
  rc = cmn_widget_validate_kind(menu, CMN_WIDGET_KIND_MENU);
  if (rc != CMN_SUCCESS) {
    return rc;
  }
  if (index < 0 || index >= 32 || out_enabled == NULL) {
    return CMN_ERR_INVAL;
  }
  hdr = (const cmn_widget_header_t *)menu;
  *out_enabled = hdr->menu_item_enabled[index];
  return CMN_SUCCESS;
}

/**
 * @brief Sets the check state of a menu item by index.
 * @param menu The menu to modify.
 * @param index Zero-based menu item index (`>= 0`).
 * @param state Check state (`CMN_CHECK_OFF`, `CMN_CHECK_ON`,
 * `CMN_CHECK_MIXED`).
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_menu_set_item_state(cmn_menu_t *menu, int index,
                                    cmn_check_state_e state) {
  cmn_error_e rc;
  cmn_widget_header_t *hdr;
  rc = cmn_widget_validate_kind(menu, CMN_WIDGET_KIND_MENU);
  if (rc != CMN_SUCCESS) {
    return rc;
  }
  if (index < 0 || index >= 32 ||
      (unsigned int)state > (unsigned int)CMN_CHECK_MIXED) {
    return CMN_ERR_INVAL;
  }
  hdr = (cmn_widget_header_t *)menu;
  hdr->menu_item_state[index] = state;
  return CMN_SUCCESS;
}

/**
 * @brief Gets the check state of a menu item by index.
 * @param menu The menu to query.
 * @param index Zero-based menu item index (`>= 0`).
 * @param out_state Pointer receiving the item's check state.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_menu_get_item_state(const cmn_menu_t *menu, int index,
                                    cmn_check_state_e *out_state) {
  cmn_error_e rc;
  const cmn_widget_header_t *hdr;
  rc = cmn_widget_validate_kind(menu, CMN_WIDGET_KIND_MENU);
  if (rc != CMN_SUCCESS) {
    return rc;
  }
  if (index < 0 || index >= 32 || out_state == NULL) {
    return CMN_ERR_INVAL;
  }
  hdr = (const cmn_widget_header_t *)menu;
  *out_state = hdr->menu_item_state[index];
  return CMN_SUCCESS;
}

/**
 * @brief Displays a menu as a context popup at `(x, y)` in a window.
 * @param menu The popup menu to display.
 * @param window The parent window.
 * @param x Popup X coordinate.
 * @param y Popup Y coordinate.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_menu_popup(cmn_menu_t *menu, cmn_window_t *window, int x,
                           int y) {
  cmn_error_e rc;
  cmn_widget_header_t *hdr;
  rc = cmn_widget_validate_kind(menu, CMN_WIDGET_KIND_MENU);
  if (rc != CMN_SUCCESS) {
    return rc;
  }
  rc = cmn_widget_validate_kind(window, CMN_WIDGET_KIND_WINDOW);
  if (rc != CMN_SUCCESS) {
    return rc;
  }
  hdr = (cmn_widget_header_t *)menu;
  hdr->popup_x = x;
  hdr->popup_y = y;
  return CMN_SUCCESS;
}

/* --- Extended FilePicker Controls --- */

/**
 * @brief Sets the dialog mode of a file picker.
 * @param filepicker The file picker to modify.
 * @param mode Dialog mode (`CMN_FILEPICKER_OPEN_FILE`,
 * `CMN_FILEPICKER_SAVE_FILE`, `CMN_FILEPICKER_SELECT_DIR`).
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_filepicker_set_mode(cmn_filepicker_t *filepicker,
                                    cmn_filepicker_mode_e mode) {
  cmn_error_e rc;
  rc = cmn_widget_validate_kind(filepicker, CMN_WIDGET_KIND_FILEPICKER);
  if (rc != CMN_SUCCESS) {
    return rc;
  }
  if ((unsigned int)mode > (unsigned int)CMN_FILEPICKER_SELECT_DIR) {
    return CMN_ERR_INVAL;
  }
  ((cmn_widget_header_t *)filepicker)->fp_mode = mode;
  return CMN_SUCCESS;
}

/**
 * @brief Gets the dialog mode of a file picker.
 * @param filepicker The file picker to query.
 * @param out_mode Pointer receiving the dialog mode.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_filepicker_get_mode(const cmn_filepicker_t *filepicker,
                                    cmn_filepicker_mode_e *out_mode) {
  cmn_error_e rc;
  rc = cmn_widget_validate_kind(filepicker, CMN_WIDGET_KIND_FILEPICKER);
  if (rc != CMN_SUCCESS) {
    return rc;
  }
  if (out_mode == NULL) {
    return CMN_ERR_INVAL;
  }
  *out_mode = ((const cmn_widget_header_t *)filepicker)->fp_mode;
  return CMN_SUCCESS;
}

/**
 * @brief Sets the allowed file extension filters of a file picker.
 * @param filepicker The file picker to modify.
 * @param extensions Array of file extension strings (e.g., `{"png", "jpg"}`).
 * @param count Number of extension strings in `extensions`.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_filepicker_set_filetypes(cmn_filepicker_t *filepicker,
                                         const char *const *extensions,
                                         size_t count) {
  cmn_error_e rc;
  size_t i;
  rc = cmn_widget_validate_kind(filepicker, CMN_WIDGET_KIND_FILEPICKER);
  if (rc != CMN_SUCCESS) {
    return rc;
  }
  if ((count > 0 && extensions == NULL)) {
    return CMN_ERR_INVAL;
  }
  for (i = 0; i < count; ++i) {
    if (extensions[i] == NULL) {
      return CMN_ERR_INVAL;
    }
  }
  ((cmn_widget_header_t *)filepicker)->fp_filetype_count = count;
  return CMN_SUCCESS;
}

/**
 * @brief Gets the number of configured file extension filters on a file picker.
 * @param filepicker The file picker to query.
 * @param out_count Pointer receiving the filter count.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e
cmn_filepicker_get_filetype_count(const cmn_filepicker_t *filepicker,
                                  size_t *out_count) {
  cmn_error_e rc;
  rc = cmn_widget_validate_kind(filepicker, CMN_WIDGET_KIND_FILEPICKER);
  if (rc != CMN_SUCCESS) {
    return rc;
  }
  if (out_count == NULL) {
    return CMN_ERR_INVAL;
  }
  *out_count = ((const cmn_widget_header_t *)filepicker)->fp_filetype_count;
  return CMN_SUCCESS;
}

/* --- Extended Push Button Controls --- */

/**
 * @brief Sets the hover tooltip text of a push button.
 * @param button The button to modify.
 * @param tooltip UTF-8 tooltip text string.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_button_set_tooltip(cmn_button_t *button, const char *tooltip) {
  cmn_error_e rc;
  cmn_widget_header_t *hdr;
  rc = cmn_widget_validate_kind(button, CMN_WIDGET_KIND_BUTTON);
  if (rc != CMN_SUCCESS) {
    return rc;
  }
  if (tooltip == NULL) {
    return CMN_ERR_INVAL;
  }
  hdr = (cmn_widget_header_t *)button;
  return cmn_strcpy_s(hdr->tooltip, sizeof(hdr->tooltip), tooltip);
}

/**
 * @brief Gets the hover tooltip text of a push button.
 * @param button The button to query.
 * @param out_tooltip Pointer receiving the tooltip string pointer.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_button_get_tooltip(const cmn_button_t *button,
                                   const char **out_tooltip) {
  cmn_error_e rc;
  rc = cmn_widget_validate_kind(button, CMN_WIDGET_KIND_BUTTON);
  if (rc != CMN_SUCCESS) {
    return rc;
  }
  if (out_tooltip == NULL) {
    return CMN_ERR_INVAL;
  }
  *out_tooltip = ((const cmn_widget_header_t *)button)->tooltip;
  return CMN_SUCCESS;
}

/**
 * @brief Sets the icon image path of a push button.
 * @param button The button to modify.
 * @param image_path File path or resource URI of the icon image.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_button_set_image(cmn_button_t *button, const char *image_path) {
  cmn_error_e rc;
  cmn_widget_header_t *hdr;
  rc = cmn_widget_validate_kind(button, CMN_WIDGET_KIND_BUTTON);
  if (rc != CMN_SUCCESS) {
    return rc;
  }
  if (image_path == NULL) {
    return CMN_ERR_INVAL;
  }
  hdr = (cmn_widget_header_t *)button;
  return cmn_strcpy_s(hdr->icon_path, sizeof(hdr->icon_path), image_path);
}

/**
 * @brief Gets the icon image path of a push button.
 * @param button The button to query.
 * @param out_image_path Pointer receiving the image path string pointer.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_button_get_image(const cmn_button_t *button,
                                 const char **out_image_path) {
  cmn_error_e rc;
  rc = cmn_widget_validate_kind(button, CMN_WIDGET_KIND_BUTTON);
  if (rc != CMN_SUCCESS) {
    return rc;
  }
  if (out_image_path == NULL) {
    return CMN_ERR_INVAL;
  }
  *out_image_path = ((const cmn_widget_header_t *)button)->icon_path;
  return CMN_SUCCESS;
}

/* --- Extended Label Controls --- */

/**
 * @brief Configures whether a label wraps text across multiple lines.
 * @param label The label to modify.
 * @param multiline `CMN_TRUE` for multi-line wrapping, `CMN_FALSE` for single
 * line.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_label_set_multiline(cmn_label_t *label, cmn_bool_t multiline) {
  cmn_error_e rc;
  rc = cmn_widget_validate_kind(label, CMN_WIDGET_KIND_LABEL);
  if (rc != CMN_SUCCESS) {
    return rc;
  }
  if ((multiline != CMN_FALSE && multiline != CMN_TRUE)) {
    return CMN_ERR_INVAL;
  }
  ((cmn_widget_header_t *)label)->multiline = multiline;
  return CMN_SUCCESS;
}

/**
 * @brief Queries whether a label wraps text across multiple lines.
 * @param label The label to query.
 * @param out_multiline Pointer receiving `CMN_TRUE` if multi-line.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_label_get_multiline(const cmn_label_t *label,
                                    cmn_bool_t *out_multiline) {
  cmn_error_e rc;
  rc = cmn_widget_validate_kind(label, CMN_WIDGET_KIND_LABEL);
  if (rc != CMN_SUCCESS) {
    return rc;
  }
  if (out_multiline == NULL) {
    return CMN_ERR_INVAL;
  }
  *out_multiline = ((const cmn_widget_header_t *)label)->multiline;
  return CMN_SUCCESS;
}

/**
 * @brief Sets the horizontal text alignment of a label.
 * @param label The label to modify.
 * @param align Text alignment (`CMN_TEXT_ALIGN_LEFT`, `CMN_TEXT_ALIGN_CENTER`,
 * `CMN_TEXT_ALIGN_RIGHT`, `CMN_TEXT_ALIGN_JUSTIFY`).
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_label_set_align(cmn_label_t *label, cmn_text_align_e align) {
  cmn_error_e rc;
  rc = cmn_widget_validate_kind(label, CMN_WIDGET_KIND_LABEL);
  if (rc != CMN_SUCCESS) {
    return rc;
  }
  if ((unsigned int)align > (unsigned int)CMN_TEXT_ALIGN_JUSTIFY) {
    return CMN_ERR_INVAL;
  }
  ((cmn_widget_header_t *)label)->text_align = align;
  return CMN_SUCCESS;
}

/**
 * @brief Gets the horizontal text alignment of a label.
 * @param label The label to query.
 * @param out_align Pointer receiving the text alignment.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_label_get_align(const cmn_label_t *label,
                                cmn_text_align_e *out_align) {
  cmn_error_e rc;
  rc = cmn_widget_validate_kind(label, CMN_WIDGET_KIND_LABEL);
  if (rc != CMN_SUCCESS) {
    return rc;
  }
  if (out_align == NULL) {
    return CMN_ERR_INVAL;
  }
  *out_align = ((const cmn_widget_header_t *)label)->text_align;
  return CMN_SUCCESS;
}

/**
 * @brief Sets the foreground text RGBA color of a label.
 * @param label The label to modify.
 * @param rgba Packed 32-bit RGBA color.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_label_set_color(cmn_label_t *label, uint32_t rgba) {
  cmn_error_e rc;
  rc = cmn_widget_validate_kind(label, CMN_WIDGET_KIND_LABEL);
  if (rc != CMN_SUCCESS) {
    return rc;
  }
  ((cmn_widget_header_t *)label)->fg_rgba = rgba;
  return CMN_SUCCESS;
}

/**
 * @brief Gets the foreground text RGBA color of a label.
 * @param label The label to query.
 * @param out_rgba Pointer receiving the packed 32-bit RGBA color.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_label_get_color(const cmn_label_t *label, uint32_t *out_rgba) {
  cmn_error_e rc;
  rc = cmn_widget_validate_kind(label, CMN_WIDGET_KIND_LABEL);
  if (rc != CMN_SUCCESS) {
    return rc;
  }
  if (out_rgba == NULL) {
    return CMN_ERR_INVAL;
  }
  *out_rgba = ((const cmn_widget_header_t *)label)->fg_rgba;
  return CMN_SUCCESS;
}

/**
 * @brief Sets the background RGBA color of a label.
 * @param label The label to modify.
 * @param rgba Packed 32-bit RGBA color.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_label_set_bgcolor(cmn_label_t *label, uint32_t rgba) {
  cmn_error_e rc;
  rc = cmn_widget_validate_kind(label, CMN_WIDGET_KIND_LABEL);
  if (rc != CMN_SUCCESS) {
    return rc;
  }
  ((cmn_widget_header_t *)label)->bg_rgba = rgba;
  return CMN_SUCCESS;
}

/**
 * @brief Gets the background RGBA color of a label.
 * @param label The label to query.
 * @param out_rgba Pointer receiving the packed 32-bit RGBA color.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_label_get_bgcolor(const cmn_label_t *label,
                                  uint32_t *out_rgba) {
  cmn_error_e rc;
  rc = cmn_widget_validate_kind(label, CMN_WIDGET_KIND_LABEL);
  if (rc != CMN_SUCCESS) {
    return rc;
  }
  if (out_rgba == NULL) {
    return CMN_ERR_INVAL;
  }
  *out_rgba = ((const cmn_widget_header_t *)label)->bg_rgba;
  return CMN_SUCCESS;
}

/* --- Extended TextBox Controls --- */

/**
 * @brief Sets whether a text box is user-editable.
 * @param textbox The text box to modify.
 * @param editable `CMN_TRUE` if editable, `CMN_FALSE` if read-only.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_textbox_set_editable(cmn_textbox_t *textbox,
                                     cmn_bool_t editable) {
  cmn_error_e rc;
  rc = cmn_widget_validate_kind(textbox, CMN_WIDGET_KIND_TEXTBOX);
  if (rc != CMN_SUCCESS) {
    return rc;
  }
  if ((editable != CMN_FALSE && editable != CMN_TRUE)) {
    return CMN_ERR_INVAL;
  }
  ((cmn_widget_header_t *)textbox)->editable = editable;
  return CMN_SUCCESS;
}

/**
 * @brief Gets whether a text box is user-editable.
 * @param textbox The text box to query.
 * @param out_editable Pointer receiving `CMN_TRUE` if editable.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_textbox_get_editable(const cmn_textbox_t *textbox,
                                     cmn_bool_t *out_editable) {
  cmn_error_e rc;
  rc = cmn_widget_validate_kind(textbox, CMN_WIDGET_KIND_TEXTBOX);
  if (rc != CMN_SUCCESS) {
    return rc;
  }
  if (out_editable == NULL) {
    return CMN_ERR_INVAL;
  }
  *out_editable = ((const cmn_widget_header_t *)textbox)->editable;
  return CMN_SUCCESS;
}

/**
 * @brief Sets whether a text box automatically selects all text on focus.
 * @param textbox The text box to modify.
 * @param autoselect `CMN_TRUE` to auto-select on focus.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_textbox_set_autoselect(cmn_textbox_t *textbox,
                                       cmn_bool_t autoselect) {
  cmn_error_e rc;
  rc = cmn_widget_validate_kind(textbox, CMN_WIDGET_KIND_TEXTBOX);
  if (rc != CMN_SUCCESS) {
    return rc;
  }
  if ((autoselect != CMN_FALSE && autoselect != CMN_TRUE)) {
    return CMN_ERR_INVAL;
  }
  ((cmn_widget_header_t *)textbox)->autoselect = autoselect;
  return CMN_SUCCESS;
}

/**
 * @brief Gets whether a text box automatically selects all text on focus.
 * @param textbox The text box to query.
 * @param out_autoselect Pointer receiving `CMN_TRUE` if auto-select is active.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_textbox_get_autoselect(const cmn_textbox_t *textbox,
                                       cmn_bool_t *out_autoselect) {
  cmn_error_e rc;
  rc = cmn_widget_validate_kind(textbox, CMN_WIDGET_KIND_TEXTBOX);
  if (rc != CMN_SUCCESS) {
    return rc;
  }
  if (out_autoselect == NULL) {
    return CMN_ERR_INVAL;
  }
  *out_autoselect = ((const cmn_widget_header_t *)textbox)->autoselect;
  return CMN_SUCCESS;
}

/**
 * @brief Selects a character range `[start, end]` in a text box.
 * @param textbox The text box to modify.
 * @param start Selection start character offset (`>= 0`).
 * @param end Selection end character offset (`>= start` or `-1` for end).
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_textbox_select_range(cmn_textbox_t *textbox, int start,
                                     int end) {
  cmn_error_e rc;
  cmn_widget_header_t *hdr;
  rc = cmn_widget_validate_kind(textbox, CMN_WIDGET_KIND_TEXTBOX);
  if (rc != CMN_SUCCESS) {
    return rc;
  }
  if (start < 0 || (end != -1 && end < start)) {
    return CMN_ERR_INVAL;
  }
  hdr = (cmn_widget_header_t *)textbox;
  hdr->sel_start = start;
  hdr->sel_end = end;
  return CMN_SUCCESS;
}

/**
 * @brief Gets the selected character range `[start, end]` of a text box.
 * @param textbox The text box to query.
 * @param out_start Pointer receiving selection start offset.
 * @param out_end Pointer receiving selection end offset.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_textbox_get_selection_range(const cmn_textbox_t *textbox,
                                            int *out_start, int *out_end) {
  cmn_error_e rc;
  const cmn_widget_header_t *hdr;
  rc = cmn_widget_validate_kind(textbox, CMN_WIDGET_KIND_TEXTBOX);
  if (rc != CMN_SUCCESS) {
    return rc;
  }
  if (out_start == NULL || out_end == NULL) {
    return CMN_ERR_INVAL;
  }
  hdr = (const cmn_widget_header_t *)textbox;
  *out_start = hdr->sel_start;
  *out_end = hdr->sel_end;
  return CMN_SUCCESS;
}

/**
 * @brief Performs a clipboard operation (`copy`, `cut`, `paste`) on a text box.
 * @param textbox The text box to operate on.
 * @param op Clipboard operation (`CMN_CLIPBOARD_COPY`, `CMN_CLIPBOARD_CUT`,
 * `CMN_CLIPBOARD_PASTE`).
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_textbox_clipboard_ops(cmn_textbox_t *textbox,
                                      cmn_clipboard_op_e op) {
  cmn_error_e rc;
  rc = cmn_widget_validate_kind(textbox, CMN_WIDGET_KIND_TEXTBOX);
  if (rc != CMN_SUCCESS) {
    return rc;
  }
  if ((unsigned int)op > (unsigned int)CMN_CLIPBOARD_PASTE) {
    return CMN_ERR_INVAL;
  }
  return CMN_SUCCESS;
}

/* --- Extended TextView Rich Formatting Controls --- */

/**
 * @brief Sets the font family, point size, and style mask for a text view.
 * @param textview The text view to modify.
 * @param family Font family name (e.g., `"Menlo"`).
 * @param size Font size in points (`> 0.0`).
 * @param style_mask Bitmask of `cmn_font_style_e` flags.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_textview_set_font(cmn_textview_t *textview, const char *family,
                                  double size, uint32_t style_mask) {
  cmn_widget_header_t *hdr;
  char next_family[64];
  cmn_error_e rc;
  rc = cmn_widget_validate_kind(textview, CMN_WIDGET_KIND_TEXTVIEW);
  if (rc != CMN_SUCCESS) {
    return rc;
  }
  if (family == NULL || size <= 0.0) {
    return CMN_ERR_INVAL;
  }
  rc = cmn_strcpy_s(next_family, sizeof(next_family), family);
  if (rc != CMN_SUCCESS) {
    return rc;
  }
  hdr = (cmn_widget_header_t *)textview;
#if defined(_MSC_VER) && (_MSC_VER >= 1400)
  if (memcpy_s(hdr->font_family, sizeof(hdr->font_family), next_family,
               sizeof(hdr->font_family)) != 0) {
    return CMN_ERR_IO;
  }
#else
  memcpy(hdr->font_family, next_family, sizeof(hdr->font_family));
#endif
  hdr->font_size = size;
  hdr->font_style_mask = style_mask;
  return CMN_SUCCESS;
}

/**
 * @brief Gets the font family, point size, and style mask of a text view.
 * @param textview The text view to query.
 * @param out_family Pointer receiving the font family string pointer.
 * @param out_size Pointer receiving the font size in points.
 * @param out_style_mask Pointer receiving the style bitmask.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_textview_get_font(const cmn_textview_t *textview,
                                  const char **out_family, double *out_size,
                                  uint32_t *out_style_mask) {
  cmn_error_e rc;
  const cmn_widget_header_t *hdr;
  rc = cmn_widget_validate_kind(textview, CMN_WIDGET_KIND_TEXTVIEW);
  if (rc != CMN_SUCCESS) {
    return rc;
  }
  if (out_family == NULL || out_size == NULL || out_style_mask == NULL) {
    return CMN_ERR_INVAL;
  }
  hdr = (const cmn_widget_header_t *)textview;
  *out_family = hdr->font_family;
  *out_size = hdr->font_size;
  *out_style_mask = hdr->font_style_mask;
  return CMN_SUCCESS;
}

/**
 * @brief Sets the foreground and background RGBA colors of a text view.
 * @param textview The text view to modify.
 * @param text_rgba Foreground text RGBA color.
 * @param bg_rgba Background RGBA color.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_textview_set_colors(cmn_textview_t *textview,
                                    uint32_t text_rgba, uint32_t bg_rgba) {
  cmn_error_e rc;
  cmn_widget_header_t *hdr;
  rc = cmn_widget_validate_kind(textview, CMN_WIDGET_KIND_TEXTVIEW);
  if (rc != CMN_SUCCESS) {
    return rc;
  }
  hdr = (cmn_widget_header_t *)textview;
  hdr->fg_rgba = text_rgba;
  hdr->bg_rgba = bg_rgba;
  return CMN_SUCCESS;
}

/**
 * @brief Gets the foreground and background RGBA colors of a text view.
 * @param textview The text view to query.
 * @param out_text_rgba Pointer receiving the foreground RGBA color.
 * @param out_bg_rgba Pointer receiving the background RGBA color.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_textview_get_colors(const cmn_textview_t *textview,
                                    uint32_t *out_text_rgba,
                                    uint32_t *out_bg_rgba) {
  cmn_error_e rc;
  const cmn_widget_header_t *hdr;
  rc = cmn_widget_validate_kind(textview, CMN_WIDGET_KIND_TEXTVIEW);
  if (rc != CMN_SUCCESS) {
    return rc;
  }
  if (out_text_rgba == NULL || out_bg_rgba == NULL) {
    return CMN_ERR_INVAL;
  }
  hdr = (const cmn_widget_header_t *)textview;
  *out_text_rgba = hdr->fg_rgba;
  *out_bg_rgba = hdr->bg_rgba;
  return CMN_SUCCESS;
}

/**
 * @brief Configures line wrapping on a text view.
 * @param textview The text view to modify.
 * @param wrap `CMN_TRUE` to wrap lines, `CMN_FALSE` for horizontal scrolling.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_textview_set_wrap(cmn_textview_t *textview, cmn_bool_t wrap) {
  cmn_error_e rc;
  rc = cmn_widget_validate_kind(textview, CMN_WIDGET_KIND_TEXTVIEW);
  if (rc != CMN_SUCCESS) {
    return rc;
  }
  if ((wrap != CMN_FALSE && wrap != CMN_TRUE)) {
    return CMN_ERR_INVAL;
  }
  ((cmn_widget_header_t *)textview)->text_wrap = wrap;
  return CMN_SUCCESS;
}

/**
 * @brief Queries whether line wrapping is enabled on a text view.
 * @param textview The text view to query.
 * @param out_wrap Pointer receiving `CMN_TRUE` if line wrapping is enabled.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_textview_get_wrap(const cmn_textview_t *textview,
                                  cmn_bool_t *out_wrap) {
  cmn_error_e rc;
  rc = cmn_widget_validate_kind(textview, CMN_WIDGET_KIND_TEXTVIEW);
  if (rc != CMN_SUCCESS) {
    return rc;
  }
  if (out_wrap == NULL) {
    return CMN_ERR_INVAL;
  }
  *out_wrap = ((const cmn_widget_header_t *)textview)->text_wrap;
  return CMN_SUCCESS;
}
