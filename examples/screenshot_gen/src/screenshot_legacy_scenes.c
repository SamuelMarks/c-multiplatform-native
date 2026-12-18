/* clang-format off */
#include "screenshot_gen.h"
#include "screenshot_internal.h"
#include "cmn/app.h"
#include "cmn/automation.h"
#include "cmn/form.h"
#include "cmn/layout.h"
#include "cmn/memory.h"
#include "cmn/string_safe.h"
#include "cmn/widget.h"
#include <stddef.h>
#include <stdio.h>
#include <string.h>
/* clang-format on */

/**
 * @file screenshot_legacy_scenes.c
 * @brief Standalone multi-widget showcase scenes (Buttons, Inputs, Hello World,
 * Password Flow).
 */

/**
 * @brief Button click callback used in the native Buttons showcase window.
 * @param userdata Pointer to an integer click counter.
 * @return CMN_SUCCESS on success.
 */
static cmn_error_e on_showcase_btn_click(void *userdata) {
  int *count = (int *)userdata;
  *count = *count + 1;
  return CMN_SUCCESS;
}

/**
 * @brief Builds a real native Buttons showcase window (`cmn_button_t` inside
 * responsive `cmn_flex_t` containers), triggers programmatic button clicks, and
 * captures the live OS window to `filepath`.
 * @param filepath Destination PNG file path.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_screenshot_capture_buttons_scene(const char *filepath) {
  cmn_app_t *app = NULL;
  cmn_window_t *win = NULL;
  cmn_flex_t *root_flex = NULL;
  cmn_flex_t *row_flex = NULL;
  cmn_label_t *lbl_header = NULL;
  cmn_button_t *btn_primary = NULL;
  cmn_button_t *btn_secondary = NULL;
  cmn_button_t *btn_counter = NULL;
  cmn_label_t *lbl_status = NULL;
  cmn_edges_t pad = {20, 24, 20, 24};
  int clicks = 0;
  char status_buf[128];
  cmn_error_e clean_acc = CMN_SUCCESS;
  cmn_rect_t r_hdr = {0, 0, 432, 26};
  cmn_rect_t r_row = {0, 0, 432, 36};
  cmn_rect_t r_btn = {0, 0, 160, 32};
  cmn_rect_t r_act = {0, 0, 432, 32};
  cmn_rect_t r_stat = {0, 0, 432, 26};
  cmn_flex_item_style_t grow_btn;
  cmn_error_e rc;

  if (filepath == NULL || filepath[0] == '\0') {
    return CMN_ERR_INVAL;
  }

  rc = cmn_app_create(&app);
  if (rc != CMN_SUCCESS) {
    goto cleanup;
  }
  rc = cmn_window_create(app, &win);
  if (rc != CMN_SUCCESS) {
    goto cleanup;
  }
  rc = cmn_flex_create(&root_flex);
  if (rc != CMN_SUCCESS) {
    goto cleanup;
  }
  rc = cmn_flex_create(&row_flex);
  if (rc != CMN_SUCCESS) {
    goto cleanup;
  }
  rc = cmn_label_create(&lbl_header);
  if (rc != CMN_SUCCESS) {
    goto cleanup;
  }
  rc = cmn_button_create(&btn_primary);
  if (rc != CMN_SUCCESS) {
    goto cleanup;
  }
  rc = cmn_button_create(&btn_secondary);
  if (rc != CMN_SUCCESS) {
    goto cleanup;
  }
  rc = cmn_button_create(&btn_counter);
  if (rc != CMN_SUCCESS) {
    goto cleanup;
  }
  rc = cmn_label_create(&lbl_status);
  if (rc != CMN_SUCCESS) {
    goto cleanup;
  }

  rc = cmn_window_set_title(win, "cmn Native Buttons (cmn_button_t)");
  if (rc != CMN_SUCCESS) {
    goto cleanup;
  }
  rc = cmn_flex_set_direction(root_flex, CMN_FLEX_COLUMN);

  if (rc != CMN_SUCCESS) {

    goto cleanup;
  }
  rc = cmn_flex_set_align_items(root_flex, CMN_ALIGN_STRETCH);

  if (rc != CMN_SUCCESS) {

    goto cleanup;
  }
  rc = cmn_flex_set_gap(root_flex, 16, 16);

  if (rc != CMN_SUCCESS) {

    goto cleanup;
  }
  rc = cmn_flex_set_padding(root_flex, pad);

  if (rc != CMN_SUCCESS) {

    goto cleanup;
  }
  rc = cmn_flex_set_direction(row_flex, CMN_FLEX_ROW);

  if (rc != CMN_SUCCESS) {

    goto cleanup;
  }
  rc = cmn_flex_set_justify_content(row_flex, CMN_JUSTIFY_FLEX_START);

  if (rc != CMN_SUCCESS) {

    goto cleanup;
  }
  rc = cmn_flex_set_align_items(row_flex, CMN_ALIGN_CENTER);

  if (rc != CMN_SUCCESS) {

    goto cleanup;
  }
  rc = cmn_flex_set_gap(row_flex, 12, 16);

  if (rc != CMN_SUCCESS) {

    goto cleanup;
  }
  rc = cmn_flex_add_breakpoint(row_flex, 320, CMN_FLEX_COLUMN, CMN_FLEX_NOWRAP);

  if (rc != CMN_SUCCESS) {

    goto cleanup;
  }
  rc = cmn_label_set_text(lbl_header, "Native OS Push Buttons (cmn_button_t)");

  if (rc != CMN_SUCCESS) {

    goto cleanup;
  }
  rc = cmn_button_set_text(btn_primary, "Save Changes");

  if (rc != CMN_SUCCESS) {

    goto cleanup;
  }
  rc = cmn_button_set_text(btn_secondary, "Cancel");

  if (rc != CMN_SUCCESS) {

    goto cleanup;
  }
  rc = cmn_button_set_text(btn_counter, "Trigger Action (Click Me)");

  if (rc != CMN_SUCCESS) {

    goto cleanup;
  }
  rc = cmn_button_set_on_click(btn_counter, on_showcase_btn_click, &clicks);

  if (rc != CMN_SUCCESS) {

    goto cleanup;
  }
  rc = cmn_widget_set_bounds(lbl_header, r_hdr);

  if (rc != CMN_SUCCESS) {

    goto cleanup;
  }
  rc = cmn_widget_set_bounds(row_flex, r_row);

  if (rc != CMN_SUCCESS) {

    goto cleanup;
  }
  rc = cmn_widget_set_bounds(btn_primary, r_btn);

  if (rc != CMN_SUCCESS) {

    goto cleanup;
  }
  rc = cmn_widget_set_bounds(btn_secondary, r_btn);

  if (rc != CMN_SUCCESS) {

    goto cleanup;
  }
  rc = cmn_widget_set_bounds(btn_counter, r_act);

  if (rc != CMN_SUCCESS) {

    goto cleanup;
  }
  rc = cmn_widget_set_bounds(lbl_status, r_stat);

  if (rc != CMN_SUCCESS) {

    goto cleanup;
  }
  rc = cmn_flex_item_style_init(&grow_btn);

  if (rc != CMN_SUCCESS) {

    goto cleanup;
  }
  grow_btn.flex_grow = 1.0f;
  grow_btn.flex_basis = 160;
  rc = cmn_flex_add_child(row_flex, btn_primary, &grow_btn);

  if (rc != CMN_SUCCESS) {

    goto cleanup;
  }
  rc = cmn_flex_add_child(row_flex, btn_secondary, &grow_btn);

  if (rc != CMN_SUCCESS) {

    goto cleanup;
  }
  rc = cmn_flex_add_child(root_flex, lbl_header, NULL);

  if (rc != CMN_SUCCESS) {

    goto cleanup;
  }
  rc = cmn_flex_add_child(root_flex, row_flex, NULL);

  if (rc != CMN_SUCCESS) {

    goto cleanup;
  }
  rc = cmn_flex_add_child(root_flex, btn_counter, NULL);

  if (rc != CMN_SUCCESS) {

    goto cleanup;
  }
  rc = cmn_flex_add_child(root_flex, lbl_status, NULL);

  if (rc != CMN_SUCCESS) {

    goto cleanup;
  }
  rc = cmn_window_set_layout(win, root_flex);

  if (rc != CMN_SUCCESS) {

    goto cleanup;
  }
  rc = cmn_window_set_size(win, 480, 360);

  if (rc != CMN_SUCCESS) {

    goto cleanup;
  }
  rc = cmn_automation_click(btn_counter);

  if (rc != CMN_SUCCESS) {

    goto cleanup;
  }
  rc = cmn_automation_click(btn_counter);

  if (rc != CMN_SUCCESS) {

    goto cleanup;
  }
  rc = cmn_automation_click(btn_counter);

  if (rc != CMN_SUCCESS) {

    goto cleanup;
  }
  rc = cmn_sprintf_s(status_buf, sizeof(status_buf),
                     "Status: Button clicked " CMN_INT32_FMT " times", clicks);

  if (rc != CMN_SUCCESS) {

    goto cleanup;
  }
  rc = cmn_label_set_text(lbl_status, status_buf);

  if (rc != CMN_SUCCESS) {

    goto cleanup;
  }
  rc = cmn_window_show(win);

  if (rc != CMN_SUCCESS) {

    goto cleanup;
  }
  rc = cmn_automation_capture_screenshot(win, filepath);

  if (rc != CMN_SUCCESS) {

    goto cleanup;
  }

cleanup:
  if (lbl_status != NULL) {
    clean_acc = cmn_screenshot_combine_teardown_destroy(
        clean_acc, cmn_label_destroy(&lbl_status));
  }
  if (btn_counter != NULL) {
    clean_acc = cmn_screenshot_combine_teardown_destroy(
        clean_acc, cmn_button_destroy(&btn_counter));
  }
  if (btn_secondary != NULL) {
    clean_acc = cmn_screenshot_combine_teardown_destroy(
        clean_acc, cmn_button_destroy(&btn_secondary));
  }
  if (btn_primary != NULL) {
    clean_acc = cmn_screenshot_combine_teardown_destroy(
        clean_acc, cmn_button_destroy(&btn_primary));
  }
  if (lbl_header != NULL) {
    clean_acc = cmn_screenshot_combine_teardown_destroy(
        clean_acc, cmn_label_destroy(&lbl_header));
  }
  if (row_flex != NULL) {
    clean_acc = cmn_screenshot_combine_teardown_destroy(
        clean_acc, cmn_flex_destroy(&row_flex));
  }
  if (root_flex != NULL) {
    clean_acc = cmn_screenshot_combine_teardown_destroy(
        clean_acc, cmn_flex_destroy(&root_flex));
  }
  if (win != NULL) {
    clean_acc = cmn_screenshot_combine_teardown_destroy(
        clean_acc, cmn_window_destroy(&win));
  }
  if (app != NULL) {
    clean_acc = cmn_screenshot_combine_teardown_destroy(clean_acc,
                                                        cmn_app_destroy(&app));
  }
  if (rc != CMN_SUCCESS) {
    return rc;
  }
  return clean_acc;
}

/**
 * @brief Builds a real native Inputs showcase window (`cmn_label_t`,
 * `cmn_textbox_t`, and scrollable `cmn_textview_t`), populates them via UI
 * automation, and captures the live OS window to `filepath`.
 * @param filepath Destination PNG file path.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_screenshot_capture_inputs_scene(const char *filepath) {
  cmn_app_t *app = NULL;
  cmn_window_t *win = NULL;
  cmn_grid_t *grid = NULL;
  cmn_label_t *lbl_search = NULL;
  cmn_textbox_t *tb_query = NULL;
  cmn_label_t *lbl_log = NULL;
  cmn_textview_t *tv_log = NULL;
  cmn_grid_track_t col_track;
  cmn_edges_t pad = {20, 24, 20, 24};
  cmn_error_e clean_acc = CMN_SUCCESS;
  cmn_grid_track_t row_tracks[4];
  char log_line[128];
  cmn_error_e rc;

  if (filepath == NULL || filepath[0] == '\0') {
    return CMN_ERR_INVAL;
  }

  rc = cmn_app_create(&app);
  if (rc != CMN_SUCCESS) {
    goto cleanup;
  }
  rc = cmn_window_create(app, &win);
  if (rc != CMN_SUCCESS) {
    goto cleanup;
  }
  rc = cmn_grid_create(&grid);
  if (rc != CMN_SUCCESS) {
    goto cleanup;
  }
  rc = cmn_label_create(&lbl_search);
  if (rc != CMN_SUCCESS) {
    goto cleanup;
  }
  rc = cmn_textbox_create(&tb_query);
  if (rc != CMN_SUCCESS) {
    goto cleanup;
  }
  rc = cmn_label_create(&lbl_log);
  if (rc != CMN_SUCCESS) {
    goto cleanup;
  }
  rc = cmn_textview_create(&tv_log);
  if (rc != CMN_SUCCESS) {
    goto cleanup;
  }

  memset(&col_track, 0, sizeof(col_track));
  memset(row_tracks, 0, sizeof(row_tracks));
  col_track.unit = CMN_GRID_UNIT_FR;
  col_track.value = 1.0f;
  row_tracks[0].unit = CMN_GRID_UNIT_PX;
  row_tracks[0].value = 24.0f;
  row_tracks[1].unit = CMN_GRID_UNIT_PX;
  row_tracks[1].value = 30.0f;
  row_tracks[2].unit = CMN_GRID_UNIT_PX;
  row_tracks[2].value = 24.0f;
  row_tracks[3].unit = CMN_GRID_UNIT_FR;
  row_tracks[3].value = 1.0f;

  rc = cmn_grid_set_columns(grid, &col_track, 1);

  if (rc != CMN_SUCCESS) {

    goto cleanup;
  }
  rc = cmn_grid_set_rows(grid, row_tracks, 4);

  if (rc != CMN_SUCCESS) {

    goto cleanup;
  }
  rc = cmn_grid_set_gap(grid, 10, 10);

  if (rc != CMN_SUCCESS) {

    goto cleanup;
  }
  rc = cmn_grid_set_padding(grid, pad);

  if (rc != CMN_SUCCESS) {

    goto cleanup;
  }
  rc =
      cmn_window_set_title(win, "cmn Native Inputs (Label, TextBox, TextView)");

  if (rc != CMN_SUCCESS) {

    goto cleanup;
  }
  rc = cmn_label_set_text(lbl_search, "Search Filter (cmn_textbox_t):");

  if (rc != CMN_SUCCESS) {

    goto cleanup;
  }
  rc =
      cmn_automation_type_text(tb_query, "SELECT * FROM tasks WHERE id = 1", 0);

  if (rc != CMN_SUCCESS) {

    goto cleanup;
  }
  rc = cmn_label_set_text(lbl_log, "Event Log (Scrollable cmn_textview_t):");

  if (rc != CMN_SUCCESS) {

    goto cleanup;
  }
  rc = cmn_textview_set_text(tv_log, "");

  if (rc != CMN_SUCCESS) {

    goto cleanup;
  }
  rc = cmn_sprintf_s(log_line, sizeof(log_line),
                     "[01] Signal initialized (val = 0)%c", 10);

  if (rc != CMN_SUCCESS) {

    goto cleanup;
  }
  rc = cmn_textview_append_text(tv_log, log_line);

  if (rc != CMN_SUCCESS) {

    goto cleanup;
  }
  rc = cmn_sprintf_s(log_line, sizeof(log_line),
                     "[02] Route /login -> /welcome%c", 10);

  if (rc != CMN_SUCCESS) {

    goto cleanup;
  }
  rc = cmn_textview_append_text(tv_log, log_line);

  if (rc != CMN_SUCCESS) {

    goto cleanup;
  }
  rc = cmn_sprintf_s(log_line, sizeof(log_line),
                     "[03] Room DAO synced 12 SQLite rows%c", 10);

  if (rc != CMN_SUCCESS) {

    goto cleanup;
  }
  rc = cmn_textview_append_text(tv_log, log_line);

  if (rc != CMN_SUCCESS) {

    goto cleanup;
  }
  rc = cmn_grid_add_child(grid, lbl_search, NULL);

  if (rc != CMN_SUCCESS) {

    goto cleanup;
  }
  rc = cmn_grid_add_child(grid, tb_query, NULL);

  if (rc != CMN_SUCCESS) {

    goto cleanup;
  }
  rc = cmn_grid_add_child(grid, lbl_log, NULL);

  if (rc != CMN_SUCCESS) {

    goto cleanup;
  }
  rc = cmn_grid_add_child(grid, tv_log, NULL);

  if (rc != CMN_SUCCESS) {

    goto cleanup;
  }
  rc = cmn_window_set_layout(win, grid);

  if (rc != CMN_SUCCESS) {

    goto cleanup;
  }
  rc = cmn_window_set_size(win, 480, 360);

  if (rc != CMN_SUCCESS) {

    goto cleanup;
  }
  rc = cmn_window_show(win);

  if (rc != CMN_SUCCESS) {

    goto cleanup;
  }
  rc = cmn_automation_capture_screenshot(win, filepath);

  if (rc != CMN_SUCCESS) {

    goto cleanup;
  }

cleanup:
  if (tv_log != NULL) {
    clean_acc = cmn_screenshot_combine_teardown_destroy(
        clean_acc, cmn_textview_destroy(&tv_log));
  }
  if (lbl_log != NULL) {
    clean_acc = cmn_screenshot_combine_teardown_destroy(
        clean_acc, cmn_label_destroy(&lbl_log));
  }
  if (tb_query != NULL) {
    clean_acc = cmn_screenshot_combine_teardown_destroy(
        clean_acc, cmn_textbox_destroy(&tb_query));
  }
  if (lbl_search != NULL) {
    clean_acc = cmn_screenshot_combine_teardown_destroy(
        clean_acc, cmn_label_destroy(&lbl_search));
  }
  if (grid != NULL) {
    clean_acc = cmn_screenshot_combine_teardown_destroy(
        clean_acc, cmn_grid_destroy(&grid));
  }
  if (win != NULL) {
    clean_acc = cmn_screenshot_combine_teardown_destroy(
        clean_acc, cmn_window_destroy(&win));
  }
  if (app != NULL) {
    clean_acc = cmn_screenshot_combine_teardown_destroy(clean_acc,
                                                        cmn_app_destroy(&app));
  }
  if (rc != CMN_SUCCESS) {
    return rc;
  }
  return clean_acc;
}

/**
 * @brief Context for the Hello World counter scene.
 */
struct hello_scene_ctx_s {
  cmn_textview_t *tv; /**< Target scrollable textview. */
  int count;          /**< Number of clicks recorded. */
};

/**
 * @brief Button click handler for the Hello World counter scene.
 * @param userdata Pointer to `struct hello_scene_ctx_s`.
 * @return CMN_SUCCESS on success.
 */
static cmn_error_e on_hello_scene_click(void *userdata) {
  struct hello_scene_ctx_s *ctx = (struct hello_scene_ctx_s *)userdata;
  char line[128];
  cmn_error_e rc;
  ctx->count++;
  rc = cmn_sprintf_s(line, sizeof(line), "Button click (" CMN_INT32_FMT ")%c",
                     ctx->count, 10);
  if (rc != CMN_SUCCESS) {
    return rc;
  }
  return cmn_textview_append_text(ctx->tv, line);
}

/**
 * @brief Builds the real Hello World 3-row counter application window
 * (`cmn_label_t`, `cmn_button_t`, `cmn_textview_t`), simulates 4 native button
 * clicks, and captures the live OS window to `filepath`.
 * @param filepath Destination PNG file path.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_screenshot_capture_hello_world_scene(const char *filepath) {
  cmn_app_t *app = NULL;
  cmn_window_t *win = NULL;
  cmn_flex_t *flex = NULL;
  cmn_label_t *lbl = NULL;
  cmn_button_t *btn = NULL;
  cmn_textview_t *tv = NULL;
  cmn_edges_t pad = {16, 20, 16, 20};
  cmn_flex_item_style_t tv_style;
  struct hello_scene_ctx_s ctx;
  cmn_error_e clean_acc = CMN_SUCCESS;
  cmn_rect_t r_lbl = {0, 0, 400, 26};
  cmn_rect_t r_btn = {0, 0, 160, 32};
  cmn_rect_t r_tv = {0, 0, 400, 160};
  cmn_flex_item_style_t btn_style;
  cmn_error_e rc;

  if (filepath == NULL || filepath[0] == '\0') {
    return CMN_ERR_INVAL;
  }

  rc = cmn_app_create(&app);
  if (rc != CMN_SUCCESS) {
    goto cleanup;
  }
  rc = cmn_window_create(app, &win);
  if (rc != CMN_SUCCESS) {
    goto cleanup;
  }
  rc = cmn_flex_create(&flex);
  if (rc != CMN_SUCCESS) {
    goto cleanup;
  }
  rc = cmn_label_create(&lbl);
  if (rc != CMN_SUCCESS) {
    goto cleanup;
  }
  rc = cmn_button_create(&btn);
  if (rc != CMN_SUCCESS) {
    goto cleanup;
  }
  rc = cmn_textview_create(&tv);
  if (rc != CMN_SUCCESS) {
    goto cleanup;
  }

  ctx.tv = tv;
  ctx.count = 0;

  rc = cmn_window_set_title(win, "Hello World");

  if (rc != CMN_SUCCESS) {

    goto cleanup;
  }
  rc = cmn_flex_set_direction(flex, CMN_FLEX_COLUMN);

  if (rc != CMN_SUCCESS) {

    goto cleanup;
  }
  rc = cmn_flex_set_gap(flex, 12, 12);

  if (rc != CMN_SUCCESS) {

    goto cleanup;
  }
  rc = cmn_flex_set_padding(flex, pad);

  if (rc != CMN_SUCCESS) {

    goto cleanup;
  }
  rc = cmn_label_set_text(lbl, "Hello!, I'm a label");

  if (rc != CMN_SUCCESS) {

    goto cleanup;
  }
  rc = cmn_button_set_text(btn, "Click Me!");

  if (rc != CMN_SUCCESS) {

    goto cleanup;
  }
  rc = cmn_button_set_on_click(btn, on_hello_scene_click, &ctx);

  if (rc != CMN_SUCCESS) {

    goto cleanup;
  }
  rc = cmn_widget_set_bounds(lbl, r_lbl);

  if (rc != CMN_SUCCESS) {

    goto cleanup;
  }
  rc = cmn_widget_set_bounds(btn, r_btn);

  if (rc != CMN_SUCCESS) {

    goto cleanup;
  }
  rc = cmn_widget_set_bounds(tv, r_tv);

  if (rc != CMN_SUCCESS) {

    goto cleanup;
  }
  rc = cmn_flex_add_child(flex, lbl, NULL);

  if (rc != CMN_SUCCESS) {

    goto cleanup;
  }
  rc = cmn_flex_item_style_init(&btn_style);

  if (rc != CMN_SUCCESS) {

    goto cleanup;
  }
  btn_style.align_self = CMN_ALIGN_FLEX_START;
  rc = cmn_flex_add_child(flex, btn, &btn_style);

  if (rc != CMN_SUCCESS) {

    goto cleanup;
  }
  rc = cmn_flex_item_style_init(&tv_style);

  if (rc != CMN_SUCCESS) {

    goto cleanup;
  }
  tv_style.flex_grow = 1.0f;
  tv_style.flex_basis = 160;
  rc = cmn_flex_add_child(flex, tv, &tv_style);

  if (rc != CMN_SUCCESS) {

    goto cleanup;
  }
  rc = cmn_window_set_layout(win, flex);

  if (rc != CMN_SUCCESS) {

    goto cleanup;
  }
  rc = cmn_window_set_size(win, 480, 360);

  if (rc != CMN_SUCCESS) {

    goto cleanup;
  }
  rc = cmn_automation_click(btn);

  if (rc != CMN_SUCCESS) {

    goto cleanup;
  }
  rc = cmn_automation_click(btn);

  if (rc != CMN_SUCCESS) {

    goto cleanup;
  }
  rc = cmn_automation_click(btn);

  if (rc != CMN_SUCCESS) {

    goto cleanup;
  }
  rc = cmn_automation_click(btn);

  if (rc != CMN_SUCCESS) {

    goto cleanup;
  }
  rc = cmn_window_show(win);

  if (rc != CMN_SUCCESS) {

    goto cleanup;
  }
  rc = cmn_automation_capture_screenshot(win, filepath);

  if (rc != CMN_SUCCESS) {

    goto cleanup;
  }

cleanup:
  if (tv != NULL) {
    clean_acc = cmn_screenshot_combine_teardown_destroy(
        clean_acc, cmn_textview_destroy(&tv));
  }
  if (btn != NULL) {
    clean_acc = cmn_screenshot_combine_teardown_destroy(
        clean_acc, cmn_button_destroy(&btn));
  }
  if (lbl != NULL) {
    clean_acc = cmn_screenshot_combine_teardown_destroy(
        clean_acc, cmn_label_destroy(&lbl));
  }
  if (flex != NULL) {
    clean_acc = cmn_screenshot_combine_teardown_destroy(
        clean_acc, cmn_flex_destroy(&flex));
  }
  if (win != NULL) {
    clean_acc = cmn_screenshot_combine_teardown_destroy(
        clean_acc, cmn_window_destroy(&win));
  }
  if (app != NULL) {
    clean_acc = cmn_screenshot_combine_teardown_destroy(clean_acc,
                                                        cmn_app_destroy(&app));
  }
  if (rc != CMN_SUCCESS) {
    return rc;
  }
  return clean_acc;
}

/**
 * @brief Non-empty validator for the Password Flow scene.
 * @param text Input text.
 * @param userdata Unused pointer.
 * @param out_valid Pointer to store validity flag.
 * @param out_err Pointer to store error message string.
 * @return CMN_SUCCESS on success.
 */
static cmn_error_e validate_non_empty(const char *text, void *userdata,
                                      int *out_valid, char **out_err) {
  *out_valid = (text != NULL && strlen(text) >= 4) ? 1 : 0;
  *out_err = (char *)userdata;
  return CMN_SUCCESS;
}

/**
 * @brief Builds the real Simple Password Flow application window (`cmn_form_t`,
 * `cmn_textbox_t`, `cmn_button_t`, `cmn_label_t`), enters credentials,
 * validates the form, and captures the live OS window to `filepath`.
 * @param filepath Destination PNG file path.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_screenshot_capture_password_flow_scene(const char *filepath) {
  cmn_app_t *app = NULL;
  cmn_window_t *win = NULL;
  cmn_grid_t *grid = NULL;
  cmn_form_t *form = NULL;
  cmn_label_t *lbl_user = NULL;
  cmn_textbox_t *tb_user = NULL;
  cmn_label_t *lbl_pass = NULL;
  cmn_textbox_t *tb_pass = NULL;
  cmn_label_t *lbl_status = NULL;
  cmn_button_t *btn_submit = NULL;
  cmn_edges_t pad = {20, 24, 20, 24};
  int is_valid = 0;
  cmn_error_e clean_acc = CMN_SUCCESS;
  cmn_grid_track_t row_tracks[6];
  cmn_grid_item_style_t btn_gs;
  cmn_rect_t r_btn = {0, 0, 180, 34};
  cmn_error_e rc;

  if (filepath == NULL || filepath[0] == '\0') {
    return CMN_ERR_INVAL;
  }

  rc = cmn_app_create(&app);
  if (rc != CMN_SUCCESS) {
    goto cleanup;
  }
  rc = cmn_window_create(app, &win);
  if (rc != CMN_SUCCESS) {
    goto cleanup;
  }
  rc = cmn_grid_create(&grid);
  if (rc != CMN_SUCCESS) {
    goto cleanup;
  }
  rc = cmn_form_create(&form);
  if (rc != CMN_SUCCESS) {
    goto cleanup;
  }
  rc = cmn_label_create(&lbl_user);
  if (rc != CMN_SUCCESS) {
    goto cleanup;
  }
  rc = cmn_textbox_create(&tb_user);
  if (rc != CMN_SUCCESS) {
    goto cleanup;
  }
  rc = cmn_label_create(&lbl_pass);
  if (rc != CMN_SUCCESS) {
    goto cleanup;
  }
  rc = cmn_textbox_create(&tb_pass);
  if (rc != CMN_SUCCESS) {
    goto cleanup;
  }
  rc = cmn_label_create(&lbl_status);
  if (rc != CMN_SUCCESS) {
    goto cleanup;
  }
  rc = cmn_button_create(&btn_submit);
  if (rc != CMN_SUCCESS) {
    goto cleanup;
  }

  memset(row_tracks, 0, sizeof(row_tracks));
  row_tracks[0].unit = CMN_GRID_UNIT_PX;
  row_tracks[0].value = 24.0f;
  row_tracks[1].unit = CMN_GRID_UNIT_PX;
  row_tracks[1].value = 30.0f;
  row_tracks[2].unit = CMN_GRID_UNIT_PX;
  row_tracks[2].value = 24.0f;
  row_tracks[3].unit = CMN_GRID_UNIT_PX;
  row_tracks[3].value = 30.0f;
  row_tracks[4].unit = CMN_GRID_UNIT_PX;
  row_tracks[4].value = 26.0f;
  row_tracks[5].unit = CMN_GRID_UNIT_PX;
  row_tracks[5].value = 34.0f;

  rc = cmn_window_set_title(win, "Simple Password Flow (/login)");

  if (rc != CMN_SUCCESS) {

    goto cleanup;
  }
  rc = cmn_grid_set_auto_fit_columns(grid, 260, 1);

  if (rc != CMN_SUCCESS) {

    goto cleanup;
  }
  rc = cmn_grid_set_rows(grid, row_tracks, 6);

  if (rc != CMN_SUCCESS) {

    goto cleanup;
  }
  rc = cmn_grid_set_gap(grid, 10, 10);

  if (rc != CMN_SUCCESS) {

    goto cleanup;
  }
  rc = cmn_grid_set_padding(grid, pad);

  if (rc != CMN_SUCCESS) {

    goto cleanup;
  }
  rc = cmn_grid_add_breakpoint(grid, 400, 1);

  if (rc != CMN_SUCCESS) {

    goto cleanup;
  }
  rc = cmn_label_set_text(lbl_user, "Username:");

  if (rc != CMN_SUCCESS) {

    goto cleanup;
  }
  rc = cmn_automation_type_text(tb_user, "samuel_marks", 0);

  if (rc != CMN_SUCCESS) {

    goto cleanup;
  }
  rc = cmn_label_set_text(lbl_pass, "Password (min 4 chars):");

  if (rc != CMN_SUCCESS) {

    goto cleanup;
  }
  rc = cmn_textbox_set_password(tb_pass, 1);

  if (rc != CMN_SUCCESS) {

    goto cleanup;
  }
  rc = cmn_automation_type_text(tb_pass, "correct_horse_battery", 0);

  if (rc != CMN_SUCCESS) {

    goto cleanup;
  }
  rc = cmn_button_set_text(btn_submit, "Sign in / Sign up");

  if (rc != CMN_SUCCESS) {

    goto cleanup;
  }
  rc = cmn_form_add_input(form, tb_user, validate_non_empty, NULL);

  if (rc != CMN_SUCCESS) {

    goto cleanup;
  }
  rc = cmn_form_add_input(form, tb_pass, validate_non_empty, NULL);

  if (rc != CMN_SUCCESS) {

    goto cleanup;
  }
  rc = cmn_form_validate(form, &is_valid);

  if (rc != CMN_SUCCESS) {

    goto cleanup;
  }
  rc = cmn_label_set_text(lbl_status, is_valid ? "Form Status: Valid (Ready)"
                                               : "Form Status: Invalid");

  if (rc != CMN_SUCCESS) {

    goto cleanup;
  }
  rc = cmn_widget_set_bounds(btn_submit, r_btn);

  if (rc != CMN_SUCCESS) {

    goto cleanup;
  }
  rc = cmn_grid_item_style_init(&btn_gs);

  if (rc != CMN_SUCCESS) {

    goto cleanup;
  }
  btn_gs.justify_self = CMN_ALIGN_FLEX_START;

  rc = cmn_grid_add_child(grid, lbl_user, NULL);

  if (rc != CMN_SUCCESS) {

    goto cleanup;
  }
  rc = cmn_grid_add_child(grid, tb_user, NULL);

  if (rc != CMN_SUCCESS) {

    goto cleanup;
  }
  rc = cmn_grid_add_child(grid, lbl_pass, NULL);

  if (rc != CMN_SUCCESS) {

    goto cleanup;
  }
  rc = cmn_grid_add_child(grid, tb_pass, NULL);

  if (rc != CMN_SUCCESS) {

    goto cleanup;
  }
  rc = cmn_grid_add_child(grid, lbl_status, NULL);

  if (rc != CMN_SUCCESS) {

    goto cleanup;
  }
  rc = cmn_grid_add_child(grid, btn_submit, &btn_gs);

  if (rc != CMN_SUCCESS) {

    goto cleanup;
  }
  rc = cmn_window_set_layout(win, grid);

  if (rc != CMN_SUCCESS) {

    goto cleanup;
  }
  rc = cmn_window_set_size(win, 480, 360);

  if (rc != CMN_SUCCESS) {

    goto cleanup;
  }
  rc = cmn_window_show(win);

  if (rc != CMN_SUCCESS) {

    goto cleanup;
  }
  rc = cmn_automation_capture_screenshot(win, filepath);

  if (rc != CMN_SUCCESS) {

    goto cleanup;
  }

cleanup:
  if (btn_submit != NULL) {
    clean_acc = cmn_screenshot_combine_teardown_destroy(
        clean_acc, cmn_button_destroy(&btn_submit));
  }
  if (lbl_status != NULL) {
    clean_acc = cmn_screenshot_combine_teardown_destroy(
        clean_acc, cmn_label_destroy(&lbl_status));
  }
  if (tb_pass != NULL) {
    clean_acc = cmn_screenshot_combine_teardown_destroy(
        clean_acc, cmn_textbox_destroy(&tb_pass));
  }
  if (lbl_pass != NULL) {
    clean_acc = cmn_screenshot_combine_teardown_destroy(
        clean_acc, cmn_label_destroy(&lbl_pass));
  }
  if (tb_user != NULL) {
    clean_acc = cmn_screenshot_combine_teardown_destroy(
        clean_acc, cmn_textbox_destroy(&tb_user));
  }
  if (lbl_user != NULL) {
    clean_acc = cmn_screenshot_combine_teardown_destroy(
        clean_acc, cmn_label_destroy(&lbl_user));
  }
  if (form != NULL) {
    clean_acc = cmn_screenshot_combine_teardown_destroy(
        clean_acc, cmn_form_destroy(&form));
  }
  if (grid != NULL) {
    clean_acc = cmn_screenshot_combine_teardown_destroy(
        clean_acc, cmn_grid_destroy(&grid));
  }
  if (win != NULL) {
    clean_acc = cmn_screenshot_combine_teardown_destroy(
        clean_acc, cmn_window_destroy(&win));
  }
  if (app != NULL) {
    clean_acc = cmn_screenshot_combine_teardown_destroy(clean_acc,
                                                        cmn_app_destroy(&app));
  }
  if (rc != CMN_SUCCESS) {
    return rc;
  }
  return clean_acc;
}
