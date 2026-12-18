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
 * @file test_widgets_extended.c
 * @brief Behavioral unit tests for extended toggle, numeric, selector, rich
 * view, and container widgets.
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
 * @brief Tests CheckBox, RadioButton, ToggleButton, Line, Slider, Progress, and
 * UpDown widgets.
 * @return Greatest test result code.
 */
TEST test_extended_basic_widgets(void) {
  cmn_checkbox_t *cb = NULL;
  cmn_checkbox_t *cb3 = NULL;
  cmn_radiobutton_t *rb = NULL;
  cmn_togglebutton_t *tb = NULL;
  cmn_line_t *hline = NULL;
  cmn_line_t *vline = NULL;
  cmn_slider_t *hslider = NULL;
  cmn_slider_t *vslider = NULL;
  cmn_progress_t *prog = NULL;
  cmn_updown_t *ud = NULL;
  cmn_widget_t *w = NULL;
  const char *txt = NULL;
  cmn_check_state_e cstate = CMN_CHECK_OFF;
  cmn_bool_t bval = CMN_FALSE;
  double dval = 0.0;
  uint32_t uval = 0;
  int events = 0;

  /* Allocation & NULL validation */
  ASSERT_EQ(CMN_ERR_INVAL, cmn_checkbox_create(NULL));
  ASSERT_EQ(CMN_SUCCESS, cmn_mock_alloc_set(1, 0));
  ASSERT_EQ(CMN_ERR_NOMEM, cmn_checkbox_create(&cb));
  ASSERT_EQ(CMN_ERR_NOMEM, cmn_checkbox_create_tristate(&cb3));
  ASSERT_EQ(CMN_ERR_NOMEM, cmn_line_create_vertical(&vline));
  ASSERT_EQ(CMN_ERR_NOMEM, cmn_slider_create_vertical(&vslider));
  ASSERT_EQ(CMN_ERR_NOMEM, cmn_updown_create(&ud));
  ASSERT_EQ(CMN_SUCCESS, cmn_mock_alloc_set(0, 0));

  /* CheckBox & Tri-state CheckBox */
  ASSERT_EQ(CMN_SUCCESS, cmn_checkbox_create(&cb));
  ASSERT_EQ(CMN_SUCCESS, cmn_checkbox_create_tristate(&cb3));
  ASSERT_EQ(CMN_ERR_INVAL, cmn_checkbox_set_text(NULL, "A"));
  ASSERT_EQ(CMN_ERR_INVAL, cmn_checkbox_set_text(cb, NULL));
  ASSERT_EQ(CMN_SUCCESS, cmn_checkbox_set_text(cb, "Accept"));
  ASSERT_EQ(CMN_ERR_INVAL, cmn_checkbox_get_text(NULL, &txt));
  ASSERT_EQ(CMN_ERR_INVAL, cmn_checkbox_get_text(cb, NULL));
  ASSERT_EQ(CMN_SUCCESS, cmn_checkbox_get_text(cb, &txt));
  ASSERT_STR_EQ("Accept", txt);

  ASSERT_EQ(CMN_ERR_INVAL, cmn_checkbox_set_state(NULL, CMN_CHECK_ON));
  ASSERT_EQ(CMN_ERR_INVAL, cmn_checkbox_set_state(cb, (cmn_check_state_e)99));
  ASSERT_EQ(CMN_ERR_INVAL, cmn_checkbox_set_state(cb, CMN_CHECK_MIXED));
  ASSERT_EQ(CMN_SUCCESS, cmn_checkbox_set_state(cb3, CMN_CHECK_MIXED));
  ASSERT_EQ(CMN_ERR_INVAL, cmn_checkbox_get_state(NULL, &cstate));
  ASSERT_EQ(CMN_ERR_INVAL, cmn_checkbox_get_state(cb3, NULL));
  ASSERT_EQ(CMN_SUCCESS, cmn_checkbox_get_state(cb3, &cstate));
  ASSERT_EQ(CMN_CHECK_MIXED, cstate);

  ASSERT_EQ(CMN_ERR_INVAL, cmn_checkbox_set_on_toggle(NULL, NULL, NULL));
  ASSERT_EQ(CMN_ERR_INVAL, cmn_checkbox_trigger_toggle(NULL));
  ASSERT_EQ(CMN_SUCCESS, cmn_checkbox_trigger_toggle(cb));
  ASSERT_EQ(CMN_SUCCESS,
            cmn_checkbox_set_on_toggle(cb, widget_event_counter_cb, &events));
  ASSERT_EQ(CMN_SUCCESS, cmn_checkbox_trigger_toggle(cb));
  ASSERT_EQ(1, events);
  ASSERT_EQ(CMN_SUCCESS, cmn_checkbox_as_widget(cb, &w));
  ASSERT_EQ(CMN_ERR_INVAL, cmn_checkbox_destroy(NULL));
  ASSERT_EQ(CMN_SUCCESS, cmn_checkbox_destroy(&cb));
  ASSERT_EQ(CMN_SUCCESS, cmn_widget_destroy((cmn_widget_t **)(void *)&cb3));

  /* RadioButton */
  ASSERT_EQ(CMN_SUCCESS, cmn_radiobutton_create(&rb));
  ASSERT_EQ(CMN_ERR_INVAL, cmn_radiobutton_set_text(NULL, "R"));
  ASSERT_EQ(CMN_ERR_INVAL, cmn_radiobutton_set_text(rb, NULL));
  ASSERT_EQ(CMN_SUCCESS, cmn_radiobutton_set_text(rb, "Option 1"));
  ASSERT_EQ(CMN_ERR_INVAL, cmn_radiobutton_get_text(NULL, &txt));
  ASSERT_EQ(CMN_ERR_INVAL, cmn_radiobutton_get_text(rb, NULL));
  ASSERT_EQ(CMN_SUCCESS, cmn_radiobutton_get_text(rb, &txt));
  ASSERT_STR_EQ("Option 1", txt);
  ASSERT_EQ(CMN_ERR_INVAL, cmn_radiobutton_set_selected(NULL, CMN_TRUE));
  ASSERT_EQ(CMN_ERR_INVAL, cmn_radiobutton_set_selected(rb, 2));
  ASSERT_EQ(CMN_SUCCESS, cmn_radiobutton_set_selected(rb, CMN_FALSE));
  ASSERT_EQ(CMN_SUCCESS, cmn_radiobutton_set_selected(rb, CMN_TRUE));
  ASSERT_EQ(CMN_ERR_INVAL, cmn_radiobutton_get_selected(NULL, &bval));
  ASSERT_EQ(CMN_ERR_INVAL, cmn_radiobutton_get_selected(rb, NULL));
  ASSERT_EQ(CMN_SUCCESS, cmn_radiobutton_get_selected(rb, &bval));
  ASSERT_EQ(CMN_TRUE, bval);
  ASSERT_EQ(CMN_ERR_INVAL, cmn_radiobutton_set_on_select(NULL, NULL, NULL));
  ASSERT_EQ(CMN_ERR_INVAL, cmn_radiobutton_trigger_select(NULL));
  ASSERT_EQ(CMN_SUCCESS, cmn_radiobutton_trigger_select(rb));
  ASSERT_EQ(CMN_SUCCESS, cmn_radiobutton_set_on_select(
                             rb, widget_event_counter_cb, &events));
  ASSERT_EQ(CMN_SUCCESS, cmn_radiobutton_trigger_select(rb));
  ASSERT_EQ(2, events);
  ASSERT_EQ(CMN_SUCCESS, cmn_radiobutton_as_widget(rb, &w));
  ASSERT_EQ(CMN_SUCCESS, cmn_widget_destroy(&w));

  /* ToggleButton */
  ASSERT_EQ(CMN_SUCCESS, cmn_togglebutton_create(&tb));
  ASSERT_EQ(CMN_ERR_INVAL, cmn_togglebutton_set_text(NULL, "T"));
  ASSERT_EQ(CMN_ERR_INVAL, cmn_togglebutton_set_text(tb, NULL));
  ASSERT_EQ(CMN_SUCCESS, cmn_togglebutton_set_text(tb, "Bold"));
  ASSERT_EQ(CMN_ERR_INVAL, cmn_togglebutton_get_text(NULL, &txt));
  ASSERT_EQ(CMN_ERR_INVAL, cmn_togglebutton_get_text(tb, NULL));
  ASSERT_EQ(CMN_SUCCESS, cmn_togglebutton_get_text(tb, &txt));
  ASSERT_STR_EQ("Bold", txt);
  ASSERT_EQ(CMN_ERR_INVAL, cmn_togglebutton_set_toggled(NULL, CMN_TRUE));
  ASSERT_EQ(CMN_ERR_INVAL, cmn_togglebutton_set_toggled(tb, 2));
  ASSERT_EQ(CMN_SUCCESS, cmn_togglebutton_set_toggled(tb, CMN_FALSE));
  ASSERT_EQ(CMN_SUCCESS, cmn_togglebutton_set_toggled(tb, CMN_TRUE));
  ASSERT_EQ(CMN_ERR_INVAL, cmn_togglebutton_get_toggled(NULL, &bval));
  ASSERT_EQ(CMN_ERR_INVAL, cmn_togglebutton_get_toggled(tb, NULL));
  ASSERT_EQ(CMN_SUCCESS, cmn_togglebutton_get_toggled(tb, &bval));
  ASSERT_EQ(CMN_TRUE, bval);
  ASSERT_EQ(CMN_ERR_INVAL, cmn_togglebutton_set_on_toggle(NULL, NULL, NULL));
  ASSERT_EQ(CMN_ERR_INVAL, cmn_togglebutton_trigger_toggle(NULL));
  ASSERT_EQ(CMN_SUCCESS, cmn_togglebutton_trigger_toggle(tb));
  ASSERT_EQ(CMN_SUCCESS, cmn_togglebutton_set_on_toggle(
                             tb, widget_event_counter_cb, &events));
  ASSERT_EQ(CMN_SUCCESS, cmn_togglebutton_trigger_toggle(tb));
  ASSERT_EQ(3, events);
  ASSERT_EQ(CMN_SUCCESS, cmn_togglebutton_as_widget(tb, &w));
  ASSERT_EQ(CMN_SUCCESS, cmn_widget_destroy(&w));

  /* Line */
  ASSERT_EQ(CMN_SUCCESS, cmn_line_create_horizontal(&hline));
  ASSERT_EQ(CMN_SUCCESS, cmn_line_create_vertical(&vline));
  ASSERT_EQ(CMN_ERR_INVAL, cmn_line_is_vertical(NULL, &bval));
  ASSERT_EQ(CMN_ERR_INVAL, cmn_line_is_vertical(hline, NULL));
  ASSERT_EQ(CMN_SUCCESS, cmn_line_is_vertical(hline, &bval));
  ASSERT_EQ(CMN_FALSE, bval);
  ASSERT_EQ(CMN_SUCCESS, cmn_line_is_vertical(vline, &bval));
  ASSERT_EQ(CMN_TRUE, bval);
  ASSERT_EQ(CMN_SUCCESS, cmn_line_as_widget(hline, &w));
  ASSERT_EQ(CMN_SUCCESS, cmn_widget_destroy(&w));
  ASSERT_EQ(CMN_SUCCESS, cmn_line_destroy(&vline));

  /* Slider */
  ASSERT_EQ(CMN_SUCCESS, cmn_slider_create(&hslider));
  ASSERT_EQ(CMN_SUCCESS, cmn_slider_create_vertical(&vslider));
  ASSERT_EQ(CMN_ERR_INVAL, cmn_slider_is_vertical(NULL, &bval));
  ASSERT_EQ(CMN_ERR_INVAL, cmn_slider_is_vertical(vslider, NULL));
  ASSERT_EQ(CMN_SUCCESS, cmn_slider_is_vertical(vslider, &bval));
  ASSERT_EQ(CMN_TRUE, bval);
  ASSERT_EQ(CMN_ERR_INVAL, cmn_slider_set_value(NULL, 0.5));
  ASSERT_EQ(CMN_ERR_INVAL, cmn_slider_set_value(hslider, -0.1));
  ASSERT_EQ(CMN_ERR_INVAL, cmn_slider_set_value(hslider, 1.5));
  ASSERT_EQ(CMN_SUCCESS, cmn_slider_set_value(hslider, 0.75));
  ASSERT_EQ(CMN_ERR_INVAL, cmn_slider_get_value(NULL, &dval));
  ASSERT_EQ(CMN_ERR_INVAL, cmn_slider_get_value(hslider, NULL));
  ASSERT_EQ(CMN_SUCCESS, cmn_slider_get_value(hslider, &dval));
  ASSERT_EQ(0.75, dval);
  ASSERT_EQ(CMN_ERR_INVAL, cmn_slider_set_steps(NULL, 5));
  ASSERT_EQ(CMN_SUCCESS, cmn_slider_set_steps(hslider, 10));
  ASSERT_EQ(CMN_ERR_INVAL, cmn_slider_get_steps(NULL, &uval));
  ASSERT_EQ(CMN_ERR_INVAL, cmn_slider_get_steps(hslider, NULL));
  ASSERT_EQ(CMN_SUCCESS, cmn_slider_get_steps(hslider, &uval));
  ASSERT_EQ(10u, uval);
  ASSERT_EQ(CMN_ERR_INVAL, cmn_slider_set_on_moved(NULL, NULL, NULL));
  ASSERT_EQ(CMN_ERR_INVAL, cmn_slider_trigger_moved(NULL));
  ASSERT_EQ(CMN_SUCCESS, cmn_slider_trigger_moved(hslider));
  ASSERT_EQ(CMN_SUCCESS,
            cmn_slider_set_on_moved(hslider, widget_event_counter_cb, &events));
  ASSERT_EQ(CMN_SUCCESS, cmn_slider_trigger_moved(hslider));
  ASSERT_EQ(4, events);
  ASSERT_EQ(CMN_SUCCESS, cmn_slider_as_widget(hslider, &w));
  ASSERT_EQ(CMN_SUCCESS, cmn_widget_destroy(&w));
  ASSERT_EQ(CMN_SUCCESS, cmn_slider_destroy(&vslider));

  /* Progress */
  ASSERT_EQ(CMN_SUCCESS, cmn_progress_create(&prog));
  ASSERT_EQ(CMN_ERR_INVAL, cmn_progress_set_value(NULL, 0.5));
  ASSERT_EQ(CMN_ERR_INVAL, cmn_progress_set_value(prog, -0.1));
  ASSERT_EQ(CMN_ERR_INVAL, cmn_progress_set_value(prog, 1.1));
  ASSERT_EQ(CMN_SUCCESS, cmn_progress_set_value(prog, 0.5));
  ASSERT_EQ(CMN_ERR_INVAL, cmn_progress_get_value(NULL, &dval));
  ASSERT_EQ(CMN_ERR_INVAL, cmn_progress_get_value(prog, NULL));
  ASSERT_EQ(CMN_SUCCESS, cmn_progress_get_value(prog, &dval));
  ASSERT_EQ(0.5, dval);
  ASSERT_EQ(CMN_ERR_INVAL, cmn_progress_set_indeterminate(NULL, CMN_TRUE));
  ASSERT_EQ(CMN_ERR_INVAL, cmn_progress_set_indeterminate(prog, 2));
  ASSERT_EQ(CMN_SUCCESS, cmn_progress_set_indeterminate(prog, CMN_TRUE));
  ASSERT_EQ(CMN_ERR_INVAL, cmn_progress_get_indeterminate(NULL, &bval));
  ASSERT_EQ(CMN_ERR_INVAL, cmn_progress_get_indeterminate(prog, NULL));
  ASSERT_EQ(CMN_SUCCESS, cmn_progress_get_indeterminate(prog, &bval));
  ASSERT_EQ(CMN_TRUE, bval);
  ASSERT_EQ(CMN_SUCCESS, cmn_progress_as_widget(prog, &w));
  ASSERT_EQ(CMN_SUCCESS, cmn_widget_destroy(&w));

  /* UpDown */
  ASSERT_EQ(CMN_SUCCESS, cmn_updown_create(&ud));
  ASSERT_EQ(CMN_ERR_INVAL, cmn_updown_set_value(NULL, 5.0));
  ASSERT_EQ(CMN_SUCCESS, cmn_updown_set_value(ud, 10.0));
  ASSERT_EQ(CMN_ERR_INVAL, cmn_updown_get_value(NULL, &dval));
  ASSERT_EQ(CMN_ERR_INVAL, cmn_updown_get_value(ud, NULL));
  ASSERT_EQ(CMN_SUCCESS, cmn_updown_get_value(ud, &dval));
  ASSERT_EQ(10.0, dval);
  ASSERT_EQ(CMN_ERR_INVAL, cmn_updown_set_step(NULL, 2.0));
  ASSERT_EQ(CMN_ERR_INVAL, cmn_updown_set_step(ud, 0.0));
  ASSERT_EQ(CMN_SUCCESS, cmn_updown_set_step(ud, 2.5));
  ASSERT_EQ(CMN_ERR_INVAL, cmn_updown_get_step(NULL, &dval));
  ASSERT_EQ(CMN_ERR_INVAL, cmn_updown_get_step(ud, NULL));
  ASSERT_EQ(CMN_SUCCESS, cmn_updown_get_step(ud, &dval));
  ASSERT_EQ(2.5, dval);
  ASSERT_EQ(CMN_ERR_INVAL, cmn_updown_set_on_step(NULL, NULL, NULL));
  ASSERT_EQ(CMN_ERR_INVAL, cmn_updown_trigger_step(NULL, 1));
  ASSERT_EQ(CMN_ERR_INVAL, cmn_updown_trigger_step(ud, 0));
  ASSERT_EQ(CMN_SUCCESS, cmn_updown_trigger_step(ud, 1));
  ASSERT_EQ(CMN_SUCCESS,
            cmn_updown_set_on_step(ud, widget_event_counter_cb, &events));
  ASSERT_EQ(CMN_SUCCESS, cmn_updown_trigger_step(ud, -1));
  ASSERT_EQ(5, events);
  ASSERT_EQ(CMN_SUCCESS, cmn_updown_as_widget(ud, &w));
  ASSERT_EQ(CMN_SUCCESS, cmn_widget_destroy(&w));

  PASS();
}

/**
 * @brief Tests PopUp, Combo, and ListBox widgets.
 * @return Greatest test result code.
 */
TEST test_extended_selection_widgets(void) {
  cmn_popup_t *pu = NULL;
  cmn_combo_t *co = NULL;
  cmn_listbox_t *lb = NULL;
  cmn_widget_t *w = NULL;
  const char *txt = NULL;
  uint32_t uval = 0;
  uint32_t i;
  cmn_bool_t bval = CMN_FALSE;
  int events = 0;

  /* PopUp */
  ASSERT_EQ(CMN_SUCCESS, cmn_popup_create(&pu));
  ASSERT_EQ(CMN_ERR_INVAL, cmn_popup_add_item(NULL, "A"));
  ASSERT_EQ(CMN_ERR_INVAL, cmn_popup_add_item(pu, NULL));
  for (i = 0; i < CMN_WIDGET_MAX_ITEMS; ++i) {
    ASSERT_EQ(CMN_SUCCESS, cmn_popup_add_item(pu, "Item"));
  }
  ASSERT_EQ(CMN_ERR_NOMEM, cmn_popup_add_item(pu, "Overflow"));
  ASSERT_EQ(CMN_ERR_INVAL, cmn_popup_clear(NULL));
  ASSERT_EQ(CMN_SUCCESS, cmn_popup_clear(pu));
  ASSERT_EQ(CMN_SUCCESS, cmn_popup_add_item(pu, "First"));
  ASSERT_EQ(CMN_SUCCESS, cmn_popup_add_item(pu, "Second"));
  ASSERT_EQ(CMN_ERR_INVAL, cmn_popup_set_item(NULL, 0, "X"));
  ASSERT_EQ(CMN_ERR_INVAL, cmn_popup_set_item(pu, 0, NULL));
  ASSERT_EQ(CMN_ERR_INVAL, cmn_popup_set_item(pu, 99, "X"));
  ASSERT_EQ(CMN_SUCCESS, cmn_popup_set_item(pu, 1, "Updated"));
  ASSERT_EQ(CMN_ERR_INVAL, cmn_popup_get_count(NULL, &uval));
  ASSERT_EQ(CMN_ERR_INVAL, cmn_popup_get_count(pu, NULL));
  ASSERT_EQ(CMN_SUCCESS, cmn_popup_get_count(pu, &uval));
  ASSERT_EQ(2u, uval);
  ASSERT_EQ(CMN_ERR_INVAL, cmn_popup_set_selected(NULL, 0));
  ASSERT_EQ(CMN_ERR_INVAL, cmn_popup_set_selected(pu, 99));
  ASSERT_EQ(CMN_SUCCESS, cmn_popup_set_selected(pu, 1));
  ASSERT_EQ(CMN_ERR_INVAL, cmn_popup_get_selected(NULL, &uval));
  ASSERT_EQ(CMN_ERR_INVAL, cmn_popup_get_selected(pu, NULL));
  ASSERT_EQ(CMN_SUCCESS, cmn_popup_get_selected(pu, &uval));
  ASSERT_EQ(1u, uval);
  ASSERT_EQ(CMN_ERR_INVAL, cmn_popup_get_item_text(NULL, 0, &txt));
  ASSERT_EQ(CMN_ERR_INVAL, cmn_popup_get_item_text(pu, 0, NULL));
  ASSERT_EQ(CMN_ERR_INVAL, cmn_popup_get_item_text(pu, 99, &txt));
  ASSERT_EQ(CMN_SUCCESS, cmn_popup_get_item_text(pu, 1, &txt));
  ASSERT_STR_EQ("Updated", txt);
  ASSERT_EQ(CMN_ERR_INVAL, cmn_popup_set_on_select(NULL, NULL, NULL));
  ASSERT_EQ(CMN_ERR_INVAL, cmn_popup_trigger_select(NULL));
  ASSERT_EQ(CMN_SUCCESS, cmn_popup_trigger_select(pu));
  ASSERT_EQ(CMN_SUCCESS,
            cmn_popup_set_on_select(pu, widget_event_counter_cb, &events));
  ASSERT_EQ(CMN_SUCCESS, cmn_popup_trigger_select(pu));
  ASSERT_EQ(1, events);
  ASSERT_EQ(CMN_SUCCESS, cmn_popup_as_widget(pu, &w));
  ASSERT_EQ(CMN_SUCCESS, cmn_widget_destroy(&w));

  /* Combo */
  ASSERT_EQ(CMN_SUCCESS, cmn_combo_create(&co));
  ASSERT_EQ(CMN_ERR_INVAL, cmn_combo_set_text(NULL, "A"));
  ASSERT_EQ(CMN_ERR_INVAL, cmn_combo_set_text(co, NULL));
  ASSERT_EQ(CMN_SUCCESS, cmn_combo_set_text(co, "Typed"));
  ASSERT_EQ(CMN_ERR_INVAL, cmn_combo_get_text(NULL, &txt));
  ASSERT_EQ(CMN_ERR_INVAL, cmn_combo_get_text(co, NULL));
  ASSERT_EQ(CMN_SUCCESS, cmn_combo_get_text(co, &txt));
  ASSERT_STR_EQ("Typed", txt);
  ASSERT_EQ(CMN_ERR_INVAL, cmn_combo_add_item(NULL, "A"));
  ASSERT_EQ(CMN_ERR_INVAL, cmn_combo_add_item(co, NULL));
  for (i = 0; i < CMN_WIDGET_MAX_ITEMS; ++i) {
    ASSERT_EQ(CMN_SUCCESS, cmn_combo_add_item(co, "Opt"));
  }
  ASSERT_EQ(CMN_ERR_NOMEM, cmn_combo_add_item(co, "Overflow"));
  ASSERT_EQ(CMN_ERR_INVAL, cmn_combo_clear(NULL));
  ASSERT_EQ(CMN_SUCCESS, cmn_combo_clear(co));
  ASSERT_EQ(CMN_SUCCESS, cmn_combo_add_item(co, "Alpha"));
  ASSERT_EQ(CMN_SUCCESS, cmn_combo_add_item(co, "Beta"));
  ASSERT_EQ(CMN_ERR_INVAL, cmn_combo_get_count(NULL, &uval));
  ASSERT_EQ(CMN_ERR_INVAL, cmn_combo_get_count(co, NULL));
  ASSERT_EQ(CMN_SUCCESS, cmn_combo_get_count(co, &uval));
  ASSERT_EQ(2u, uval);
  ASSERT_EQ(CMN_ERR_INVAL, cmn_combo_set_selected(NULL, 0));
  ASSERT_EQ(CMN_ERR_INVAL, cmn_combo_set_selected(co, 99));
  ASSERT_EQ(CMN_SUCCESS, cmn_combo_set_selected(co, 1));
  ASSERT_EQ(CMN_ERR_INVAL, cmn_combo_get_selected(NULL, &uval));
  ASSERT_EQ(CMN_ERR_INVAL, cmn_combo_get_selected(co, NULL));
  ASSERT_EQ(CMN_SUCCESS, cmn_combo_get_selected(co, &uval));
  ASSERT_EQ(1u, uval);
  ASSERT_EQ(CMN_ERR_INVAL, cmn_combo_set_on_change(NULL, NULL, NULL));
  ASSERT_EQ(CMN_ERR_INVAL, cmn_combo_trigger_change(NULL));
  ASSERT_EQ(CMN_SUCCESS, cmn_combo_trigger_change(co));
  ASSERT_EQ(CMN_SUCCESS,
            cmn_combo_set_on_change(co, widget_event_counter_cb, &events));
  ASSERT_EQ(CMN_SUCCESS, cmn_combo_trigger_change(co));
  ASSERT_EQ(2, events);
  ASSERT_EQ(CMN_SUCCESS, cmn_combo_as_widget(co, &w));
  ASSERT_EQ(CMN_SUCCESS, cmn_widget_destroy(&w));

  /* ListBox */
  ASSERT_EQ(CMN_SUCCESS, cmn_listbox_create(&lb));
  ASSERT_EQ(CMN_ERR_INVAL, cmn_listbox_add_item(NULL, "A"));
  ASSERT_EQ(CMN_ERR_INVAL, cmn_listbox_add_item(lb, NULL));
  for (i = 0; i < CMN_WIDGET_MAX_ITEMS; ++i) {
    ASSERT_EQ(CMN_SUCCESS, cmn_listbox_add_item(lb, "Row"));
  }
  ASSERT_EQ(CMN_ERR_NOMEM, cmn_listbox_add_item(lb, "Overflow"));
  ASSERT_EQ(CMN_ERR_INVAL, cmn_listbox_clear(NULL));
  ASSERT_EQ(CMN_SUCCESS, cmn_listbox_clear(lb));
  ASSERT_EQ(CMN_SUCCESS, cmn_listbox_add_item(lb, "Row0"));
  ASSERT_EQ(CMN_SUCCESS, cmn_listbox_add_item(lb, "Row1"));
  ASSERT_EQ(CMN_SUCCESS, cmn_listbox_add_item(lb, "Row2"));
  ASSERT_EQ(CMN_ERR_INVAL, cmn_listbox_get_count(NULL, &uval));
  ASSERT_EQ(CMN_ERR_INVAL, cmn_listbox_get_count(lb, NULL));
  ASSERT_EQ(CMN_SUCCESS, cmn_listbox_get_count(lb, &uval));
  ASSERT_EQ(3u, uval);
  ASSERT_EQ(CMN_ERR_INVAL, cmn_listbox_get_item_text(NULL, 0, &txt));
  ASSERT_EQ(CMN_ERR_INVAL, cmn_listbox_get_item_text(lb, 0, NULL));
  ASSERT_EQ(CMN_ERR_INVAL, cmn_listbox_get_item_text(lb, 99, &txt));
  ASSERT_EQ(CMN_SUCCESS, cmn_listbox_get_item_text(lb, 1, &txt));
  ASSERT_STR_EQ("Row1", txt);
  ASSERT_EQ(CMN_ERR_INVAL, cmn_listbox_set_selected(NULL, 0));
  ASSERT_EQ(CMN_ERR_INVAL, cmn_listbox_set_selected(lb, 99));
  ASSERT_EQ(CMN_SUCCESS, cmn_listbox_set_selected(lb, 2));
  ASSERT_EQ(CMN_ERR_INVAL, cmn_listbox_get_selected(NULL, &uval));
  ASSERT_EQ(CMN_ERR_INVAL, cmn_listbox_get_selected(lb, NULL));
  ASSERT_EQ(CMN_SUCCESS, cmn_listbox_get_selected(lb, &uval));
  ASSERT_EQ(2u, uval);
  ASSERT_EQ(CMN_ERR_INVAL, cmn_listbox_remove_item(NULL, 0));
  ASSERT_EQ(CMN_ERR_INVAL, cmn_listbox_remove_item(lb, 99));
  ASSERT_EQ(CMN_SUCCESS, cmn_listbox_remove_item(lb, 1));
  ASSERT_EQ(CMN_ERR_INVAL, cmn_listbox_set_checkable(NULL, CMN_TRUE));
  ASSERT_EQ(CMN_ERR_INVAL, cmn_listbox_set_checkable(lb, 2));
  ASSERT_EQ(CMN_SUCCESS, cmn_listbox_set_checkable(lb, CMN_TRUE));
  ASSERT_EQ(CMN_ERR_INVAL, cmn_listbox_get_checkable(NULL, &bval));
  ASSERT_EQ(CMN_ERR_INVAL, cmn_listbox_get_checkable(lb, NULL));
  ASSERT_EQ(CMN_SUCCESS, cmn_listbox_get_checkable(lb, &bval));
  ASSERT_EQ(CMN_TRUE, bval);
  ASSERT_EQ(CMN_ERR_INVAL, cmn_listbox_set_checked(NULL, 0, CMN_TRUE));
  ASSERT_EQ(CMN_ERR_INVAL, cmn_listbox_set_checked(lb, 99, CMN_TRUE));
  ASSERT_EQ(CMN_ERR_INVAL, cmn_listbox_set_checked(lb, 0, 2));
  ASSERT_EQ(CMN_SUCCESS, cmn_listbox_set_checked(lb, 0, CMN_TRUE));
  ASSERT_EQ(CMN_ERR_INVAL, cmn_listbox_get_checked(NULL, 0, &bval));
  ASSERT_EQ(CMN_ERR_INVAL, cmn_listbox_get_checked(lb, 0, NULL));
  ASSERT_EQ(CMN_ERR_INVAL, cmn_listbox_get_checked(lb, 99, &bval));
  ASSERT_EQ(CMN_SUCCESS, cmn_listbox_get_checked(lb, 0, &bval));
  ASSERT_EQ(CMN_TRUE, bval);
  ASSERT_EQ(CMN_ERR_INVAL, cmn_listbox_set_on_select(NULL, NULL, NULL));
  ASSERT_EQ(CMN_ERR_INVAL, cmn_listbox_trigger_select(NULL));
  ASSERT_EQ(CMN_SUCCESS, cmn_listbox_trigger_select(lb));
  ASSERT_EQ(CMN_SUCCESS,
            cmn_listbox_set_on_select(lb, widget_event_counter_cb, &events));
  ASSERT_EQ(CMN_SUCCESS, cmn_listbox_trigger_select(lb));
  ASSERT_EQ(3, events);
  ASSERT_EQ(CMN_SUCCESS, cmn_listbox_as_widget(lb, &w));
  ASSERT_EQ(CMN_SUCCESS, cmn_widget_destroy(&w));

  PASS();
}

/**
 * @brief Tests ImageView, TableView, View, WebView, Panel, Tabs, SplitView,
 * and ColorPicker widgets.
 * @return Greatest test result code.
 */
TEST test_extended_rich_and_container_widgets(void) {
  cmn_imageview_t *iv = NULL;
  cmn_tableview_t *tv = NULL;
  cmn_view_t *view = NULL;
  cmn_view_t *sview = NULL;
  cmn_webview_t *wv = NULL;
  cmn_panel_t *panel = NULL;
  cmn_panel_t *spanel = NULL;
  cmn_tabs_t *tabs = NULL;
  cmn_splitview_t *hsplit = NULL;
  cmn_splitview_t *vsplit = NULL;
  cmn_colorpicker_t *cp = NULL;
  cmn_container_t *cont = NULL;
  cmn_widget_t *w = NULL;
  const char *txt = NULL;
  void *ptr0 = NULL;
  void *ptr1 = NULL;
  cmn_scale_mode_e scale = CMN_SCALE_AUTO;
  cmn_bool_t bval = CMN_FALSE;
  uint32_t uval = 0;
  uint32_t i;
  int cw = 0;
  int ch = 0;
  double dval = 0.0;
  int events = 0;
  cmn_rect_t rect = {0, 0, 100, 100};
  uint64_t bad_widget_buf[128];

  ASSERT_EQ(CMN_SUCCESS, cmn_mock_alloc_set(1, 0));
  ASSERT_EQ(CMN_ERR_NOMEM, cmn_view_create(&view));
  ASSERT_EQ(CMN_ERR_NOMEM, cmn_view_create_scroll(&sview));
  ASSERT_EQ(CMN_ERR_NOMEM, cmn_panel_create_scroll(&spanel));
  ASSERT_EQ(CMN_ERR_NOMEM, cmn_splitview_create_horizontal(&hsplit));
  ASSERT_EQ(CMN_ERR_NOMEM, cmn_splitview_create_vertical(&vsplit));
  ASSERT_EQ(CMN_ERR_NOMEM, cmn_colorpicker_create(&cp));
  ASSERT_EQ(CMN_SUCCESS, cmn_mock_alloc_set(0, 0));

  /* ImageView */
  ASSERT_EQ(CMN_SUCCESS, cmn_imageview_create(&iv));
  ASSERT_EQ(CMN_ERR_INVAL, cmn_imageview_set_image_path(NULL, "a.png"));
  ASSERT_EQ(CMN_ERR_INVAL, cmn_imageview_set_image_path(iv, NULL));
  ASSERT_EQ(CMN_SUCCESS, cmn_imageview_set_image_path(iv, "logo.png"));
  ASSERT_EQ(CMN_ERR_INVAL, cmn_imageview_get_image_path(NULL, &txt));
  ASSERT_EQ(CMN_ERR_INVAL, cmn_imageview_get_image_path(iv, NULL));
  ASSERT_EQ(CMN_SUCCESS, cmn_imageview_get_image_path(iv, &txt));
  ASSERT_STR_EQ("logo.png", txt);
  ASSERT_EQ(CMN_ERR_INVAL, cmn_imageview_set_scale(NULL, CMN_SCALE_FIT));
  ASSERT_EQ(CMN_ERR_INVAL, cmn_imageview_set_scale(iv, (cmn_scale_mode_e)99));
  ASSERT_EQ(CMN_SUCCESS, cmn_imageview_set_scale(iv, CMN_SCALE_FIT));
  ASSERT_EQ(CMN_ERR_INVAL, cmn_imageview_get_scale(NULL, &scale));
  ASSERT_EQ(CMN_ERR_INVAL, cmn_imageview_get_scale(iv, NULL));
  ASSERT_EQ(CMN_SUCCESS, cmn_imageview_get_scale(iv, &scale));
  ASSERT_EQ(CMN_SCALE_FIT, scale);
  ASSERT_EQ(CMN_ERR_INVAL, cmn_imageview_set_on_click(NULL, NULL, NULL));
  ASSERT_EQ(CMN_ERR_INVAL, cmn_imageview_trigger_click(NULL));
  ASSERT_EQ(CMN_SUCCESS, cmn_imageview_trigger_click(iv));
  ASSERT_EQ(CMN_SUCCESS,
            cmn_imageview_set_on_click(iv, widget_event_counter_cb, &events));
  ASSERT_EQ(CMN_SUCCESS, cmn_imageview_trigger_click(iv));
  ASSERT_EQ(1, events);
  ASSERT_EQ(CMN_SUCCESS, cmn_imageview_as_widget(iv, &w));

  /* TableView */
  ASSERT_EQ(CMN_SUCCESS, cmn_tableview_create(&tv));
  ASSERT_EQ(CMN_ERR_INVAL, cmn_tableview_add_column(NULL, "C", 50));
  ASSERT_EQ(CMN_ERR_INVAL, cmn_tableview_add_column(tv, NULL, 50));
  ASSERT_EQ(CMN_ERR_INVAL, cmn_tableview_add_column(tv, "C", 0));
  for (i = 0; i < CMN_TABLEVIEW_MAX_COLS; ++i) {
    ASSERT_EQ(CMN_SUCCESS, cmn_tableview_add_column(tv, "Col", 80));
  }
  ASSERT_EQ(CMN_ERR_NOMEM, cmn_tableview_add_column(tv, "Extra", 80));
  ASSERT_EQ(CMN_ERR_INVAL, cmn_tableview_get_column_count(NULL, &uval));
  ASSERT_EQ(CMN_ERR_INVAL, cmn_tableview_get_column_count(tv, NULL));
  ASSERT_EQ(CMN_SUCCESS, cmn_tableview_get_column_count(tv, &uval));
  ASSERT_EQ((uint32_t)CMN_TABLEVIEW_MAX_COLS, uval);
  ASSERT_EQ(CMN_ERR_INVAL, cmn_tableview_get_column_title(NULL, 0, &txt));
  ASSERT_EQ(CMN_ERR_INVAL, cmn_tableview_get_column_title(tv, 0, NULL));
  ASSERT_EQ(CMN_ERR_INVAL, cmn_tableview_get_column_title(tv, 99, &txt));
  ASSERT_EQ(CMN_SUCCESS, cmn_tableview_get_column_title(tv, 0, &txt));
  ASSERT_STR_EQ("Col", txt);
  ASSERT_EQ(CMN_ERR_INVAL, cmn_tableview_set_row_count(NULL, 2));
  ASSERT_EQ(CMN_ERR_INVAL,
            cmn_tableview_set_row_count(tv, CMN_TABLEVIEW_MAX_ROWS + 1));
  ASSERT_EQ(CMN_SUCCESS, cmn_tableview_set_row_count(tv, 3));
  ASSERT_EQ(CMN_ERR_INVAL, cmn_tableview_get_row_count(NULL, &uval));
  ASSERT_EQ(CMN_ERR_INVAL, cmn_tableview_get_row_count(tv, NULL));
  ASSERT_EQ(CMN_SUCCESS, cmn_tableview_get_row_count(tv, &uval));
  ASSERT_EQ(3u, uval);
  ASSERT_EQ(CMN_ERR_INVAL, cmn_tableview_set_cell_text(NULL, 0, 0, "V"));
  ASSERT_EQ(CMN_ERR_INVAL, cmn_tableview_set_cell_text(tv, 0, 0, NULL));
  ASSERT_EQ(CMN_ERR_INVAL, cmn_tableview_set_cell_text(tv, 99, 0, "V"));
  ASSERT_EQ(CMN_ERR_INVAL, cmn_tableview_set_cell_text(tv, 0, 99, "V"));
  ASSERT_EQ(CMN_SUCCESS, cmn_tableview_set_cell_text(tv, 1, 0, "Cell10"));
  ASSERT_EQ(CMN_ERR_INVAL, cmn_tableview_get_cell_text(NULL, 1, 0, &txt));
  ASSERT_EQ(CMN_ERR_INVAL, cmn_tableview_get_cell_text(tv, 1, 0, NULL));
  ASSERT_EQ(CMN_ERR_INVAL, cmn_tableview_get_cell_text(tv, 99, 0, &txt));
  ASSERT_EQ(CMN_ERR_INVAL, cmn_tableview_get_cell_text(tv, 1, 99, &txt));
  ASSERT_EQ(CMN_SUCCESS, cmn_tableview_get_cell_text(tv, 1, 0, &txt));
  ASSERT_STR_EQ("Cell10", txt);
  ASSERT_EQ(CMN_ERR_INVAL, cmn_tableview_set_selected_row(NULL, 0));
  ASSERT_EQ(CMN_ERR_INVAL, cmn_tableview_set_selected_row(tv, 99));
  ASSERT_EQ(CMN_SUCCESS, cmn_tableview_set_selected_row(tv, 1));
  ASSERT_EQ(CMN_ERR_INVAL, cmn_tableview_get_selected_row(NULL, &uval));
  ASSERT_EQ(CMN_ERR_INVAL, cmn_tableview_get_selected_row(tv, NULL));
  ASSERT_EQ(CMN_SUCCESS, cmn_tableview_get_selected_row(tv, &uval));
  ASSERT_EQ(1u, uval);
  ASSERT_EQ(CMN_ERR_INVAL, cmn_tableview_set_on_select(NULL, NULL, NULL));
  ASSERT_EQ(CMN_ERR_INVAL, cmn_tableview_trigger_select(NULL));
  ASSERT_EQ(CMN_SUCCESS, cmn_tableview_trigger_select(tv));
  ASSERT_EQ(CMN_SUCCESS,
            cmn_tableview_set_on_select(tv, widget_event_counter_cb, &events));
  ASSERT_EQ(CMN_SUCCESS, cmn_tableview_trigger_select(tv));
  ASSERT_EQ(2, events);
  ASSERT_EQ(CMN_SUCCESS, cmn_tableview_as_widget(tv, &w));

  /* Custom View */
  ASSERT_EQ(CMN_SUCCESS, cmn_view_create(&view));
  ASSERT_EQ(CMN_SUCCESS, cmn_view_create_scroll(&sview));
  ASSERT_EQ(CMN_ERR_INVAL, cmn_view_is_scrollable(NULL, &bval));
  ASSERT_EQ(CMN_ERR_INVAL, cmn_view_is_scrollable(sview, NULL));
  ASSERT_EQ(CMN_SUCCESS, cmn_view_is_scrollable(sview, &bval));
  ASSERT_EQ(CMN_TRUE, bval);
  ASSERT_EQ(CMN_ERR_INVAL, cmn_view_set_content_size(NULL, 100, 100));
  ASSERT_EQ(CMN_ERR_INVAL, cmn_view_set_content_size(view, 0, 100));
  ASSERT_EQ(CMN_ERR_INVAL, cmn_view_set_content_size(view, 100, 0));
  ASSERT_EQ(CMN_SUCCESS, cmn_view_set_content_size(view, 800, 600));
  ASSERT_EQ(CMN_ERR_INVAL, cmn_view_get_content_size(NULL, &cw, &ch));
  ASSERT_EQ(CMN_ERR_INVAL, cmn_view_get_content_size(view, NULL, &ch));
  ASSERT_EQ(CMN_ERR_INVAL, cmn_view_get_content_size(view, &cw, NULL));
  ASSERT_EQ(CMN_SUCCESS, cmn_view_get_content_size(view, &cw, &ch));
  ASSERT_EQ(800, cw);
  ASSERT_EQ(600, ch);
  ASSERT_EQ(CMN_ERR_INVAL, cmn_view_set_on_draw(NULL, NULL, NULL));
  ASSERT_EQ(CMN_ERR_INVAL, cmn_view_invalidate(NULL));
  ASSERT_EQ(CMN_SUCCESS, cmn_view_invalidate(view));
  ASSERT_EQ(CMN_SUCCESS,
            cmn_view_set_on_draw(view, widget_event_counter_cb, &events));
  ASSERT_EQ(CMN_SUCCESS, cmn_view_invalidate(view));
  ASSERT_EQ(3, events);
  ASSERT_EQ(CMN_ERR_INVAL, cmn_view_set_on_click(NULL, NULL, NULL));
  ASSERT_EQ(CMN_ERR_INVAL, cmn_view_trigger_click(NULL));
  ASSERT_EQ(CMN_SUCCESS, cmn_view_trigger_click(view));
  ASSERT_EQ(CMN_SUCCESS,
            cmn_view_set_on_click(view, widget_event_counter_cb, &events));
  ASSERT_EQ(CMN_SUCCESS, cmn_view_trigger_click(view));
  ASSERT_EQ(4, events);
  ASSERT_EQ(CMN_SUCCESS, cmn_view_as_widget(view, &w));
  ASSERT_EQ(CMN_SUCCESS, cmn_view_destroy(&sview));

  /* WebView */
  ASSERT_EQ(CMN_SUCCESS, cmn_webview_create(&wv));
  ASSERT_EQ(CMN_ERR_INVAL, cmn_webview_navigate(NULL, "https://example.com"));
  ASSERT_EQ(CMN_ERR_INVAL, cmn_webview_navigate(wv, NULL));
  ASSERT_EQ(CMN_ERR_INVAL, cmn_webview_go_back(NULL));
  ASSERT_EQ(CMN_ERR_INVAL, cmn_webview_go_forward(NULL));
  ASSERT_EQ(CMN_SUCCESS, cmn_webview_go_back(wv));
  ASSERT_EQ(CMN_SUCCESS, cmn_webview_go_forward(wv));
  ASSERT_EQ(CMN_SUCCESS, cmn_webview_navigate(wv, "https://a.example"));
  ASSERT_EQ(CMN_SUCCESS, cmn_webview_navigate(wv, "https://b.example"));
  ASSERT_EQ(CMN_ERR_INVAL, cmn_webview_get_url(NULL, &txt));
  ASSERT_EQ(CMN_ERR_INVAL, cmn_webview_get_url(wv, NULL));
  ASSERT_EQ(CMN_SUCCESS, cmn_webview_get_url(wv, &txt));
  ASSERT_STR_EQ("https://b.example", txt);
  ASSERT_EQ(CMN_SUCCESS, cmn_webview_go_back(wv));
  ASSERT_EQ(CMN_SUCCESS, cmn_webview_get_url(wv, &txt));
  ASSERT_STR_EQ("https://a.example", txt);
  ASSERT_EQ(CMN_SUCCESS, cmn_webview_go_forward(wv));
  ASSERT_EQ(CMN_SUCCESS, cmn_webview_get_url(wv, &txt));
  ASSERT_STR_EQ("https://b.example", txt);
  ASSERT_EQ(CMN_ERR_INVAL, cmn_webview_load_html(NULL, "<p>Hi</p>"));
  ASSERT_EQ(CMN_ERR_INVAL, cmn_webview_load_html(wv, NULL));
  ASSERT_EQ(CMN_SUCCESS, cmn_webview_load_html(wv, "<h1>Hello</h1>"));
  ASSERT_EQ(CMN_ERR_INVAL, cmn_webview_get_html(NULL, &txt));
  ASSERT_EQ(CMN_ERR_INVAL, cmn_webview_get_html(wv, NULL));
  ASSERT_EQ(CMN_SUCCESS, cmn_webview_get_html(wv, &txt));
  ASSERT_STR_EQ("<h1>Hello</h1>", txt);
  ASSERT_EQ(CMN_SUCCESS, cmn_webview_as_widget(wv, &w));

  /* Panel */
  ASSERT_EQ(CMN_SUCCESS, cmn_panel_create(&panel));
  ASSERT_EQ(CMN_SUCCESS, cmn_panel_create_scroll(&spanel));
  ASSERT_EQ(CMN_ERR_INVAL, cmn_panel_is_scrollable(NULL, &bval));
  ASSERT_EQ(CMN_ERR_INVAL, cmn_panel_is_scrollable(spanel, NULL));
  ASSERT_EQ(CMN_SUCCESS, cmn_panel_is_scrollable(spanel, &bval));
  ASSERT_EQ(CMN_TRUE, bval);
  ASSERT_EQ(CMN_SUCCESS, cmn_panel_as_container(panel, &cont));
  ASSERT_EQ(CMN_SUCCESS, cmn_panel_as_widget(panel, &w));
  ASSERT_EQ(CMN_SUCCESS, cmn_widget_set_parent(panel, iv));
  ASSERT_EQ(CMN_SUCCESS, cmn_panel_destroy(&spanel));

  /* Tabs */
  ASSERT_EQ(CMN_SUCCESS, cmn_tabs_create(&tabs));
  ASSERT_EQ(CMN_ERR_INVAL, cmn_tabs_add_tab(NULL, "T", NULL));
  ASSERT_EQ(CMN_ERR_INVAL, cmn_tabs_add_tab(tabs, NULL, NULL));
  for (i = 0; i < CMN_WIDGET_MAX_ITEMS; ++i) {
    ASSERT_EQ(CMN_SUCCESS, cmn_tabs_add_tab(tabs, "Tab", panel));
  }
  ASSERT_EQ(CMN_ERR_NOMEM, cmn_tabs_add_tab(tabs, "Overflow", NULL));
  ASSERT_EQ(CMN_ERR_INVAL, cmn_tabs_get_count(NULL, &uval));
  ASSERT_EQ(CMN_ERR_INVAL, cmn_tabs_get_count(tabs, NULL));
  ASSERT_EQ(CMN_SUCCESS, cmn_tabs_get_count(tabs, &uval));
  ASSERT_EQ((uint32_t)CMN_WIDGET_MAX_ITEMS, uval);
  ASSERT_EQ(CMN_ERR_INVAL, cmn_tabs_get_tab_title(NULL, 0, &txt));
  ASSERT_EQ(CMN_ERR_INVAL, cmn_tabs_get_tab_title(tabs, 0, NULL));
  ASSERT_EQ(CMN_ERR_INVAL, cmn_tabs_get_tab_title(tabs, 99, &txt));
  ASSERT_EQ(CMN_SUCCESS, cmn_tabs_get_tab_title(tabs, 0, &txt));
  ASSERT_STR_EQ("Tab", txt);
  ASSERT_EQ(CMN_ERR_INVAL, cmn_tabs_get_tab_content(NULL, 0, &ptr0));
  ASSERT_EQ(CMN_ERR_INVAL, cmn_tabs_get_tab_content(tabs, 0, NULL));
  ASSERT_EQ(CMN_ERR_INVAL, cmn_tabs_get_tab_content(tabs, 99, &ptr0));
  ASSERT_EQ(CMN_SUCCESS, cmn_tabs_get_tab_content(tabs, 0, &ptr0));
  ASSERT_EQ((void *)panel, ptr0);
  ASSERT_EQ(CMN_ERR_INVAL, cmn_tabs_set_selected(NULL, 0));
  ASSERT_EQ(CMN_ERR_INVAL, cmn_tabs_set_selected(tabs, 99));
  ASSERT_EQ(CMN_SUCCESS, cmn_tabs_set_selected(tabs, 1));
  ASSERT_EQ(CMN_ERR_INVAL, cmn_tabs_get_selected(NULL, &uval));
  ASSERT_EQ(CMN_ERR_INVAL, cmn_tabs_get_selected(tabs, NULL));
  ASSERT_EQ(CMN_SUCCESS, cmn_tabs_get_selected(tabs, &uval));
  ASSERT_EQ(1u, uval);
  ASSERT_EQ(CMN_ERR_INVAL, cmn_tabs_set_on_select(NULL, NULL, NULL));
  ASSERT_EQ(CMN_ERR_INVAL, cmn_tabs_trigger_select(NULL));
  ASSERT_EQ(CMN_SUCCESS, cmn_tabs_trigger_select(tabs));
  ASSERT_EQ(CMN_SUCCESS,
            cmn_tabs_set_on_select(tabs, widget_event_counter_cb, &events));
  ASSERT_EQ(CMN_SUCCESS, cmn_tabs_trigger_select(tabs));
  ASSERT_EQ(5, events);
  ASSERT_EQ(CMN_SUCCESS, cmn_tabs_as_widget(tabs, &w));
  ASSERT_EQ(CMN_SUCCESS, cmn_widget_destroy(&w));

  /* SplitView */
  ASSERT_EQ(CMN_SUCCESS, cmn_splitview_create_horizontal(&hsplit));
  ASSERT_EQ(CMN_SUCCESS, cmn_splitview_create_vertical(&vsplit));
  ASSERT_EQ(CMN_ERR_INVAL, cmn_splitview_is_vertical(NULL, &bval));
  ASSERT_EQ(CMN_ERR_INVAL, cmn_splitview_is_vertical(vsplit, NULL));
  ASSERT_EQ(CMN_SUCCESS, cmn_splitview_is_vertical(vsplit, &bval));
  ASSERT_EQ(CMN_TRUE, bval);
  memset(bad_widget_buf, 0, sizeof(bad_widget_buf));
  ASSERT_EQ(CMN_ERR_INVAL, cmn_splitview_set_children(NULL, view, wv));
  ASSERT_EQ(CMN_ERR_INVAL, cmn_splitview_set_children(hsplit, NULL, wv));
  ASSERT_EQ(CMN_ERR_INVAL, cmn_splitview_set_children(hsplit, view, NULL));
  ASSERT_EQ(CMN_ERR_INVAL,
            cmn_splitview_set_children(hsplit, bad_widget_buf, wv));
  ASSERT_EQ(CMN_ERR_INVAL,
            cmn_splitview_set_children(hsplit, view, bad_widget_buf));
  ASSERT_EQ(CMN_SUCCESS, cmn_splitview_set_children(hsplit, view, wv));
  ASSERT_EQ(CMN_ERR_INVAL, cmn_splitview_get_children(NULL, &ptr0, &ptr1));
  ASSERT_EQ(CMN_ERR_INVAL, cmn_splitview_get_children(hsplit, NULL, &ptr1));
  ASSERT_EQ(CMN_ERR_INVAL, cmn_splitview_get_children(hsplit, &ptr0, NULL));
  ASSERT_EQ(CMN_SUCCESS, cmn_splitview_get_children(hsplit, &ptr0, &ptr1));
  ASSERT_EQ((void *)view, ptr0);
  ASSERT_EQ((void *)wv, ptr1);
  ASSERT_EQ(CMN_ERR_INVAL, cmn_splitview_set_pos(NULL, 0.5));
  ASSERT_EQ(CMN_ERR_INVAL, cmn_splitview_set_pos(hsplit, -0.1));
  ASSERT_EQ(CMN_ERR_INVAL, cmn_splitview_set_pos(hsplit, 1.1));
  ASSERT_EQ(CMN_SUCCESS, cmn_splitview_set_pos(hsplit, 0.3));
  ASSERT_EQ(CMN_ERR_INVAL, cmn_splitview_get_pos(NULL, &dval));
  ASSERT_EQ(CMN_ERR_INVAL, cmn_splitview_get_pos(hsplit, NULL));
  ASSERT_EQ(CMN_SUCCESS, cmn_splitview_get_pos(hsplit, &dval));
  ASSERT_EQ(0.3, dval);
  ASSERT_EQ(CMN_ERR_INVAL, cmn_splitview_set_pane_visible(NULL, 0, CMN_FALSE));
  ASSERT_EQ(CMN_ERR_INVAL,
            cmn_splitview_set_pane_visible(hsplit, 2, CMN_FALSE));
  ASSERT_EQ(CMN_ERR_INVAL, cmn_splitview_set_pane_visible(hsplit, 0, 2));
  ASSERT_EQ(CMN_SUCCESS, cmn_splitview_set_pane_visible(hsplit, 0, CMN_FALSE));
  ASSERT_EQ(CMN_ERR_INVAL, cmn_splitview_get_pane_visible(NULL, 0, &bval));
  ASSERT_EQ(CMN_ERR_INVAL, cmn_splitview_get_pane_visible(hsplit, 2, &bval));
  ASSERT_EQ(CMN_ERR_INVAL, cmn_splitview_get_pane_visible(hsplit, 0, NULL));
  ASSERT_EQ(CMN_SUCCESS, cmn_splitview_get_pane_visible(hsplit, 0, &bval));
  ASSERT_EQ(CMN_FALSE, bval);
  ASSERT_EQ(CMN_SUCCESS, cmn_splitview_as_widget(hsplit, &w));
  ASSERT_EQ(CMN_SUCCESS, cmn_widget_destroy(&w));
  ASSERT_EQ(CMN_SUCCESS, cmn_splitview_destroy(&vsplit));

  /* ColorPicker */
  ASSERT_EQ(CMN_SUCCESS, cmn_colorpicker_create(&cp));
  ASSERT_EQ(CMN_ERR_INVAL, cmn_widget_set_bounds(cp, rect));
  ASSERT_EQ(CMN_ERR_INVAL, cmn_widget_get_bounds(cp, &rect));
  ASSERT_EQ(CMN_ERR_INVAL, cmn_colorpicker_set_color(NULL, 0));
  ASSERT_EQ(CMN_SUCCESS, cmn_colorpicker_set_color(cp, 0xFF00AAFFu));
  ASSERT_EQ(CMN_ERR_INVAL, cmn_colorpicker_get_color(NULL, &uval));
  ASSERT_EQ(CMN_ERR_INVAL, cmn_colorpicker_get_color(cp, NULL));
  ASSERT_EQ(CMN_SUCCESS, cmn_colorpicker_get_color(cp, &uval));
  ASSERT_EQ(0xFF00AAFFu, uval);
  ASSERT_EQ(CMN_ERR_INVAL, cmn_colorpicker_show_dialog(NULL));
  ASSERT_EQ(CMN_SUCCESS, cmn_colorpicker_show_dialog(cp));
  ASSERT_EQ(CMN_ERR_INVAL, cmn_colorpicker_set_on_change(NULL, NULL, NULL));
  ASSERT_EQ(CMN_ERR_INVAL, cmn_colorpicker_trigger_change(NULL));
  ASSERT_EQ(CMN_SUCCESS, cmn_colorpicker_trigger_change(cp));
  ASSERT_EQ(CMN_SUCCESS, cmn_colorpicker_set_on_change(
                             cp, widget_event_counter_cb, &events));
  ASSERT_EQ(CMN_SUCCESS, cmn_colorpicker_trigger_change(cp));
  ASSERT_EQ(6, events);
  w = (cmn_widget_t *)(void *)cp;
  ASSERT_EQ(CMN_SUCCESS, cmn_widget_destroy(&w));

  w = (cmn_widget_t *)(void *)iv;
  ASSERT_EQ(CMN_SUCCESS, cmn_widget_destroy(&w));
  w = (cmn_widget_t *)(void *)tv;
  ASSERT_EQ(CMN_SUCCESS, cmn_widget_destroy(&w));
  w = (cmn_widget_t *)(void *)view;
  ASSERT_EQ(CMN_SUCCESS, cmn_widget_destroy(&w));
  w = (cmn_widget_t *)(void *)wv;
  ASSERT_EQ(CMN_SUCCESS, cmn_widget_destroy(&w));
  w = (cmn_widget_t *)(void *)panel;
  ASSERT_EQ(CMN_SUCCESS, cmn_widget_destroy(&w));

  PASS();
}

/**
 * @brief Test suite for extended visual, selection, rich view, and container
 * widgets.
 */
SUITE(widgets_extended_suite) {
  RUN_TEST(test_extended_basic_widgets);
  RUN_TEST(test_extended_selection_widgets);
  RUN_TEST(test_extended_rich_and_container_widgets);
}
