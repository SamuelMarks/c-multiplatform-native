/* clang-format off */
#include "greatest.h"
#include "../src/cmn_internal.h"
#include "../src/handle_map.h"
#include "cmn/app.h"
#include "cmn/memory.h"
#include "cmn/string_safe.h"
#include "cmn/widget.h"
#include <string.h>
#include <stdio.h>
/* clang-format on */

/**
 * @file test_widgets_properties.c
 * @brief Behavioral unit tests for extended widget properties, full branch
 * coverage, and allocation rollback paths.
 */

/**
 * @brief Generic callback incrementing an integer counter for widget events.
 * @param userdata Pointer to an `int` counter.
 * @return CMN_SUCCESS on success.
 */
static cmn_error_e widget_event_counter_cb(void *userdata) {
  int *count = (int *)userdata;
  if (count != NULL) {
    (*count)++;
  }
  return CMN_SUCCESS;
}

/**
 * @brief Virtualized TableView cell data provider for testing `OnData`.
 * @param row Requested row index.
 * @param col Requested column index.
 * @param out_buf Output buffer for cell text.
 * @param buf_size Output buffer size.
 * @param userdata Optional error code override pointer.
 * @return CMN_SUCCESS or error code in `userdata`.
 */
static cmn_error_e test_tableview_on_data_cb(uint32_t row, uint32_t col,
                                             char *out_buf, size_t buf_size,
                                             void *userdata) {
  if (userdata != NULL && *(int *)userdata != 0) {
    return CMN_ERR_IO;
  }
  return cmn_strcpy_s(out_buf, buf_size,
                      (row == 0 && col == 0) ? "VirtualCell" : "OtherCell");
}

/**
 * @brief Tests extended Window, Menu, FilePicker, Button, Label, TextBox,
 * TextView, TableView, Custom View, and Cell-level widget controls.
 * @return Greatest test result code.
 */
TEST test_extended_widget_properties(void) {
  cmn_app_t *app = NULL;
  cmn_window_t *win = NULL;
  cmn_button_t *btn = NULL;
  cmn_button_t *out_btn = NULL;
  cmn_label_t *lbl = NULL;
  cmn_textbox_t *tb = NULL;
  cmn_textview_t *txv = NULL;
  cmn_menu_t *menu = NULL;
  cmn_menu_t *sub = NULL;
  cmn_filepicker_t *fp = NULL;
  cmn_tableview_t *tv = NULL;
  cmn_view_t *view = NULL;
  cmn_cursor_e cur = CMN_CURSOR_ARROW;
  cmn_bool_t bval = CMN_FALSE;
  cmn_check_state_e cstate = CMN_CHECK_OFF;
  cmn_filepicker_mode_e fpmode = CMN_FILEPICKER_OPEN_FILE;
  cmn_text_align_e align = CMN_TEXT_ALIGN_LEFT;
  const char *exts[2] = {"png", "jpg"};
  const char *bad_exts[2] = {"png", NULL};
  const char *txt = NULL;
  size_t sz = 0;
  uint32_t u0 = 0;
  uint32_t u1 = 0;
  double dval = 0.0;
  int i0 = 0;
  int i1 = 0;
  int events = 0;
  int fail_data = 0;
  int k;
  cmn_rect_t r = {10, 20, 50, 40};
  cmn_rect_t bad_r = {0, 0, -1, 10};
  cmn_edges_t pad = {4, 8, 4, 8};
  cmn_edges_t out_pad = {0, 0, 0, 0};
  cmn_edges_t bad_pad = {-1, 0, 0, 0};

  ASSERT_EQ(CMN_SUCCESS, cmn_app_create(&app));
  ASSERT_EQ(CMN_SUCCESS, cmn_window_create(app, &win));
  ASSERT_EQ(CMN_SUCCESS, cmn_button_create(&btn));
  ASSERT_EQ(CMN_SUCCESS, cmn_label_create(&lbl));
  ASSERT_EQ(CMN_SUCCESS, cmn_textbox_create(&tb));
  ASSERT_EQ(CMN_SUCCESS, cmn_textview_create(&txv));
  ASSERT_EQ(CMN_SUCCESS, cmn_menu_create(&menu));
  ASSERT_EQ(CMN_SUCCESS, cmn_menu_create(&sub));
  ASSERT_EQ(CMN_SUCCESS, cmn_filepicker_create(&fp));
  ASSERT_EQ(CMN_SUCCESS, cmn_tableview_create(&tv));
  ASSERT_EQ(CMN_SUCCESS, cmn_view_create(&view));

  /* Window extended parity */
  ASSERT_EQ(CMN_ERR_INVAL, cmn_window_set_default_button(NULL, btn));
  ASSERT_EQ(CMN_ERR_INVAL,
            cmn_window_set_default_button(win, (cmn_button_t *)(void *)lbl));
  ASSERT_EQ(CMN_SUCCESS, cmn_window_set_default_button(win, btn));
  ASSERT_EQ(CMN_ERR_INVAL, cmn_window_get_default_button(NULL, &out_btn));
  ASSERT_EQ(CMN_ERR_INVAL, cmn_window_get_default_button(win, NULL));
  ASSERT_EQ(CMN_SUCCESS, cmn_window_get_default_button(win, &out_btn));
  ASSERT_EQ(btn, out_btn);
  ASSERT_EQ(CMN_SUCCESS, cmn_window_set_default_button(win, NULL));

  ASSERT_EQ(CMN_ERR_INVAL, cmn_window_set_cursor(NULL, CMN_CURSOR_HAND));
  ASSERT_EQ(CMN_ERR_INVAL, cmn_window_set_cursor(win, (cmn_cursor_e)99));
  ASSERT_EQ(CMN_SUCCESS, cmn_window_set_cursor(win, CMN_CURSOR_HAND));
  ASSERT_EQ(CMN_ERR_INVAL, cmn_window_get_cursor(NULL, &cur));
  ASSERT_EQ(CMN_ERR_INVAL, cmn_window_get_cursor(win, NULL));
  ASSERT_EQ(CMN_SUCCESS, cmn_window_get_cursor(win, &cur));
  ASSERT_EQ(CMN_CURSOR_HAND, cur);

  ASSERT_EQ(CMN_ERR_INVAL, cmn_window_client_to_screen(NULL, 5, 10, &i0, &i1));
  ASSERT_EQ(CMN_ERR_INVAL, cmn_window_client_to_screen(win, 5, 10, NULL, &i1));
  ASSERT_EQ(CMN_ERR_INVAL, cmn_window_client_to_screen(win, 5, 10, &i0, NULL));
  ASSERT_EQ(CMN_SUCCESS, cmn_window_client_to_screen(win, 5, 10, &i0, &i1));
  ASSERT_EQ(5, i0);
  ASSERT_EQ(10, i1);

  ASSERT_EQ(CMN_ERR_INVAL, cmn_window_set_on_close(NULL, NULL, NULL));
  ASSERT_EQ(CMN_ERR_INVAL, cmn_window_trigger_close(NULL));
  ASSERT_EQ(CMN_SUCCESS, cmn_window_trigger_close(win));
  ASSERT_EQ(CMN_SUCCESS,
            cmn_window_set_on_close(win, widget_event_counter_cb, &events));
  ASSERT_EQ(CMN_SUCCESS, cmn_window_trigger_close(win));
  ASSERT_EQ(1, events);

  ASSERT_EQ(CMN_ERR_INVAL, cmn_window_set_on_moved(NULL, NULL, NULL));
  ASSERT_EQ(CMN_ERR_INVAL, cmn_window_trigger_moved(NULL));
  ASSERT_EQ(CMN_SUCCESS, cmn_window_trigger_moved(win));
  ASSERT_EQ(CMN_SUCCESS,
            cmn_window_set_on_moved(win, widget_event_counter_cb, &events));
  ASSERT_EQ(CMN_SUCCESS, cmn_window_trigger_moved(win));
  ASSERT_EQ(2, events);

  ASSERT_EQ(CMN_ERR_INVAL, cmn_window_set_on_activate(NULL, NULL, NULL));
  ASSERT_EQ(CMN_ERR_INVAL, cmn_window_trigger_activate(NULL));
  ASSERT_EQ(CMN_SUCCESS, cmn_window_trigger_activate(win));
  ASSERT_EQ(CMN_SUCCESS,
            cmn_window_set_on_activate(win, widget_event_counter_cb, &events));
  ASSERT_EQ(CMN_SUCCESS, cmn_window_trigger_activate(win));
  ASSERT_EQ(3, events);

  /* Menu extended parity */
  ASSERT_EQ(CMN_ERR_INVAL, cmn_menu_add_separator(NULL));
  ASSERT_EQ(CMN_ERR_INVAL, cmn_menu_add_submenu(NULL, "Sub", sub));
  ASSERT_EQ(CMN_ERR_INVAL, cmn_menu_add_submenu(menu, NULL, sub));
  ASSERT_EQ(CMN_ERR_INVAL, cmn_menu_add_submenu(menu, "Sub", NULL));
  ASSERT_EQ(CMN_SUCCESS, cmn_menu_add_submenu(menu, "Sub", sub));
  for (k = 0; k < 31; ++k) {
    ASSERT_EQ(CMN_SUCCESS, cmn_menu_add_separator(menu));
  }
  ASSERT_EQ(CMN_ERR_NOMEM, cmn_menu_add_separator(menu));
  ASSERT_EQ(CMN_ERR_NOMEM, cmn_menu_add_submenu(menu, "Overflow", sub));

  ASSERT_EQ(CMN_ERR_INVAL, cmn_menu_set_item_enabled(NULL, 0, CMN_FALSE));
  ASSERT_EQ(CMN_ERR_INVAL, cmn_menu_set_item_enabled(menu, -1, CMN_FALSE));
  ASSERT_EQ(CMN_ERR_INVAL, cmn_menu_set_item_enabled(menu, 32, CMN_FALSE));
  ASSERT_EQ(CMN_ERR_INVAL, cmn_menu_set_item_enabled(menu, 0, 2));
  ASSERT_EQ(CMN_SUCCESS, cmn_menu_set_item_enabled(menu, 0, CMN_FALSE));
  ASSERT_EQ(CMN_ERR_INVAL, cmn_menu_get_item_enabled(NULL, 0, &bval));
  ASSERT_EQ(CMN_ERR_INVAL, cmn_menu_get_item_enabled(menu, -1, &bval));
  ASSERT_EQ(CMN_ERR_INVAL, cmn_menu_get_item_enabled(menu, 32, &bval));
  ASSERT_EQ(CMN_ERR_INVAL, cmn_menu_get_item_enabled(menu, 0, NULL));
  ASSERT_EQ(CMN_SUCCESS, cmn_menu_get_item_enabled(menu, 0, &bval));
  ASSERT_EQ(CMN_FALSE, bval);

  ASSERT_EQ(CMN_ERR_INVAL, cmn_menu_set_item_state(NULL, 0, CMN_CHECK_ON));
  ASSERT_EQ(CMN_ERR_INVAL, cmn_menu_set_item_state(menu, -1, CMN_CHECK_ON));
  ASSERT_EQ(CMN_ERR_INVAL, cmn_menu_set_item_state(menu, 32, CMN_CHECK_ON));
  ASSERT_EQ(CMN_ERR_INVAL,
            cmn_menu_set_item_state(menu, 0, (cmn_check_state_e)99));
  ASSERT_EQ(CMN_SUCCESS, cmn_menu_set_item_state(menu, 0, CMN_CHECK_ON));
  ASSERT_EQ(CMN_ERR_INVAL, cmn_menu_get_item_state(NULL, 0, &cstate));
  ASSERT_EQ(CMN_ERR_INVAL, cmn_menu_get_item_state(menu, -1, &cstate));
  ASSERT_EQ(CMN_ERR_INVAL, cmn_menu_get_item_state(menu, 32, &cstate));
  ASSERT_EQ(CMN_ERR_INVAL, cmn_menu_get_item_state(menu, 0, NULL));
  ASSERT_EQ(CMN_SUCCESS, cmn_menu_get_item_state(menu, 0, &cstate));
  ASSERT_EQ(CMN_CHECK_ON, cstate);

  ASSERT_EQ(CMN_ERR_INVAL, cmn_menu_popup(NULL, win, 10, 10));
  ASSERT_EQ(CMN_ERR_INVAL, cmn_menu_popup(menu, NULL, 10, 10));
  ASSERT_EQ(CMN_SUCCESS, cmn_menu_popup(menu, win, 10, 10));

  /* FilePicker extended parity */
  ASSERT_EQ(CMN_ERR_INVAL,
            cmn_filepicker_set_mode(NULL, CMN_FILEPICKER_SAVE_FILE));
  ASSERT_EQ(CMN_ERR_INVAL,
            cmn_filepicker_set_mode(fp, (cmn_filepicker_mode_e)99));
  ASSERT_EQ(CMN_SUCCESS,
            cmn_filepicker_set_mode(fp, CMN_FILEPICKER_SELECT_DIR));
  ASSERT_EQ(CMN_ERR_INVAL, cmn_filepicker_get_mode(NULL, &fpmode));
  ASSERT_EQ(CMN_ERR_INVAL, cmn_filepicker_get_mode(fp, NULL));
  ASSERT_EQ(CMN_SUCCESS, cmn_filepicker_get_mode(fp, &fpmode));
  ASSERT_EQ(CMN_FILEPICKER_SELECT_DIR, fpmode);

  ASSERT_EQ(CMN_ERR_INVAL, cmn_filepicker_set_filetypes(NULL, exts, 2));
  ASSERT_EQ(CMN_ERR_INVAL, cmn_filepicker_set_filetypes(fp, NULL, 2));
  ASSERT_EQ(CMN_ERR_INVAL, cmn_filepicker_set_filetypes(fp, bad_exts, 2));
  ASSERT_EQ(CMN_SUCCESS, cmn_filepicker_set_filetypes(fp, exts, 2));
  ASSERT_EQ(CMN_ERR_INVAL, cmn_filepicker_get_filetype_count(NULL, &sz));
  ASSERT_EQ(CMN_ERR_INVAL, cmn_filepicker_get_filetype_count(fp, NULL));
  ASSERT_EQ(CMN_SUCCESS, cmn_filepicker_get_filetype_count(fp, &sz));
  ASSERT_EQ((size_t)2, sz);

  /* Button extended parity */
  ASSERT_EQ(CMN_ERR_INVAL, cmn_button_set_tooltip(NULL, "Tip"));
  ASSERT_EQ(CMN_ERR_INVAL, cmn_button_set_tooltip(btn, NULL));
  ASSERT_EQ(CMN_SUCCESS, cmn_button_set_tooltip(btn, "Click me"));
  ASSERT_EQ(CMN_ERR_INVAL, cmn_button_get_tooltip(NULL, &txt));
  ASSERT_EQ(CMN_ERR_INVAL, cmn_button_get_tooltip(btn, NULL));
  ASSERT_EQ(CMN_SUCCESS, cmn_button_get_tooltip(btn, &txt));
  ASSERT_STR_EQ("Click me", txt);

  ASSERT_EQ(CMN_ERR_INVAL, cmn_button_set_image(NULL, "icon.png"));
  ASSERT_EQ(CMN_ERR_INVAL, cmn_button_set_image(btn, NULL));
  ASSERT_EQ(CMN_SUCCESS, cmn_button_set_image(btn, "icon.png"));
  ASSERT_EQ(CMN_ERR_INVAL, cmn_button_get_image(NULL, &txt));
  ASSERT_EQ(CMN_ERR_INVAL, cmn_button_get_image(btn, NULL));
  ASSERT_EQ(CMN_SUCCESS, cmn_button_get_image(btn, &txt));
  ASSERT_STR_EQ("icon.png", txt);

  /* Label extended parity */
  ASSERT_EQ(CMN_ERR_INVAL, cmn_label_set_multiline(NULL, CMN_TRUE));
  ASSERT_EQ(CMN_ERR_INVAL, cmn_label_set_multiline(lbl, 2));
  ASSERT_EQ(CMN_SUCCESS, cmn_label_set_multiline(lbl, CMN_TRUE));
  ASSERT_EQ(CMN_ERR_INVAL, cmn_label_get_multiline(NULL, &bval));
  ASSERT_EQ(CMN_ERR_INVAL, cmn_label_get_multiline(lbl, NULL));
  ASSERT_EQ(CMN_SUCCESS, cmn_label_get_multiline(lbl, &bval));
  ASSERT_EQ(CMN_TRUE, bval);

  ASSERT_EQ(CMN_ERR_INVAL, cmn_label_set_align(NULL, CMN_TEXT_ALIGN_CENTER));
  ASSERT_EQ(CMN_ERR_INVAL, cmn_label_set_align(lbl, (cmn_text_align_e)99));
  ASSERT_EQ(CMN_SUCCESS, cmn_label_set_align(lbl, CMN_TEXT_ALIGN_CENTER));
  ASSERT_EQ(CMN_ERR_INVAL, cmn_label_get_align(NULL, &align));
  ASSERT_EQ(CMN_ERR_INVAL, cmn_label_get_align(lbl, NULL));
  ASSERT_EQ(CMN_SUCCESS, cmn_label_get_align(lbl, &align));
  ASSERT_EQ(CMN_TEXT_ALIGN_CENTER, align);

  ASSERT_EQ(CMN_ERR_INVAL, cmn_label_set_color(NULL, 0x112233FFu));
  ASSERT_EQ(CMN_SUCCESS, cmn_label_set_color(lbl, 0x112233FFu));
  ASSERT_EQ(CMN_ERR_INVAL, cmn_label_get_color(NULL, &u0));
  ASSERT_EQ(CMN_ERR_INVAL, cmn_label_get_color(lbl, NULL));
  ASSERT_EQ(CMN_SUCCESS, cmn_label_get_color(lbl, &u0));
  ASSERT_EQ(0x112233FFu, u0);

  ASSERT_EQ(CMN_ERR_INVAL, cmn_label_set_bgcolor(NULL, 0x445566FFu));
  ASSERT_EQ(CMN_SUCCESS, cmn_label_set_bgcolor(lbl, 0x445566FFu));
  ASSERT_EQ(CMN_ERR_INVAL, cmn_label_get_bgcolor(NULL, &u0));
  ASSERT_EQ(CMN_ERR_INVAL, cmn_label_get_bgcolor(lbl, NULL));
  ASSERT_EQ(CMN_SUCCESS, cmn_label_get_bgcolor(lbl, &u0));
  ASSERT_EQ(0x445566FFu, u0);

  /* TextBox extended parity */
  ASSERT_EQ(CMN_ERR_INVAL, cmn_textbox_set_editable(NULL, CMN_FALSE));
  ASSERT_EQ(CMN_ERR_INVAL, cmn_textbox_set_editable(tb, 2));
  ASSERT_EQ(CMN_SUCCESS, cmn_textbox_set_editable(tb, CMN_FALSE));
  ASSERT_EQ(CMN_ERR_INVAL, cmn_textbox_get_editable(NULL, &bval));
  ASSERT_EQ(CMN_ERR_INVAL, cmn_textbox_get_editable(tb, NULL));
  ASSERT_EQ(CMN_SUCCESS, cmn_textbox_get_editable(tb, &bval));
  ASSERT_EQ(CMN_FALSE, bval);

  ASSERT_EQ(CMN_ERR_INVAL, cmn_textbox_set_autoselect(NULL, CMN_TRUE));
  ASSERT_EQ(CMN_ERR_INVAL, cmn_textbox_set_autoselect(tb, 2));
  ASSERT_EQ(CMN_SUCCESS, cmn_textbox_set_autoselect(tb, CMN_TRUE));
  ASSERT_EQ(CMN_ERR_INVAL, cmn_textbox_get_autoselect(NULL, &bval));
  ASSERT_EQ(CMN_ERR_INVAL, cmn_textbox_get_autoselect(tb, NULL));
  ASSERT_EQ(CMN_SUCCESS, cmn_textbox_get_autoselect(tb, &bval));
  ASSERT_EQ(CMN_TRUE, bval);

  ASSERT_EQ(CMN_ERR_INVAL, cmn_textbox_select_range(NULL, 0, 5));
  ASSERT_EQ(CMN_ERR_INVAL, cmn_textbox_select_range(tb, -1, 5));
  ASSERT_EQ(CMN_ERR_INVAL, cmn_textbox_select_range(tb, 5, 2));
  ASSERT_EQ(CMN_SUCCESS, cmn_textbox_select_range(tb, 2, 6));
  ASSERT_EQ(CMN_ERR_INVAL, cmn_textbox_get_selection_range(NULL, &i0, &i1));
  ASSERT_EQ(CMN_ERR_INVAL, cmn_textbox_get_selection_range(tb, NULL, &i1));
  ASSERT_EQ(CMN_ERR_INVAL, cmn_textbox_get_selection_range(tb, &i0, NULL));
  ASSERT_EQ(CMN_SUCCESS, cmn_textbox_get_selection_range(tb, &i0, &i1));
  ASSERT_EQ(2, i0);
  ASSERT_EQ(6, i1);

  ASSERT_EQ(CMN_ERR_INVAL, cmn_textbox_clipboard_ops(NULL, CMN_CLIPBOARD_COPY));
  ASSERT_EQ(CMN_ERR_INVAL,
            cmn_textbox_clipboard_ops(tb, (cmn_clipboard_op_e)99));
  ASSERT_EQ(CMN_SUCCESS, cmn_textbox_clipboard_ops(tb, CMN_CLIPBOARD_COPY));

  /* TextView extended parity */
  ASSERT_EQ(CMN_ERR_INVAL,
            cmn_textview_set_font(NULL, "Menlo", 14.0, CMN_FONT_STYLE_BOLD));
  ASSERT_EQ(CMN_ERR_INVAL,
            cmn_textview_set_font(txv, NULL, 14.0, CMN_FONT_STYLE_BOLD));
  ASSERT_EQ(CMN_ERR_INVAL,
            cmn_textview_set_font(txv, "Menlo", 0.0, CMN_FONT_STYLE_BOLD));
  ASSERT_EQ(CMN_SUCCESS,
            cmn_textview_set_font(txv, "Menlo", 14.0, CMN_FONT_STYLE_BOLD));
  ASSERT_EQ(CMN_ERR_INVAL, cmn_textview_get_font(NULL, &txt, &dval, &u0));
  ASSERT_EQ(CMN_ERR_INVAL, cmn_textview_get_font(txv, NULL, &dval, &u0));
  ASSERT_EQ(CMN_ERR_INVAL, cmn_textview_get_font(txv, &txt, NULL, &u0));
  ASSERT_EQ(CMN_ERR_INVAL, cmn_textview_get_font(txv, &txt, &dval, NULL));
  ASSERT_EQ(CMN_SUCCESS, cmn_textview_get_font(txv, &txt, &dval, &u0));
  ASSERT_STR_EQ("Menlo", txt);
  ASSERT_EQ(14.0, dval);
  ASSERT_EQ((uint32_t)CMN_FONT_STYLE_BOLD, u0);

  ASSERT_EQ(CMN_ERR_INVAL, cmn_textview_set_colors(NULL, 1, 2));
  ASSERT_EQ(CMN_SUCCESS,
            cmn_textview_set_colors(txv, 0x102030FFu, 0xF0E0D0FFu));
  ASSERT_EQ(CMN_ERR_INVAL, cmn_textview_get_colors(NULL, &u0, &u1));
  ASSERT_EQ(CMN_ERR_INVAL, cmn_textview_get_colors(txv, NULL, &u1));
  ASSERT_EQ(CMN_ERR_INVAL, cmn_textview_get_colors(txv, &u0, NULL));
  ASSERT_EQ(CMN_SUCCESS, cmn_textview_get_colors(txv, &u0, &u1));
  ASSERT_EQ(0x102030FFu, u0);
  ASSERT_EQ(0xF0E0D0FFu, u1);

  ASSERT_EQ(CMN_ERR_INVAL, cmn_textview_set_wrap(NULL, CMN_FALSE));
  ASSERT_EQ(CMN_ERR_INVAL, cmn_textview_set_wrap(txv, 2));
  ASSERT_EQ(CMN_SUCCESS, cmn_textview_set_wrap(txv, CMN_FALSE));
  ASSERT_EQ(CMN_ERR_INVAL, cmn_textview_get_wrap(NULL, &bval));
  ASSERT_EQ(CMN_ERR_INVAL, cmn_textview_get_wrap(txv, NULL));
  ASSERT_EQ(CMN_SUCCESS, cmn_textview_get_wrap(txv, &bval));
  ASSERT_EQ(CMN_FALSE, bval);

  /* TableView extended parity */
  ASSERT_EQ(CMN_SUCCESS, cmn_tableview_add_column(tv, "C0", 80));
  ASSERT_EQ(CMN_SUCCESS, cmn_tableview_add_column(tv, "C1", 80));
  ASSERT_EQ(CMN_SUCCESS, cmn_tableview_set_row_count(tv, 2));
  ASSERT_EQ(CMN_ERR_INVAL, cmn_tableview_set_on_data(NULL, NULL, NULL));
  ASSERT_EQ(CMN_SUCCESS, cmn_tableview_set_on_data(
                             tv, test_tableview_on_data_cb, &fail_data));
  ASSERT_EQ(CMN_SUCCESS, cmn_tableview_get_cell_text(tv, 0, 0, &txt));
  ASSERT_STR_EQ("VirtualCell", txt);
  fail_data = 1;
  ASSERT_EQ(CMN_ERR_IO, cmn_tableview_get_cell_text(tv, 0, 0, &txt));

  ASSERT_EQ(CMN_ERR_INVAL, cmn_tableview_set_column_limits(NULL, 0, 40, 200));
  ASSERT_EQ(CMN_ERR_INVAL, cmn_tableview_set_column_limits(tv, 99, 40, 200));
  ASSERT_EQ(CMN_ERR_INVAL, cmn_tableview_set_column_limits(tv, 0, -1, 200));
  ASSERT_EQ(CMN_ERR_INVAL, cmn_tableview_set_column_limits(tv, 0, 200, 40));
  ASSERT_EQ(CMN_SUCCESS, cmn_tableview_set_column_limits(tv, 0, 40, 200));
  ASSERT_EQ(CMN_ERR_INVAL, cmn_tableview_get_column_limits(NULL, 0, &i0, &i1));
  ASSERT_EQ(CMN_ERR_INVAL, cmn_tableview_get_column_limits(tv, 99, &i0, &i1));
  ASSERT_EQ(CMN_ERR_INVAL, cmn_tableview_get_column_limits(tv, 0, NULL, &i1));
  ASSERT_EQ(CMN_ERR_INVAL, cmn_tableview_get_column_limits(tv, 0, &i0, NULL));
  ASSERT_EQ(CMN_SUCCESS, cmn_tableview_get_column_limits(tv, 0, &i0, &i1));
  ASSERT_EQ(40, i0);
  ASSERT_EQ(200, i1);

  ASSERT_EQ(CMN_ERR_INVAL, cmn_tableview_set_column_freeze(NULL, 1));
  ASSERT_EQ(CMN_ERR_INVAL, cmn_tableview_set_column_freeze(tv, 99));
  ASSERT_EQ(CMN_SUCCESS, cmn_tableview_set_column_freeze(tv, 1));
  ASSERT_EQ(CMN_ERR_INVAL, cmn_tableview_get_column_freeze(NULL, &u0));
  ASSERT_EQ(CMN_ERR_INVAL, cmn_tableview_get_column_freeze(tv, NULL));
  ASSERT_EQ(CMN_SUCCESS, cmn_tableview_get_column_freeze(tv, &u0));
  ASSERT_EQ(1u, u0);

  /* Custom View 2D drawing & events */
  ASSERT_EQ(CMN_ERR_INVAL, cmn_view_draw_rect(NULL, r, 0));
  ASSERT_EQ(CMN_ERR_INVAL, cmn_view_draw_rect(view, bad_r, 0));
  ASSERT_EQ(CMN_SUCCESS, cmn_view_draw_rect(view, r, 0xFF0000FFu));
  ASSERT_EQ(CMN_ERR_INVAL, cmn_view_draw_line(NULL, 0, 0, 10, 10, 0));
  ASSERT_EQ(CMN_SUCCESS, cmn_view_draw_line(view, 0, 0, 10, 10, 0x00FF00FFu));
  ASSERT_EQ(CMN_ERR_INVAL, cmn_view_draw_text(NULL, "Hi", 5, 5));
  ASSERT_EQ(CMN_ERR_INVAL, cmn_view_draw_text(view, NULL, 5, 5));
  ASSERT_EQ(CMN_SUCCESS, cmn_view_draw_text(view, "Hi", 5, 5));
  ASSERT_EQ(CMN_ERR_INVAL, cmn_view_get_draw_command_count(NULL, &u0));
  ASSERT_EQ(CMN_ERR_INVAL, cmn_view_get_draw_command_count(view, NULL));
  ASSERT_EQ(CMN_SUCCESS, cmn_view_get_draw_command_count(view, &u0));
  ASSERT_EQ(3u, u0);

  ASSERT_EQ(CMN_ERR_INVAL, cmn_view_set_on_wheel(NULL, NULL, NULL));
  ASSERT_EQ(CMN_ERR_INVAL, cmn_view_trigger_wheel(NULL));
  ASSERT_EQ(CMN_SUCCESS, cmn_view_trigger_wheel(view));
  ASSERT_EQ(CMN_SUCCESS,
            cmn_view_set_on_wheel(view, widget_event_counter_cb, &events));
  ASSERT_EQ(CMN_SUCCESS, cmn_view_trigger_wheel(view));
  ASSERT_EQ(4, events);

  ASSERT_EQ(CMN_ERR_INVAL, cmn_view_set_on_drag(NULL, NULL, NULL));
  ASSERT_EQ(CMN_ERR_INVAL, cmn_view_trigger_drag(NULL));
  ASSERT_EQ(CMN_SUCCESS, cmn_view_trigger_drag(view));
  ASSERT_EQ(CMN_SUCCESS,
            cmn_view_set_on_drag(view, widget_event_counter_cb, &events));
  ASSERT_EQ(CMN_SUCCESS, cmn_view_trigger_drag(view));
  ASSERT_EQ(5, events);

  ASSERT_EQ(CMN_ERR_INVAL, cmn_view_set_on_key_down(NULL, NULL, NULL));
  ASSERT_EQ(CMN_ERR_INVAL, cmn_view_trigger_key_down(NULL));
  ASSERT_EQ(CMN_SUCCESS, cmn_view_trigger_key_down(view));
  ASSERT_EQ(CMN_SUCCESS,
            cmn_view_set_on_key_down(view, widget_event_counter_cb, &events));
  ASSERT_EQ(CMN_SUCCESS, cmn_view_trigger_key_down(view));
  ASSERT_EQ(6, events);

  ASSERT_EQ(CMN_ERR_INVAL, cmn_view_set_on_key_up(NULL, NULL, NULL));
  ASSERT_EQ(CMN_ERR_INVAL, cmn_view_trigger_key_up(NULL));
  ASSERT_EQ(CMN_SUCCESS, cmn_view_trigger_key_up(view));
  ASSERT_EQ(CMN_SUCCESS,
            cmn_view_set_on_key_up(view, widget_event_counter_cb, &events));
  ASSERT_EQ(CMN_SUCCESS, cmn_view_trigger_key_up(view));
  ASSERT_EQ(7, events);

  /* Cell-level widget controls */
  ASSERT_EQ(CMN_ERR_INVAL, cmn_widget_set_enabled(NULL, CMN_FALSE));
  ASSERT_EQ(CMN_ERR_INVAL, cmn_widget_set_enabled(menu, CMN_FALSE));
  ASSERT_EQ(CMN_ERR_INVAL, cmn_widget_set_enabled(btn, 2));
  ASSERT_EQ(CMN_SUCCESS, cmn_widget_set_enabled(btn, CMN_FALSE));
  ASSERT_EQ(CMN_ERR_INVAL, cmn_widget_get_enabled(NULL, &bval));
  ASSERT_EQ(CMN_ERR_INVAL, cmn_widget_get_enabled(menu, &bval));
  ASSERT_EQ(CMN_ERR_INVAL, cmn_widget_get_enabled(btn, NULL));
  ASSERT_EQ(CMN_SUCCESS, cmn_widget_get_enabled(btn, &bval));
  ASSERT_EQ(CMN_FALSE, bval);

  ASSERT_EQ(CMN_ERR_INVAL, cmn_widget_set_visible(NULL, CMN_FALSE));
  ASSERT_EQ(CMN_ERR_INVAL, cmn_widget_set_visible(menu, CMN_FALSE));
  ASSERT_EQ(CMN_ERR_INVAL, cmn_widget_set_visible(btn, 2));
  ASSERT_EQ(CMN_SUCCESS, cmn_widget_set_visible(btn, CMN_FALSE));
  ASSERT_EQ(CMN_ERR_INVAL, cmn_widget_get_visible(NULL, &bval));
  ASSERT_EQ(CMN_ERR_INVAL, cmn_widget_get_visible(menu, &bval));
  ASSERT_EQ(CMN_ERR_INVAL, cmn_widget_get_visible(btn, NULL));
  ASSERT_EQ(CMN_SUCCESS, cmn_widget_get_visible(btn, &bval));
  ASSERT_EQ(CMN_FALSE, bval);

  ASSERT_EQ(CMN_ERR_INVAL, cmn_widget_set_padding(NULL, pad));
  ASSERT_EQ(CMN_ERR_INVAL, cmn_widget_set_padding(menu, pad));
  ASSERT_EQ(CMN_ERR_INVAL, cmn_widget_set_padding(btn, bad_pad));
  ASSERT_EQ(CMN_SUCCESS, cmn_widget_set_padding(btn, pad));
  ASSERT_EQ(CMN_ERR_INVAL, cmn_widget_get_padding(NULL, &out_pad));
  ASSERT_EQ(CMN_ERR_INVAL, cmn_widget_get_padding(menu, &out_pad));
  ASSERT_EQ(CMN_ERR_INVAL, cmn_widget_get_padding(btn, NULL));
  ASSERT_EQ(CMN_SUCCESS, cmn_widget_get_padding(btn, &out_pad));
  ASSERT_EQ(4, out_pad.top);
  ASSERT_EQ(8, out_pad.right);

  ASSERT_EQ(CMN_SUCCESS, cmn_view_destroy(&view));
  ASSERT_EQ(CMN_SUCCESS, cmn_tableview_destroy(&tv));
  ASSERT_EQ(CMN_SUCCESS, cmn_filepicker_destroy(&fp));
  ASSERT_EQ(CMN_SUCCESS, cmn_menu_destroy(&sub));
  ASSERT_EQ(CMN_SUCCESS, cmn_menu_destroy(&menu));
  ASSERT_EQ(CMN_SUCCESS, cmn_textview_destroy(&txv));
  ASSERT_EQ(CMN_SUCCESS, cmn_textbox_destroy(&tb));
  ASSERT_EQ(CMN_SUCCESS, cmn_label_destroy(&lbl));
  ASSERT_EQ(CMN_SUCCESS, cmn_button_destroy(&btn));
  ASSERT_EQ(CMN_SUCCESS, cmn_window_destroy(&win));
  ASSERT_EQ(CMN_SUCCESS, cmn_app_destroy(&app));
  PASS();
}

/**
 * @brief Callback returning `CMN_ERR_IO` to verify widget event error
 * percolation.
 * @param userdata Unused callback context.
 * @return Always `CMN_ERR_IO`.
 */
static cmn_error_e widget_failing_event_cb(void *userdata) {
  if (userdata != NULL) {
    *(int *)userdata += 1;
  }
  return CMN_ERR_IO;
}

/**
 * @brief Exercises remaining validation, error-percolation, and boundary
 * branches across `src/widget.c`.
 */
TEST test_widget_full_branch_coverage(void) {
  cmn_app_t *app = NULL;
  cmn_filepicker_t *fp = NULL;
  cmn_checkbox_t *cb = NULL;
  cmn_checkbox_t *null_cb = NULL;
  cmn_slider_t *sl = NULL;
  cmn_progress_t *pr = NULL;
  cmn_listbox_t *lb = NULL;
  cmn_splitview_t *sv = NULL;
  cmn_menu_t *menu = NULL;
  cmn_label_t *lbl = NULL;
  cmn_textbox_t *tb = NULL;
  cmn_textview_t *txv = NULL;
  cmn_view_t *view = NULL;
  cmn_button_t *btn = NULL;
  cmn_bool_t bval = CMN_FALSE;
  cmn_rect_t bad_h_rect = {0, 0, 10, -5};
  cmn_edges_t pad_bad_right = {1, -1, 1, 1};
  cmn_edges_t pad_bad_bottom = {1, 1, -1, 1};
  cmn_edges_t pad_bad_left = {1, 1, 1, -1};
  const char *exts[1] = {"txt"};
  int err_hits = 0;

  ASSERT_EQ(CMN_SUCCESS, cmn_app_create(&app));
  ASSERT_EQ(CMN_SUCCESS, cmn_filepicker_create(&fp));
  ASSERT_EQ(CMN_SUCCESS, cmn_checkbox_create(&cb));
  ASSERT_EQ(CMN_SUCCESS, cmn_slider_create(&sl));
  ASSERT_EQ(CMN_SUCCESS, cmn_progress_create(&pr));
  ASSERT_EQ(CMN_SUCCESS, cmn_listbox_create(&lb));
  ASSERT_EQ(CMN_SUCCESS, cmn_splitview_create_horizontal(&sv));
  ASSERT_EQ(CMN_SUCCESS, cmn_menu_create(&menu));
  ASSERT_EQ(CMN_SUCCESS, cmn_label_create(&lbl));
  ASSERT_EQ(CMN_SUCCESS, cmn_textbox_create(&tb));
  ASSERT_EQ(CMN_SUCCESS, cmn_textview_create(&txv));
  ASSERT_EQ(CMN_SUCCESS, cmn_view_create(&view));
  ASSERT_EQ(CMN_SUCCESS, cmn_button_create(&btn));

  /* L150 & L164: filepicker is non-visual widget; invalid magic header check */
  {
    int bogus_hdr[8] = {0, 0, 0, 0, 0, 0, 0, 0};
    ASSERT_EQ(CMN_ERR_INVAL,
              cmn_checkbox_set_text((cmn_checkbox_t *)(void *)bogus_hdr, "x"));
  }
  ASSERT_EQ(CMN_ERR_INVAL, cmn_widget_set_enabled(fp, CMN_TRUE));

  /* L221: destroy_extended_widget with non-NULL pointer to NULL handle */
  ASSERT_EQ(CMN_ERR_INVAL, cmn_checkbox_destroy(&null_cb));

  /* L543-544 & L1089-1090: callback error percolation */
  ASSERT_EQ(CMN_SUCCESS,
            cmn_checkbox_set_on_toggle(cb, widget_failing_event_cb, &err_hits));
  ASSERT_EQ(CMN_ERR_IO, cmn_checkbox_trigger_toggle(cb));
  ASSERT_EQ(1, err_hits);

  ASSERT_EQ(CMN_SUCCESS,
            cmn_slider_set_on_moved(sl, widget_failing_event_cb, &err_hits));
  ASSERT_EQ(CMN_ERR_IO, cmn_slider_trigger_moved(sl));
  ASSERT_EQ(2, err_hits);

  /* L1180: invalid cmn_bool_t on progress indeterminate */
  ASSERT_EQ(CMN_ERR_INVAL, cmn_progress_set_indeterminate(pr, (cmn_bool_t)2));
  ASSERT_EQ(CMN_SUCCESS, cmn_progress_set_indeterminate(pr, CMN_FALSE));
  ASSERT_EQ(CMN_SUCCESS, cmn_progress_set_indeterminate(pr, CMN_TRUE));

  /* L1790, L1881, L1915: listbox remove_item selection branches & bool checks
   */
  ASSERT_EQ(CMN_SUCCESS, cmn_listbox_add_item(lb, "A"));
  ASSERT_EQ(CMN_SUCCESS, cmn_listbox_add_item(lb, "B"));
  ASSERT_EQ(CMN_ERR_INVAL, cmn_listbox_set_checkable(lb, (cmn_bool_t)2));
  ASSERT_EQ(CMN_SUCCESS, cmn_listbox_set_checkable(lb, CMN_FALSE));
  ASSERT_EQ(CMN_SUCCESS, cmn_listbox_set_checkable(lb, CMN_TRUE));
  ASSERT_EQ(CMN_ERR_INVAL, cmn_listbox_set_checked(lb, 0, (cmn_bool_t)2));
  ASSERT_EQ(CMN_SUCCESS, cmn_listbox_set_checked(lb, 0, CMN_FALSE));
  ASSERT_EQ(CMN_SUCCESS, cmn_listbox_set_checked(lb, 0, CMN_TRUE));
  ASSERT_EQ(CMN_SUCCESS, cmn_listbox_set_selected(lb, 0));
  /* Remove item 1 while selected == 0 (< new count 1) */
  ASSERT_EQ(CMN_SUCCESS, cmn_listbox_remove_item(lb, 1));
  /* Remove last remaining item 0 (new count == 0) */
  ASSERT_EQ(CMN_SUCCESS, cmn_listbox_remove_item(lb, 0));

  /* L3085 & L3104: splitview pane_index == 1 and invalid pane_index / bool */
  ASSERT_EQ(CMN_ERR_INVAL, cmn_splitview_set_pane_visible(sv, 2, CMN_TRUE));
  ASSERT_EQ(CMN_ERR_INVAL,
            cmn_splitview_set_pane_visible(sv, 0, (cmn_bool_t)2));
  ASSERT_EQ(CMN_ERR_INVAL,
            cmn_splitview_set_pane_visible(sv, 1, (cmn_bool_t)2));
  ASSERT_EQ(CMN_SUCCESS, cmn_splitview_set_pane_visible(sv, 0, CMN_FALSE));
  ASSERT_EQ(CMN_SUCCESS, cmn_splitview_set_pane_visible(sv, 0, CMN_TRUE));
  ASSERT_EQ(CMN_SUCCESS, cmn_splitview_set_pane_visible(sv, 1, CMN_FALSE));
  ASSERT_EQ(CMN_SUCCESS, cmn_splitview_set_pane_visible(sv, 1, CMN_TRUE));
  ASSERT_EQ(CMN_ERR_INVAL, cmn_splitview_get_pane_visible(sv, 2, &bval));
  ASSERT_EQ(CMN_ERR_INVAL, cmn_splitview_get_pane_visible(sv, 0, NULL));
  ASSERT_EQ(CMN_ERR_INVAL, cmn_splitview_get_pane_visible(sv, 1, NULL));
  ASSERT_EQ(CMN_SUCCESS, cmn_splitview_get_pane_visible(sv, 0, &bval));
  ASSERT_EQ(CMN_SUCCESS, cmn_splitview_get_pane_visible(sv, 1, &bval));
  ASSERT_EQ(CMN_TRUE, bval);

  /* L3496: menu_set_item_enabled with CMN_TRUE */
  ASSERT_EQ(CMN_SUCCESS, cmn_menu_add_separator(menu));
  ASSERT_EQ(CMN_SUCCESS, cmn_menu_set_item_enabled(menu, 0, CMN_TRUE));

  /* L3631: filepicker_set_filetypes with count == 0 and count > 0, NULL */
  ASSERT_EQ(CMN_SUCCESS, cmn_filepicker_set_filetypes(fp, NULL, 0));
  ASSERT_EQ(CMN_ERR_INVAL, cmn_filepicker_set_filetypes(fp, NULL, 1));
  ASSERT_EQ(CMN_SUCCESS, cmn_filepicker_set_filetypes(fp, exts, 1));

  /* L3734, L3854, L3887, L3921, L4059, L4421: remaining bool & range branches
   */
  ASSERT_EQ(CMN_ERR_INVAL, cmn_label_set_multiline(lbl, (cmn_bool_t)2));
  ASSERT_EQ(CMN_SUCCESS, cmn_label_set_multiline(lbl, CMN_FALSE));
  ASSERT_EQ(CMN_SUCCESS, cmn_label_set_multiline(lbl, CMN_TRUE));

  ASSERT_EQ(CMN_SUCCESS, cmn_textbox_set_editable(tb, CMN_TRUE));
  ASSERT_EQ(CMN_ERR_INVAL, cmn_textbox_set_autoselect(tb, (cmn_bool_t)2));
  ASSERT_EQ(CMN_SUCCESS, cmn_textbox_set_autoselect(tb, CMN_FALSE));
  ASSERT_EQ(CMN_SUCCESS, cmn_textbox_set_autoselect(tb, CMN_TRUE));
  ASSERT_EQ(CMN_SUCCESS, cmn_textbox_select_range(tb, 0, -1));
  ASSERT_EQ(CMN_ERR_INVAL, cmn_textbox_select_range(tb, 3, 1));

  ASSERT_EQ(CMN_SUCCESS, cmn_textview_set_wrap(txv, CMN_TRUE));
  ASSERT_EQ(CMN_SUCCESS, cmn_widget_set_visible(btn, CMN_TRUE));

  /* L4186 & L4452-4453: negative rect height & individual negative padding */
  ASSERT_EQ(CMN_ERR_INVAL, cmn_view_draw_rect(view, bad_h_rect, 0xFF0000FFu));
  ASSERT_EQ(CMN_ERR_INVAL, cmn_widget_set_padding(btn, pad_bad_right));
  ASSERT_EQ(CMN_ERR_INVAL, cmn_widget_set_padding(btn, pad_bad_bottom));
  ASSERT_EQ(CMN_ERR_INVAL, cmn_widget_set_padding(btn, pad_bad_left));

  ASSERT_EQ(CMN_SUCCESS, cmn_button_destroy(&btn));
  ASSERT_EQ(CMN_SUCCESS, cmn_view_destroy(&view));
  ASSERT_EQ(CMN_SUCCESS, cmn_textview_destroy(&txv));
  ASSERT_EQ(CMN_SUCCESS, cmn_textbox_destroy(&tb));
  ASSERT_EQ(CMN_SUCCESS, cmn_label_destroy(&lbl));
  ASSERT_EQ(CMN_SUCCESS, cmn_menu_destroy(&menu));
  ASSERT_EQ(CMN_SUCCESS, cmn_splitview_destroy(&sv));
  ASSERT_EQ(CMN_SUCCESS, cmn_listbox_destroy(&lb));
  ASSERT_EQ(CMN_SUCCESS, cmn_progress_destroy(&pr));
  ASSERT_EQ(CMN_SUCCESS, cmn_slider_destroy(&sl));
  ASSERT_EQ(CMN_SUCCESS, cmn_checkbox_destroy(&cb));
  ASSERT_EQ(CMN_SUCCESS, cmn_filepicker_destroy(&fp));
  ASSERT_EQ(CMN_SUCCESS, cmn_app_destroy(&app));
  PASS();
}

/**
 * @brief Verifies backend `cleanup:` rollback on `cmn_handle_map_add` failures
 * and atomic state preservation when widget string buffers overflow.
 * @return Greatest test result code.
 */
TEST test_widget_cleanup_and_overflow_rollbacks(void) {
  cmn_app_t *app = NULL;
  cmn_popup_t *pu = NULL;
  cmn_combo_t *co = NULL;
  cmn_listbox_t *lb = NULL;
  cmn_tableview_t *tbl = NULL;
  cmn_webview_t *wv = NULL;
  cmn_tabs_t *tabs = NULL;
  cmn_textview_t *tv = NULL;
  cmn_textbox_t *tb = NULL;
  const char *str_out = NULL;
  double font_sz = 0.0;
  uint32_t font_mask = 0u;
  uint32_t cnt = 99u;
  char over_item[160];
  char over_text[520];

  memset(over_item, 'x', sizeof(over_item) - 1u);
  over_item[sizeof(over_item) - 1u] = '\0';
  memset(over_text, 'y', sizeof(over_text) - 1u);
  over_text[sizeof(over_text) - 1u] = '\0';

  ASSERT_EQ(CMN_SUCCESS, cmn_app_create(&app));
  ASSERT_EQ(CMN_SUCCESS, cmn_handle_map_init());

#ifdef __APPLE__
  {
    cmn_window_t *win_fail = (cmn_window_t *)0x1;
    cmn_button_t *btn_fail = (cmn_button_t *)0x1;
    cmn_label_t *lbl_fail = (cmn_label_t *)0x1;
    cmn_textbox_t *tb_fail = (cmn_textbox_t *)0x1;
    cmn_textview_t *tv_fail = (cmn_textview_t *)0x1;
    cmn_vbox_t *vb_fail = (cmn_vbox_t *)0x1;
    cmn_hbox_t *hb_fail = (cmn_hbox_t *)0x1;
    cmn_error_e rc_win;
    cmn_error_e rc_btn;
    cmn_error_e rc_lbl;
    cmn_error_e rc_tb;
    cmn_error_e rc_tv;
    cmn_error_e rc_vb;
    cmn_error_e rc_hb;

    ASSERT_EQ(CMN_SUCCESS, cmn_handle_map_mock_mutex_lock_set(1));
    rc_win = cmn_window_create(app, &win_fail);
    rc_btn = cmn_button_create(&btn_fail);
    rc_lbl = cmn_label_create(&lbl_fail);
    rc_tb = cmn_textbox_create(&tb_fail);
    rc_tv = cmn_textview_create(&tv_fail);
    rc_vb = cmn_vbox_create(&vb_fail);
    rc_hb = cmn_hbox_create(&hb_fail);
    ASSERT_EQ(CMN_SUCCESS, cmn_handle_map_mock_mutex_lock_set(0));

    ASSERT_EQ(CMN_ERR_IO, rc_win);
    ASSERT_EQ((void *)NULL, win_fail);
    ASSERT_EQ(CMN_ERR_IO, rc_btn);
    ASSERT_EQ((void *)NULL, btn_fail);
    ASSERT_EQ(CMN_ERR_IO, rc_lbl);
    ASSERT_EQ((void *)NULL, lbl_fail);
    ASSERT_EQ(CMN_ERR_IO, rc_tb);
    ASSERT_EQ((void *)NULL, tb_fail);
    ASSERT_EQ(CMN_ERR_IO, rc_tv);
    ASSERT_EQ((void *)NULL, tv_fail);
    ASSERT_EQ(CMN_ERR_IO, rc_vb);
    ASSERT_EQ((void *)NULL, vb_fail);
    ASSERT_EQ(CMN_ERR_IO, rc_hb);
    ASSERT_EQ((void *)NULL, hb_fail);
  }
#endif

  ASSERT_EQ(CMN_SUCCESS, cmn_textbox_create(&tb));
  ASSERT_EQ(CMN_SUCCESS, cmn_textbox_set_text(tb, "keep_me"));
#if defined(__APPLE__) && defined(__clang__)
  {
    cmn_error_e rc_pw;
    ASSERT_EQ(CMN_SUCCESS, cmn_handle_map_mock_mutex_lock_set(1));
    rc_pw = cmn_textbox_set_password(tb, 1);
    ASSERT_EQ(CMN_SUCCESS, cmn_handle_map_mock_mutex_lock_set(0));
    ASSERT_EQ(CMN_ERR_IO, rc_pw);
    ASSERT_EQ(CMN_SUCCESS, cmn_textbox_get_text(tb, &str_out));
    ASSERT_STR_EQ("keep_me", str_out);
  }
#endif
  ASSERT_EQ(CMN_SUCCESS, cmn_textbox_destroy(&tb));

  ASSERT_EQ(CMN_SUCCESS, cmn_popup_create(&pu));
  ASSERT_EQ(CMN_ERR_IO, cmn_popup_add_item(pu, over_item));
  ASSERT_EQ(CMN_SUCCESS, cmn_popup_get_count(pu, &cnt));
  ASSERT_EQ(0u, cnt);

  ASSERT_EQ(CMN_SUCCESS, cmn_combo_create(&co));
  ASSERT_EQ(CMN_ERR_IO, cmn_combo_add_item(co, over_item));
  ASSERT_EQ(CMN_SUCCESS, cmn_combo_get_count(co, &cnt));
  ASSERT_EQ(0u, cnt);

  ASSERT_EQ(CMN_SUCCESS, cmn_listbox_create(&lb));
  ASSERT_EQ(CMN_ERR_IO, cmn_listbox_add_item(lb, over_item));
  ASSERT_EQ(CMN_SUCCESS, cmn_listbox_get_count(lb, &cnt));
  ASSERT_EQ(0u, cnt);

  ASSERT_EQ(CMN_SUCCESS, cmn_tableview_create(&tbl));
  ASSERT_EQ(CMN_ERR_IO, cmn_tableview_add_column(tbl, over_item, 80));
  ASSERT_EQ(CMN_SUCCESS, cmn_tableview_get_column_count(tbl, &cnt));
  ASSERT_EQ(0u, cnt);

  ASSERT_EQ(CMN_SUCCESS, cmn_webview_create(&wv));
  ASSERT_EQ(CMN_SUCCESS, cmn_webview_navigate(wv, "https://first.test"));
  ASSERT_EQ(CMN_SUCCESS, cmn_webview_navigate(wv, "https://second.test"));
  ASSERT_EQ(CMN_ERR_IO, cmn_webview_navigate(wv, over_text));
  ASSERT_EQ(CMN_SUCCESS, cmn_webview_get_url(wv, &str_out));
  ASSERT_STR_EQ("https://second.test", str_out);
  ASSERT_EQ(CMN_SUCCESS, cmn_webview_go_back(wv));
  ASSERT_EQ(CMN_SUCCESS, cmn_webview_get_url(wv, &str_out));
  ASSERT_STR_EQ("https://first.test", str_out);

  ASSERT_EQ(CMN_SUCCESS, cmn_tabs_create(&tabs));
  ASSERT_EQ(CMN_ERR_IO, cmn_tabs_add_tab(tabs, over_item, NULL));
  ASSERT_EQ(CMN_SUCCESS, cmn_tabs_get_count(tabs, &cnt));
  ASSERT_EQ(0u, cnt);

  ASSERT_EQ(CMN_SUCCESS, cmn_textview_create(&tv));
  ASSERT_EQ(CMN_SUCCESS,
            cmn_textview_set_font(tv, "Menlo", 14.0, CMN_FONT_STYLE_BOLD));
  ASSERT_EQ(CMN_ERR_IO,
            cmn_textview_set_font(tv, over_item, 22.0, CMN_FONT_STYLE_ITALIC));
  ASSERT_EQ(CMN_SUCCESS,
            cmn_textview_get_font(tv, &str_out, &font_sz, &font_mask));
  ASSERT_STR_EQ("Menlo", str_out);
  ASSERT_EQ(14.0, font_sz);
  ASSERT_EQ((uint32_t)CMN_FONT_STYLE_BOLD, font_mask);

  ASSERT_EQ(CMN_SUCCESS, cmn_textview_destroy(&tv));
  ASSERT_EQ(CMN_SUCCESS, cmn_tabs_destroy(&tabs));
  ASSERT_EQ(CMN_SUCCESS, cmn_webview_destroy(&wv));
  ASSERT_EQ(CMN_SUCCESS, cmn_tableview_destroy(&tbl));
  ASSERT_EQ(CMN_SUCCESS, cmn_listbox_destroy(&lb));
  ASSERT_EQ(CMN_SUCCESS, cmn_combo_destroy(&co));
  ASSERT_EQ(CMN_SUCCESS, cmn_popup_destroy(&pu));
  ASSERT_EQ(CMN_SUCCESS, cmn_handle_map_cleanup());
  ASSERT_EQ(CMN_SUCCESS, cmn_app_destroy(&app));
  PASS();
}

/**
 * @brief Test suite for extended widget properties, branch coverage, and
 * rollback paths.
 */
SUITE(widgets_properties_suite) {
  RUN_TEST(test_extended_widget_properties);
  RUN_TEST(test_widget_full_branch_coverage);
  RUN_TEST(test_widget_cleanup_and_overflow_rollbacks);
}
