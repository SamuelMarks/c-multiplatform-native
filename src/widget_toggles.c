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
 * @file widget_toggles.c
 * @brief Cross-platform toggle, separator, and numeric range widget
 * implementations (checkbox, radiobutton, togglebutton, line, slider, progress,
 * updown).
 */

/* --- CheckBox --- */

/**
 * @brief Polymorphic destructor adapter for `cmn_checkbox_t`.
 * @param ptr Address of the checkbox pointer.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
static cmn_error_e destroy_checkbox_adapter(void **ptr) {
  return cmn_checkbox_destroy((cmn_checkbox_t **)ptr);
}

/**
 * @brief Creates a new 2-state checkbox widget.
 * @param out_checkbox Pointer to store the created checkbox.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_checkbox_create(cmn_checkbox_t **out_checkbox) {
  return cmn_widget_alloc_and_init(
      sizeof(cmn_checkbox_t), CMN_WIDGET_KIND_CHECKBOX,
      destroy_checkbox_adapter, (void **)out_checkbox);
}

/**
 * @brief Creates a new 3-state checkbox widget.
 * @param out_checkbox Pointer to store the created tri-state checkbox.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_checkbox_create_tristate(cmn_checkbox_t **out_checkbox) {
  cmn_error_e rc;
  rc = cmn_checkbox_create(out_checkbox);
  if (rc != CMN_SUCCESS) {
    return rc;
  }
  (*out_checkbox)->is_tristate = CMN_TRUE;
  return cmn_backend_widget_sync(&(*out_checkbox)->base);
}

/**
 * @brief Sets the label text of a checkbox.
 * @param checkbox The checkbox to modify.
 * @param text The new UTF-8 text string.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_checkbox_set_text(cmn_checkbox_t *checkbox, const char *text) {
  cmn_error_e rc;
  rc = cmn_widget_validate_kind(checkbox, CMN_WIDGET_KIND_CHECKBOX);
  if (rc != CMN_SUCCESS) {
    return rc;
  }
  if (text == NULL) {
    return CMN_ERR_INVAL;
  }
  return cmn_widget_sync_after_op(
      cmn_strcpy_s(checkbox->text, sizeof(checkbox->text), text),
      &checkbox->base);
}

/**
 * @brief Gets the label text of a checkbox.
 * @param checkbox The checkbox to query.
 * @param out_text Pointer to store the UTF-8 text string pointer.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_checkbox_get_text(const cmn_checkbox_t *checkbox,
                                  const char **out_text) {
  cmn_error_e rc;
  rc = cmn_widget_validate_kind(checkbox, CMN_WIDGET_KIND_CHECKBOX);
  if (rc != CMN_SUCCESS) {
    return rc;
  }
  if (out_text == NULL) {
    return CMN_ERR_INVAL;
  }
  *out_text = checkbox->text;
  return CMN_SUCCESS;
}

/**
 * @brief Sets the check state of a checkbox.
 * @param checkbox The checkbox to modify.
 * @param state Desired check state (`CMN_CHECK_OFF`, `CMN_CHECK_ON`, or
 * `CMN_CHECK_MIXED` if tri-state).
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_checkbox_set_state(cmn_checkbox_t *checkbox,
                                   cmn_check_state_e state) {
  cmn_error_e rc;
  rc = cmn_widget_validate_kind(checkbox, CMN_WIDGET_KIND_CHECKBOX);
  if (rc != CMN_SUCCESS) {
    return rc;
  }
  if ((unsigned int)state > (unsigned int)CMN_CHECK_MIXED ||
      (state == CMN_CHECK_MIXED && !checkbox->is_tristate)) {
    return CMN_ERR_INVAL;
  }
  checkbox->state = state;
  return cmn_backend_widget_sync(&checkbox->base);
}

/**
 * @brief Gets the current check state of a checkbox.
 * @param checkbox The checkbox to query.
 * @param out_state Pointer to store the current check state.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_checkbox_get_state(const cmn_checkbox_t *checkbox,
                                   cmn_check_state_e *out_state) {
  cmn_error_e rc;
  rc = cmn_widget_validate_kind(checkbox, CMN_WIDGET_KIND_CHECKBOX);
  if (rc != CMN_SUCCESS) {
    return rc;
  }
  if (out_state == NULL) {
    return CMN_ERR_INVAL;
  }
  *out_state = checkbox->state;
  return CMN_SUCCESS;
}

/**
 * @brief Sets the toggle callback for a checkbox.
 * @param checkbox The checkbox to modify.
 * @param cb Callback function invoked when toggled.
 * @param userdata User data passed to `cb`.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_checkbox_set_on_toggle(cmn_checkbox_t *checkbox,
                                       cmn_checkbox_toggle_fn cb,
                                       void *userdata) {
  cmn_error_e rc;
  rc = cmn_widget_validate_kind(checkbox, CMN_WIDGET_KIND_CHECKBOX);
  if (rc != CMN_SUCCESS) {
    return rc;
  }
  checkbox->on_toggle = cb;
  checkbox->userdata = userdata;
  return CMN_SUCCESS;
}

/**
 * @brief Invokes user and CVA toggle listeners after synchronizing a checkbox.
 * @param checkbox Validated checkbox widget handle.
 * @param sync_rc Return status from `cmn_backend_widget_sync`.
 * @return CMN_SUCCESS on success, or percolated callback error.
 */
static CMN_NO_DISCARD cmn_error_e
cmn_checkbox_fire_callbacks(cmn_checkbox_t *checkbox, cmn_error_e sync_rc) {
  cfc_signal_payload_u val;
  cmn_error_e rc;

  if (checkbox->on_toggle != NULL) {
    rc = checkbox->on_toggle(checkbox->userdata);
    if (rc != CMN_SUCCESS) {
      return cmn_error_combine(sync_rc, rc);
    }
  }
  memset(&val, 0, sizeof(val));
  val.bool_val = (checkbox->state == CMN_CHECK_ON) ? CFC_TRUE : CFC_FALSE;
  return cmn_error_combine(sync_rc, cmn_cva_fire_change(checkbox, val));
}

/**
 * @brief Programmatically toggles a checkbox and invokes its callback.
 * @param checkbox The checkbox to toggle.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_checkbox_trigger_toggle(cmn_checkbox_t *checkbox) {
  cmn_error_e rc;
  rc = cmn_widget_validate_kind(checkbox, CMN_WIDGET_KIND_CHECKBOX);
  if (rc != CMN_SUCCESS) {
    return rc;
  }
  checkbox->state =
      (checkbox->state == CMN_CHECK_ON) ? CMN_CHECK_OFF : CMN_CHECK_ON;
  return cmn_checkbox_fire_callbacks(checkbox,
                                     cmn_backend_widget_sync(&checkbox->base));
}

/**
 * @brief Upcasts a `cmn_checkbox_t` to a `cmn_widget_t`.
 * @param checkbox The checkbox instance.
 * @param out_widget Output pointer receiving the widget handle.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_checkbox_as_widget(cmn_checkbox_t *checkbox,
                                   cmn_widget_t **out_widget) {
  return cmn_widget_upcast_checked(checkbox, CMN_WIDGET_KIND_CHECKBOX,
                                   (void **)out_widget);
}

/**
 * @brief Destroys a checkbox and frees its memory.
 * @param checkbox Pointer to the checkbox pointer to destroy.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_checkbox_destroy(cmn_checkbox_t **checkbox) {
  return cmn_widget_destroy_extended((void **)checkbox,
                                     CMN_WIDGET_KIND_CHECKBOX);
}

/* --- RadioButton --- */

/**
 * @brief Polymorphic destructor adapter for `cmn_radiobutton_t`.
 * @param ptr Address of the radio button pointer.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
static cmn_error_e destroy_radiobutton_adapter(void **ptr) {
  return cmn_radiobutton_destroy((cmn_radiobutton_t **)ptr);
}

/**
 * @brief Creates a new radio button widget.
 * @param out_radiobutton Pointer to store the created radio button.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_radiobutton_create(cmn_radiobutton_t **out_radiobutton) {
  return cmn_widget_alloc_and_init(
      sizeof(cmn_radiobutton_t), CMN_WIDGET_KIND_RADIOBUTTON,
      destroy_radiobutton_adapter, (void **)out_radiobutton);
}

/**
 * @brief Sets the label text of a radio button.
 * @param radiobutton The radio button to modify.
 * @param text The new UTF-8 text string.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_radiobutton_set_text(cmn_radiobutton_t *radiobutton,
                                     const char *text) {
  cmn_error_e rc;
  rc = cmn_widget_validate_kind(radiobutton, CMN_WIDGET_KIND_RADIOBUTTON);
  if (rc != CMN_SUCCESS) {
    return rc;
  }
  if (text == NULL) {
    return CMN_ERR_INVAL;
  }
  return cmn_widget_sync_after_op(
      cmn_strcpy_s(radiobutton->text, sizeof(radiobutton->text), text),
      &radiobutton->base);
}

/**
 * @brief Gets the label text of a radio button.
 * @param radiobutton The radio button to query.
 * @param out_text Pointer to store the UTF-8 text string pointer.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_radiobutton_get_text(const cmn_radiobutton_t *radiobutton,
                                     const char **out_text) {
  cmn_error_e rc;
  rc = cmn_widget_validate_kind(radiobutton, CMN_WIDGET_KIND_RADIOBUTTON);
  if (rc != CMN_SUCCESS) {
    return rc;
  }
  if (out_text == NULL) {
    return CMN_ERR_INVAL;
  }
  *out_text = radiobutton->text;
  return CMN_SUCCESS;
}

/**
 * @brief Sets whether a radio button is selected.
 * @param radiobutton The radio button to modify.
 * @param selected `CMN_TRUE` if selected, `CMN_FALSE` otherwise.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_radiobutton_set_selected(cmn_radiobutton_t *radiobutton,
                                         cmn_bool_t selected) {
  cmn_error_e rc;
  rc = cmn_widget_validate_kind(radiobutton, CMN_WIDGET_KIND_RADIOBUTTON);
  if (rc != CMN_SUCCESS) {
    return rc;
  }
  if ((selected != CMN_FALSE && selected != CMN_TRUE)) {
    return CMN_ERR_INVAL;
  }
  radiobutton->selected = selected;
  return cmn_backend_widget_sync(&radiobutton->base);
}

/**
 * @brief Gets whether a radio button is selected.
 * @param radiobutton The radio button to query.
 * @param out_selected Pointer to store the selection state.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_radiobutton_get_selected(const cmn_radiobutton_t *radiobutton,
                                         cmn_bool_t *out_selected) {
  cmn_error_e rc;
  rc = cmn_widget_validate_kind(radiobutton, CMN_WIDGET_KIND_RADIOBUTTON);
  if (rc != CMN_SUCCESS) {
    return rc;
  }
  if (out_selected == NULL) {
    return CMN_ERR_INVAL;
  }
  *out_selected = radiobutton->selected;
  return CMN_SUCCESS;
}

/**
 * @brief Sets the selection callback for a radio button.
 * @param radiobutton The radio button to modify.
 * @param cb Callback function invoked when selected.
 * @param userdata User data passed to `cb`.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_radiobutton_set_on_select(cmn_radiobutton_t *radiobutton,
                                          cmn_radiobutton_select_fn cb,
                                          void *userdata) {
  cmn_error_e rc;
  rc = cmn_widget_validate_kind(radiobutton, CMN_WIDGET_KIND_RADIOBUTTON);
  if (rc != CMN_SUCCESS) {
    return rc;
  }
  radiobutton->on_select = cb;
  radiobutton->userdata = userdata;
  return CMN_SUCCESS;
}

/**
 * @brief Programmatically selects a radio button and invokes its callback.
 * @param radiobutton The radio button to trigger.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_radiobutton_trigger_select(cmn_radiobutton_t *radiobutton) {
  cmn_error_e rc;
  rc = cmn_widget_validate_kind(radiobutton, CMN_WIDGET_KIND_RADIOBUTTON);
  if (rc != CMN_SUCCESS) {
    return rc;
  }
  radiobutton->selected = CMN_TRUE;
  if (radiobutton->on_select != NULL) {
    return cmn_widget_fire_cb_after_sync(
        cmn_backend_widget_sync(&radiobutton->base), radiobutton->on_select,
        radiobutton->userdata);
  }
  return cmn_backend_widget_sync(&radiobutton->base);
}

/**
 * @brief Upcasts a `cmn_radiobutton_t` to a `cmn_widget_t`.
 * @param radiobutton The radio button instance.
 * @param out_widget Output pointer receiving the widget handle.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_radiobutton_as_widget(cmn_radiobutton_t *radiobutton,
                                      cmn_widget_t **out_widget) {
  return cmn_widget_upcast_checked(radiobutton, CMN_WIDGET_KIND_RADIOBUTTON,
                                   (void **)out_widget);
}

/**
 * @brief Destroys a radio button and frees its memory.
 * @param radiobutton Pointer to the radio button pointer to destroy.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_radiobutton_destroy(cmn_radiobutton_t **radiobutton) {
  return cmn_widget_destroy_extended((void **)radiobutton,
                                     CMN_WIDGET_KIND_RADIOBUTTON);
}

/* --- ToggleButton --- */

/**
 * @brief Polymorphic destructor adapter for `cmn_togglebutton_t`.
 * @param ptr Address of the toggle button pointer.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
static cmn_error_e destroy_togglebutton_adapter(void **ptr) {
  return cmn_togglebutton_destroy((cmn_togglebutton_t **)ptr);
}

/**
 * @brief Creates a new flat/toggle button widget.
 * @param out_togglebutton Pointer to store the created toggle button.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_togglebutton_create(cmn_togglebutton_t **out_togglebutton) {
  return cmn_widget_alloc_and_init(
      sizeof(cmn_togglebutton_t), CMN_WIDGET_KIND_TOGGLEBUTTON,
      destroy_togglebutton_adapter, (void **)out_togglebutton);
}

/**
 * @brief Sets the text of a toggle button.
 * @param togglebutton The toggle button to modify.
 * @param text The new UTF-8 text string.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_togglebutton_set_text(cmn_togglebutton_t *togglebutton,
                                      const char *text) {
  cmn_error_e rc;
  rc = cmn_widget_validate_kind(togglebutton, CMN_WIDGET_KIND_TOGGLEBUTTON);
  if (rc != CMN_SUCCESS) {
    return rc;
  }
  if (text == NULL) {
    return CMN_ERR_INVAL;
  }
  return cmn_widget_sync_after_op(
      cmn_strcpy_s(togglebutton->text, sizeof(togglebutton->text), text),
      &togglebutton->base);
}

/**
 * @brief Gets the text of a toggle button.
 * @param togglebutton The toggle button to query.
 * @param out_text Pointer to store the UTF-8 text string pointer.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_togglebutton_get_text(const cmn_togglebutton_t *togglebutton,
                                      const char **out_text) {
  cmn_error_e rc;
  rc = cmn_widget_validate_kind(togglebutton, CMN_WIDGET_KIND_TOGGLEBUTTON);
  if (rc != CMN_SUCCESS) {
    return rc;
  }
  if (out_text == NULL) {
    return CMN_ERR_INVAL;
  }
  *out_text = togglebutton->text;
  return CMN_SUCCESS;
}

/**
 * @brief Sets the toggled state of a toggle button.
 * @param togglebutton The toggle button to modify.
 * @param toggled `CMN_TRUE` if pressed/active, `CMN_FALSE` otherwise.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_togglebutton_set_toggled(cmn_togglebutton_t *togglebutton,
                                         cmn_bool_t toggled) {
  cmn_error_e rc;
  rc = cmn_widget_validate_kind(togglebutton, CMN_WIDGET_KIND_TOGGLEBUTTON);
  if (rc != CMN_SUCCESS) {
    return rc;
  }
  if ((toggled != CMN_FALSE && toggled != CMN_TRUE)) {
    return CMN_ERR_INVAL;
  }
  togglebutton->toggled = toggled;
  return cmn_backend_widget_sync(&togglebutton->base);
}

/**
 * @brief Gets the toggled state of a toggle button.
 * @param togglebutton The toggle button to query.
 * @param out_toggled Pointer to store the toggled state.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_togglebutton_get_toggled(const cmn_togglebutton_t *togglebutton,
                                         cmn_bool_t *out_toggled) {
  cmn_error_e rc;
  rc = cmn_widget_validate_kind(togglebutton, CMN_WIDGET_KIND_TOGGLEBUTTON);
  if (rc != CMN_SUCCESS) {
    return rc;
  }
  if (out_toggled == NULL) {
    return CMN_ERR_INVAL;
  }
  *out_toggled = togglebutton->toggled;
  return CMN_SUCCESS;
}

/**
 * @brief Sets the toggle callback for a toggle button.
 * @param togglebutton The toggle button to modify.
 * @param cb Callback function invoked when toggled.
 * @param userdata User data passed to `cb`.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_togglebutton_set_on_toggle(cmn_togglebutton_t *togglebutton,
                                           cmn_togglebutton_toggle_fn cb,
                                           void *userdata) {
  cmn_error_e rc;
  rc = cmn_widget_validate_kind(togglebutton, CMN_WIDGET_KIND_TOGGLEBUTTON);
  if (rc != CMN_SUCCESS) {
    return rc;
  }
  togglebutton->on_toggle = cb;
  togglebutton->userdata = userdata;
  return CMN_SUCCESS;
}

/**
 * @brief Programmatically toggles a toggle button and invokes its callback.
 * @param togglebutton The toggle button to trigger.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_togglebutton_trigger_toggle(cmn_togglebutton_t *togglebutton) {
  cmn_error_e rc;
  rc = cmn_widget_validate_kind(togglebutton, CMN_WIDGET_KIND_TOGGLEBUTTON);
  if (rc != CMN_SUCCESS) {
    return rc;
  }
  togglebutton->toggled =
      (togglebutton->toggled == CMN_TRUE) ? CMN_FALSE : CMN_TRUE;
  if (togglebutton->on_toggle != NULL) {
    return cmn_widget_fire_cb_after_sync(
        cmn_backend_widget_sync(&togglebutton->base), togglebutton->on_toggle,
        togglebutton->userdata);
  }
  return cmn_backend_widget_sync(&togglebutton->base);
}

/**
 * @brief Upcasts a `cmn_togglebutton_t` to a `cmn_widget_t`.
 * @param togglebutton The toggle button instance.
 * @param out_widget Output pointer receiving the widget handle.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_togglebutton_as_widget(cmn_togglebutton_t *togglebutton,
                                       cmn_widget_t **out_widget) {
  return cmn_widget_upcast_checked(togglebutton, CMN_WIDGET_KIND_TOGGLEBUTTON,
                                   (void **)out_widget);
}

/**
 * @brief Destroys a toggle button and frees its memory.
 * @param togglebutton Pointer to the toggle button pointer to destroy.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_togglebutton_destroy(cmn_togglebutton_t **togglebutton) {
  return cmn_widget_destroy_extended((void **)togglebutton,
                                     CMN_WIDGET_KIND_TOGGLEBUTTON);
}

/* --- Line Separator --- */

/**
 * @brief Polymorphic destructor adapter for `cmn_line_t`.
 * @param ptr Address of the line pointer.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
static cmn_error_e destroy_line_adapter(void **ptr) {
  return cmn_line_destroy((cmn_line_t **)ptr);
}

/**
 * @brief Creates a horizontal separator line widget.
 * @param out_line Pointer to store the created line widget.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_line_create_horizontal(cmn_line_t **out_line) {
  return cmn_widget_alloc_and_init(sizeof(cmn_line_t), CMN_WIDGET_KIND_LINE,
                                   destroy_line_adapter, (void **)out_line);
}

/**
 * @brief Creates a vertical separator line widget.
 * @param out_line Pointer to store the created line widget.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_line_create_vertical(cmn_line_t **out_line) {
  cmn_error_e rc;
  rc = cmn_line_create_horizontal(out_line);
  if (rc != CMN_SUCCESS) {
    return rc;
  }
  (*out_line)->vertical = CMN_TRUE;
  return cmn_backend_widget_sync(&(*out_line)->base);
}

/**
 * @brief Queries whether a separator line is vertical.
 * @param line The line widget to query.
 * @param out_vertical Pointer receiving `CMN_TRUE` if vertical, `CMN_FALSE` if
 * horizontal.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_line_is_vertical(const cmn_line_t *line,
                                 cmn_bool_t *out_vertical) {
  cmn_error_e rc;
  rc = cmn_widget_validate_kind(line, CMN_WIDGET_KIND_LINE);
  if (rc != CMN_SUCCESS) {
    return rc;
  }
  if (out_vertical == NULL) {
    return CMN_ERR_INVAL;
  }
  *out_vertical = line->vertical;
  return CMN_SUCCESS;
}

/**
 * @brief Upcasts a `cmn_line_t` to a `cmn_widget_t`.
 * @param line The line widget instance.
 * @param out_widget Output pointer receiving the widget handle.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_line_as_widget(cmn_line_t *line, cmn_widget_t **out_widget) {
  return cmn_widget_upcast_checked(line, CMN_WIDGET_KIND_LINE,
                                   (void **)out_widget);
}

/**
 * @brief Destroys a separator line widget and frees its memory.
 * @param line Pointer to the line widget pointer to destroy.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_line_destroy(cmn_line_t **line) {
  return cmn_widget_destroy_extended((void **)line, CMN_WIDGET_KIND_LINE);
}

/* --- Slider --- */

/**
 * @brief Polymorphic destructor adapter for `cmn_slider_t`.
 * @param ptr Address of the slider pointer.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
static cmn_error_e destroy_slider_adapter(void **ptr) {
  return cmn_slider_destroy((cmn_slider_t **)ptr);
}

/**
 * @brief Creates a horizontal slider widget.
 * @param out_slider Pointer to store the created slider.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_slider_create(cmn_slider_t **out_slider) {
  return cmn_widget_alloc_and_init(sizeof(cmn_slider_t), CMN_WIDGET_KIND_SLIDER,
                                   destroy_slider_adapter, (void **)out_slider);
}

/**
 * @brief Creates a vertical slider widget.
 * @param out_slider Pointer to store the created vertical slider.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_slider_create_vertical(cmn_slider_t **out_slider) {
  cmn_error_e rc;
  rc = cmn_slider_create(out_slider);
  if (rc != CMN_SUCCESS) {
    return rc;
  }
  (*out_slider)->vertical = CMN_TRUE;
  return cmn_backend_widget_sync(&(*out_slider)->base);
}

/**
 * @brief Queries whether a slider is oriented vertically.
 * @param slider The slider to query.
 * @param out_vertical Pointer receiving `CMN_TRUE` if vertical, `CMN_FALSE` if
 * horizontal.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_slider_is_vertical(const cmn_slider_t *slider,
                                   cmn_bool_t *out_vertical) {
  cmn_error_e rc;
  rc = cmn_widget_validate_kind(slider, CMN_WIDGET_KIND_SLIDER);
  if (rc != CMN_SUCCESS) {
    return rc;
  }
  if (out_vertical == NULL) {
    return CMN_ERR_INVAL;
  }
  *out_vertical = slider->vertical;
  return CMN_SUCCESS;
}

/**
 * @brief Sets the normalized value (`[0.0, 1.0]`) of a slider.
 * @param slider The slider to modify.
 * @param value Normalized position in `[0.0, 1.0]`.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_slider_set_value(cmn_slider_t *slider, double value) {
  cmn_error_e rc;
  rc = cmn_widget_validate_kind(slider, CMN_WIDGET_KIND_SLIDER);
  if (rc != CMN_SUCCESS) {
    return rc;
  }
  if (value < 0.0 || value > 1.0) {
    return CMN_ERR_INVAL;
  }
  slider->value = value;
  return cmn_backend_widget_sync(&slider->base);
}

/**
 * @brief Gets the normalized value (`[0.0, 1.0]`) of a slider.
 * @param slider The slider to query.
 * @param out_value Pointer to store the current value.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_slider_get_value(const cmn_slider_t *slider,
                                 double *out_value) {
  cmn_error_e rc;
  rc = cmn_widget_validate_kind(slider, CMN_WIDGET_KIND_SLIDER);
  if (rc != CMN_SUCCESS) {
    return rc;
  }
  if (out_value == NULL) {
    return CMN_ERR_INVAL;
  }
  *out_value = slider->value;
  return CMN_SUCCESS;
}

/**
 * @brief Sets the discrete tick step count of a slider.
 * @param slider The slider to modify.
 * @param steps Number of discrete steps (`0` for continuous).
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_slider_set_steps(cmn_slider_t *slider, uint32_t steps) {
  cmn_error_e rc;
  rc = cmn_widget_validate_kind(slider, CMN_WIDGET_KIND_SLIDER);
  if (rc != CMN_SUCCESS) {
    return rc;
  }
  slider->steps = steps;
  return cmn_backend_widget_sync(&slider->base);
}

/**
 * @brief Gets the discrete tick step count of a slider.
 * @param slider The slider to query.
 * @param out_steps Pointer to store the discrete step count.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_slider_get_steps(const cmn_slider_t *slider,
                                 uint32_t *out_steps) {
  cmn_error_e rc;
  rc = cmn_widget_validate_kind(slider, CMN_WIDGET_KIND_SLIDER);
  if (rc != CMN_SUCCESS) {
    return rc;
  }
  if (out_steps == NULL) {
    return CMN_ERR_INVAL;
  }
  *out_steps = slider->steps;
  return CMN_SUCCESS;
}

/**
 * @brief Sets the movement callback for a slider.
 * @param slider The slider to modify.
 * @param cb Callback function invoked when slider value changes.
 * @param userdata User data passed to `cb`.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_slider_set_on_moved(cmn_slider_t *slider,
                                    cmn_slider_moved_fn cb, void *userdata) {
  cmn_error_e rc;
  rc = cmn_widget_validate_kind(slider, CMN_WIDGET_KIND_SLIDER);
  if (rc != CMN_SUCCESS) {
    return rc;
  }
  slider->on_moved = cb;
  slider->userdata = userdata;
  return CMN_SUCCESS;
}

/**
 * @brief Programmatically triggers the movement callback of a slider.
 * @param slider The slider to trigger.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_slider_trigger_moved(cmn_slider_t *slider) {
  cfc_signal_payload_u val;
  cmn_error_e rc;
  rc = cmn_widget_validate_kind(slider, CMN_WIDGET_KIND_SLIDER);
  if (rc != CMN_SUCCESS) {
    return rc;
  }
  if (slider->on_moved != NULL) {
    rc = slider->on_moved(slider->userdata);
    if (rc != CMN_SUCCESS) {
      return rc;
    }
  }
  memset(&val, 0, sizeof(val));
  val.f64_val = slider->value;
  return cmn_cva_fire_change(slider, val);
}

/**
 * @brief Upcasts a `cmn_slider_t` to a `cmn_widget_t`.
 * @param slider The slider instance.
 * @param out_widget Output pointer receiving the widget handle.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_slider_as_widget(cmn_slider_t *slider,
                                 cmn_widget_t **out_widget) {
  return cmn_widget_upcast_checked(slider, CMN_WIDGET_KIND_SLIDER,
                                   (void **)out_widget);
}

/**
 * @brief Destroys a slider and frees its memory.
 * @param slider Pointer to the slider pointer to destroy.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_slider_destroy(cmn_slider_t **slider) {
  return cmn_widget_destroy_extended((void **)slider, CMN_WIDGET_KIND_SLIDER);
}

/* --- Progress Bar --- */

/**
 * @brief Polymorphic destructor adapter for `cmn_progress_t`.
 * @param ptr Address of the progress bar pointer.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
static cmn_error_e destroy_progress_adapter(void **ptr) {
  return cmn_progress_destroy((cmn_progress_t **)ptr);
}

/**
 * @brief Creates a new progress bar widget.
 * @param out_progress Pointer to store the created progress bar.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_progress_create(cmn_progress_t **out_progress) {
  return cmn_widget_alloc_and_init(
      sizeof(cmn_progress_t), CMN_WIDGET_KIND_PROGRESS,
      destroy_progress_adapter, (void **)out_progress);
}

/**
 * @brief Sets the normalized value (`[0.0, 1.0]`) of a progress bar.
 * @param progress The progress bar to modify.
 * @param value Normalized completion ratio in `[0.0, 1.0]`.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_progress_set_value(cmn_progress_t *progress, double value) {
  cmn_error_e rc;
  rc = cmn_widget_validate_kind(progress, CMN_WIDGET_KIND_PROGRESS);
  if (rc != CMN_SUCCESS) {
    return rc;
  }
  if (value < 0.0 || value > 1.0) {
    return CMN_ERR_INVAL;
  }
  progress->value = value;
  progress->indeterminate = CMN_FALSE;
  return cmn_backend_widget_sync(&progress->base);
}

/**
 * @brief Gets the normalized value (`[0.0, 1.0]`) of a progress bar.
 * @param progress The progress bar to query.
 * @param out_value Pointer to store the current value.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_progress_get_value(const cmn_progress_t *progress,
                                   double *out_value) {
  cmn_error_e rc;
  rc = cmn_widget_validate_kind(progress, CMN_WIDGET_KIND_PROGRESS);
  if (rc != CMN_SUCCESS) {
    return rc;
  }
  if (out_value == NULL) {
    return CMN_ERR_INVAL;
  }
  *out_value = progress->value;
  return CMN_SUCCESS;
}

/**
 * @brief Configures whether a progress bar is in indeterminate animation mode.
 * @param progress The progress bar to modify.
 * @param indeterminate `CMN_TRUE` for indeterminate mode, `CMN_FALSE` for
 * determinate mode.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_progress_set_indeterminate(cmn_progress_t *progress,
                                           cmn_bool_t indeterminate) {
  cmn_error_e rc;
  rc = cmn_widget_validate_kind(progress, CMN_WIDGET_KIND_PROGRESS);
  if (rc != CMN_SUCCESS) {
    return rc;
  }
  if ((indeterminate != CMN_FALSE && indeterminate != CMN_TRUE)) {
    return CMN_ERR_INVAL;
  }
  progress->indeterminate = indeterminate;
  return cmn_backend_widget_sync(&progress->base);
}

/**
 * @brief Queries whether a progress bar is in indeterminate mode.
 * @param progress The progress bar to query.
 * @param out_indeterminate Pointer receiving `CMN_TRUE` if indeterminate.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_progress_get_indeterminate(const cmn_progress_t *progress,
                                           cmn_bool_t *out_indeterminate) {
  cmn_error_e rc;
  rc = cmn_widget_validate_kind(progress, CMN_WIDGET_KIND_PROGRESS);
  if (rc != CMN_SUCCESS) {
    return rc;
  }
  if (out_indeterminate == NULL) {
    return CMN_ERR_INVAL;
  }
  *out_indeterminate = progress->indeterminate;
  return CMN_SUCCESS;
}

/**
 * @brief Upcasts a `cmn_progress_t` to a `cmn_widget_t`.
 * @param progress The progress bar instance.
 * @param out_widget Output pointer receiving the widget handle.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_progress_as_widget(cmn_progress_t *progress,
                                   cmn_widget_t **out_widget) {
  return cmn_widget_upcast_checked(progress, CMN_WIDGET_KIND_PROGRESS,
                                   (void **)out_widget);
}

/**
 * @brief Destroys a progress bar and frees its memory.
 * @param progress Pointer to the progress bar pointer to destroy.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_progress_destroy(cmn_progress_t **progress) {
  return cmn_widget_destroy_extended((void **)progress,
                                     CMN_WIDGET_KIND_PROGRESS);
}

/* --- UpDown / Stepper --- */

/**
 * @brief Polymorphic destructor adapter for `cmn_updown_t`.
 * @param ptr Address of the up-down pointer.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
static cmn_error_e destroy_updown_adapter(void **ptr) {
  return cmn_updown_destroy((cmn_updown_t **)ptr);
}

/**
 * @brief Creates a new stepper / up-down widget.
 * @param out_updown Pointer to store the created up-down widget.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_updown_create(cmn_updown_t **out_updown) {
  cmn_error_e rc;
  rc = cmn_widget_alloc_and_init(sizeof(cmn_updown_t), CMN_WIDGET_KIND_UPDOWN,
                                 destroy_updown_adapter, (void **)out_updown);
  if (rc != CMN_SUCCESS) {
    return rc;
  }
  (*out_updown)->step = 1.0;
  return CMN_SUCCESS;
}

/**
 * @brief Sets the current numeric value of an up-down stepper.
 * @param updown The up-down widget to modify.
 * @param value The numeric value to set.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_updown_set_value(cmn_updown_t *updown, double value) {
  cmn_error_e rc;
  rc = cmn_widget_validate_kind(updown, CMN_WIDGET_KIND_UPDOWN);
  if (rc != CMN_SUCCESS) {
    return rc;
  }
  updown->value = value;
  return cmn_backend_widget_sync(&updown->base);
}

/**
 * @brief Gets the current numeric value of an up-down stepper.
 * @param updown The up-down widget to query.
 * @param out_value Pointer to store the current numeric value.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_updown_get_value(const cmn_updown_t *updown,
                                 double *out_value) {
  cmn_error_e rc;
  rc = cmn_widget_validate_kind(updown, CMN_WIDGET_KIND_UPDOWN);
  if (rc != CMN_SUCCESS) {
    return rc;
  }
  if (out_value == NULL) {
    return CMN_ERR_INVAL;
  }
  *out_value = updown->value;
  return CMN_SUCCESS;
}

/**
 * @brief Sets the step delta of an up-down stepper.
 * @param updown The up-down widget to modify.
 * @param step Positive step increment (`> 0.0`).
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_updown_set_step(cmn_updown_t *updown, double step) {
  cmn_error_e rc;
  rc = cmn_widget_validate_kind(updown, CMN_WIDGET_KIND_UPDOWN);
  if (rc != CMN_SUCCESS) {
    return rc;
  }
  if (step <= 0.0) {
    return CMN_ERR_INVAL;
  }
  updown->step = step;
  return cmn_backend_widget_sync(&updown->base);
}

/**
 * @brief Gets the step delta of an up-down stepper.
 * @param updown The up-down widget to query.
 * @param out_step Pointer to store the step increment.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_updown_get_step(const cmn_updown_t *updown, double *out_step) {
  cmn_error_e rc;
  rc = cmn_widget_validate_kind(updown, CMN_WIDGET_KIND_UPDOWN);
  if (rc != CMN_SUCCESS) {
    return rc;
  }
  if (out_step == NULL) {
    return CMN_ERR_INVAL;
  }
  *out_step = updown->step;
  return CMN_SUCCESS;
}

/**
 * @brief Sets the step callback for an up-down stepper.
 * @param updown The up-down widget to modify.
 * @param cb Callback function invoked when stepped up or down.
 * @param userdata User data passed to `cb`.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_updown_set_on_step(cmn_updown_t *updown, cmn_updown_step_fn cb,
                                   void *userdata) {
  cmn_error_e rc;
  rc = cmn_widget_validate_kind(updown, CMN_WIDGET_KIND_UPDOWN);
  if (rc != CMN_SUCCESS) {
    return rc;
  }
  updown->on_step = cb;
  updown->userdata = userdata;
  return CMN_SUCCESS;
}

/**
 * @brief Programmatically steps an up-down widget (`direction > 0` for up,
 * `< 0` for down) and invokes its callback.
 * @param updown The up-down widget to step.
 * @param direction `+1` to increment, `-1` to decrement.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_updown_trigger_step(cmn_updown_t *updown, int direction) {
  cmn_error_e rc;
  rc = cmn_widget_validate_kind(updown, CMN_WIDGET_KIND_UPDOWN);
  if (rc != CMN_SUCCESS) {
    return rc;
  }
  if (direction == 0) {
    return CMN_ERR_INVAL;
  }
  updown->value += (direction > 0) ? updown->step : -updown->step;
  if (updown->on_step != NULL) {
    return cmn_widget_fire_cb_after_sync(cmn_backend_widget_sync(&updown->base),
                                         updown->on_step, updown->userdata);
  }
  return cmn_backend_widget_sync(&updown->base);
}

/**
 * @brief Upcasts a `cmn_updown_t` to a `cmn_widget_t`.
 * @param updown The up-down instance.
 * @param out_widget Output pointer receiving the widget handle.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_updown_as_widget(cmn_updown_t *updown,
                                 cmn_widget_t **out_widget) {
  return cmn_widget_upcast_checked(updown, CMN_WIDGET_KIND_UPDOWN,
                                   (void **)out_widget);
}

/**
 * @brief Destroys an up-down widget and frees its memory.
 * @param updown Pointer to the up-down pointer to destroy.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_updown_destroy(cmn_updown_t **updown) {
  return cmn_widget_destroy_extended((void **)updown, CMN_WIDGET_KIND_UPDOWN);
}
