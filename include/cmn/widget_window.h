#ifndef CMN_WIDGET_WINDOW_H
#define CMN_WIDGET_WINDOW_H

/* clang-format off */
#include "cmn/error.h"
#include "cmn/types.h"
/* clang-format on */

#ifdef __cplusplus
extern "C" {
#endif /* __cplusplus */

/**
 * @file widget_window.h
 * @brief Native windows, modal dialogs, menus, file pickers, and color pickers.
 */

/**
 * @ingroup cmn_widget
 * @{
 */

/* --- Window --- */

/**
 * @brief Window style flags enumeration and bitmask.
 */
typedef enum cmn_window_style_e {
  /** @brief Default titled, resizable, closable window style. */
  CMN_WINDOW_STYLE_DEFAULT = 0,
  /** @brief Frameless borderless window style. */
  CMN_WINDOW_STYLE_FRAMELESS = 1 << 0,
  /** @brief Transparent background window style. */
  CMN_WINDOW_STYLE_TRANSPARENT = 1 << 1
} cmn_window_style_e;

/**
 * @brief Creates a new window for the given application.
 * @param app The application instance.
 * @param out_window Pointer to store the created window.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
CMN_NO_DISCARD cmn_error_e cmn_window_create(cmn_app_t *app,
                                             cmn_window_t **out_window);

/**
 * @brief Sets the title of a window.
 * @param window The window to modify.
 * @param title The new title string (UTF-8).
 * @return CMN_SUCCESS on success, error code otherwise.
 */
CMN_NO_DISCARD cmn_error_e cmn_window_set_title(cmn_window_t *window,
                                                const char *title);

/**
 * @brief Sets the style of a window (e.g., frameless, transparent).
 * @param window The window to modify.
 * @param style Bitmask of `cmn_window_style_e` flags.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
CMN_NO_DISCARD cmn_error_e cmn_window_set_style(cmn_window_t *window,
                                                cmn_window_style_e style);

/**
 * @brief Sets the fullscreen state of a window.
 * @param window The window to modify.
 * @param is_fullscreen `true` (non-zero) for fullscreen, `false` (0) for
 * windowed.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
CMN_NO_DISCARD cmn_error_e cmn_window_set_fullscreen(cmn_window_t *window,
                                                     cmn_bool_t is_fullscreen);

/**
 * @brief Maximizes a window.
 * @param window The window to maximize.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
CMN_NO_DISCARD cmn_error_e cmn_window_maximize(cmn_window_t *window);

/**
 * @brief Minimizes a window.
 * @param window The window to minimize.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
CMN_NO_DISCARD cmn_error_e cmn_window_minimize(cmn_window_t *window);

/**
 * @brief Centers a window on a specific display.
 * @param window The window to center.
 * @param display_index The 0-based index of the display.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
CMN_NO_DISCARD cmn_error_e cmn_window_center_on_display(cmn_window_t *window,
                                                        int display_index);

/**
 * @brief Gets the DPI scale factor for a window.
 * @param window The window to query.
 * @param out_scale Pointer to store the DPI scale factor (e.g., 1.0f, 2.0f).
 * @return CMN_SUCCESS on success, error code otherwise.
 */
CMN_NO_DISCARD cmn_error_e cmn_window_get_dpi_scale(cmn_window_t *window,
                                                    float *out_scale);

/**
 * @brief Gets the number of available displays/monitors.
 * @param out_count Pointer to store the display count.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
CMN_NO_DISCARD cmn_error_e cmn_display_get_count(int *out_count);

/**
 * @brief Shows a window on the screen.
 * @param window The window to show.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
CMN_NO_DISCARD cmn_error_e cmn_window_show(cmn_window_t *window);

/**
 * @brief Destroys a window and frees its memory.
 * @param window Pointer to the window pointer to destroy.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
CMN_NO_DISCARD cmn_error_e cmn_window_destroy(cmn_window_t **window);

/* --- Multiwindow & Dialogs --- */

/**
 * @brief Shows a modal dialog attached to a parent window.
 * @param parent The parent window.
 * @param modal The modal window to show.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
CMN_NO_DISCARD cmn_error_e cmn_dialog_show_modal(cmn_window_t *parent,
                                                 cmn_window_t *modal);

/**
 * @brief Shows a native message box alert.
 * @param title The title of the message box.
 * @param msg The message body of the message box.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
CMN_NO_DISCARD cmn_error_e cmn_message_box_show(const char *title,
                                                const char *msg);

/* --- Menus & System Tray --- */

/** @brief Opaque handle for a menu. */
typedef struct cmn_menu_s cmn_menu_t;
/** @brief Opaque handle for a menu item. */
typedef struct cmn_menu_item_s cmn_menu_item_t;

/**
 * @brief Creates a new menu.
 * @param out_menu Pointer to store the created menu.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
CMN_NO_DISCARD cmn_error_e cmn_menu_create(cmn_menu_t **out_menu);

/**
 * @brief Destroys a menu and frees its memory.
 * @param menu Pointer to the menu pointer to destroy.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
CMN_NO_DISCARD cmn_error_e cmn_menu_destroy(cmn_menu_t **menu);

/**
 * @brief Adds an item to a menu.
 * @param menu The menu to add the item to.
 * @param title The text of the menu item.
 * @param on_click The callback function when the item is clicked.
 * @param userdata User data passed to the callback.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
CMN_NO_DISCARD cmn_error_e cmn_menu_add_item(cmn_menu_t *menu,
                                             const char *title,
                                             cmn_error_e (*on_click)(void *),
                                             void *userdata);

/**
 * @brief Programmatically triggers a menu item's callback by index.
 * @param menu The menu containing the item.
 * @param index The 0-based index of the menu item to trigger.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
CMN_NO_DISCARD cmn_error_e cmn_menu_trigger_item(cmn_menu_t *menu, int index);

/**
 * @brief Sets the main menu bar for a window.
 * @param window The window to set the menu on.
 * @param menu The menu to attach.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
CMN_NO_DISCARD cmn_error_e cmn_window_set_menu(cmn_window_t *window,
                                               cmn_menu_t *menu);

/* --- Native File Picker --- */

/** @brief Opaque handle for a file picker dialog. */
typedef struct cmn_filepicker_s cmn_filepicker_t;

/**
 * @brief Creates a new file picker dialog.
 * @param out_filepicker Pointer to store the created file picker.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
CMN_NO_DISCARD cmn_error_e
cmn_filepicker_create(cmn_filepicker_t **out_filepicker);

/**
 * @brief Shows the file picker dialog and waits for user selection.
 * @param filepicker The file picker to show.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
CMN_NO_DISCARD cmn_error_e
cmn_filepicker_show_dialog(cmn_filepicker_t *filepicker);

/**
 * @brief Gets the selected file path from the file picker.
 * @param filepicker The file picker to query.
 * @param out_path Pointer to store the selected file path string.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
CMN_NO_DISCARD cmn_error_e cmn_filepicker_get_path(cmn_filepicker_t *filepicker,
                                                   const char **out_path);

/**
 * @brief Destroys a file picker and frees its memory.
 * @param filepicker Pointer to the file picker pointer to destroy.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
CMN_NO_DISCARD cmn_error_e
cmn_filepicker_destroy(cmn_filepicker_t **filepicker);

/* --- ColorPicker Dialog --- */

/**
 * @brief Callback function signature for color picker selection events.
 * @param userdata User data pointer passed when registering the callback.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
typedef cmn_error_e (*cmn_colorpicker_change_fn)(void *userdata);

/**
 * @brief Creates a new native color picker dialog.
 * @param out_colorpicker Pointer to store the created color picker.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
CMN_NO_DISCARD cmn_error_e
cmn_colorpicker_create(cmn_colorpicker_t **out_colorpicker);

/**
 * @brief Sets the packed RGBA (`0xRRGGBBAA`) color of a color picker.
 * @param colorpicker The color picker to modify.
 * @param rgba Packed 32-bit RGBA color value.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
CMN_NO_DISCARD cmn_error_e
cmn_colorpicker_set_color(cmn_colorpicker_t *colorpicker, uint32_t rgba);

/**
 * @brief Gets the packed RGBA (`0xRRGGBBAA`) color of a color picker.
 * @param colorpicker The color picker to query.
 * @param out_rgba Pointer to store the packed 32-bit RGBA color value.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
CMN_NO_DISCARD cmn_error_e cmn_colorpicker_get_color(
    const cmn_colorpicker_t *colorpicker, uint32_t *out_rgba);

/**
 * @brief Shows the native color picker dialog.
 * @param colorpicker The color picker dialog to show.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
CMN_NO_DISCARD cmn_error_e
cmn_colorpicker_show_dialog(cmn_colorpicker_t *colorpicker);

/**
 * @brief Sets the color change callback for a color picker.
 * @param colorpicker The color picker to modify.
 * @param cb Callback function invoked when a color is chosen.
 * @param userdata User data passed to `cb`.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
CMN_NO_DISCARD cmn_error_e
cmn_colorpicker_set_on_change(cmn_colorpicker_t *colorpicker,
                              cmn_colorpicker_change_fn cb, void *userdata);

/**
 * @brief Programmatically triggers the color change callback.
 * @param colorpicker The color picker to trigger.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
CMN_NO_DISCARD cmn_error_e
cmn_colorpicker_trigger_change(cmn_colorpicker_t *colorpicker);

/**
 * @brief Destroys a color picker and frees its memory.
 * @param colorpicker Pointer to the color picker pointer to destroy.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
CMN_NO_DISCARD cmn_error_e
cmn_colorpicker_destroy(cmn_colorpicker_t **colorpicker);

/* --- Extended Window Controls --- */

/**
 * @brief Callback function signature for window lifecycle events (`OnClose`,
 * `OnMoved`, `OnActivate`).
 * @param userdata User data pointer passed when registering the callback.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
typedef cmn_error_e (*cmn_window_event_fn)(void *userdata);

/**
 * @brief Sets the default push button activated on Enter key in a window.
 * @param window The window to modify.
 * @param button The default push button (may be NULL to clear).
 * @return CMN_SUCCESS on success, error code otherwise.
 */
CMN_NO_DISCARD cmn_error_e cmn_window_set_default_button(cmn_window_t *window,
                                                         cmn_button_t *button);

/**
 * @brief Gets the default push button configured for a window.
 * @param window The window to query.
 * @param out_button Pointer to store the default push button handle.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
CMN_NO_DISCARD cmn_error_e cmn_window_get_default_button(
    const cmn_window_t *window, cmn_button_t **out_button);

/**
 * @brief Sets the active mouse cursor shape for a window.
 * @param window The window to modify.
 * @param cursor Cursor shape (`CMN_CURSOR_ARROW`, `CMN_CURSOR_HAND`, etc.).
 * @return CMN_SUCCESS on success, error code otherwise.
 */
CMN_NO_DISCARD cmn_error_e cmn_window_set_cursor(cmn_window_t *window,
                                                 cmn_cursor_e cursor);

/**
 * @brief Gets the active mouse cursor shape for a window.
 * @param window The window to query.
 * @param out_cursor Pointer to store the cursor shape.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
CMN_NO_DISCARD cmn_error_e cmn_window_get_cursor(const cmn_window_t *window,
                                                 cmn_cursor_e *out_cursor);

/**
 * @brief Converts window client-area coordinates to screen coordinates.
 * @param window The reference window.
 * @param client_x X coordinate in window client space.
 * @param client_y Y coordinate in window client space.
 * @param out_screen_x Pointer receiving screen X coordinate.
 * @param out_screen_y Pointer receiving screen Y coordinate.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
CMN_NO_DISCARD cmn_error_e
cmn_window_client_to_screen(const cmn_window_t *window, int client_x,
                            int client_y, int *out_screen_x, int *out_screen_y);

/**
 * @brief Registers the close lifecycle callback for a window.
 * @param window The window to modify.
 * @param cb Callback invoked when the window is closing.
 * @param userdata User data passed to `cb`.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
CMN_NO_DISCARD cmn_error_e cmn_window_set_on_close(cmn_window_t *window,
                                                   cmn_window_event_fn cb,
                                                   void *userdata);

/**
 * @brief Programmatically triggers the close callback of a window.
 * @param window The window to trigger.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
CMN_NO_DISCARD cmn_error_e cmn_window_trigger_close(cmn_window_t *window);

/**
 * @brief Registers the moved lifecycle callback for a window.
 * @param window The window to modify.
 * @param cb Callback invoked when the window moves.
 * @param userdata User data passed to `cb`.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
CMN_NO_DISCARD cmn_error_e cmn_window_set_on_moved(cmn_window_t *window,
                                                   cmn_window_event_fn cb,
                                                   void *userdata);

/**
 * @brief Programmatically triggers the moved callback of a window.
 * @param window The window to trigger.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
CMN_NO_DISCARD cmn_error_e cmn_window_trigger_moved(cmn_window_t *window);

/**
 * @brief Registers the activation lifecycle callback for a window.
 * @param window The window to modify.
 * @param cb Callback invoked when the window becomes active.
 * @param userdata User data passed to `cb`.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
CMN_NO_DISCARD cmn_error_e cmn_window_set_on_activate(cmn_window_t *window,
                                                      cmn_window_event_fn cb,
                                                      void *userdata);

/**
 * @brief Programmatically triggers the activate callback of a window.
 * @param window The window to trigger.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
CMN_NO_DISCARD cmn_error_e cmn_window_trigger_activate(cmn_window_t *window);

/* --- Extended Menu & MenuItem Controls --- */

/**
 * @brief Appends a horizontal separator item to a menu.
 * @param menu The menu to modify.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
CMN_NO_DISCARD cmn_error_e cmn_menu_add_separator(cmn_menu_t *menu);

/**
 * @brief Attaches a hierarchical submenu item to a menu.
 * @param menu The parent menu to modify.
 * @param title Label title for the submenu item.
 * @param submenu The child submenu to attach.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
CMN_NO_DISCARD cmn_error_e cmn_menu_add_submenu(cmn_menu_t *menu,
                                                const char *title,
                                                cmn_menu_t *submenu);

/**
 * @brief Sets the enabled state of a menu item by index.
 * @param menu The menu to modify.
 * @param index Zero-based menu item index (`>= 0`).
 * @param enabled `CMN_TRUE` to enable, `CMN_FALSE` to disable.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
CMN_NO_DISCARD cmn_error_e cmn_menu_set_item_enabled(cmn_menu_t *menu,
                                                     int index,
                                                     cmn_bool_t enabled);

/**
 * @brief Gets the enabled state of a menu item by index.
 * @param menu The menu to query.
 * @param index Zero-based menu item index (`>= 0`).
 * @param out_enabled Pointer receiving `CMN_TRUE` if enabled.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
CMN_NO_DISCARD cmn_error_e cmn_menu_get_item_enabled(const cmn_menu_t *menu,
                                                     int index,
                                                     cmn_bool_t *out_enabled);

/**
 * @brief Sets the check state of a menu item by index.
 * @param menu The menu to modify.
 * @param index Zero-based menu item index (`>= 0`).
 * @param state Check state (`CMN_CHECK_OFF`, `CMN_CHECK_ON`,
 * `CMN_CHECK_MIXED`).
 * @return CMN_SUCCESS on success, error code otherwise.
 */
CMN_NO_DISCARD cmn_error_e cmn_menu_set_item_state(cmn_menu_t *menu, int index,
                                                   cmn_check_state_e state);

/**
 * @brief Gets the check state of a menu item by index.
 * @param menu The menu to query.
 * @param index Zero-based menu item index (`>= 0`).
 * @param out_state Pointer receiving the item's check state.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
CMN_NO_DISCARD cmn_error_e cmn_menu_get_item_state(
    const cmn_menu_t *menu, int index, cmn_check_state_e *out_state);

/**
 * @brief Displays a menu as a context popup at `(x, y)` in a window.
 * @param menu The popup menu to display.
 * @param window The parent window.
 * @param x Popup X coordinate.
 * @param y Popup Y coordinate.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
CMN_NO_DISCARD cmn_error_e cmn_menu_popup(cmn_menu_t *menu,
                                          cmn_window_t *window, int x, int y);

/* --- Extended FilePicker Controls --- */

/**
 * @brief Sets the dialog mode of a file picker.
 * @param filepicker The file picker to modify.
 * @param mode Dialog mode (`CMN_FILEPICKER_OPEN_FILE`,
 * `CMN_FILEPICKER_SAVE_FILE`, `CMN_FILEPICKER_SELECT_DIR`).
 * @return CMN_SUCCESS on success, error code otherwise.
 */
CMN_NO_DISCARD cmn_error_e cmn_filepicker_set_mode(cmn_filepicker_t *filepicker,
                                                   cmn_filepicker_mode_e mode);

/**
 * @brief Gets the dialog mode of a file picker.
 * @param filepicker The file picker to query.
 * @param out_mode Pointer receiving the dialog mode.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
CMN_NO_DISCARD cmn_error_e cmn_filepicker_get_mode(
    const cmn_filepicker_t *filepicker, cmn_filepicker_mode_e *out_mode);

/**
 * @brief Sets the allowed file extension filters of a file picker.
 * @param filepicker The file picker to modify.
 * @param extensions Array of file extension strings (e.g., `{"png", "jpg"}`).
 * @param count Number of extension strings in `extensions`.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
CMN_NO_DISCARD cmn_error_e cmn_filepicker_set_filetypes(
    cmn_filepicker_t *filepicker, const char *const *extensions, size_t count);

/**
 * @brief Gets the number of configured file extension filters on a file picker.
 * @param filepicker The file picker to query.
 * @param out_count Pointer receiving the filter count.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
CMN_NO_DISCARD cmn_error_e cmn_filepicker_get_filetype_count(
    const cmn_filepicker_t *filepicker, size_t *out_count);

#ifdef CMN_TESTING
/**
 * @brief Sets mock bypass state for cmn_filepicker_show_dialog.
 * @param bypass 1 to bypass, 0 for normal behavior.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
CMN_NO_DISCARD cmn_error_e cmn_mock_filepicker_show_dialog_set(int bypass);
#endif

/** @} */

#ifdef __cplusplus
}
#endif /* __cplusplus */

#endif /* CMN_WIDGET_WINDOW_H */
