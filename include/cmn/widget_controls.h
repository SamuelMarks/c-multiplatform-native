#ifndef CMN_WIDGET_CONTROLS_H
#define CMN_WIDGET_CONTROLS_H

/* clang-format off */
#include "cmn/error.h"
#include "cmn/types.h"
/* clang-format on */

#ifdef __cplusplus
extern "C" {
#endif /* __cplusplus */

/**
 * @file widget_controls.h
 * @brief Push buttons, static labels, text boxes, rich text views, and line
 * separators.
 */

/**
 * @ingroup cmn_widget
 * @{
 */

/* --- Button --- */

/**
 * @brief Callback function type for button click events.
 * @param userdata User data pointer passed when registering the callback.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
typedef cmn_error_e (*cmn_button_click_fn)(void *userdata);

/**
 * @brief Creates a new button widget.
 * @param out_button Pointer to store the created button.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
CMN_NO_DISCARD cmn_error_e cmn_button_create(cmn_button_t **out_button);

/**
 * @brief Sets the text of a button.
 * @param button The button to modify.
 * @param text The new text string.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
CMN_NO_DISCARD cmn_error_e cmn_button_set_text(cmn_button_t *button,
                                               const char *text);

/**
 * @brief Sets the click callback for a button.
 * @param button The button to modify.
 * @param on_click The callback function.
 * @param userdata User data to pass to the callback.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
CMN_NO_DISCARD cmn_error_e cmn_button_set_on_click(cmn_button_t *button,
                                                   cmn_button_click_fn on_click,
                                                   void *userdata);

/**
 * @brief Programmatically triggers a button's click event.
 * @param button The button to click.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
CMN_NO_DISCARD cmn_error_e cmn_button_trigger_click(cmn_button_t *button);

/**
 * @brief Destroys a button and frees its memory.
 * @param button Pointer to the button pointer to destroy.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
CMN_NO_DISCARD cmn_error_e cmn_button_destroy(cmn_button_t **button);

/* --- Label --- */

/**
 * @brief Creates a new label widget.
 * @param out_label Pointer to store the created label.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
CMN_NO_DISCARD cmn_error_e cmn_label_create(cmn_label_t **out_label);

/**
 * @brief Sets the text of a label.
 * @param label The label to modify.
 * @param text The new text string.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
CMN_NO_DISCARD cmn_error_e cmn_label_set_text(cmn_label_t *label,
                                              const char *text);

/**
 * @brief Destroys a label and frees its memory.
 * @param label Pointer to the label pointer to destroy.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
CMN_NO_DISCARD cmn_error_e cmn_label_destroy(cmn_label_t **label);

/* --- TextBox --- */

/**
 * @brief Creates a new text box widget.
 * @param out_textbox Pointer to store the created text box.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
CMN_NO_DISCARD cmn_error_e cmn_textbox_create(cmn_textbox_t **out_textbox);

/**
 * @brief Sets the text of a text box.
 * @param textbox The text box to modify.
 * @param text The new text string.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
CMN_NO_DISCARD cmn_error_e cmn_textbox_set_text(cmn_textbox_t *textbox,
                                                const char *text);

/**
 * @brief Configures whether a text box masks its characters as a password.
 * @param textbox The text box to modify.
 * @param is_password Non-zero to enable password masking, zero for plain text.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
CMN_NO_DISCARD cmn_error_e cmn_textbox_set_password(cmn_textbox_t *textbox,
                                                    int is_password);

/**
 * @brief Gets the current text of a text box.
 * @param textbox The text box to query.
 * @param out_text Pointer to store the text string pointer.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
CMN_NO_DISCARD cmn_error_e cmn_textbox_get_text(cmn_textbox_t *textbox,
                                                const char **out_text);

/**
 * @brief Destroys a text box and frees its memory.
 * @param textbox Pointer to the text box pointer to destroy.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
CMN_NO_DISCARD cmn_error_e cmn_textbox_destroy(cmn_textbox_t **textbox);

#ifdef CMN_TESTING
/**
 * @brief Sets mock failure state for cmn_textbox_get_text.
 * @param fail Whether to fail (1) or not (0).
 * @return CMN_SUCCESS on success, error code otherwise.
 */
CMN_NO_DISCARD cmn_error_e cmn_mock_textbox_get_text_set(int fail);
#endif

/* --- TextView (Multi-line Scrollable) --- */

/**
 * @brief Creates a new multi-line scrollable text view widget.
 * @param out_textview Pointer to store the created text view.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
CMN_NO_DISCARD cmn_error_e cmn_textview_create(cmn_textview_t **out_textview);

/**
 * @brief Sets the entire text of a text view.
 * @param textview The text view to modify.
 * @param text The new text string.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
CMN_NO_DISCARD cmn_error_e cmn_textview_set_text(cmn_textview_t *textview,
                                                 const char *text);

/**
 * @brief Appends text to the end of a text view and scrolls to the bottom.
 * @param textview The text view to modify.
 * @param text The text string to append.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
CMN_NO_DISCARD cmn_error_e cmn_textview_append_text(cmn_textview_t *textview,
                                                    const char *text);

/**
 * @brief Gets the current text of a text view.
 * @param textview The text view to query.
 * @param out_text Pointer to store the text string pointer.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
CMN_NO_DISCARD cmn_error_e cmn_textview_get_text(cmn_textview_t *textview,
                                                 const char **out_text);

/**
 * @brief Destroys a text view and frees its memory.
 * @param textview Pointer to the text view pointer to destroy.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
CMN_NO_DISCARD cmn_error_e cmn_textview_destroy(cmn_textview_t **textview);

#ifdef CMN_TESTING
/**
 * @brief Sets mock failure state for cmn_textview_get_text.
 * @param fail Whether to fail (1) or not (0).
 * @return CMN_SUCCESS on success, error code otherwise.
 */
CMN_NO_DISCARD cmn_error_e cmn_mock_textview_get_text_set(int fail);
#endif

/* --- Line Separator --- */

/**
 * @brief Creates a horizontal separator line widget.
 * @param out_line Pointer to store the created line widget.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
CMN_NO_DISCARD cmn_error_e cmn_line_create_horizontal(cmn_line_t **out_line);

/**
 * @brief Creates a vertical separator line widget.
 * @param out_line Pointer to store the created line widget.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
CMN_NO_DISCARD cmn_error_e cmn_line_create_vertical(cmn_line_t **out_line);

/**
 * @brief Queries whether a separator line is vertical.
 * @param line The line widget to query.
 * @param out_vertical Pointer receiving `CMN_TRUE` if vertical, `CMN_FALSE` if
 * horizontal.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
CMN_NO_DISCARD cmn_error_e cmn_line_is_vertical(const cmn_line_t *line,
                                                cmn_bool_t *out_vertical);

/**
 * @brief Upcasts a `cmn_line_t` to a `cmn_widget_t`.
 * @param line The line widget instance.
 * @param out_widget Output pointer receiving the widget handle.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
CMN_NO_DISCARD cmn_error_e cmn_line_as_widget(cmn_line_t *line,
                                              cmn_widget_t **out_widget);

/**
 * @brief Destroys a separator line widget and frees its memory.
 * @param line Pointer to the line widget pointer to destroy.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
CMN_NO_DISCARD cmn_error_e cmn_line_destroy(cmn_line_t **line);

/* --- Extended Push Button Controls --- */

/**
 * @brief Sets the hover tooltip text of a push button.
 * @param button The button to modify.
 * @param tooltip UTF-8 tooltip text string.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
CMN_NO_DISCARD cmn_error_e cmn_button_set_tooltip(cmn_button_t *button,
                                                  const char *tooltip);

/**
 * @brief Gets the hover tooltip text of a push button.
 * @param button The button to query.
 * @param out_tooltip Pointer receiving the tooltip string pointer.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
CMN_NO_DISCARD cmn_error_e cmn_button_get_tooltip(const cmn_button_t *button,
                                                  const char **out_tooltip);

/**
 * @brief Sets the icon image path of a push button.
 * @param button The button to modify.
 * @param image_path File path or resource URI of the icon image.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
CMN_NO_DISCARD cmn_error_e cmn_button_set_image(cmn_button_t *button,
                                                const char *image_path);

/**
 * @brief Gets the icon image path of a push button.
 * @param button The button to query.
 * @param out_image_path Pointer receiving the image path string pointer.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
CMN_NO_DISCARD cmn_error_e cmn_button_get_image(const cmn_button_t *button,
                                                const char **out_image_path);

/* --- Extended Label Controls --- */

/**
 * @brief Configures whether a label wraps text across multiple lines.
 * @param label The label to modify.
 * @param multiline `CMN_TRUE` for multi-line wrapping, `CMN_FALSE` for single
 * line.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
CMN_NO_DISCARD cmn_error_e cmn_label_set_multiline(cmn_label_t *label,
                                                   cmn_bool_t multiline);

/**
 * @brief Queries whether a label wraps text across multiple lines.
 * @param label The label to query.
 * @param out_multiline Pointer receiving `CMN_TRUE` if multi-line.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
CMN_NO_DISCARD cmn_error_e cmn_label_get_multiline(const cmn_label_t *label,
                                                   cmn_bool_t *out_multiline);

/**
 * @brief Sets the horizontal text alignment of a label.
 * @param label The label to modify.
 * @param align Text alignment (`CMN_TEXT_ALIGN_LEFT`, `CMN_TEXT_ALIGN_CENTER`,
 * `CMN_TEXT_ALIGN_RIGHT`, `CMN_TEXT_ALIGN_JUSTIFY`).
 * @return CMN_SUCCESS on success, error code otherwise.
 */
CMN_NO_DISCARD cmn_error_e cmn_label_set_align(cmn_label_t *label,
                                               cmn_text_align_e align);

/**
 * @brief Gets the horizontal text alignment of a label.
 * @param label The label to query.
 * @param out_align Pointer receiving the text alignment.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
CMN_NO_DISCARD cmn_error_e cmn_label_get_align(const cmn_label_t *label,
                                               cmn_text_align_e *out_align);

/**
 * @brief Sets the foreground text RGBA color of a label.
 * @param label The label to modify.
 * @param rgba Packed 32-bit RGBA color.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
CMN_NO_DISCARD cmn_error_e cmn_label_set_color(cmn_label_t *label,
                                               uint32_t rgba);

/**
 * @brief Gets the foreground text RGBA color of a label.
 * @param label The label to query.
 * @param out_rgba Pointer receiving the packed 32-bit RGBA color.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
CMN_NO_DISCARD cmn_error_e cmn_label_get_color(const cmn_label_t *label,
                                               uint32_t *out_rgba);

/**
 * @brief Sets the background RGBA color of a label.
 * @param label The label to modify.
 * @param rgba Packed 32-bit RGBA color.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
CMN_NO_DISCARD cmn_error_e cmn_label_set_bgcolor(cmn_label_t *label,
                                                 uint32_t rgba);

/**
 * @brief Gets the background RGBA color of a label.
 * @param label The label to query.
 * @param out_rgba Pointer receiving the packed 32-bit RGBA color.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
CMN_NO_DISCARD cmn_error_e cmn_label_get_bgcolor(const cmn_label_t *label,
                                                 uint32_t *out_rgba);

/* --- Extended TextBox Controls --- */

/**
 * @brief Sets whether a text box is user-editable.
 * @param textbox The text box to modify.
 * @param editable `CMN_TRUE` if editable, `CMN_FALSE` if read-only.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
CMN_NO_DISCARD cmn_error_e cmn_textbox_set_editable(cmn_textbox_t *textbox,
                                                    cmn_bool_t editable);

/**
 * @brief Gets whether a text box is user-editable.
 * @param textbox The text box to query.
 * @param out_editable Pointer receiving `CMN_TRUE` if editable.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
CMN_NO_DISCARD cmn_error_e cmn_textbox_get_editable(
    const cmn_textbox_t *textbox, cmn_bool_t *out_editable);

/**
 * @brief Sets whether a text box automatically selects all text on focus.
 * @param textbox The text box to modify.
 * @param autoselect `CMN_TRUE` to auto-select on focus.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
CMN_NO_DISCARD cmn_error_e cmn_textbox_set_autoselect(cmn_textbox_t *textbox,
                                                      cmn_bool_t autoselect);

/**
 * @brief Gets whether a text box automatically selects all text on focus.
 * @param textbox The text box to query.
 * @param out_autoselect Pointer receiving `CMN_TRUE` if auto-select is active.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
CMN_NO_DISCARD cmn_error_e cmn_textbox_get_autoselect(
    const cmn_textbox_t *textbox, cmn_bool_t *out_autoselect);

/**
 * @brief Selects a character range `[start, end]` in a text box.
 * @param textbox The text box to modify.
 * @param start Selection start character offset (`>= 0`).
 * @param end Selection end character offset (`>= start` or `-1` for end).
 * @return CMN_SUCCESS on success, error code otherwise.
 */
CMN_NO_DISCARD cmn_error_e cmn_textbox_select_range(cmn_textbox_t *textbox,
                                                    int start, int end);

/**
 * @brief Gets the selected character range `[start, end]` of a text box.
 * @param textbox The text box to query.
 * @param out_start Pointer receiving selection start offset.
 * @param out_end Pointer receiving selection end offset.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
CMN_NO_DISCARD cmn_error_e cmn_textbox_get_selection_range(
    const cmn_textbox_t *textbox, int *out_start, int *out_end);

/**
 * @brief Performs a clipboard operation (`copy`, `cut`, `paste`) on a text box.
 * @param textbox The text box to operate on.
 * @param op Clipboard operation (`CMN_CLIPBOARD_COPY`, `CMN_CLIPBOARD_CUT`,
 * `CMN_CLIPBOARD_PASTE`).
 * @return CMN_SUCCESS on success, error code otherwise.
 */
CMN_NO_DISCARD cmn_error_e cmn_textbox_clipboard_ops(cmn_textbox_t *textbox,
                                                     cmn_clipboard_op_e op);

/* --- Extended TextView Rich Formatting Controls --- */

/**
 * @brief Sets the font family, point size, and style mask for a text view.
 * @param textview The text view to modify.
 * @param family Font family name (e.g., `"Menlo"`).
 * @param size Font size in points (`> 0.0`).
 * @param style_mask Bitmask of `cmn_font_style_e` flags.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
CMN_NO_DISCARD cmn_error_e cmn_textview_set_font(cmn_textview_t *textview,
                                                 const char *family,
                                                 double size,
                                                 uint32_t style_mask);

/**
 * @brief Gets the font family, point size, and style mask of a text view.
 * @param textview The text view to query.
 * @param out_family Pointer receiving the font family string pointer.
 * @param out_size Pointer receiving the font size in points.
 * @param out_style_mask Pointer receiving the style bitmask.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
CMN_NO_DISCARD cmn_error_e cmn_textview_get_font(const cmn_textview_t *textview,
                                                 const char **out_family,
                                                 double *out_size,
                                                 uint32_t *out_style_mask);

/**
 * @brief Sets the foreground and background RGBA colors of a text view.
 * @param textview The text view to modify.
 * @param text_rgba Foreground text RGBA color.
 * @param bg_rgba Background RGBA color.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
CMN_NO_DISCARD cmn_error_e cmn_textview_set_colors(cmn_textview_t *textview,
                                                   uint32_t text_rgba,
                                                   uint32_t bg_rgba);

/**
 * @brief Gets the foreground and background RGBA colors of a text view.
 * @param textview The text view to query.
 * @param out_text_rgba Pointer receiving the foreground RGBA color.
 * @param out_bg_rgba Pointer receiving the background RGBA color.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
CMN_NO_DISCARD cmn_error_e
cmn_textview_get_colors(const cmn_textview_t *textview, uint32_t *out_text_rgba,
                        uint32_t *out_bg_rgba);

/**
 * @brief Configures line wrapping on a text view.
 * @param textview The text view to modify.
 * @param wrap `CMN_TRUE` to wrap lines, `CMN_FALSE` for horizontal scrolling.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
CMN_NO_DISCARD cmn_error_e cmn_textview_set_wrap(cmn_textview_t *textview,
                                                 cmn_bool_t wrap);

/**
 * @brief Queries whether line wrapping is enabled on a text view.
 * @param textview The text view to query.
 * @param out_wrap Pointer receiving `CMN_TRUE` if line wrapping is enabled.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
CMN_NO_DISCARD cmn_error_e cmn_textview_get_wrap(const cmn_textview_t *textview,
                                                 cmn_bool_t *out_wrap);

/** @} */

#ifdef __cplusplus
}
#endif /* __cplusplus */

#endif /* CMN_WIDGET_CONTROLS_H */
