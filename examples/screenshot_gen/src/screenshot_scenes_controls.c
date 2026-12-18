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
 * @file screenshot_scenes_controls.c
 * @brief Native screenshot scene builders for basic controls, toggles, and
 * numeric widgets (scenes 1..10).
 */

/**
 * @brief Captures a basic control or numeric widget showcase scene (`1`..`10`)
 * to `filepath`.
 * @param scene_id Scene index (`1`..`10`).
 * @param filepath Destination PNG file path.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_screenshot_capture_control_scene(int scene_id,
                                                 const char *filepath) {
  cmn_app_t *app = NULL;
  cmn_window_t *win = NULL;
  cmn_flex_t *flex = NULL;
  cmn_label_t *lbl_hdr = NULL;
  cmn_label_t *lbl_sub = NULL;
  cmn_edges_t pad = {20, 24, 20, 24};
  cmn_rect_t r_hdr = {0, 0, 432, 26};
  cmn_rect_t r_sub = {0, 0, 432, 24};
  cmn_error_e clean_acc = CMN_SUCCESS;
  cmn_error_e rc;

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
  rc = cmn_label_create(&lbl_hdr);
  if (rc != CMN_SUCCESS) {
    goto cleanup;
  }
  rc = cmn_label_create(&lbl_sub);
  if (rc != CMN_SUCCESS) {
    goto cleanup;
  }

  rc = cmn_flex_set_direction(flex, CMN_FLEX_COLUMN);

  if (rc != CMN_SUCCESS) {

    goto cleanup;
  }
  rc = cmn_flex_set_align_items(flex, CMN_ALIGN_STRETCH);

  if (rc != CMN_SUCCESS) {

    goto cleanup;
  }
  rc = cmn_flex_set_gap(flex, 14, 14);

  if (rc != CMN_SUCCESS) {

    goto cleanup;
  }
  rc = cmn_flex_set_padding(flex, pad);

  if (rc != CMN_SUCCESS) {

    goto cleanup;
  }
  rc = cmn_widget_set_bounds(lbl_hdr, r_hdr);

  if (rc != CMN_SUCCESS) {

    goto cleanup;
  }
  rc = cmn_widget_set_bounds(lbl_sub, r_sub);

  if (rc != CMN_SUCCESS) {

    goto cleanup;
  }
  rc = cmn_flex_add_child(flex, lbl_hdr, NULL);

  if (rc != CMN_SUCCESS) {

    goto cleanup;
  }
  switch (scene_id) {
  case 1: { /* label */
    cmn_label_t *l1 = NULL, *l2 = NULL;
    cmn_rect_t rl = {0, 0, 432, 28};
    rc = cmn_window_set_title(win, "cmn Native Label (cmn_label_t)");

    if (rc != CMN_SUCCESS) {

      goto case_cleanup_1;
    }
    rc = cmn_label_set_text(lbl_hdr, "Native OS Text Labels (cmn_label_t)");

    if (rc != CMN_SUCCESS) {

      goto case_cleanup_1;
    }
    rc = cmn_label_create(&l1);

    if (rc != CMN_SUCCESS) {

      goto case_cleanup_1;
    }
    rc = cmn_label_create(&l2);

    if (rc != CMN_SUCCESS) {

      goto case_cleanup_1;
    }
    rc =
        cmn_label_set_text(l1, "Primary Heading: Cross-Platform C89 Native UI");

    if (rc != CMN_SUCCESS) {

      goto case_cleanup_1;
    }
    rc =
        cmn_label_set_text(l2, "Multiline & Ellipsis-Aware Typography Control");

    if (rc != CMN_SUCCESS) {

      goto case_cleanup_1;
    }
    rc = cmn_label_set_text(lbl_sub, "Status: UTF-8 & i18n Ready");

    if (rc != CMN_SUCCESS) {

      goto case_cleanup_1;
    }
    rc = cmn_widget_set_bounds(l1, rl);

    if (rc != CMN_SUCCESS) {

      goto case_cleanup_1;
    }
    rc = cmn_widget_set_bounds(l2, rl);

    if (rc != CMN_SUCCESS) {

      goto case_cleanup_1;
    }
    rc = cmn_flex_add_child(flex, l1, NULL);

    if (rc != CMN_SUCCESS) {

      goto case_cleanup_1;
    }
    rc = cmn_flex_add_child(flex, l2, NULL);

    if (rc != CMN_SUCCESS) {

      goto case_cleanup_1;
    }
    rc = cmn_flex_add_child(flex, lbl_sub, NULL);

    if (rc != CMN_SUCCESS) {

      goto case_cleanup_1;
    }
    rc = cmn_window_set_layout(win, flex);

    if (rc != CMN_SUCCESS) {

      goto case_cleanup_1;
    }
    rc = cmn_window_set_size(win, 480, 360);

    if (rc != CMN_SUCCESS) {

      goto case_cleanup_1;
    }
    rc = cmn_window_show(win);

    if (rc != CMN_SUCCESS) {

      goto case_cleanup_1;
    }
    rc = cmn_automation_capture_screenshot(win, filepath);

    if (rc != CMN_SUCCESS) {

      goto case_cleanup_1;
    }
  case_cleanup_1:
    if (l2 != NULL) {
      clean_acc = cmn_screenshot_combine_teardown_destroy(
          clean_acc, cmn_label_destroy(&l2));
    }
    if (l1 != NULL) {
      clean_acc = cmn_screenshot_combine_teardown_destroy(
          clean_acc, cmn_label_destroy(&l1));
    }
    if (rc != CMN_SUCCESS) {
      goto cleanup;
    }
    break;
  }
  case 2: { /* textbox */
    cmn_textbox_t *tb1 = NULL, *tb2 = NULL;
    cmn_rect_t rt = {0, 0, 432, 30};
    rc = cmn_window_set_title(win, "cmn Native TextBox (cmn_textbox_t)");

    if (rc != CMN_SUCCESS) {

      goto case_cleanup_2;
    }
    rc = cmn_label_set_text(lbl_hdr, "Single-Line Text & Password Inputs "
                                     "(cmn_textbox_t)");

    if (rc != CMN_SUCCESS) {

      goto case_cleanup_2;
    }
    rc = cmn_textbox_create(&tb1);

    if (rc != CMN_SUCCESS) {

      goto case_cleanup_2;
    }
    rc = cmn_textbox_create(&tb2);

    if (rc != CMN_SUCCESS) {

      goto case_cleanup_2;
    }
    rc = cmn_automation_type_text(tb1, "https://api.cmn.dev/v1/sync", 0);

    if (rc != CMN_SUCCESS) {

      goto case_cleanup_2;
    }
    rc = cmn_textbox_set_password(tb2, 1);

    if (rc != CMN_SUCCESS) {

      goto case_cleanup_2;
    }
    rc = cmn_automation_type_text(tb2, "super_secret_token", 0);

    if (rc != CMN_SUCCESS) {

      goto case_cleanup_2;
    }
    rc = cmn_label_set_text(lbl_sub, "Supports plain text, password masking & "
                                     "selection");

    if (rc != CMN_SUCCESS) {

      goto case_cleanup_2;
    }
    rc = cmn_widget_set_bounds(tb1, rt);

    if (rc != CMN_SUCCESS) {

      goto case_cleanup_2;
    }
    rc = cmn_widget_set_bounds(tb2, rt);

    if (rc != CMN_SUCCESS) {

      goto case_cleanup_2;
    }
    rc = cmn_flex_add_child(flex, tb1, NULL);

    if (rc != CMN_SUCCESS) {

      goto case_cleanup_2;
    }
    rc = cmn_flex_add_child(flex, tb2, NULL);

    if (rc != CMN_SUCCESS) {

      goto case_cleanup_2;
    }
    rc = cmn_flex_add_child(flex, lbl_sub, NULL);

    if (rc != CMN_SUCCESS) {

      goto case_cleanup_2;
    }
    rc = cmn_window_set_layout(win, flex);

    if (rc != CMN_SUCCESS) {

      goto case_cleanup_2;
    }
    rc = cmn_window_set_size(win, 480, 360);

    if (rc != CMN_SUCCESS) {

      goto case_cleanup_2;
    }
    rc = cmn_window_show(win);

    if (rc != CMN_SUCCESS) {

      goto case_cleanup_2;
    }
    rc = cmn_automation_capture_screenshot(win, filepath);

    if (rc != CMN_SUCCESS) {

      goto case_cleanup_2;
    }
  case_cleanup_2:
    if (tb2 != NULL) {
      clean_acc = cmn_screenshot_combine_teardown_destroy(
          clean_acc, cmn_textbox_destroy(&tb2));
    }
    if (tb1 != NULL) {
      clean_acc = cmn_screenshot_combine_teardown_destroy(
          clean_acc, cmn_textbox_destroy(&tb1));
    }
    if (rc != CMN_SUCCESS) {
      goto cleanup;
    }
    break;
  }
  case 3: { /* textview */
    cmn_textview_t *tv = NULL;
    cmn_rect_t rtv = {0, 0, 432, 210};
    rc = cmn_window_set_title(win, "cmn Native TextView (cmn_textview_t)");

    if (rc != CMN_SUCCESS) {

      goto case_cleanup_3;
    }
    rc = cmn_label_set_text(lbl_hdr, "Multi-Line Scrollable Text Editor "
                                     "(cmn_textview_t)");

    if (rc != CMN_SUCCESS) {

      goto case_cleanup_3;
    }
    rc = cmn_textview_create(&tv);

    if (rc != CMN_SUCCESS) {

      goto case_cleanup_3;
    }
    rc = cmn_textview_set_text(
        tv, "[INFO] Initialized cmn v0.1.0 runtime\n"
            "[INFO] Loaded SQLite Room database schema\n"
            "[SYNC] Fetched 24 records from remote endpoint\n"
            "[A11Y] Attached native accessibility tree "
            "roles\n");

    if (rc != CMN_SUCCESS) {

      goto case_cleanup_3;
    }
    rc = cmn_widget_set_bounds(tv, rtv);

    if (rc != CMN_SUCCESS) {

      goto case_cleanup_3;
    }
    rc = cmn_flex_add_child(flex, tv, NULL);

    if (rc != CMN_SUCCESS) {

      goto case_cleanup_3;
    }
    rc = cmn_window_set_layout(win, flex);

    if (rc != CMN_SUCCESS) {

      goto case_cleanup_3;
    }
    rc = cmn_window_set_size(win, 480, 360);

    if (rc != CMN_SUCCESS) {

      goto case_cleanup_3;
    }
    rc = cmn_window_show(win);

    if (rc != CMN_SUCCESS) {

      goto case_cleanup_3;
    }
    rc = cmn_automation_capture_screenshot(win, filepath);

    if (rc != CMN_SUCCESS) {

      goto case_cleanup_3;
    }
  case_cleanup_3:
    if (tv != NULL) {
      clean_acc = cmn_screenshot_combine_teardown_destroy(
          clean_acc, cmn_textview_destroy(&tv));
    }
    if (rc != CMN_SUCCESS) {
      goto cleanup;
    }
    break;
  }
  case 4: { /* checkbox */
    cmn_checkbox_t *cb1 = NULL, *cb2 = NULL, *cb3 = NULL;
    cmn_rect_t rcb = {0, 0, 432, 28};
    rc = cmn_window_set_title(win, "cmn Native CheckBox (cmn_checkbox_t)");

    if (rc != CMN_SUCCESS) {

      goto case_cleanup_4;
    }
    rc = cmn_label_set_text(lbl_hdr, "Two-State & Tri-State Checkboxes "
                                     "(cmn_checkbox_t)");

    if (rc != CMN_SUCCESS) {

      goto case_cleanup_4;
    }
    rc = cmn_checkbox_create(&cb1);

    if (rc != CMN_SUCCESS) {

      goto case_cleanup_4;
    }
    rc = cmn_checkbox_create(&cb2);

    if (rc != CMN_SUCCESS) {

      goto case_cleanup_4;
    }
    rc = cmn_checkbox_create_tristate(&cb3);

    if (rc != CMN_SUCCESS) {

      goto case_cleanup_4;
    }
    rc =
        cmn_checkbox_set_text(cb1, "Enable automatic background database sync");

    if (rc != CMN_SUCCESS) {

      goto case_cleanup_4;
    }
    rc = cmn_checkbox_set_state(cb1, CMN_CHECK_ON);

    if (rc != CMN_SUCCESS) {

      goto case_cleanup_4;
    }
    rc = cmn_checkbox_set_text(cb2, "Send anonymous crash diagnostics");

    if (rc != CMN_SUCCESS) {

      goto case_cleanup_4;
    }
    rc = cmn_checkbox_set_state(cb2, CMN_CHECK_OFF);

    if (rc != CMN_SUCCESS) {

      goto case_cleanup_4;
    }
    rc = cmn_checkbox_set_text(
        cb3, "Select all workspace modules (Tri-State Mixed)");

    if (rc != CMN_SUCCESS) {

      goto case_cleanup_4;
    }
    rc = cmn_checkbox_set_state(cb3, CMN_CHECK_MIXED);

    if (rc != CMN_SUCCESS) {

      goto case_cleanup_4;
    }
    rc = cmn_widget_set_bounds(cb1, rcb);

    if (rc != CMN_SUCCESS) {

      goto case_cleanup_4;
    }
    rc = cmn_widget_set_bounds(cb2, rcb);

    if (rc != CMN_SUCCESS) {

      goto case_cleanup_4;
    }
    rc = cmn_widget_set_bounds(cb3, rcb);

    if (rc != CMN_SUCCESS) {

      goto case_cleanup_4;
    }
    rc = cmn_flex_add_child(flex, cb1, NULL);

    if (rc != CMN_SUCCESS) {

      goto case_cleanup_4;
    }
    rc = cmn_flex_add_child(flex, cb2, NULL);

    if (rc != CMN_SUCCESS) {

      goto case_cleanup_4;
    }
    rc = cmn_flex_add_child(flex, cb3, NULL);

    if (rc != CMN_SUCCESS) {

      goto case_cleanup_4;
    }
    rc = cmn_window_set_layout(win, flex);

    if (rc != CMN_SUCCESS) {

      goto case_cleanup_4;
    }
    rc = cmn_window_set_size(win, 480, 360);

    if (rc != CMN_SUCCESS) {

      goto case_cleanup_4;
    }
    rc = cmn_window_show(win);

    if (rc != CMN_SUCCESS) {

      goto case_cleanup_4;
    }
    rc = cmn_automation_capture_screenshot(win, filepath);

    if (rc != CMN_SUCCESS) {

      goto case_cleanup_4;
    }
  case_cleanup_4:
    if (cb3 != NULL) {
      clean_acc = cmn_screenshot_combine_teardown_destroy(
          clean_acc, cmn_checkbox_destroy(&cb3));
    }
    if (cb2 != NULL) {
      clean_acc = cmn_screenshot_combine_teardown_destroy(
          clean_acc, cmn_checkbox_destroy(&cb2));
    }
    if (cb1 != NULL) {
      clean_acc = cmn_screenshot_combine_teardown_destroy(
          clean_acc, cmn_checkbox_destroy(&cb1));
    }
    if (rc != CMN_SUCCESS) {
      goto cleanup;
    }
    break;
  }
  case 5: { /* radiobutton */
    cmn_radiobutton_t *rb1 = NULL, *rb2 = NULL, *rb3 = NULL;
    cmn_rect_t rrb = {0, 0, 432, 28};
    rc =
        cmn_window_set_title(win, "cmn Native RadioButton (cmn_radiobutton_t)");

    if (rc != CMN_SUCCESS) {

      goto case_cleanup_5;
    }
    rc = cmn_label_set_text(lbl_hdr, "Mutually Exclusive Radio Buttons "
                                     "(cmn_radiobutton_t)");

    if (rc != CMN_SUCCESS) {

      goto case_cleanup_5;
    }
    rc = cmn_radiobutton_create(&rb1);

    if (rc != CMN_SUCCESS) {

      goto case_cleanup_5;
    }
    rc = cmn_radiobutton_create(&rb2);

    if (rc != CMN_SUCCESS) {

      goto case_cleanup_5;
    }
    rc = cmn_radiobutton_create(&rb3);

    if (rc != CMN_SUCCESS) {

      goto case_cleanup_5;
    }
    rc = cmn_radiobutton_set_text(rb1, "Release Mode (-O3, LTO Enabled)");

    if (rc != CMN_SUCCESS) {

      goto case_cleanup_5;
    }
    rc = cmn_radiobutton_set_selected(rb1, CMN_TRUE);

    if (rc != CMN_SUCCESS) {

      goto case_cleanup_5;
    }
    rc = cmn_radiobutton_set_text(rb2, "Debug Mode (-g, AddressSanitizer)");

    if (rc != CMN_SUCCESS) {

      goto case_cleanup_5;
    }
    rc = cmn_radiobutton_set_selected(rb2, CMN_FALSE);

    if (rc != CMN_SUCCESS) {

      goto case_cleanup_5;
    }
    rc = cmn_radiobutton_set_text(rb3, "Minimum Size (-Os, Strip Symbols)");

    if (rc != CMN_SUCCESS) {

      goto case_cleanup_5;
    }
    rc = cmn_radiobutton_set_selected(rb3, CMN_FALSE);

    if (rc != CMN_SUCCESS) {

      goto case_cleanup_5;
    }
    rc = cmn_widget_set_bounds(rb1, rrb);

    if (rc != CMN_SUCCESS) {

      goto case_cleanup_5;
    }
    rc = cmn_widget_set_bounds(rb2, rrb);

    if (rc != CMN_SUCCESS) {

      goto case_cleanup_5;
    }
    rc = cmn_widget_set_bounds(rb3, rrb);

    if (rc != CMN_SUCCESS) {

      goto case_cleanup_5;
    }
    rc = cmn_flex_add_child(flex, rb1, NULL);

    if (rc != CMN_SUCCESS) {

      goto case_cleanup_5;
    }
    rc = cmn_flex_add_child(flex, rb2, NULL);

    if (rc != CMN_SUCCESS) {

      goto case_cleanup_5;
    }
    rc = cmn_flex_add_child(flex, rb3, NULL);

    if (rc != CMN_SUCCESS) {

      goto case_cleanup_5;
    }
    rc = cmn_window_set_layout(win, flex);

    if (rc != CMN_SUCCESS) {

      goto case_cleanup_5;
    }
    rc = cmn_window_set_size(win, 480, 360);

    if (rc != CMN_SUCCESS) {

      goto case_cleanup_5;
    }
    rc = cmn_window_show(win);

    if (rc != CMN_SUCCESS) {

      goto case_cleanup_5;
    }
    rc = cmn_automation_capture_screenshot(win, filepath);

    if (rc != CMN_SUCCESS) {

      goto case_cleanup_5;
    }
  case_cleanup_5:
    if (rb3 != NULL) {
      clean_acc = cmn_screenshot_combine_teardown_destroy(
          clean_acc, cmn_radiobutton_destroy(&rb3));
    }
    if (rb2 != NULL) {
      clean_acc = cmn_screenshot_combine_teardown_destroy(
          clean_acc, cmn_radiobutton_destroy(&rb2));
    }
    if (rb1 != NULL) {
      clean_acc = cmn_screenshot_combine_teardown_destroy(
          clean_acc, cmn_radiobutton_destroy(&rb1));
    }
    if (rc != CMN_SUCCESS) {
      goto cleanup;
    }
    break;
  }
  case 6: { /* togglebutton */
    cmn_togglebutton_t *tb1 = NULL, *tb2 = NULL;
    cmn_rect_t rtb = {0, 0, 260, 34};
    rc = cmn_window_set_title(win,
                              "cmn Native ToggleButton (cmn_togglebutton_t)");

    if (rc != CMN_SUCCESS) {

      goto case_cleanup_6;
    }
    rc = cmn_label_set_text(lbl_hdr, "Latching Push Toggle Buttons "
                                     "(cmn_togglebutton_t)");

    if (rc != CMN_SUCCESS) {

      goto case_cleanup_6;
    }
    rc = cmn_togglebutton_create(&tb1);

    if (rc != CMN_SUCCESS) {

      goto case_cleanup_6;
    }
    rc = cmn_togglebutton_create(&tb2);

    if (rc != CMN_SUCCESS) {

      goto case_cleanup_6;
    }
    rc = cmn_togglebutton_set_text(tb1, "Live Telemetry Stream: ON");

    if (rc != CMN_SUCCESS) {

      goto case_cleanup_6;
    }
    rc = cmn_togglebutton_set_toggled(tb1, CMN_TRUE);

    if (rc != CMN_SUCCESS) {

      goto case_cleanup_6;
    }
    rc = cmn_togglebutton_set_text(tb2, "Offline Cache Mode: OFF");

    if (rc != CMN_SUCCESS) {

      goto case_cleanup_6;
    }
    rc = cmn_togglebutton_set_toggled(tb2, CMN_FALSE);

    if (rc != CMN_SUCCESS) {

      goto case_cleanup_6;
    }
    rc = cmn_widget_set_bounds(tb1, rtb);

    if (rc != CMN_SUCCESS) {

      goto case_cleanup_6;
    }
    rc = cmn_widget_set_bounds(tb2, rtb);

    if (rc != CMN_SUCCESS) {

      goto case_cleanup_6;
    }
    rc = cmn_flex_add_child(flex, tb1, NULL);

    if (rc != CMN_SUCCESS) {

      goto case_cleanup_6;
    }
    rc = cmn_flex_add_child(flex, tb2, NULL);

    if (rc != CMN_SUCCESS) {

      goto case_cleanup_6;
    }
    rc = cmn_window_set_layout(win, flex);

    if (rc != CMN_SUCCESS) {

      goto case_cleanup_6;
    }
    rc = cmn_window_set_size(win, 480, 360);

    if (rc != CMN_SUCCESS) {

      goto case_cleanup_6;
    }
    rc = cmn_window_show(win);

    if (rc != CMN_SUCCESS) {

      goto case_cleanup_6;
    }
    rc = cmn_automation_capture_screenshot(win, filepath);

    if (rc != CMN_SUCCESS) {

      goto case_cleanup_6;
    }
  case_cleanup_6:
    if (tb2 != NULL) {
      clean_acc = cmn_screenshot_combine_teardown_destroy(
          clean_acc, cmn_togglebutton_destroy(&tb2));
    }
    if (tb1 != NULL) {
      clean_acc = cmn_screenshot_combine_teardown_destroy(
          clean_acc, cmn_togglebutton_destroy(&tb1));
    }
    if (rc != CMN_SUCCESS) {
      goto cleanup;
    }
    break;
  }
  case 7: { /* line */
    cmn_line_t *ln1 = NULL, *ln2 = NULL;
    cmn_rect_t rln = {0, 0, 432, 16};
    rc = cmn_window_set_title(win, "cmn Native Separator Line (cmn_line_t)");

    if (rc != CMN_SUCCESS) {

      goto case_cleanup_7;
    }
    rc = cmn_label_set_text(lbl_hdr, "Section 1: Network Configuration");

    if (rc != CMN_SUCCESS) {

      goto case_cleanup_7;
    }
    rc = cmn_line_create_horizontal(&ln1);

    if (rc != CMN_SUCCESS) {

      goto case_cleanup_7;
    }
    rc =
        cmn_label_set_text(lbl_sub, "Section 2: Storage & Encryption Settings");

    if (rc != CMN_SUCCESS) {

      goto case_cleanup_7;
    }
    rc = cmn_line_create_horizontal(&ln2);

    if (rc != CMN_SUCCESS) {

      goto case_cleanup_7;
    }
    rc = cmn_widget_set_bounds(ln1, rln);

    if (rc != CMN_SUCCESS) {

      goto case_cleanup_7;
    }
    rc = cmn_widget_set_bounds(ln2, rln);

    if (rc != CMN_SUCCESS) {

      goto case_cleanup_7;
    }
    rc = cmn_flex_add_child(flex, ln1, NULL);

    if (rc != CMN_SUCCESS) {

      goto case_cleanup_7;
    }
    rc = cmn_flex_add_child(flex, lbl_sub, NULL);

    if (rc != CMN_SUCCESS) {

      goto case_cleanup_7;
    }
    rc = cmn_flex_add_child(flex, ln2, NULL);

    if (rc != CMN_SUCCESS) {

      goto case_cleanup_7;
    }
    rc = cmn_window_set_layout(win, flex);

    if (rc != CMN_SUCCESS) {

      goto case_cleanup_7;
    }
    rc = cmn_window_set_size(win, 480, 360);

    if (rc != CMN_SUCCESS) {

      goto case_cleanup_7;
    }
    rc = cmn_window_show(win);

    if (rc != CMN_SUCCESS) {

      goto case_cleanup_7;
    }
    rc = cmn_automation_capture_screenshot(win, filepath);

    if (rc != CMN_SUCCESS) {

      goto case_cleanup_7;
    }
  case_cleanup_7:
    if (ln2 != NULL) {
      clean_acc = cmn_screenshot_combine_teardown_destroy(
          clean_acc, cmn_line_destroy(&ln2));
    }
    if (ln1 != NULL) {
      clean_acc = cmn_screenshot_combine_teardown_destroy(
          clean_acc, cmn_line_destroy(&ln1));
    }
    if (rc != CMN_SUCCESS) {
      goto cleanup;
    }
    break;
  }
  case 8: { /* slider */
    cmn_slider_t *sl1 = NULL, *sl2 = NULL;
    cmn_rect_t rsl = {0, 0, 432, 32};
    rc = cmn_window_set_title(win, "cmn Native Slider (cmn_slider_t)");

    if (rc != CMN_SUCCESS) {

      goto case_cleanup_8;
    }
    rc = cmn_label_set_text(lbl_hdr, "Continuous & Discrete Trackbar Sliders "
                                     "(cmn_slider_t)");

    if (rc != CMN_SUCCESS) {

      goto case_cleanup_8;
    }
    rc = cmn_slider_create(&sl1);

    if (rc != CMN_SUCCESS) {

      goto case_cleanup_8;
    }
    rc = cmn_slider_create(&sl2);

    if (rc != CMN_SUCCESS) {

      goto case_cleanup_8;
    }
    rc = cmn_slider_set_value(sl1, 0.72);

    if (rc != CMN_SUCCESS) {

      goto case_cleanup_8;
    }
    rc = cmn_slider_set_steps(sl2, 10);

    if (rc != CMN_SUCCESS) {

      goto case_cleanup_8;
    }
    rc = cmn_slider_set_value(sl2, 0.40);

    if (rc != CMN_SUCCESS) {

      goto case_cleanup_8;
    }
    rc = cmn_label_set_text(lbl_sub,
                            "Audio Gain: 72%   |   Thread Pool Scale: 40%");

    if (rc != CMN_SUCCESS) {

      goto case_cleanup_8;
    }
    rc = cmn_widget_set_bounds(sl1, rsl);

    if (rc != CMN_SUCCESS) {

      goto case_cleanup_8;
    }
    rc = cmn_widget_set_bounds(sl2, rsl);

    if (rc != CMN_SUCCESS) {

      goto case_cleanup_8;
    }
    rc = cmn_flex_add_child(flex, sl1, NULL);

    if (rc != CMN_SUCCESS) {

      goto case_cleanup_8;
    }
    rc = cmn_flex_add_child(flex, sl2, NULL);

    if (rc != CMN_SUCCESS) {

      goto case_cleanup_8;
    }
    rc = cmn_flex_add_child(flex, lbl_sub, NULL);

    if (rc != CMN_SUCCESS) {

      goto case_cleanup_8;
    }
    rc = cmn_window_set_layout(win, flex);

    if (rc != CMN_SUCCESS) {

      goto case_cleanup_8;
    }
    rc = cmn_window_set_size(win, 480, 360);

    if (rc != CMN_SUCCESS) {

      goto case_cleanup_8;
    }
    rc = cmn_window_show(win);

    if (rc != CMN_SUCCESS) {

      goto case_cleanup_8;
    }
    rc = cmn_automation_capture_screenshot(win, filepath);

    if (rc != CMN_SUCCESS) {

      goto case_cleanup_8;
    }
  case_cleanup_8:
    if (sl2 != NULL) {
      clean_acc = cmn_screenshot_combine_teardown_destroy(
          clean_acc, cmn_slider_destroy(&sl2));
    }
    if (sl1 != NULL) {
      clean_acc = cmn_screenshot_combine_teardown_destroy(
          clean_acc, cmn_slider_destroy(&sl1));
    }
    if (rc != CMN_SUCCESS) {
      goto cleanup;
    }
    break;
  }
  case 9: { /* progress */
    cmn_progress_t *pr1 = NULL, *pr2 = NULL;
    cmn_rect_t rpr = {0, 0, 432, 28};
    rc = cmn_window_set_title(win, "cmn Native Progress Bar (cmn_progress_t)");

    if (rc != CMN_SUCCESS) {

      goto case_cleanup_9;
    }
    rc = cmn_label_set_text(lbl_hdr, "Progress Indicators (cmn_progress_t)");

    if (rc != CMN_SUCCESS) {

      goto case_cleanup_9;
    }
    rc = cmn_progress_create(&pr1);

    if (rc != CMN_SUCCESS) {

      goto case_cleanup_9;
    }
    rc = cmn_progress_create(&pr2);

    if (rc != CMN_SUCCESS) {

      goto case_cleanup_9;
    }
    rc = cmn_progress_set_value(pr1, 0.68);

    if (rc != CMN_SUCCESS) {

      goto case_cleanup_9;
    }
    rc = cmn_progress_set_value(pr2, 0.90);

    if (rc != CMN_SUCCESS) {

      goto case_cleanup_9;
    }
    rc = cmn_label_set_text(lbl_sub,
                            "Compiling C89 Targets: 68%  |  Linking Assets: "
                            "90%");

    if (rc != CMN_SUCCESS) {

      goto case_cleanup_9;
    }
    rc = cmn_widget_set_bounds(pr1, rpr);

    if (rc != CMN_SUCCESS) {

      goto case_cleanup_9;
    }
    rc = cmn_widget_set_bounds(pr2, rpr);

    if (rc != CMN_SUCCESS) {

      goto case_cleanup_9;
    }
    rc = cmn_flex_add_child(flex, pr1, NULL);

    if (rc != CMN_SUCCESS) {

      goto case_cleanup_9;
    }
    rc = cmn_flex_add_child(flex, pr2, NULL);

    if (rc != CMN_SUCCESS) {

      goto case_cleanup_9;
    }
    rc = cmn_flex_add_child(flex, lbl_sub, NULL);

    if (rc != CMN_SUCCESS) {

      goto case_cleanup_9;
    }
    rc = cmn_window_set_layout(win, flex);

    if (rc != CMN_SUCCESS) {

      goto case_cleanup_9;
    }
    rc = cmn_window_set_size(win, 480, 360);

    if (rc != CMN_SUCCESS) {

      goto case_cleanup_9;
    }
    rc = cmn_window_show(win);

    if (rc != CMN_SUCCESS) {

      goto case_cleanup_9;
    }
    rc = cmn_automation_capture_screenshot(win, filepath);

    if (rc != CMN_SUCCESS) {

      goto case_cleanup_9;
    }
  case_cleanup_9:
    if (pr2 != NULL) {
      clean_acc = cmn_screenshot_combine_teardown_destroy(
          clean_acc, cmn_progress_destroy(&pr2));
    }
    if (pr1 != NULL) {
      clean_acc = cmn_screenshot_combine_teardown_destroy(
          clean_acc, cmn_progress_destroy(&pr1));
    }
    if (rc != CMN_SUCCESS) {
      goto cleanup;
    }
    break;
  }
  case 10: { /* updown */
    cmn_flex_t *row = NULL;
    cmn_textbox_t *tb_val = NULL;
    cmn_updown_t *ud = NULL;
    cmn_rect_t rrow = {0, 0, 260, 32};
    cmn_rect_t rtb = {0, 0, 140, 28};
    cmn_rect_t rud = {0, 0, 80, 28};
    rc = cmn_window_set_title(win, "cmn Native UpDown Stepper (cmn_updown_t)");

    if (rc != CMN_SUCCESS) {

      goto case_cleanup_10;
    }
    rc = cmn_label_set_text(lbl_hdr,
                            "Numeric Up/Down Stepper Control (cmn_updown_t)");

    if (rc != CMN_SUCCESS) {

      goto case_cleanup_10;
    }
    rc = cmn_flex_create(&row);

    if (rc != CMN_SUCCESS) {

      goto case_cleanup_10;
    }
    rc = cmn_flex_set_direction(row, CMN_FLEX_ROW);

    if (rc != CMN_SUCCESS) {

      goto case_cleanup_10;
    }
    rc = cmn_flex_set_align_items(row, CMN_ALIGN_CENTER);

    if (rc != CMN_SUCCESS) {

      goto case_cleanup_10;
    }
    rc = cmn_flex_set_gap(row, 8, 8);

    if (rc != CMN_SUCCESS) {

      goto case_cleanup_10;
    }
    rc = cmn_textbox_create(&tb_val);

    if (rc != CMN_SUCCESS) {

      goto case_cleanup_10;
    }
    rc = cmn_textbox_set_text(tb_val, "45.0");

    if (rc != CMN_SUCCESS) {

      goto case_cleanup_10;
    }
    rc = cmn_updown_create(&ud);

    if (rc != CMN_SUCCESS) {

      goto case_cleanup_10;
    }
    rc = cmn_updown_set_step(ud, 5.0);

    if (rc != CMN_SUCCESS) {

      goto case_cleanup_10;
    }
    rc = cmn_updown_set_value(ud, 45.0);

    if (rc != CMN_SUCCESS) {

      goto case_cleanup_10;
    }
    rc = cmn_label_set_text(lbl_sub,
                            "Current Stepper Value: 45.0 (Step Increment: "
                            "5.0)");

    if (rc != CMN_SUCCESS) {

      goto case_cleanup_10;
    }
    rc = cmn_widget_set_bounds(row, rrow);

    if (rc != CMN_SUCCESS) {

      goto case_cleanup_10;
    }
    rc = cmn_widget_set_bounds(tb_val, rtb);

    if (rc != CMN_SUCCESS) {

      goto case_cleanup_10;
    }
    rc = cmn_widget_set_bounds(ud, rud);

    if (rc != CMN_SUCCESS) {

      goto case_cleanup_10;
    }
    rc = cmn_flex_add_child(row, tb_val, NULL);

    if (rc != CMN_SUCCESS) {

      goto case_cleanup_10;
    }
    rc = cmn_flex_add_child(row, ud, NULL);

    if (rc != CMN_SUCCESS) {

      goto case_cleanup_10;
    }
    rc = cmn_flex_add_child(flex, row, NULL);

    if (rc != CMN_SUCCESS) {

      goto case_cleanup_10;
    }
    rc = cmn_flex_add_child(flex, lbl_sub, NULL);

    if (rc != CMN_SUCCESS) {

      goto case_cleanup_10;
    }
    rc = cmn_window_set_layout(win, flex);

    if (rc != CMN_SUCCESS) {

      goto case_cleanup_10;
    }
    rc = cmn_window_set_size(win, 480, 360);

    if (rc != CMN_SUCCESS) {

      goto case_cleanup_10;
    }
    rc = cmn_window_show(win);

    if (rc != CMN_SUCCESS) {

      goto case_cleanup_10;
    }
    rc = cmn_automation_capture_screenshot(win, filepath);

    if (rc != CMN_SUCCESS) {

      goto case_cleanup_10;
    }
  case_cleanup_10:
    if (ud != NULL) {
      clean_acc = cmn_screenshot_combine_teardown_destroy(
          clean_acc, cmn_updown_destroy(&ud));
    }
    if (tb_val != NULL) {
      clean_acc = cmn_screenshot_combine_teardown_destroy(
          clean_acc, cmn_textbox_destroy(&tb_val));
    }
    if (row != NULL) {
      clean_acc = cmn_screenshot_combine_teardown_destroy(
          clean_acc, cmn_flex_destroy(&row));
    }
    if (rc != CMN_SUCCESS) {
      goto cleanup;
    }
    break;
  }
  default:
    rc = CMN_ERR_INVAL;
    goto cleanup;
  }

cleanup:
  if (lbl_sub != NULL) {
    clean_acc = cmn_screenshot_combine_teardown_destroy(
        clean_acc, cmn_label_destroy(&lbl_sub));
  }
  if (lbl_hdr != NULL) {
    clean_acc = cmn_screenshot_combine_teardown_destroy(
        clean_acc, cmn_label_destroy(&lbl_hdr));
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
