#ifndef CMN_WIDGET_VIEWS_H
#define CMN_WIDGET_VIEWS_H

/* clang-format off */
#include "cmn/error.h"
#include "cmn/types.h"
/* clang-format on */

#ifdef __cplusplus
extern "C" {
#endif /* __cplusplus */

/**
 * @file widget_views.h
 * @brief Image views, multi-column table views, custom 2D drawing views, and
 * web views.
 */

/**
 * @ingroup cmn_widget
 * @{
 */

/* --- ImageView --- */

/**
 * @brief Callback function signature for image view click events.
 * @param userdata User data pointer passed when registering the callback.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
typedef cmn_error_e (*cmn_imageview_click_fn)(void *userdata);

/**
 * @brief Creates a new image view widget.
 * @param out_imageview Pointer to store the created image view.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
CMN_NO_DISCARD cmn_error_e
cmn_imageview_create(cmn_imageview_t **out_imageview);

/**
 * @brief Sets the image path or URI displayed by an image view.
 * @param imageview The image view to modify.
 * @param path File path or URI string of the image.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
CMN_NO_DISCARD cmn_error_e
cmn_imageview_set_image_path(cmn_imageview_t *imageview, const char *path);

/**
 * @brief Gets the image path or URI displayed by an image view.
 * @param imageview The image view to query.
 * @param out_path Pointer to store the image path string pointer.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
CMN_NO_DISCARD cmn_error_e cmn_imageview_get_image_path(
    const cmn_imageview_t *imageview, const char **out_path);

/**
 * @brief Sets the scaling mode of an image view.
 * @param imageview The image view to modify.
 * @param scale Scaling mode (`CMN_SCALE_AUTO`, `CMN_SCALE_NONE`,
 * `CMN_SCALE_ASPECT`, `CMN_SCALE_FIT`).
 * @return CMN_SUCCESS on success, error code otherwise.
 */
CMN_NO_DISCARD cmn_error_e cmn_imageview_set_scale(cmn_imageview_t *imageview,
                                                   cmn_scale_mode_e scale);

/**
 * @brief Gets the scaling mode of an image view.
 * @param imageview The image view to query.
 * @param out_scale Pointer to store the scaling mode.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
CMN_NO_DISCARD cmn_error_e cmn_imageview_get_scale(
    const cmn_imageview_t *imageview, cmn_scale_mode_e *out_scale);

/**
 * @brief Sets the click callback for an image view.
 * @param imageview The image view to modify.
 * @param cb Callback function invoked when clicked.
 * @param userdata User data passed to `cb`.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
CMN_NO_DISCARD cmn_error_e cmn_imageview_set_on_click(
    cmn_imageview_t *imageview, cmn_imageview_click_fn cb, void *userdata);

/**
 * @brief Programmatically triggers the click callback of an image view.
 * @param imageview The image view to trigger.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
CMN_NO_DISCARD cmn_error_e
cmn_imageview_trigger_click(cmn_imageview_t *imageview);

/**
 * @brief Upcasts a `cmn_imageview_t` to a `cmn_widget_t`.
 * @param imageview The image view instance.
 * @param out_widget Output pointer receiving the widget handle.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
CMN_NO_DISCARD cmn_error_e cmn_imageview_as_widget(cmn_imageview_t *imageview,
                                                   cmn_widget_t **out_widget);

/**
 * @brief Destroys an image view and frees its memory.
 * @param imageview Pointer to the image view pointer to destroy.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
CMN_NO_DISCARD cmn_error_e cmn_imageview_destroy(cmn_imageview_t **imageview);

/* --- TableView --- */

/**
 * @brief Callback function signature for table view row selection events.
 * @param userdata User data pointer passed when registering the callback.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
typedef cmn_error_e (*cmn_tableview_select_fn)(void *userdata);

/**
 * @brief Creates a new multi-column table view widget.
 * @param out_tableview Pointer to store the created table view.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
CMN_NO_DISCARD cmn_error_e
cmn_tableview_create(cmn_tableview_t **out_tableview);

/**
 * @brief Appends a text column to a table view.
 * @param tableview The table view to modify.
 * @param title Header title for the column.
 * @param width Initial column width in pixels (`> 0`).
 * @return CMN_SUCCESS on success, error code otherwise.
 */
CMN_NO_DISCARD cmn_error_e cmn_tableview_add_column(cmn_tableview_t *tableview,
                                                    const char *title,
                                                    int width);

/**
 * @brief Gets the number of columns in a table view.
 * @param tableview The table view to query.
 * @param out_cols Pointer to store the column count.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
CMN_NO_DISCARD cmn_error_e cmn_tableview_get_column_count(
    const cmn_tableview_t *tableview, uint32_t *out_cols);

/**
 * @brief Gets the header title of a column in a table view.
 * @param tableview The table view to query.
 * @param col Zero-based column index.
 * @param out_title Pointer to store the column title string pointer.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
CMN_NO_DISCARD cmn_error_e cmn_tableview_get_column_title(
    const cmn_tableview_t *tableview, uint32_t col, const char **out_title);

/**
 * @brief Sets the total row count of a table view.
 * @param tableview The table view to modify.
 * @param rows Number of rows.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
CMN_NO_DISCARD cmn_error_e
cmn_tableview_set_row_count(cmn_tableview_t *tableview, uint32_t rows);

/**
 * @brief Gets the total row count of a table view.
 * @param tableview The table view to query.
 * @param out_rows Pointer to store the row count.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
CMN_NO_DISCARD cmn_error_e cmn_tableview_get_row_count(
    const cmn_tableview_t *tableview, uint32_t *out_rows);

/**
 * @brief Sets the text of a cell at `(row, col)` in a table view.
 * @param tableview The table view to modify.
 * @param row Zero-based row index.
 * @param col Zero-based column index.
 * @param text Cell text string.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
CMN_NO_DISCARD cmn_error_e cmn_tableview_set_cell_text(
    cmn_tableview_t *tableview, uint32_t row, uint32_t col, const char *text);

/**
 * @brief Gets the text of a cell at `(row, col)` in a table view.
 * @param tableview The table view to query.
 * @param row Zero-based row index.
 * @param col Zero-based column index.
 * @param out_text Pointer to store the cell text string pointer.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
CMN_NO_DISCARD cmn_error_e
cmn_tableview_get_cell_text(const cmn_tableview_t *tableview, uint32_t row,
                            uint32_t col, const char **out_text);

/**
 * @brief Selects a row in a table view.
 * @param tableview The table view to modify.
 * @param row Zero-based row index.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
CMN_NO_DISCARD cmn_error_e
cmn_tableview_set_selected_row(cmn_tableview_t *tableview, uint32_t row);

/**
 * @brief Gets the currently selected row in a table view.
 * @param tableview The table view to query.
 * @param out_row Pointer to store the selected row index.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
CMN_NO_DISCARD cmn_error_e cmn_tableview_get_selected_row(
    const cmn_tableview_t *tableview, uint32_t *out_row);

/**
 * @brief Sets the row selection callback for a table view.
 * @param tableview The table view to modify.
 * @param cb Callback function invoked when row selection changes.
 * @param userdata User data passed to `cb`.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
CMN_NO_DISCARD cmn_error_e cmn_tableview_set_on_select(
    cmn_tableview_t *tableview, cmn_tableview_select_fn cb, void *userdata);

/**
 * @brief Programmatically triggers the row selection callback of a table view.
 * @param tableview The table view to trigger.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
CMN_NO_DISCARD cmn_error_e
cmn_tableview_trigger_select(cmn_tableview_t *tableview);

/**
 * @brief Upcasts a `cmn_tableview_t` to a `cmn_widget_t`.
 * @param tableview The table view instance.
 * @param out_widget Output pointer receiving the widget handle.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
CMN_NO_DISCARD cmn_error_e cmn_tableview_as_widget(cmn_tableview_t *tableview,
                                                   cmn_widget_t **out_widget);

/**
 * @brief Destroys a table view and frees its memory.
 * @param tableview Pointer to the table view pointer to destroy.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
CMN_NO_DISCARD cmn_error_e cmn_tableview_destroy(cmn_tableview_t **tableview);

/* --- Custom View --- */

/**
 * @brief Callback function signature for custom view draw/click events.
 * @param userdata User data pointer passed when registering the callback.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
typedef cmn_error_e (*cmn_view_event_fn)(void *userdata);

/**
 * @brief Creates a new custom 2D drawing view widget.
 * @param out_view Pointer to store the created custom view.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
CMN_NO_DISCARD cmn_error_e cmn_view_create(cmn_view_t **out_view);

/**
 * @brief Creates a new scrollable custom 2D drawing view widget.
 * @param out_view Pointer to store the created scrollable custom view.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
CMN_NO_DISCARD cmn_error_e cmn_view_create_scroll(cmn_view_t **out_view);

/**
 * @brief Queries whether a custom view is scrollable.
 * @param view The custom view to query.
 * @param out_scrollable Pointer receiving `CMN_TRUE` if scrollable.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
CMN_NO_DISCARD cmn_error_e cmn_view_is_scrollable(const cmn_view_t *view,
                                                  cmn_bool_t *out_scrollable);

/**
 * @brief Sets the virtual content size of a custom view.
 * @param view The custom view to modify.
 * @param width Content width in pixels (`> 0`).
 * @param height Content height in pixels (`> 0`).
 * @return CMN_SUCCESS on success, error code otherwise.
 */
CMN_NO_DISCARD cmn_error_e cmn_view_set_content_size(cmn_view_t *view,
                                                     int width, int height);

/**
 * @brief Gets the virtual content size of a custom view.
 * @param view The custom view to query.
 * @param out_width Pointer to store the content width.
 * @param out_height Pointer to store the content height.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
CMN_NO_DISCARD cmn_error_e cmn_view_get_content_size(const cmn_view_t *view,
                                                     int *out_width,
                                                     int *out_height);

/**
 * @brief Sets the draw callback for a custom view.
 * @param view The custom view to modify.
 * @param cb Callback function invoked on redraw.
 * @param userdata User data passed to `cb`.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
CMN_NO_DISCARD cmn_error_e cmn_view_set_on_draw(cmn_view_t *view,
                                                cmn_view_event_fn cb,
                                                void *userdata);

/**
 * @brief Invalidates a custom view and triggers its draw callback.
 * @param view The custom view to invalidate.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
CMN_NO_DISCARD cmn_error_e cmn_view_invalidate(cmn_view_t *view);

/**
 * @brief Sets the click callback for a custom view.
 * @param view The custom view to modify.
 * @param cb Callback function invoked when clicked.
 * @param userdata User data passed to `cb`.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
CMN_NO_DISCARD cmn_error_e cmn_view_set_on_click(cmn_view_t *view,
                                                 cmn_view_event_fn cb,
                                                 void *userdata);

/**
 * @brief Programmatically triggers the click callback of a custom view.
 * @param view The custom view to trigger.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
CMN_NO_DISCARD cmn_error_e cmn_view_trigger_click(cmn_view_t *view);

/**
 * @brief Upcasts a `cmn_view_t` to a `cmn_widget_t`.
 * @param view The custom view instance.
 * @param out_widget Output pointer receiving the widget handle.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
CMN_NO_DISCARD cmn_error_e cmn_view_as_widget(cmn_view_t *view,
                                              cmn_widget_t **out_widget);

/**
 * @brief Destroys a custom view and frees its memory.
 * @param view Pointer to the custom view pointer to destroy.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
CMN_NO_DISCARD cmn_error_e cmn_view_destroy(cmn_view_t **view);

/* --- WebView --- */

/**
 * @brief Creates a new embedded web browser view widget.
 * @param out_webview Pointer to store the created web view.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
CMN_NO_DISCARD cmn_error_e cmn_webview_create(cmn_webview_t **out_webview);

/**
 * @brief Navigates a web view to the given URL.
 * @param webview The web view to navigate.
 * @param url Target URL string.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
CMN_NO_DISCARD cmn_error_e cmn_webview_navigate(cmn_webview_t *webview,
                                                const char *url);

/**
 * @brief Gets the current URL of a web view.
 * @param webview The web view to query.
 * @param out_url Pointer to store the URL string pointer.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
CMN_NO_DISCARD cmn_error_e cmn_webview_get_url(const cmn_webview_t *webview,
                                               const char **out_url);

/**
 * @brief Loads raw HTML source code into a web view.
 * @param webview The web view to modify.
 * @param html UTF-8 HTML document string.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
CMN_NO_DISCARD cmn_error_e cmn_webview_load_html(cmn_webview_t *webview,
                                                 const char *html);

/**
 * @brief Gets the last loaded HTML source code of a web view.
 * @param webview The web view to query.
 * @param out_html Pointer to store the HTML string pointer.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
CMN_NO_DISCARD cmn_error_e cmn_webview_get_html(const cmn_webview_t *webview,
                                                const char **out_html);

/**
 * @brief Navigates back in the web view history.
 * @param webview The web view to navigate.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
CMN_NO_DISCARD cmn_error_e cmn_webview_go_back(cmn_webview_t *webview);

/**
 * @brief Navigates forward in the web view history.
 * @param webview The web view to navigate.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
CMN_NO_DISCARD cmn_error_e cmn_webview_go_forward(cmn_webview_t *webview);

/**
 * @brief Upcasts a `cmn_webview_t` to a `cmn_widget_t`.
 * @param webview The web view instance.
 * @param out_widget Output pointer receiving the widget handle.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
CMN_NO_DISCARD cmn_error_e cmn_webview_as_widget(cmn_webview_t *webview,
                                                 cmn_widget_t **out_widget);

/**
 * @brief Destroys a web view and frees its memory.
 * @param webview Pointer to the web view pointer to destroy.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
CMN_NO_DISCARD cmn_error_e cmn_webview_destroy(cmn_webview_t **webview);

/* --- Extended TableView Controls --- */

/**
 * @brief Virtualized data provider callback for `cmn_tableview_t`.
 * @param row Zero-based row index requested.
 * @param col Zero-based column index requested.
 * @param out_buf Destination buffer for the cell text.
 * @param buf_size Capacity of `out_buf` in bytes.
 * @param userdata User data pointer passed when registering the callback.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
typedef cmn_error_e (*cmn_tableview_data_fn)(uint32_t row, uint32_t col,
                                             char *out_buf, size_t buf_size,
                                             void *userdata);

/**
 * @brief Registers a virtualized cell data callback on a table view.
 * @param tableview The table view to modify.
 * @param cb Data provider callback invoked when querying virtual cells.
 * @param userdata User data passed to `cb`.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
CMN_NO_DISCARD cmn_error_e cmn_tableview_set_on_data(cmn_tableview_t *tableview,
                                                     cmn_tableview_data_fn cb,
                                                     void *userdata);

/**
 * @brief Sets minimum and maximum width limits for a table column.
 * @param tableview The table view to modify.
 * @param col Zero-based column index.
 * @param min_width Minimum column width in pixels (`>= 0`).
 * @param max_width Maximum column width in pixels (`>= min_width`).
 * @return CMN_SUCCESS on success, error code otherwise.
 */
CMN_NO_DISCARD cmn_error_e cmn_tableview_set_column_limits(
    cmn_tableview_t *tableview, uint32_t col, int min_width, int max_width);

/**
 * @brief Gets the minimum and maximum width limits for a table column.
 * @param tableview The table view to query.
 * @param col Zero-based column index.
 * @param out_min_width Pointer receiving minimum column width.
 * @param out_max_width Pointer receiving maximum column width.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
CMN_NO_DISCARD cmn_error_e
cmn_tableview_get_column_limits(const cmn_tableview_t *tableview, uint32_t col,
                                int *out_min_width, int *out_max_width);

/**
 * @brief Sets the number of frozen leading columns in a table view.
 * @param tableview The table view to modify.
 * @param freeze_cols Number of leading columns to freeze (`<= col_count`).
 * @return CMN_SUCCESS on success, error code otherwise.
 */
CMN_NO_DISCARD cmn_error_e cmn_tableview_set_column_freeze(
    cmn_tableview_t *tableview, uint32_t freeze_cols);

/**
 * @brief Gets the number of frozen leading columns in a table view.
 * @param tableview The table view to query.
 * @param out_freeze_cols Pointer receiving the frozen column count.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
CMN_NO_DISCARD cmn_error_e cmn_tableview_get_column_freeze(
    const cmn_tableview_t *tableview, uint32_t *out_freeze_cols);

/* --- Extended Custom View 2D Drawing & Input Events --- */

/**
 * @brief Records a 2D filled/stroked rectangle command on a custom view.
 * @param view The custom view to draw into.
 * @param rect Rectangle geometry (`width >= 0`, `height >= 0`).
 * @param rgba Packed 32-bit RGBA color.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
CMN_NO_DISCARD cmn_error_e cmn_view_draw_rect(cmn_view_t *view, cmn_rect_t rect,
                                              uint32_t rgba);

/**
 * @brief Records a 2D line segment command on a custom view.
 * @param view The custom view to draw into.
 * @param x0 Start X coordinate.
 * @param y0 Start Y coordinate.
 * @param x1 End X coordinate.
 * @param y1 End Y coordinate.
 * @param rgba Packed 32-bit RGBA color.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
CMN_NO_DISCARD cmn_error_e cmn_view_draw_line(cmn_view_t *view, int x0, int y0,
                                              int x1, int y1, uint32_t rgba);

/**
 * @brief Records a 2D text draw command on a custom view.
 * @param view The custom view to draw into.
 * @param text UTF-8 text string to render.
 * @param x Anchor X coordinate.
 * @param y Anchor Y coordinate.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
CMN_NO_DISCARD cmn_error_e cmn_view_draw_text(cmn_view_t *view,
                                              const char *text, int x, int y);

/**
 * @brief Gets the total number of 2D draw commands recorded on a custom view.
 * @param view The custom view to query.
 * @param out_count Pointer receiving the draw command count.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
CMN_NO_DISCARD cmn_error_e
cmn_view_get_draw_command_count(const cmn_view_t *view, uint32_t *out_count);

/**
 * @brief Sets the mouse wheel callback for a custom view.
 * @param view The custom view to modify.
 * @param cb Callback invoked on wheel scroll.
 * @param userdata User data passed to `cb`.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
CMN_NO_DISCARD cmn_error_e cmn_view_set_on_wheel(cmn_view_t *view,
                                                 cmn_view_event_fn cb,
                                                 void *userdata);

/**
 * @brief Programmatically triggers the wheel callback of a custom view.
 * @param view The custom view to trigger.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
CMN_NO_DISCARD cmn_error_e cmn_view_trigger_wheel(cmn_view_t *view);

/**
 * @brief Sets the mouse drag callback for a custom view.
 * @param view The custom view to modify.
 * @param cb Callback invoked on pointer drag.
 * @param userdata User data passed to `cb`.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
CMN_NO_DISCARD cmn_error_e cmn_view_set_on_drag(cmn_view_t *view,
                                                cmn_view_event_fn cb,
                                                void *userdata);

/**
 * @brief Programmatically triggers the drag callback of a custom view.
 * @param view The custom view to trigger.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
CMN_NO_DISCARD cmn_error_e cmn_view_trigger_drag(cmn_view_t *view);

/**
 * @brief Sets the key-down callback for a custom view.
 * @param view The custom view to modify.
 * @param cb Callback invoked on key press.
 * @param userdata User data passed to `cb`.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
CMN_NO_DISCARD cmn_error_e cmn_view_set_on_key_down(cmn_view_t *view,
                                                    cmn_view_event_fn cb,
                                                    void *userdata);

/**
 * @brief Programmatically triggers the key-down callback of a custom view.
 * @param view The custom view to trigger.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
CMN_NO_DISCARD cmn_error_e cmn_view_trigger_key_down(cmn_view_t *view);

/**
 * @brief Sets the key-up callback for a custom view.
 * @param view The custom view to modify.
 * @param cb Callback invoked on key release.
 * @param userdata User data passed to `cb`.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
CMN_NO_DISCARD cmn_error_e cmn_view_set_on_key_up(cmn_view_t *view,
                                                  cmn_view_event_fn cb,
                                                  void *userdata);

/**
 * @brief Programmatically triggers the key-up callback of a custom view.
 * @param view The custom view to trigger.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
CMN_NO_DISCARD cmn_error_e cmn_view_trigger_key_up(cmn_view_t *view);

/** @} */

#ifdef __cplusplus
}
#endif /* __cplusplus */

#endif /* CMN_WIDGET_VIEWS_H */
