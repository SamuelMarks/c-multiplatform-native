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
 * @file widget_views.c
 * @brief Cross-platform rich media, data table, custom 2D drawing canvas, and
 * embedded web view implementations.
 */

/* --- ImageView --- */

/**
 * @brief Polymorphic destructor adapter for `cmn_imageview_t`.
 * @param ptr Address of the image view pointer.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
static cmn_error_e destroy_imageview_adapter(void **ptr) {
  return cmn_imageview_destroy((cmn_imageview_t **)ptr);
}

/**
 * @brief Creates a new image view widget.
 * @param out_imageview Pointer to store the created image view.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_imageview_create(cmn_imageview_t **out_imageview) {
  return cmn_widget_alloc_and_init(
      sizeof(cmn_imageview_t), CMN_WIDGET_KIND_IMAGEVIEW,
      destroy_imageview_adapter, (void **)out_imageview);
}

/**
 * @brief Sets the image path or URI displayed by an image view.
 * @param imageview The image view to modify.
 * @param path File path or URI string of the image.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_imageview_set_image_path(cmn_imageview_t *imageview,
                                         const char *path) {
  cmn_error_e rc;
  rc = cmn_widget_validate_kind(imageview, CMN_WIDGET_KIND_IMAGEVIEW);
  if (rc != CMN_SUCCESS) {
    return rc;
  }
  if (path == NULL) {
    return CMN_ERR_INVAL;
  }
  return cmn_widget_sync_after_op(
      cmn_strcpy_s(imageview->image_path, sizeof(imageview->image_path), path),
      &imageview->base);
}

/**
 * @brief Gets the image path or URI displayed by an image view.
 * @param imageview The image view to query.
 * @param out_path Pointer to store the image path string pointer.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_imageview_get_image_path(const cmn_imageview_t *imageview,
                                         const char **out_path) {
  cmn_error_e rc;
  rc = cmn_widget_validate_kind(imageview, CMN_WIDGET_KIND_IMAGEVIEW);
  if (rc != CMN_SUCCESS) {
    return rc;
  }
  if (out_path == NULL) {
    return CMN_ERR_INVAL;
  }
  *out_path = imageview->image_path;
  return CMN_SUCCESS;
}

/**
 * @brief Sets the scaling mode of an image view.
 * @param imageview The image view to modify.
 * @param scale Scaling mode (`CMN_SCALE_AUTO`, `CMN_SCALE_NONE`,
 * `CMN_SCALE_ASPECT`, `CMN_SCALE_FIT`).
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_imageview_set_scale(cmn_imageview_t *imageview,
                                    cmn_scale_mode_e scale) {
  cmn_error_e rc;
  rc = cmn_widget_validate_kind(imageview, CMN_WIDGET_KIND_IMAGEVIEW);
  if (rc != CMN_SUCCESS) {
    return rc;
  }
  if ((unsigned int)scale > (unsigned int)CMN_SCALE_FIT) {
    return CMN_ERR_INVAL;
  }
  imageview->scale = scale;
  return cmn_backend_widget_sync(&imageview->base);
}

/**
 * @brief Gets the scaling mode of an image view.
 * @param imageview The image view to query.
 * @param out_scale Pointer to store the scaling mode.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_imageview_get_scale(const cmn_imageview_t *imageview,
                                    cmn_scale_mode_e *out_scale) {
  cmn_error_e rc;
  rc = cmn_widget_validate_kind(imageview, CMN_WIDGET_KIND_IMAGEVIEW);
  if (rc != CMN_SUCCESS) {
    return rc;
  }
  if (out_scale == NULL) {
    return CMN_ERR_INVAL;
  }
  *out_scale = imageview->scale;
  return CMN_SUCCESS;
}

/**
 * @brief Sets the click callback for an image view.
 * @param imageview The image view to modify.
 * @param cb Callback function invoked when clicked.
 * @param userdata User data passed to `cb`.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_imageview_set_on_click(cmn_imageview_t *imageview,
                                       cmn_imageview_click_fn cb,
                                       void *userdata) {
  cmn_error_e rc;
  rc = cmn_widget_validate_kind(imageview, CMN_WIDGET_KIND_IMAGEVIEW);
  if (rc != CMN_SUCCESS) {
    return rc;
  }
  imageview->on_click = cb;
  imageview->userdata = userdata;
  return CMN_SUCCESS;
}

/**
 * @brief Programmatically triggers the click callback of an image view.
 * @param imageview The image view to trigger.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_imageview_trigger_click(cmn_imageview_t *imageview) {
  cmn_error_e rc;
  rc = cmn_widget_validate_kind(imageview, CMN_WIDGET_KIND_IMAGEVIEW);
  if (rc != CMN_SUCCESS) {
    return rc;
  }
  if (imageview->on_click != NULL) {
    return imageview->on_click(imageview->userdata);
  }
  return CMN_SUCCESS;
}

/**
 * @brief Upcasts a `cmn_imageview_t` to a `cmn_widget_t`.
 * @param imageview The image view instance.
 * @param out_widget Output pointer receiving the widget handle.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_imageview_as_widget(cmn_imageview_t *imageview,
                                    cmn_widget_t **out_widget) {
  return cmn_widget_upcast_checked(imageview, CMN_WIDGET_KIND_IMAGEVIEW,
                                   (void **)out_widget);
}

/**
 * @brief Destroys an image view and frees its memory.
 * @param imageview Pointer to the image view pointer to destroy.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_imageview_destroy(cmn_imageview_t **imageview) {
  return cmn_widget_destroy_extended((void **)imageview,
                                     CMN_WIDGET_KIND_IMAGEVIEW);
}

/* --- TableView --- */

/**
 * @brief Polymorphic destructor adapter for `cmn_tableview_t`.
 * @param ptr Address of the table view pointer.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
static cmn_error_e destroy_tableview_adapter(void **ptr) {
  return cmn_tableview_destroy((cmn_tableview_t **)ptr);
}

/**
 * @brief Creates a new multi-column table view widget.
 * @param out_tableview Pointer to store the created table view.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_tableview_create(cmn_tableview_t **out_tableview) {
  return cmn_widget_alloc_and_init(
      sizeof(cmn_tableview_t), CMN_WIDGET_KIND_TABLEVIEW,
      destroy_tableview_adapter, (void **)out_tableview);
}

/**
 * @brief Appends a text column to a table view.
 * @param tableview The table view to modify.
 * @param title Header title for the column.
 * @param width Initial column width in pixels (`> 0`).
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_tableview_add_column(cmn_tableview_t *tableview,
                                     const char *title, int width) {
  uint32_t slot;
  cmn_error_e rc;
  rc = cmn_widget_validate_kind(tableview, CMN_WIDGET_KIND_TABLEVIEW);
  if (rc != CMN_SUCCESS) {
    return rc;
  }
  if (title == NULL || width <= 0) {
    return CMN_ERR_INVAL;
  }
  if (tableview->col_count >= CMN_TABLEVIEW_MAX_COLS) {
    return CMN_ERR_NOMEM;
  }
  slot = tableview->col_count;
  rc = cmn_strcpy_s(tableview->col_titles[slot],
                    sizeof(tableview->col_titles[slot]), title);
  if (rc != CMN_SUCCESS) {
    return rc;
  }
  tableview->col_widths[slot] = width;
  tableview->col_min_widths[slot] = 0;
  tableview->col_max_widths[slot] = width * 4;
  tableview->col_count++;
  return cmn_backend_widget_sync(&tableview->base);
}

/**
 * @brief Gets the number of columns in a table view.
 * @param tableview The table view to query.
 * @param out_cols Pointer to store the column count.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_tableview_get_column_count(const cmn_tableview_t *tableview,
                                           uint32_t *out_cols) {
  cmn_error_e rc;
  rc = cmn_widget_validate_kind(tableview, CMN_WIDGET_KIND_TABLEVIEW);
  if (rc != CMN_SUCCESS) {
    return rc;
  }
  if (out_cols == NULL) {
    return CMN_ERR_INVAL;
  }
  *out_cols = tableview->col_count;
  return CMN_SUCCESS;
}

/**
 * @brief Gets the header title of a column in a table view.
 * @param tableview The table view to query.
 * @param col Zero-based column index.
 * @param out_title Pointer to store the column title string pointer.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_tableview_get_column_title(const cmn_tableview_t *tableview,
                                           uint32_t col,
                                           const char **out_title) {
  cmn_error_e rc;
  rc = cmn_widget_validate_kind(tableview, CMN_WIDGET_KIND_TABLEVIEW);
  if (rc != CMN_SUCCESS) {
    return rc;
  }
  if (out_title == NULL || col >= tableview->col_count) {
    return CMN_ERR_INVAL;
  }
  *out_title = tableview->col_titles[col];
  return CMN_SUCCESS;
}

/**
 * @brief Sets the total row count of a table view.
 * @param tableview The table view to modify.
 * @param rows Number of rows.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_tableview_set_row_count(cmn_tableview_t *tableview,
                                        uint32_t rows) {
  cmn_error_e rc;
  rc = cmn_widget_validate_kind(tableview, CMN_WIDGET_KIND_TABLEVIEW);
  if (rc != CMN_SUCCESS) {
    return rc;
  }
  if (rows > CMN_TABLEVIEW_MAX_ROWS) {
    return CMN_ERR_INVAL;
  }
  tableview->row_count = rows;
  return cmn_backend_widget_sync(&tableview->base);
}

/**
 * @brief Gets the total row count of a table view.
 * @param tableview The table view to query.
 * @param out_rows Pointer to store the row count.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_tableview_get_row_count(const cmn_tableview_t *tableview,
                                        uint32_t *out_rows) {
  cmn_error_e rc;
  rc = cmn_widget_validate_kind(tableview, CMN_WIDGET_KIND_TABLEVIEW);
  if (rc != CMN_SUCCESS) {
    return rc;
  }
  if (out_rows == NULL) {
    return CMN_ERR_INVAL;
  }
  *out_rows = tableview->row_count;
  return CMN_SUCCESS;
}

/**
 * @brief Sets the text of a cell at `(row, col)` in a table view.
 * @param tableview The table view to modify.
 * @param row Zero-based row index.
 * @param col Zero-based column index.
 * @param text Cell text string.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_tableview_set_cell_text(cmn_tableview_t *tableview,
                                        uint32_t row, uint32_t col,
                                        const char *text) {
  cmn_error_e rc;
  rc = cmn_widget_validate_kind(tableview, CMN_WIDGET_KIND_TABLEVIEW);
  if (rc != CMN_SUCCESS) {
    return rc;
  }
  if (text == NULL || row >= tableview->row_count ||
      col >= tableview->col_count) {
    return CMN_ERR_INVAL;
  }
  return cmn_widget_sync_after_op(
      cmn_strcpy_s(tableview->cells[row][col],
                   sizeof(tableview->cells[row][col]), text),
      &tableview->base);
}

/**
 * @brief Gets the text of a cell at `(row, col)` in a table view.
 * @param tableview The table view to query.
 * @param row Zero-based row index.
 * @param col Zero-based column index.
 * @param out_text Pointer to store the cell text string pointer.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_tableview_get_cell_text(const cmn_tableview_t *tableview,
                                        uint32_t row, uint32_t col,
                                        const char **out_text) {
  cmn_error_e rc;
  cmn_tableview_t *mut_tv;
  rc = cmn_widget_validate_kind(tableview, CMN_WIDGET_KIND_TABLEVIEW);
  if (rc != CMN_SUCCESS) {
    return rc;
  }
  if (out_text == NULL || row >= tableview->row_count ||
      col >= tableview->col_count) {
    return CMN_ERR_INVAL;
  }
  mut_tv = (cmn_tableview_t *)tableview;
  if (mut_tv->on_data != NULL) {
    rc =
        mut_tv->on_data(row, col, mut_tv->cells[row][col],
                        sizeof(mut_tv->cells[row][col]), mut_tv->data_userdata);
    if (rc != CMN_SUCCESS) {
      return rc;
    }
  }
  *out_text = tableview->cells[row][col];
  return CMN_SUCCESS;
}

/**
 * @brief Selects a row in a table view.
 * @param tableview The table view to modify.
 * @param row Zero-based row index.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_tableview_set_selected_row(cmn_tableview_t *tableview,
                                           uint32_t row) {
  cmn_error_e rc;
  rc = cmn_widget_validate_kind(tableview, CMN_WIDGET_KIND_TABLEVIEW);
  if (rc != CMN_SUCCESS) {
    return rc;
  }
  if (row >= tableview->row_count) {
    return CMN_ERR_INVAL;
  }
  tableview->selected_row = row;
  return cmn_backend_widget_sync(&tableview->base);
}

/**
 * @brief Gets the currently selected row in a table view.
 * @param tableview The table view to query.
 * @param out_row Pointer to store the selected row index.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_tableview_get_selected_row(const cmn_tableview_t *tableview,
                                           uint32_t *out_row) {
  cmn_error_e rc;
  rc = cmn_widget_validate_kind(tableview, CMN_WIDGET_KIND_TABLEVIEW);
  if (rc != CMN_SUCCESS) {
    return rc;
  }
  if (out_row == NULL) {
    return CMN_ERR_INVAL;
  }
  *out_row = tableview->selected_row;
  return CMN_SUCCESS;
}

/**
 * @brief Sets the row selection callback for a table view.
 * @param tableview The table view to modify.
 * @param cb Callback function invoked when row selection changes.
 * @param userdata User data passed to `cb`.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_tableview_set_on_select(cmn_tableview_t *tableview,
                                        cmn_tableview_select_fn cb,
                                        void *userdata) {
  cmn_error_e rc;
  rc = cmn_widget_validate_kind(tableview, CMN_WIDGET_KIND_TABLEVIEW);
  if (rc != CMN_SUCCESS) {
    return rc;
  }
  tableview->on_select = cb;
  tableview->userdata = userdata;
  return CMN_SUCCESS;
}

/**
 * @brief Programmatically triggers the row selection callback of a table view.
 * @param tableview The table view to trigger.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_tableview_trigger_select(cmn_tableview_t *tableview) {
  cmn_error_e rc;
  rc = cmn_widget_validate_kind(tableview, CMN_WIDGET_KIND_TABLEVIEW);
  if (rc != CMN_SUCCESS) {
    return rc;
  }
  if (tableview->on_select != NULL) {
    return tableview->on_select(tableview->userdata);
  }
  return CMN_SUCCESS;
}

/**
 * @brief Upcasts a `cmn_tableview_t` to a `cmn_widget_t`.
 * @param tableview The table view instance.
 * @param out_widget Output pointer receiving the widget handle.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_tableview_as_widget(cmn_tableview_t *tableview,
                                    cmn_widget_t **out_widget) {
  return cmn_widget_upcast_checked(tableview, CMN_WIDGET_KIND_TABLEVIEW,
                                   (void **)out_widget);
}

/**
 * @brief Destroys a table view and frees its memory.
 * @param tableview Pointer to the table view pointer to destroy.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_tableview_destroy(cmn_tableview_t **tableview) {
  return cmn_widget_destroy_extended((void **)tableview,
                                     CMN_WIDGET_KIND_TABLEVIEW);
}

/* --- Custom View --- */

/**
 * @brief Polymorphic destructor adapter for `cmn_view_t`.
 * @param ptr Address of the custom view pointer.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
static cmn_error_e destroy_view_adapter(void **ptr) {
  return cmn_view_destroy((cmn_view_t **)ptr);
}

/**
 * @brief Creates a new custom 2D drawing view widget.
 * @param out_view Pointer to store the created custom view.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_view_create(cmn_view_t **out_view) {
  cmn_error_e rc;
  rc = cmn_widget_alloc_and_init(sizeof(cmn_view_t), CMN_WIDGET_KIND_VIEW,
                                 destroy_view_adapter, (void **)out_view);
  if (rc != CMN_SUCCESS) {
    return rc;
  }
  (*out_view)->content_width = 360;
  (*out_view)->content_height = 140;
  return CMN_SUCCESS;
}

/**
 * @brief Creates a new scrollable custom 2D drawing view widget.
 * @param out_view Pointer to store the created scrollable custom view.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_view_create_scroll(cmn_view_t **out_view) {
  cmn_error_e rc;
  rc = cmn_view_create(out_view);
  if (rc != CMN_SUCCESS) {
    return rc;
  }
  (*out_view)->scrollable = CMN_TRUE;
  return cmn_backend_widget_sync(&(*out_view)->base);
}

/**
 * @brief Queries whether a custom view is scrollable.
 * @param view The custom view to query.
 * @param out_scrollable Pointer receiving `CMN_TRUE` if scrollable.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_view_is_scrollable(const cmn_view_t *view,
                                   cmn_bool_t *out_scrollable) {
  cmn_error_e rc;
  rc = cmn_widget_validate_kind(view, CMN_WIDGET_KIND_VIEW);
  if (rc != CMN_SUCCESS) {
    return rc;
  }
  if (out_scrollable == NULL) {
    return CMN_ERR_INVAL;
  }
  *out_scrollable = view->scrollable;
  return CMN_SUCCESS;
}

/**
 * @brief Sets the virtual content size of a custom view.
 * @param view The custom view to modify.
 * @param width Content width in pixels (`> 0`).
 * @param height Content height in pixels (`> 0`).
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_view_set_content_size(cmn_view_t *view, int width, int height) {
  cmn_error_e rc;
  rc = cmn_widget_validate_kind(view, CMN_WIDGET_KIND_VIEW);
  if (rc != CMN_SUCCESS) {
    return rc;
  }
  if (width <= 0 || height <= 0) {
    return CMN_ERR_INVAL;
  }
  view->content_width = width;
  view->content_height = height;
  return cmn_backend_widget_sync(&view->base);
}

/**
 * @brief Gets the virtual content size of a custom view.
 * @param view The custom view to query.
 * @param out_width Pointer to store the content width.
 * @param out_height Pointer to store the content height.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_view_get_content_size(const cmn_view_t *view, int *out_width,
                                      int *out_height) {
  cmn_error_e rc;
  rc = cmn_widget_validate_kind(view, CMN_WIDGET_KIND_VIEW);
  if (rc != CMN_SUCCESS) {
    return rc;
  }
  if (out_width == NULL || out_height == NULL) {
    return CMN_ERR_INVAL;
  }
  *out_width = view->content_width;
  *out_height = view->content_height;
  return CMN_SUCCESS;
}

/**
 * @brief Sets the draw callback for a custom view.
 * @param view The custom view to modify.
 * @param cb Callback function invoked on redraw.
 * @param userdata User data passed to `cb`.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_view_set_on_draw(cmn_view_t *view, cmn_view_event_fn cb,
                                 void *userdata) {
  cmn_error_e rc;
  rc = cmn_widget_validate_kind(view, CMN_WIDGET_KIND_VIEW);
  if (rc != CMN_SUCCESS) {
    return rc;
  }
  view->on_draw = cb;
  view->draw_userdata = userdata;
  return CMN_SUCCESS;
}

/**
 * @brief Invalidates a custom view and triggers its draw callback.
 * @param view The custom view to invalidate.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_view_invalidate(cmn_view_t *view) {
  cmn_error_e rc;
  rc = cmn_widget_validate_kind(view, CMN_WIDGET_KIND_VIEW);
  if (rc != CMN_SUCCESS) {
    return rc;
  }
  if (view->on_draw != NULL) {
    return cmn_widget_fire_cb_after_sync(cmn_backend_widget_sync(&view->base),
                                         view->on_draw, view->draw_userdata);
  }
  return cmn_backend_widget_sync(&view->base);
}

/**
 * @brief Sets the click callback for a custom view.
 * @param view The custom view to modify.
 * @param cb Callback function invoked when clicked.
 * @param userdata User data passed to `cb`.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_view_set_on_click(cmn_view_t *view, cmn_view_event_fn cb,
                                  void *userdata) {
  cmn_error_e rc;
  rc = cmn_widget_validate_kind(view, CMN_WIDGET_KIND_VIEW);
  if (rc != CMN_SUCCESS) {
    return rc;
  }
  view->on_click = cb;
  view->click_userdata = userdata;
  return CMN_SUCCESS;
}

/**
 * @brief Programmatically triggers the click callback of a custom view.
 * @param view The custom view to trigger.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_view_trigger_click(cmn_view_t *view) {
  cmn_error_e rc;
  rc = cmn_widget_validate_kind(view, CMN_WIDGET_KIND_VIEW);
  if (rc != CMN_SUCCESS) {
    return rc;
  }
  if (view->on_click != NULL) {
    return view->on_click(view->click_userdata);
  }
  return CMN_SUCCESS;
}

/**
 * @brief Upcasts a `cmn_view_t` to a `cmn_widget_t`.
 * @param view The custom view instance.
 * @param out_widget Output pointer receiving the widget handle.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_view_as_widget(cmn_view_t *view, cmn_widget_t **out_widget) {
  return cmn_widget_upcast_checked(view, CMN_WIDGET_KIND_VIEW,
                                   (void **)out_widget);
}

/**
 * @brief Destroys a custom view and frees its memory.
 * @param view Pointer to the custom view pointer to destroy.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_view_destroy(cmn_view_t **view) {
  return cmn_widget_destroy_extended((void **)view, CMN_WIDGET_KIND_VIEW);
}

/* --- WebView --- */

/**
 * @brief Polymorphic destructor adapter for `cmn_webview_t`.
 * @param ptr Address of the web view pointer.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
static cmn_error_e destroy_webview_adapter(void **ptr) {
  return cmn_webview_destroy((cmn_webview_t **)ptr);
}

/**
 * @brief Creates a new embedded web browser view widget.
 * @param out_webview Pointer to store the created web view.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_webview_create(cmn_webview_t **out_webview) {
  return cmn_widget_alloc_and_init(
      sizeof(cmn_webview_t), CMN_WIDGET_KIND_WEBVIEW, destroy_webview_adapter,
      (void **)out_webview);
}

/**
 * @brief Navigates a web view to the given URL.
 * @param webview The web view to navigate.
 * @param url Target URL string.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_webview_navigate(cmn_webview_t *webview, const char *url) {
  char next_url[512];
  cmn_error_e rc;
  rc = cmn_widget_validate_kind(webview, CMN_WIDGET_KIND_WEBVIEW);
  if (rc != CMN_SUCCESS) {
    return rc;
  }
  if (url == NULL) {
    return CMN_ERR_INVAL;
  }
  rc = cmn_strcpy_s(next_url, sizeof(next_url), url);
  if (rc != CMN_SUCCESS) {
    return rc;
  }
#if defined(_MSC_VER) && (_MSC_VER >= 1400)
  if (memcpy_s(webview->prev_url, sizeof(webview->prev_url), webview->url,
               sizeof(webview->prev_url)) != 0 ||
      memcpy_s(webview->url, sizeof(webview->url), next_url,
               sizeof(webview->url)) != 0) {
    return CMN_ERR_IO;
  }
#else
  memcpy(webview->prev_url, webview->url, sizeof(webview->prev_url));
  memcpy(webview->url, next_url, sizeof(webview->url));
#endif
  return cmn_backend_widget_sync(&webview->base);
}

/**
 * @brief Gets the current URL of a web view.
 * @param webview The web view to query.
 * @param out_url Pointer to store the URL string pointer.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_webview_get_url(const cmn_webview_t *webview,
                                const char **out_url) {
  cmn_error_e rc;
  rc = cmn_widget_validate_kind(webview, CMN_WIDGET_KIND_WEBVIEW);
  if (rc != CMN_SUCCESS) {
    return rc;
  }
  if (out_url == NULL) {
    return CMN_ERR_INVAL;
  }
  *out_url = webview->url;
  return CMN_SUCCESS;
}

/**
 * @brief Loads raw HTML source code into a web view.
 * @param webview The web view to modify.
 * @param html UTF-8 HTML document string.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_webview_load_html(cmn_webview_t *webview, const char *html) {
  cmn_error_e rc;
  rc = cmn_widget_validate_kind(webview, CMN_WIDGET_KIND_WEBVIEW);
  if (rc != CMN_SUCCESS) {
    return rc;
  }
  if (html == NULL) {
    return CMN_ERR_INVAL;
  }
  return cmn_widget_sync_after_op(
      cmn_strcpy_s(webview->html, sizeof(webview->html), html), &webview->base);
}

/**
 * @brief Gets the last loaded HTML source code of a web view.
 * @param webview The web view to query.
 * @param out_html Pointer to store the HTML string pointer.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_webview_get_html(const cmn_webview_t *webview,
                                 const char **out_html) {
  cmn_error_e rc;
  rc = cmn_widget_validate_kind(webview, CMN_WIDGET_KIND_WEBVIEW);
  if (rc != CMN_SUCCESS) {
    return rc;
  }
  if (out_html == NULL) {
    return CMN_ERR_INVAL;
  }
  *out_html = webview->html;
  return CMN_SUCCESS;
}

/**
 * @brief Navigates back in the web view history.
 * @param webview The web view to navigate.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_webview_go_back(cmn_webview_t *webview) {
  cmn_error_e rc;
  rc = cmn_widget_validate_kind(webview, CMN_WIDGET_KIND_WEBVIEW);
  if (rc != CMN_SUCCESS) {
    return rc;
  }
  if (webview->prev_url[0] != '\0') {
#if defined(_MSC_VER) && (_MSC_VER >= 1400)
    if (memcpy_s(webview->next_url, sizeof(webview->next_url), webview->url,
                 sizeof(webview->next_url)) != 0 ||
        memcpy_s(webview->url, sizeof(webview->url), webview->prev_url,
                 sizeof(webview->url)) != 0) {
      return CMN_ERR_IO;
    }
#else
    memcpy(webview->next_url, webview->url, sizeof(webview->next_url));
    memcpy(webview->url, webview->prev_url, sizeof(webview->url));
#endif
  }
  return cmn_backend_widget_sync(&webview->base);
}

/**
 * @brief Navigates forward in the web view history.
 * @param webview The web view to navigate.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_webview_go_forward(cmn_webview_t *webview) {
  cmn_error_e rc;
  rc = cmn_widget_validate_kind(webview, CMN_WIDGET_KIND_WEBVIEW);
  if (rc != CMN_SUCCESS) {
    return rc;
  }
  if (webview->next_url[0] != '\0') {
#if defined(_MSC_VER) && (_MSC_VER >= 1400)
    if (memcpy_s(webview->prev_url, sizeof(webview->prev_url), webview->url,
                 sizeof(webview->prev_url)) != 0 ||
        memcpy_s(webview->url, sizeof(webview->url), webview->next_url,
                 sizeof(webview->url)) != 0) {
      return CMN_ERR_IO;
    }
#else
    memcpy(webview->prev_url, webview->url, sizeof(webview->prev_url));
    memcpy(webview->url, webview->next_url, sizeof(webview->url));
#endif
  }
  return cmn_backend_widget_sync(&webview->base);
}

/**
 * @brief Upcasts a `cmn_webview_t` to a `cmn_widget_t`.
 * @param webview The web view instance.
 * @param out_widget Output pointer receiving the widget handle.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_webview_as_widget(cmn_webview_t *webview,
                                  cmn_widget_t **out_widget) {
  return cmn_widget_upcast_checked(webview, CMN_WIDGET_KIND_WEBVIEW,
                                   (void **)out_widget);
}

/**
 * @brief Destroys a web view and frees its memory.
 * @param webview Pointer to the web view pointer to destroy.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_webview_destroy(cmn_webview_t **webview) {
  return cmn_widget_destroy_extended((void **)webview, CMN_WIDGET_KIND_WEBVIEW);
}

/* --- Extended TableView Controls --- */

/**
 * @brief Registers a virtualized cell data callback on a table view.
 * @param tableview The table view to modify.
 * @param cb Data provider callback invoked when querying virtual cells.
 * @param userdata User data passed to `cb`.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_tableview_set_on_data(cmn_tableview_t *tableview,
                                      cmn_tableview_data_fn cb,
                                      void *userdata) {
  cmn_error_e rc;
  rc = cmn_widget_validate_kind(tableview, CMN_WIDGET_KIND_TABLEVIEW);
  if (rc != CMN_SUCCESS) {
    return rc;
  }
  tableview->on_data = cb;
  tableview->data_userdata = userdata;
  return CMN_SUCCESS;
}

/**
 * @brief Sets minimum and maximum width limits for a table column.
 * @param tableview The table view to modify.
 * @param col Zero-based column index.
 * @param min_width Minimum column width in pixels (`>= 0`).
 * @param max_width Maximum column width in pixels (`>= min_width`).
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_tableview_set_column_limits(cmn_tableview_t *tableview,
                                            uint32_t col, int min_width,
                                            int max_width) {
  cmn_error_e rc;
  rc = cmn_widget_validate_kind(tableview, CMN_WIDGET_KIND_TABLEVIEW);
  if (rc != CMN_SUCCESS) {
    return rc;
  }
  if (col >= tableview->col_count || min_width < 0 || max_width < min_width) {
    return CMN_ERR_INVAL;
  }
  tableview->col_min_widths[col] = min_width;
  tableview->col_max_widths[col] = max_width;
  return cmn_backend_widget_sync(&tableview->base);
}

/**
 * @brief Gets the minimum and maximum width limits for a table column.
 * @param tableview The table view to query.
 * @param col Zero-based column index.
 * @param out_min_width Pointer receiving minimum column width.
 * @param out_max_width Pointer receiving maximum column width.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_tableview_get_column_limits(const cmn_tableview_t *tableview,
                                            uint32_t col, int *out_min_width,
                                            int *out_max_width) {
  cmn_error_e rc;
  rc = cmn_widget_validate_kind(tableview, CMN_WIDGET_KIND_TABLEVIEW);
  if (rc != CMN_SUCCESS) {
    return rc;
  }
  if (col >= tableview->col_count || out_min_width == NULL ||
      out_max_width == NULL) {
    return CMN_ERR_INVAL;
  }
  *out_min_width = tableview->col_min_widths[col];
  *out_max_width = tableview->col_max_widths[col];
  return CMN_SUCCESS;
}

/**
 * @brief Sets the number of frozen leading columns in a table view.
 * @param tableview The table view to modify.
 * @param freeze_cols Number of leading columns to freeze (`<= col_count`).
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_tableview_set_column_freeze(cmn_tableview_t *tableview,
                                            uint32_t freeze_cols) {
  cmn_error_e rc;
  rc = cmn_widget_validate_kind(tableview, CMN_WIDGET_KIND_TABLEVIEW);
  if (rc != CMN_SUCCESS) {
    return rc;
  }
  if (freeze_cols > tableview->col_count) {
    return CMN_ERR_INVAL;
  }
  tableview->freeze_cols = freeze_cols;
  return cmn_backend_widget_sync(&tableview->base);
}

/**
 * @brief Gets the number of frozen leading columns in a table view.
 * @param tableview The table view to query.
 * @param out_freeze_cols Pointer receiving the frozen column count.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_tableview_get_column_freeze(const cmn_tableview_t *tableview,
                                            uint32_t *out_freeze_cols) {
  cmn_error_e rc;
  rc = cmn_widget_validate_kind(tableview, CMN_WIDGET_KIND_TABLEVIEW);
  if (rc != CMN_SUCCESS) {
    return rc;
  }
  if (out_freeze_cols == NULL) {
    return CMN_ERR_INVAL;
  }
  *out_freeze_cols = tableview->freeze_cols;
  return CMN_SUCCESS;
}

/* --- Extended Custom View 2D Drawing & Input Events --- */

/**
 * @brief Records a 2D filled/stroked rectangle command on a custom view.
 * @param view The custom view to draw into.
 * @param rect Rectangle geometry (`width >= 0`, `height >= 0`).
 * @param rgba Packed 32-bit RGBA color.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_view_draw_rect(cmn_view_t *view, cmn_rect_t rect,
                               uint32_t rgba) {
  cmn_error_e rc;
  rc = cmn_widget_validate_kind(view, CMN_WIDGET_KIND_VIEW);
  if (rc != CMN_SUCCESS) {
    return rc;
  }
  if (rect.width < 0 || rect.height < 0) {
    return CMN_ERR_INVAL;
  }
  view->last_rect = rect;
  view->last_rgba = rgba;
  view->draw_cmd_count++;
  return CMN_SUCCESS;
}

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
cmn_error_e cmn_view_draw_line(cmn_view_t *view, int x0, int y0, int x1, int y1,
                               uint32_t rgba) {
  cmn_error_e rc;
  rc = cmn_widget_validate_kind(view, CMN_WIDGET_KIND_VIEW);
  if (rc != CMN_SUCCESS) {
    return rc;
  }
  view->last_x0 = x0;
  view->last_y0 = y0;
  view->last_x1 = x1;
  view->last_y1 = y1;
  view->last_rgba = rgba;
  view->draw_cmd_count++;
  return CMN_SUCCESS;
}

/**
 * @brief Records a 2D text draw command on a custom view.
 * @param view The custom view to draw into.
 * @param text UTF-8 text string to render.
 * @param x Anchor X coordinate.
 * @param y Anchor Y coordinate.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_view_draw_text(cmn_view_t *view, const char *text, int x,
                               int y) {
  cmn_error_e rc;
  rc = cmn_widget_validate_kind(view, CMN_WIDGET_KIND_VIEW);
  if (rc != CMN_SUCCESS) {
    return rc;
  }
  if (text == NULL) {
    return CMN_ERR_INVAL;
  }
  view->last_x0 = x;
  view->last_y0 = y;
  view->draw_cmd_count++;
  return CMN_SUCCESS;
}

/**
 * @brief Gets the total number of 2D draw commands recorded on a custom view.
 * @param view The custom view to query.
 * @param out_count Pointer receiving the draw command count.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_view_get_draw_command_count(const cmn_view_t *view,
                                            uint32_t *out_count) {
  cmn_error_e rc;
  rc = cmn_widget_validate_kind(view, CMN_WIDGET_KIND_VIEW);
  if (rc != CMN_SUCCESS) {
    return rc;
  }
  if (out_count == NULL) {
    return CMN_ERR_INVAL;
  }
  *out_count = view->draw_cmd_count;
  return CMN_SUCCESS;
}

/**
 * @brief Sets the mouse wheel callback for a custom view.
 * @param view The custom view to modify.
 * @param cb Callback invoked on wheel scroll.
 * @param userdata User data passed to `cb`.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_view_set_on_wheel(cmn_view_t *view, cmn_view_event_fn cb,
                                  void *userdata) {
  cmn_error_e rc;
  rc = cmn_widget_validate_kind(view, CMN_WIDGET_KIND_VIEW);
  if (rc != CMN_SUCCESS) {
    return rc;
  }
  view->on_wheel = cb;
  view->wheel_userdata = userdata;
  return CMN_SUCCESS;
}

/**
 * @brief Programmatically triggers the wheel callback of a custom view.
 * @param view The custom view to trigger.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_view_trigger_wheel(cmn_view_t *view) {
  cmn_error_e rc;
  rc = cmn_widget_validate_kind(view, CMN_WIDGET_KIND_VIEW);
  if (rc != CMN_SUCCESS) {
    return rc;
  }
  if (view->on_wheel != NULL) {
    return view->on_wheel(view->wheel_userdata);
  }
  return CMN_SUCCESS;
}

/**
 * @brief Sets the mouse drag callback for a custom view.
 * @param view The custom view to modify.
 * @param cb Callback invoked on pointer drag.
 * @param userdata User data passed to `cb`.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_view_set_on_drag(cmn_view_t *view, cmn_view_event_fn cb,
                                 void *userdata) {
  cmn_error_e rc;
  rc = cmn_widget_validate_kind(view, CMN_WIDGET_KIND_VIEW);
  if (rc != CMN_SUCCESS) {
    return rc;
  }
  view->on_drag = cb;
  view->drag_userdata = userdata;
  return CMN_SUCCESS;
}

/**
 * @brief Programmatically triggers the drag callback of a custom view.
 * @param view The custom view to trigger.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_view_trigger_drag(cmn_view_t *view) {
  cmn_error_e rc;
  rc = cmn_widget_validate_kind(view, CMN_WIDGET_KIND_VIEW);
  if (rc != CMN_SUCCESS) {
    return rc;
  }
  if (view->on_drag != NULL) {
    return view->on_drag(view->drag_userdata);
  }
  return CMN_SUCCESS;
}

/**
 * @brief Sets the key-down callback for a custom view.
 * @param view The custom view to modify.
 * @param cb Callback invoked on key press.
 * @param userdata User data passed to `cb`.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_view_set_on_key_down(cmn_view_t *view, cmn_view_event_fn cb,
                                     void *userdata) {
  cmn_error_e rc;
  rc = cmn_widget_validate_kind(view, CMN_WIDGET_KIND_VIEW);
  if (rc != CMN_SUCCESS) {
    return rc;
  }
  view->on_key_down = cb;
  view->key_down_userdata = userdata;
  return CMN_SUCCESS;
}

/**
 * @brief Programmatically triggers the key-down callback of a custom view.
 * @param view The custom view to trigger.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_view_trigger_key_down(cmn_view_t *view) {
  cmn_error_e rc;
  rc = cmn_widget_validate_kind(view, CMN_WIDGET_KIND_VIEW);
  if (rc != CMN_SUCCESS) {
    return rc;
  }
  if (view->on_key_down != NULL) {
    return view->on_key_down(view->key_down_userdata);
  }
  return CMN_SUCCESS;
}

/**
 * @brief Sets the key-up callback for a custom view.
 * @param view The custom view to modify.
 * @param cb Callback invoked on key release.
 * @param userdata User data passed to `cb`.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_view_set_on_key_up(cmn_view_t *view, cmn_view_event_fn cb,
                                   void *userdata) {
  cmn_error_e rc;
  rc = cmn_widget_validate_kind(view, CMN_WIDGET_KIND_VIEW);
  if (rc != CMN_SUCCESS) {
    return rc;
  }
  view->on_key_up = cb;
  view->key_up_userdata = userdata;
  return CMN_SUCCESS;
}

/**
 * @brief Programmatically triggers the key-up callback of a custom view.
 * @param view The custom view to trigger.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_view_trigger_key_up(cmn_view_t *view) {
  cmn_error_e rc;
  rc = cmn_widget_validate_kind(view, CMN_WIDGET_KIND_VIEW);
  if (rc != CMN_SUCCESS) {
    return rc;
  }
  if (view->on_key_up != NULL) {
    return view->on_key_up(view->key_up_userdata);
  }
  return CMN_SUCCESS;
}
