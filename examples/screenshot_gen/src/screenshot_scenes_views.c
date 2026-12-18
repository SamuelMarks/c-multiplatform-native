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
 * @file screenshot_scenes_views.c
 * @brief Native screenshot scene builders for selectors, rich views, and
 * containers (scenes 11..20).
 */

/**
 * @brief Captures a selector, rich view, or container showcase scene
 * (`11`..`20`) to `filepath`.
 * @param scene_id Scene index (`11`..`20`).
 * @param filepath Destination PNG file path.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_screenshot_capture_view_scene(int scene_id,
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
  case 11: { /* popup */
    cmn_popup_t *pu = NULL;
    cmn_rect_t rpu = {0, 0, 340, 32};
    rc = cmn_window_set_title(win, "cmn Native PopUp Menu (cmn_popup_t)");

    if (rc != CMN_SUCCESS) {

      goto case_cleanup_11;
    }
    rc = cmn_label_set_text(lbl_hdr, "Drop-Down Selection PopUp (cmn_popup_t)");

    if (rc != CMN_SUCCESS) {

      goto case_cleanup_11;
    }
    rc = cmn_popup_create(&pu);

    if (rc != CMN_SUCCESS) {

      goto case_cleanup_11;
    }
    rc = cmn_popup_add_item(pu, "macOS AppKit (Cocoa)");

    if (rc != CMN_SUCCESS) {

      goto case_cleanup_11;
    }
    rc = cmn_popup_add_item(pu, "Linux GTK+ 3");

    if (rc != CMN_SUCCESS) {

      goto case_cleanup_11;
    }
    rc = cmn_popup_add_item(pu, "Windows Win32 (ComCtl32)");

    if (rc != CMN_SUCCESS) {

      goto case_cleanup_11;
    }
    rc = cmn_popup_add_item(pu, "WebAssembly (HTML5 DOM)");

    if (rc != CMN_SUCCESS) {

      goto case_cleanup_11;
    }
    rc = cmn_popup_set_selected(pu, 0);

    if (rc != CMN_SUCCESS) {

      goto case_cleanup_11;
    }
    rc = cmn_label_set_text(lbl_sub,
                            "Selected Target Backend: macOS AppKit (Cocoa)");

    if (rc != CMN_SUCCESS) {

      goto case_cleanup_11;
    }
    rc = cmn_widget_set_bounds(pu, rpu);

    if (rc != CMN_SUCCESS) {

      goto case_cleanup_11;
    }
    rc = cmn_flex_add_child(flex, pu, NULL);

    if (rc != CMN_SUCCESS) {

      goto case_cleanup_11;
    }
    rc = cmn_flex_add_child(flex, lbl_sub, NULL);

    if (rc != CMN_SUCCESS) {

      goto case_cleanup_11;
    }
    rc = cmn_window_set_layout(win, flex);

    if (rc != CMN_SUCCESS) {

      goto case_cleanup_11;
    }
    rc = cmn_window_set_size(win, 480, 360);

    if (rc != CMN_SUCCESS) {

      goto case_cleanup_11;
    }
    rc = cmn_window_show(win);

    if (rc != CMN_SUCCESS) {

      goto case_cleanup_11;
    }
    rc = cmn_automation_capture_screenshot(win, filepath);

    if (rc != CMN_SUCCESS) {

      goto case_cleanup_11;
    }
  case_cleanup_11:
    if (pu != NULL) {
      clean_acc = cmn_screenshot_combine_teardown_destroy(
          clean_acc, cmn_popup_destroy(&pu));
    }
    if (rc != CMN_SUCCESS) {
      goto cleanup;
    }
    break;
  }
  case 12: { /* combo */
    cmn_combo_t *co = NULL;
    cmn_rect_t rco = {0, 0, 360, 32};
    rc = cmn_window_set_title(win, "cmn Native ComboBox (cmn_combo_t)");

    if (rc != CMN_SUCCESS) {

      goto case_cleanup_12;
    }
    rc = cmn_label_set_text(lbl_hdr, "Editable ComboBox Control (cmn_combo_t)");

    if (rc != CMN_SUCCESS) {

      goto case_cleanup_12;
    }
    rc = cmn_combo_create(&co);

    if (rc != CMN_SUCCESS) {

      goto case_cleanup_12;
    }
    rc = cmn_combo_add_item(co, "sqlite://local_cache.db");

    if (rc != CMN_SUCCESS) {

      goto case_cleanup_12;
    }
    rc = cmn_combo_add_item(co, "postgres://localhost:5432/app");

    if (rc != CMN_SUCCESS) {

      goto case_cleanup_12;
    }
    rc = cmn_combo_set_text(co, "sqlite://local_cache.db");

    if (rc != CMN_SUCCESS) {

      goto case_cleanup_12;
    }
    rc = cmn_label_set_text(lbl_sub, "Allows custom text entry or preset item "
                                     "selection");

    if (rc != CMN_SUCCESS) {

      goto case_cleanup_12;
    }
    rc = cmn_widget_set_bounds(co, rco);

    if (rc != CMN_SUCCESS) {

      goto case_cleanup_12;
    }
    rc = cmn_flex_add_child(flex, co, NULL);

    if (rc != CMN_SUCCESS) {

      goto case_cleanup_12;
    }
    rc = cmn_flex_add_child(flex, lbl_sub, NULL);

    if (rc != CMN_SUCCESS) {

      goto case_cleanup_12;
    }
    rc = cmn_window_set_layout(win, flex);

    if (rc != CMN_SUCCESS) {

      goto case_cleanup_12;
    }
    rc = cmn_window_set_size(win, 480, 360);

    if (rc != CMN_SUCCESS) {

      goto case_cleanup_12;
    }
    rc = cmn_window_show(win);

    if (rc != CMN_SUCCESS) {

      goto case_cleanup_12;
    }
    rc = cmn_automation_capture_screenshot(win, filepath);

    if (rc != CMN_SUCCESS) {

      goto case_cleanup_12;
    }
  case_cleanup_12:
    if (co != NULL) {
      clean_acc = cmn_screenshot_combine_teardown_destroy(
          clean_acc, cmn_combo_destroy(&co));
    }
    if (rc != CMN_SUCCESS) {
      goto cleanup;
    }
    break;
  }
  case 13: { /* listbox */
    cmn_listbox_t *lb = NULL;
    cmn_rect_t rlb = {0, 0, 432, 180};
    rc = cmn_window_set_title(win, "cmn Native ListBox (cmn_listbox_t)");

    if (rc != CMN_SUCCESS) {

      goto case_cleanup_13;
    }
    rc = cmn_label_set_text(lbl_hdr,
                            "Scrollable Checkable ListBox (cmn_listbox_t)");

    if (rc != CMN_SUCCESS) {

      goto case_cleanup_13;
    }
    rc = cmn_listbox_create(&lb);

    if (rc != CMN_SUCCESS) {

      goto case_cleanup_13;
    }
    rc = cmn_listbox_set_checkable(lb, CMN_TRUE);

    if (rc != CMN_SUCCESS) {

      goto case_cleanup_13;
    }
    rc = cmn_listbox_add_item(lb,
                              "Core Signals & Reactive State (cmn/signals.h)");

    if (rc != CMN_SUCCESS) {

      goto case_cleanup_13;
    }
    rc = cmn_listbox_add_item(
        lb, "CSS Flexbox & Grid Layout Engine (cmn/layout.h)");

    if (rc != CMN_SUCCESS) {

      goto case_cleanup_13;
    }
    rc = cmn_listbox_add_item(lb, "Room SQLite ORM Persistence (cmn/room.h)");

    if (rc != CMN_SUCCESS) {

      goto case_cleanup_13;
    }
    rc = cmn_listbox_add_item(lb, "UI Automation & Screenshot Testing "
                                  "(cmn/automation.h)");

    if (rc != CMN_SUCCESS) {

      goto case_cleanup_13;
    }
    rc = cmn_listbox_set_checked(lb, 0, CMN_TRUE);

    if (rc != CMN_SUCCESS) {

      goto case_cleanup_13;
    }
    rc = cmn_listbox_set_checked(lb, 1, CMN_TRUE);

    if (rc != CMN_SUCCESS) {

      goto case_cleanup_13;
    }
    rc = cmn_listbox_set_checked(lb, 3, CMN_TRUE);

    if (rc != CMN_SUCCESS) {

      goto case_cleanup_13;
    }
    rc = cmn_listbox_set_selected(lb, 1);

    if (rc != CMN_SUCCESS) {

      goto case_cleanup_13;
    }
    rc = cmn_widget_set_bounds(lb, rlb);

    if (rc != CMN_SUCCESS) {

      goto case_cleanup_13;
    }
    rc = cmn_flex_add_child(flex, lb, NULL);

    if (rc != CMN_SUCCESS) {

      goto case_cleanup_13;
    }
    rc = cmn_window_set_layout(win, flex);

    if (rc != CMN_SUCCESS) {

      goto case_cleanup_13;
    }
    rc = cmn_window_set_size(win, 480, 360);

    if (rc != CMN_SUCCESS) {

      goto case_cleanup_13;
    }
    rc = cmn_window_show(win);

    if (rc != CMN_SUCCESS) {

      goto case_cleanup_13;
    }
    rc = cmn_automation_capture_screenshot(win, filepath);

    if (rc != CMN_SUCCESS) {

      goto case_cleanup_13;
    }
  case_cleanup_13:
    if (lb != NULL) {
      clean_acc = cmn_screenshot_combine_teardown_destroy(
          clean_acc, cmn_listbox_destroy(&lb));
    }
    if (rc != CMN_SUCCESS) {
      goto cleanup;
    }
    break;
  }
  case 14: { /* imageview */
    cmn_imageview_t *iv = NULL;
    cmn_rect_t riv = {0, 0, 260, 160};
    rc = cmn_window_set_title(win, "cmn Native ImageView (cmn_imageview_t)");

    if (rc != CMN_SUCCESS) {

      goto case_cleanup_14;
    }
    rc = cmn_label_set_text(lbl_hdr, "Native Raster & Vector Image Display "
                                     "(cmn_imageview_t)");

    if (rc != CMN_SUCCESS) {

      goto case_cleanup_14;
    }
    rc = cmn_imageview_create(&iv);

    if (rc != CMN_SUCCESS) {

      goto case_cleanup_14;
    }
    rc = cmn_imageview_set_scale(iv, CMN_SCALE_ASPECT);

    if (rc != CMN_SUCCESS) {

      goto case_cleanup_14;
    }
    rc = cmn_label_set_text(lbl_sub,
                            "Scale Mode: CMN_SCALE_ASPECT (160x100 Preview)");

    if (rc != CMN_SUCCESS) {

      goto case_cleanup_14;
    }
    rc = cmn_widget_set_bounds(iv, riv);

    if (rc != CMN_SUCCESS) {

      goto case_cleanup_14;
    }
    rc = cmn_flex_add_child(flex, iv, NULL);

    if (rc != CMN_SUCCESS) {

      goto case_cleanup_14;
    }
    rc = cmn_flex_add_child(flex, lbl_sub, NULL);

    if (rc != CMN_SUCCESS) {

      goto case_cleanup_14;
    }
    rc = cmn_window_set_layout(win, flex);

    if (rc != CMN_SUCCESS) {

      goto case_cleanup_14;
    }
    rc = cmn_window_set_size(win, 480, 360);

    if (rc != CMN_SUCCESS) {

      goto case_cleanup_14;
    }
    rc = cmn_window_show(win);

    if (rc != CMN_SUCCESS) {

      goto case_cleanup_14;
    }
    rc = cmn_automation_capture_screenshot(win, filepath);

    if (rc != CMN_SUCCESS) {

      goto case_cleanup_14;
    }
  case_cleanup_14:
    if (iv != NULL) {
      clean_acc = cmn_screenshot_combine_teardown_destroy(
          clean_acc, cmn_imageview_destroy(&iv));
    }
    if (rc != CMN_SUCCESS) {
      goto cleanup;
    }
    break;
  }
  case 15: { /* tableview */
    cmn_tableview_t *tbl = NULL;
    cmn_rect_t rtbl = {0, 0, 432, 190};
    rc = cmn_window_set_title(win, "cmn Native TableView (cmn_tableview_t)");

    if (rc != CMN_SUCCESS) {

      goto case_cleanup_15;
    }
    rc = cmn_label_set_text(lbl_hdr,
                            "Multi-Column Data TableView (cmn_tableview_t)");

    if (rc != CMN_SUCCESS) {

      goto case_cleanup_15;
    }
    rc = cmn_tableview_create(&tbl);

    if (rc != CMN_SUCCESS) {

      goto case_cleanup_15;
    }
    rc = cmn_tableview_add_column(tbl, "ID", 60);

    if (rc != CMN_SUCCESS) {

      goto case_cleanup_15;
    }
    rc = cmn_tableview_add_column(tbl, "Module", 180);

    if (rc != CMN_SUCCESS) {

      goto case_cleanup_15;
    }
    rc = cmn_tableview_add_column(tbl, "Status", 120);

    if (rc != CMN_SUCCESS) {

      goto case_cleanup_15;
    }
    rc = cmn_tableview_set_row_count(tbl, 3);

    if (rc != CMN_SUCCESS) {

      goto case_cleanup_15;
    }
    rc = cmn_tableview_set_cell_text(tbl, 0, 0, "101");

    if (rc != CMN_SUCCESS) {

      goto case_cleanup_15;
    }
    rc = cmn_tableview_set_cell_text(tbl, 0, 1, "auth_service");

    if (rc != CMN_SUCCESS) {

      goto case_cleanup_15;
    }
    rc = cmn_tableview_set_cell_text(tbl, 0, 2, "Running");

    if (rc != CMN_SUCCESS) {

      goto case_cleanup_15;
    }
    rc = cmn_tableview_set_cell_text(tbl, 1, 0, "102");

    if (rc != CMN_SUCCESS) {

      goto case_cleanup_15;
    }
    rc = cmn_tableview_set_cell_text(tbl, 1, 1, "sqlite_sync");

    if (rc != CMN_SUCCESS) {

      goto case_cleanup_15;
    }
    rc = cmn_tableview_set_cell_text(tbl, 1, 2, "Synced");

    if (rc != CMN_SUCCESS) {

      goto case_cleanup_15;
    }
    rc = cmn_tableview_set_cell_text(tbl, 2, 0, "103");

    if (rc != CMN_SUCCESS) {

      goto case_cleanup_15;
    }
    rc = cmn_tableview_set_cell_text(tbl, 2, 1, "ui_renderer");

    if (rc != CMN_SUCCESS) {

      goto case_cleanup_15;
    }
    rc = cmn_tableview_set_cell_text(tbl, 2, 2, "Active");

    if (rc != CMN_SUCCESS) {

      goto case_cleanup_15;
    }
    rc = cmn_tableview_set_selected_row(tbl, 1);

    if (rc != CMN_SUCCESS) {

      goto case_cleanup_15;
    }
    rc = cmn_widget_set_bounds(tbl, rtbl);

    if (rc != CMN_SUCCESS) {

      goto case_cleanup_15;
    }
    rc = cmn_flex_add_child(flex, tbl, NULL);

    if (rc != CMN_SUCCESS) {

      goto case_cleanup_15;
    }
    rc = cmn_window_set_layout(win, flex);

    if (rc != CMN_SUCCESS) {

      goto case_cleanup_15;
    }
    rc = cmn_window_set_size(win, 480, 360);

    if (rc != CMN_SUCCESS) {

      goto case_cleanup_15;
    }
    rc = cmn_window_show(win);

    if (rc != CMN_SUCCESS) {

      goto case_cleanup_15;
    }
    rc = cmn_automation_capture_screenshot(win, filepath);

    if (rc != CMN_SUCCESS) {

      goto case_cleanup_15;
    }
  case_cleanup_15:
    if (tbl != NULL) {
      clean_acc = cmn_screenshot_combine_teardown_destroy(
          clean_acc, cmn_tableview_destroy(&tbl));
    }
    if (rc != CMN_SUCCESS) {
      goto cleanup;
    }
    break;
  }
  case 16: { /* view */
    cmn_view_t *cv = NULL;
    cmn_rect_t rcv = {0, 0, 432, 180};
    rc = cmn_window_set_title(win, "cmn Custom 2D Drawing View (cmn_view_t)");

    if (rc != CMN_SUCCESS) {

      goto case_cleanup_16;
    }
    rc = cmn_label_set_text(lbl_hdr, "Custom 2D Drawing Canvas (cmn_view_t)");

    if (rc != CMN_SUCCESS) {

      goto case_cleanup_16;
    }
    rc = cmn_view_create(&cv);

    if (rc != CMN_SUCCESS) {

      goto case_cleanup_16;
    }
    rc = cmn_label_set_text(lbl_sub,
                            "Supports custom paint, mouse, wheel & keyboard "
                            "callbacks");

    if (rc != CMN_SUCCESS) {

      goto case_cleanup_16;
    }
    rc = cmn_widget_set_bounds(cv, rcv);

    if (rc != CMN_SUCCESS) {

      goto case_cleanup_16;
    }
    rc = cmn_flex_add_child(flex, cv, NULL);

    if (rc != CMN_SUCCESS) {

      goto case_cleanup_16;
    }
    rc = cmn_flex_add_child(flex, lbl_sub, NULL);

    if (rc != CMN_SUCCESS) {

      goto case_cleanup_16;
    }
    rc = cmn_window_set_layout(win, flex);

    if (rc != CMN_SUCCESS) {

      goto case_cleanup_16;
    }
    rc = cmn_window_set_size(win, 480, 360);

    if (rc != CMN_SUCCESS) {

      goto case_cleanup_16;
    }
    rc = cmn_window_show(win);

    if (rc != CMN_SUCCESS) {

      goto case_cleanup_16;
    }
    rc = cmn_automation_capture_screenshot(win, filepath);

    if (rc != CMN_SUCCESS) {

      goto case_cleanup_16;
    }
  case_cleanup_16:
    if (cv != NULL) {
      clean_acc = cmn_screenshot_combine_teardown_destroy(
          clean_acc, cmn_view_destroy(&cv));
    }
    if (rc != CMN_SUCCESS) {
      goto cleanup;
    }
    break;
  }
  case 17: { /* webview */
    cmn_webview_t *wv = NULL;
    cmn_rect_t rwv = {0, 0, 432, 200};
    rc = cmn_window_set_title(win, "cmn Embedded WebView (cmn_webview_t)");

    if (rc != CMN_SUCCESS) {

      goto case_cleanup_17;
    }
    rc =
        cmn_label_set_text(lbl_hdr, "Embedded Browser WebView (cmn_webview_t)");

    if (rc != CMN_SUCCESS) {

      goto case_cleanup_17;
    }
    rc = cmn_webview_create(&wv);

    if (rc != CMN_SUCCESS) {

      goto case_cleanup_17;
    }
    rc = cmn_webview_navigate(wv, "https://github.com/SamuelMarks/"
                                  "c-multiplatform-native");

    if (rc != CMN_SUCCESS) {

      goto case_cleanup_17;
    }
    rc = cmn_webview_load_html(wv,
                               "Interactive HTML5/JS bridge inside native C89 "
                               "window.");

    if (rc != CMN_SUCCESS) {

      goto case_cleanup_17;
    }
    rc = cmn_widget_set_bounds(wv, rwv);

    if (rc != CMN_SUCCESS) {

      goto case_cleanup_17;
    }
    rc = cmn_flex_add_child(flex, wv, NULL);

    if (rc != CMN_SUCCESS) {

      goto case_cleanup_17;
    }
    rc = cmn_window_set_layout(win, flex);

    if (rc != CMN_SUCCESS) {

      goto case_cleanup_17;
    }
    rc = cmn_window_set_size(win, 480, 360);

    if (rc != CMN_SUCCESS) {

      goto case_cleanup_17;
    }
    rc = cmn_window_show(win);

    if (rc != CMN_SUCCESS) {

      goto case_cleanup_17;
    }
    rc = cmn_automation_capture_screenshot(win, filepath);

    if (rc != CMN_SUCCESS) {

      goto case_cleanup_17;
    }
  case_cleanup_17:
    if (wv != NULL) {
      clean_acc = cmn_screenshot_combine_teardown_destroy(
          clean_acc, cmn_webview_destroy(&wv));
    }
    if (rc != CMN_SUCCESS) {
      goto cleanup;
    }
    break;
  }
  case 18: { /* panel */
    cmn_panel_t *pnl = NULL;
    cmn_rect_t rpnl = {0, 0, 432, 180};
    rc = cmn_window_set_title(win, "cmn Native Panel Container (cmn_panel_t)");

    if (rc != CMN_SUCCESS) {

      goto case_cleanup_18;
    }
    rc = cmn_label_set_text(lbl_hdr,
                            "Grouped Panel Sub-Container (cmn_panel_t)");

    if (rc != CMN_SUCCESS) {

      goto case_cleanup_18;
    }
    rc = cmn_panel_create_scroll(&pnl);

    if (rc != CMN_SUCCESS) {

      goto case_cleanup_18;
    }
    rc =
        cmn_label_set_text(lbl_sub, "Supports bordered grouping and scrollable "
                                    "viewports");

    if (rc != CMN_SUCCESS) {

      goto case_cleanup_18;
    }
    rc = cmn_widget_set_bounds(pnl, rpnl);

    if (rc != CMN_SUCCESS) {

      goto case_cleanup_18;
    }
    rc = cmn_flex_add_child(flex, pnl, NULL);

    if (rc != CMN_SUCCESS) {

      goto case_cleanup_18;
    }
    rc = cmn_flex_add_child(flex, lbl_sub, NULL);

    if (rc != CMN_SUCCESS) {

      goto case_cleanup_18;
    }
    rc = cmn_window_set_layout(win, flex);

    if (rc != CMN_SUCCESS) {

      goto case_cleanup_18;
    }
    rc = cmn_window_set_size(win, 480, 360);

    if (rc != CMN_SUCCESS) {

      goto case_cleanup_18;
    }
    rc = cmn_window_show(win);

    if (rc != CMN_SUCCESS) {

      goto case_cleanup_18;
    }
    rc = cmn_automation_capture_screenshot(win, filepath);

    if (rc != CMN_SUCCESS) {

      goto case_cleanup_18;
    }
  case_cleanup_18:
    if (pnl != NULL) {
      clean_acc = cmn_screenshot_combine_teardown_destroy(
          clean_acc, cmn_panel_destroy(&pnl));
    }
    if (rc != CMN_SUCCESS) {
      goto cleanup;
    }
    break;
  }
  case 19: { /* tabs */
    cmn_tabs_t *tabs = NULL;
    cmn_label_t *page0 = NULL, *page1 = NULL;
    cmn_rect_t rtabs = {0, 0, 432, 200};
    rc = cmn_window_set_title(win, "cmn Native Tabbed Container (cmn_tabs_t)");

    if (rc != CMN_SUCCESS) {

      goto case_cleanup_19;
    }
    rc =
        cmn_label_set_text(lbl_hdr, "Multi-Page Tabbed Container (cmn_tabs_t)");

    if (rc != CMN_SUCCESS) {

      goto case_cleanup_19;
    }
    rc = cmn_tabs_create(&tabs);

    if (rc != CMN_SUCCESS) {

      goto case_cleanup_19;
    }
    rc = cmn_label_create(&page0);

    if (rc != CMN_SUCCESS) {

      goto case_cleanup_19;
    }
    rc = cmn_label_create(&page1);

    if (rc != CMN_SUCCESS) {

      goto case_cleanup_19;
    }
    rc = cmn_label_set_text(page0, "General Workspace Settings & Preferences");

    if (rc != CMN_SUCCESS) {

      goto case_cleanup_19;
    }
    rc = cmn_label_set_text(page1, "Database Connection Pool & Sync Rules");

    if (rc != CMN_SUCCESS) {

      goto case_cleanup_19;
    }
    rc = cmn_tabs_add_tab(tabs, "General", page0);

    if (rc != CMN_SUCCESS) {

      goto case_cleanup_19;
    }
    rc = cmn_tabs_add_tab(tabs, "Database", page1);

    if (rc != CMN_SUCCESS) {

      goto case_cleanup_19;
    }
    rc = cmn_tabs_add_tab(tabs, "Advanced", NULL);

    if (rc != CMN_SUCCESS) {

      goto case_cleanup_19;
    }
    rc = cmn_tabs_set_selected(tabs, 0);

    if (rc != CMN_SUCCESS) {

      goto case_cleanup_19;
    }
    rc = cmn_widget_set_bounds(tabs, rtabs);

    if (rc != CMN_SUCCESS) {

      goto case_cleanup_19;
    }
    rc = cmn_flex_add_child(flex, tabs, NULL);

    if (rc != CMN_SUCCESS) {

      goto case_cleanup_19;
    }
    rc = cmn_window_set_layout(win, flex);

    if (rc != CMN_SUCCESS) {

      goto case_cleanup_19;
    }
    rc = cmn_window_set_size(win, 480, 360);

    if (rc != CMN_SUCCESS) {

      goto case_cleanup_19;
    }
    rc = cmn_window_show(win);

    if (rc != CMN_SUCCESS) {

      goto case_cleanup_19;
    }
    rc = cmn_automation_capture_screenshot(win, filepath);

    if (rc != CMN_SUCCESS) {

      goto case_cleanup_19;
    }
  case_cleanup_19:
    if (tabs != NULL) {
      clean_acc = cmn_screenshot_combine_teardown_destroy(
          clean_acc, cmn_tabs_destroy(&tabs));
    }
    if (page1 != NULL) {
      clean_acc = cmn_screenshot_combine_teardown_destroy(
          clean_acc, cmn_label_destroy(&page1));
    }
    if (page0 != NULL) {
      clean_acc = cmn_screenshot_combine_teardown_destroy(
          clean_acc, cmn_label_destroy(&page0));
    }
    if (rc != CMN_SUCCESS) {
      goto cleanup;
    }
    break;
  }
  default: { /* 20: splitview */
    cmn_splitview_t *sv = NULL;
    cmn_textbox_t *left_pane = NULL;
    cmn_textview_t *right_pane = NULL;
    cmn_rect_t rsv = {0, 0, 432, 200};
    rc = cmn_window_set_title(win, "cmn Native SplitView (cmn_splitview_t)");

    if (rc != CMN_SUCCESS) {

      goto case_cleanup_20;
    }
    rc = cmn_label_set_text(lbl_hdr,
                            "Resizable SplitView Divider (cmn_splitview_t)");

    if (rc != CMN_SUCCESS) {

      goto case_cleanup_20;
    }
    rc = cmn_splitview_create_vertical(&sv);

    if (rc != CMN_SUCCESS) {

      goto case_cleanup_20;
    }
    rc = cmn_textbox_create(&left_pane);

    if (rc != CMN_SUCCESS) {

      goto case_cleanup_20;
    }
    rc = cmn_textview_create(&right_pane);

    if (rc != CMN_SUCCESS) {

      goto case_cleanup_20;
    }
    rc = cmn_textbox_set_text(left_pane, "Navigation Tree");

    if (rc != CMN_SUCCESS) {

      goto case_cleanup_20;
    }
    rc = cmn_textview_set_text(right_pane,
                               "Detail Inspector Pane\nSplit Ratio: 45% / 55%");

    if (rc != CMN_SUCCESS) {

      goto case_cleanup_20;
    }
    rc = cmn_splitview_set_children(sv, left_pane, right_pane);

    if (rc != CMN_SUCCESS) {

      goto case_cleanup_20;
    }
    rc = cmn_splitview_set_pos(sv, 0.45);

    if (rc != CMN_SUCCESS) {

      goto case_cleanup_20;
    }
    rc = cmn_widget_set_bounds(sv, rsv);

    if (rc != CMN_SUCCESS) {

      goto case_cleanup_20;
    }
    rc = cmn_flex_add_child(flex, sv, NULL);

    if (rc != CMN_SUCCESS) {

      goto case_cleanup_20;
    }
    rc = cmn_window_set_layout(win, flex);

    if (rc != CMN_SUCCESS) {

      goto case_cleanup_20;
    }
    rc = cmn_window_set_size(win, 480, 360);

    if (rc != CMN_SUCCESS) {

      goto case_cleanup_20;
    }
    rc = cmn_window_show(win);

    if (rc != CMN_SUCCESS) {

      goto case_cleanup_20;
    }
    rc = cmn_automation_capture_screenshot(win, filepath);

    if (rc != CMN_SUCCESS) {

      goto case_cleanup_20;
    }
  case_cleanup_20:
    if (sv != NULL) {
      clean_acc = cmn_screenshot_combine_teardown_destroy(
          clean_acc, cmn_splitview_destroy(&sv));
    }
    if (right_pane != NULL) {
      clean_acc = cmn_screenshot_combine_teardown_destroy(
          clean_acc, cmn_textview_destroy(&right_pane));
    }
    if (left_pane != NULL) {
      clean_acc = cmn_screenshot_combine_teardown_destroy(
          clean_acc, cmn_textbox_destroy(&left_pane));
    }
    if (rc != CMN_SUCCESS) {
      goto cleanup;
    }
    break;
  }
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
