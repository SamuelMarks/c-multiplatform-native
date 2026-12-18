#ifndef CMN_WIDGET_SELECTION_H
#define CMN_WIDGET_SELECTION_H

/* clang-format off */
#include "cmn/error.h"
#include "cmn/types.h"
/* clang-format on */

#ifdef __cplusplus
extern "C" {
#endif /* __cplusplus */

/**
 * @file widget_selection.h
 * @brief Toggle controls, numeric sliders/progress/steppers, pop-ups, combos,
 * and list boxes.
 */

/**
 * @ingroup cmn_widget
 * @{
 */

/* --- CheckBox --- */

/**
 * @brief Callback function signature for checkbox toggle events.
 * @param userdata User data pointer passed when registering the callback.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
typedef cmn_error_e (*cmn_checkbox_toggle_fn)(void *userdata);

/**
 * @brief Creates a new 2-state checkbox widget.
 * @param out_checkbox Pointer to store the created checkbox.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
CMN_NO_DISCARD cmn_error_e cmn_checkbox_create(cmn_checkbox_t **out_checkbox);

/**
 * @brief Creates a new 3-state checkbox widget.
 * @param out_checkbox Pointer to store the created tri-state checkbox.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
CMN_NO_DISCARD cmn_error_e
cmn_checkbox_create_tristate(cmn_checkbox_t **out_checkbox);

/**
 * @brief Sets the label text of a checkbox.
 * @param checkbox The checkbox to modify.
 * @param text The new UTF-8 text string.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
CMN_NO_DISCARD cmn_error_e cmn_checkbox_set_text(cmn_checkbox_t *checkbox,
                                                 const char *text);

/**
 * @brief Gets the label text of a checkbox.
 * @param checkbox The checkbox to query.
 * @param out_text Pointer to store the UTF-8 text string pointer.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
CMN_NO_DISCARD cmn_error_e cmn_checkbox_get_text(const cmn_checkbox_t *checkbox,
                                                 const char **out_text);

/**
 * @brief Sets the check state of a checkbox.
 * @param checkbox The checkbox to modify.
 * @param state Desired check state (`CMN_CHECK_OFF`, `CMN_CHECK_ON`, or
 * `CMN_CHECK_MIXED` if tri-state).
 * @return CMN_SUCCESS on success, error code otherwise.
 */
CMN_NO_DISCARD cmn_error_e cmn_checkbox_set_state(cmn_checkbox_t *checkbox,
                                                  cmn_check_state_e state);

/**
 * @brief Gets the current check state of a checkbox.
 * @param checkbox The checkbox to query.
 * @param out_state Pointer to store the current check state.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
CMN_NO_DISCARD cmn_error_e cmn_checkbox_get_state(
    const cmn_checkbox_t *checkbox, cmn_check_state_e *out_state);

/**
 * @brief Sets the toggle callback for a checkbox.
 * @param checkbox The checkbox to modify.
 * @param cb Callback function invoked when toggled.
 * @param userdata User data passed to `cb`.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
CMN_NO_DISCARD cmn_error_e cmn_checkbox_set_on_toggle(cmn_checkbox_t *checkbox,
                                                      cmn_checkbox_toggle_fn cb,
                                                      void *userdata);

/**
 * @brief Programmatically toggles a checkbox and invokes its callback.
 * @param checkbox The checkbox to toggle.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
CMN_NO_DISCARD cmn_error_e
cmn_checkbox_trigger_toggle(cmn_checkbox_t *checkbox);

/**
 * @brief Upcasts a `cmn_checkbox_t` to a `cmn_widget_t`.
 * @param checkbox The checkbox instance.
 * @param out_widget Output pointer receiving the widget handle.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
CMN_NO_DISCARD cmn_error_e cmn_checkbox_as_widget(cmn_checkbox_t *checkbox,
                                                  cmn_widget_t **out_widget);

/**
 * @brief Destroys a checkbox and frees its memory.
 * @param checkbox Pointer to the checkbox pointer to destroy.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
CMN_NO_DISCARD cmn_error_e cmn_checkbox_destroy(cmn_checkbox_t **checkbox);

/* --- RadioButton --- */

/**
 * @brief Callback function signature for radio button selection events.
 * @param userdata User data pointer passed when registering the callback.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
typedef cmn_error_e (*cmn_radiobutton_select_fn)(void *userdata);

/**
 * @brief Creates a new radio button widget.
 * @param out_radiobutton Pointer to store the created radio button.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
CMN_NO_DISCARD cmn_error_e
cmn_radiobutton_create(cmn_radiobutton_t **out_radiobutton);

/**
 * @brief Sets the label text of a radio button.
 * @param radiobutton The radio button to modify.
 * @param text The new UTF-8 text string.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
CMN_NO_DISCARD cmn_error_e
cmn_radiobutton_set_text(cmn_radiobutton_t *radiobutton, const char *text);

/**
 * @brief Gets the label text of a radio button.
 * @param radiobutton The radio button to query.
 * @param out_text Pointer to store the UTF-8 text string pointer.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
CMN_NO_DISCARD cmn_error_e cmn_radiobutton_get_text(
    const cmn_radiobutton_t *radiobutton, const char **out_text);

/**
 * @brief Sets whether a radio button is selected.
 * @param radiobutton The radio button to modify.
 * @param selected `CMN_TRUE` if selected, `CMN_FALSE` otherwise.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
CMN_NO_DISCARD cmn_error_e cmn_radiobutton_set_selected(
    cmn_radiobutton_t *radiobutton, cmn_bool_t selected);

/**
 * @brief Gets whether a radio button is selected.
 * @param radiobutton The radio button to query.
 * @param out_selected Pointer to store the selection state.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
CMN_NO_DISCARD cmn_error_e cmn_radiobutton_get_selected(
    const cmn_radiobutton_t *radiobutton, cmn_bool_t *out_selected);

/**
 * @brief Sets the selection callback for a radio button.
 * @param radiobutton The radio button to modify.
 * @param cb Callback function invoked when selected.
 * @param userdata User data passed to `cb`.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
CMN_NO_DISCARD cmn_error_e
cmn_radiobutton_set_on_select(cmn_radiobutton_t *radiobutton,
                              cmn_radiobutton_select_fn cb, void *userdata);

/**
 * @brief Programmatically selects a radio button and invokes its callback.
 * @param radiobutton The radio button to trigger.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
CMN_NO_DISCARD cmn_error_e
cmn_radiobutton_trigger_select(cmn_radiobutton_t *radiobutton);

/**
 * @brief Upcasts a `cmn_radiobutton_t` to a `cmn_widget_t`.
 * @param radiobutton The radio button instance.
 * @param out_widget Output pointer receiving the widget handle.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
CMN_NO_DISCARD cmn_error_e cmn_radiobutton_as_widget(
    cmn_radiobutton_t *radiobutton, cmn_widget_t **out_widget);

/**
 * @brief Destroys a radio button and frees its memory.
 * @param radiobutton Pointer to the radio button pointer to destroy.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
CMN_NO_DISCARD cmn_error_e
cmn_radiobutton_destroy(cmn_radiobutton_t **radiobutton);

/* --- ToggleButton --- */

/**
 * @brief Callback function signature for toggle button events.
 * @param userdata User data pointer passed when registering the callback.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
typedef cmn_error_e (*cmn_togglebutton_toggle_fn)(void *userdata);

/**
 * @brief Creates a new flat/toggle button widget.
 * @param out_togglebutton Pointer to store the created toggle button.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
CMN_NO_DISCARD cmn_error_e
cmn_togglebutton_create(cmn_togglebutton_t **out_togglebutton);

/**
 * @brief Sets the text of a toggle button.
 * @param togglebutton The toggle button to modify.
 * @param text The new UTF-8 text string.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
CMN_NO_DISCARD cmn_error_e
cmn_togglebutton_set_text(cmn_togglebutton_t *togglebutton, const char *text);

/**
 * @brief Gets the text of a toggle button.
 * @param togglebutton The toggle button to query.
 * @param out_text Pointer to store the UTF-8 text string pointer.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
CMN_NO_DISCARD cmn_error_e cmn_togglebutton_get_text(
    const cmn_togglebutton_t *togglebutton, const char **out_text);

/**
 * @brief Sets the toggled state of a toggle button.
 * @param togglebutton The toggle button to modify.
 * @param toggled `CMN_TRUE` if pressed/active, `CMN_FALSE` otherwise.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
CMN_NO_DISCARD cmn_error_e cmn_togglebutton_set_toggled(
    cmn_togglebutton_t *togglebutton, cmn_bool_t toggled);

/**
 * @brief Gets the toggled state of a toggle button.
 * @param togglebutton The toggle button to query.
 * @param out_toggled Pointer to store the toggled state.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
CMN_NO_DISCARD cmn_error_e cmn_togglebutton_get_toggled(
    const cmn_togglebutton_t *togglebutton, cmn_bool_t *out_toggled);

/**
 * @brief Sets the toggle callback for a toggle button.
 * @param togglebutton The toggle button to modify.
 * @param cb Callback function invoked when toggled.
 * @param userdata User data passed to `cb`.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
CMN_NO_DISCARD cmn_error_e
cmn_togglebutton_set_on_toggle(cmn_togglebutton_t *togglebutton,
                               cmn_togglebutton_toggle_fn cb, void *userdata);

/**
 * @brief Programmatically toggles a toggle button and invokes its callback.
 * @param togglebutton The toggle button to trigger.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
CMN_NO_DISCARD cmn_error_e
cmn_togglebutton_trigger_toggle(cmn_togglebutton_t *togglebutton);

/**
 * @brief Upcasts a `cmn_togglebutton_t` to a `cmn_widget_t`.
 * @param togglebutton The toggle button instance.
 * @param out_widget Output pointer receiving the widget handle.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
CMN_NO_DISCARD cmn_error_e cmn_togglebutton_as_widget(
    cmn_togglebutton_t *togglebutton, cmn_widget_t **out_widget);

/**
 * @brief Destroys a toggle button and frees its memory.
 * @param togglebutton Pointer to the toggle button pointer to destroy.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
CMN_NO_DISCARD cmn_error_e
cmn_togglebutton_destroy(cmn_togglebutton_t **togglebutton);

/* --- Slider --- */

/**
 * @brief Callback function signature for slider movement events.
 * @param userdata User data pointer passed when registering the callback.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
typedef cmn_error_e (*cmn_slider_moved_fn)(void *userdata);

/**
 * @brief Creates a horizontal slider widget.
 * @param out_slider Pointer to store the created slider.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
CMN_NO_DISCARD cmn_error_e cmn_slider_create(cmn_slider_t **out_slider);

/**
 * @brief Creates a vertical slider widget.
 * @param out_slider Pointer to store the created vertical slider.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
CMN_NO_DISCARD cmn_error_e
cmn_slider_create_vertical(cmn_slider_t **out_slider);

/**
 * @brief Queries whether a slider is oriented vertically.
 * @param slider The slider to query.
 * @param out_vertical Pointer receiving `CMN_TRUE` if vertical, `CMN_FALSE` if
 * horizontal.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
CMN_NO_DISCARD cmn_error_e cmn_slider_is_vertical(const cmn_slider_t *slider,
                                                  cmn_bool_t *out_vertical);

/**
 * @brief Sets the normalized value (`[0.0, 1.0]`) of a slider.
 * @param slider The slider to modify.
 * @param value Normalized position in `[0.0, 1.0]`.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
CMN_NO_DISCARD cmn_error_e cmn_slider_set_value(cmn_slider_t *slider,
                                                double value);

/**
 * @brief Gets the normalized value (`[0.0, 1.0]`) of a slider.
 * @param slider The slider to query.
 * @param out_value Pointer to store the current value.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
CMN_NO_DISCARD cmn_error_e cmn_slider_get_value(const cmn_slider_t *slider,
                                                double *out_value);

/**
 * @brief Sets the discrete tick step count of a slider.
 * @param slider The slider to modify.
 * @param steps Number of discrete steps (`0` for continuous).
 * @return CMN_SUCCESS on success, error code otherwise.
 */
CMN_NO_DISCARD cmn_error_e cmn_slider_set_steps(cmn_slider_t *slider,
                                                uint32_t steps);

/**
 * @brief Gets the discrete tick step count of a slider.
 * @param slider The slider to query.
 * @param out_steps Pointer to store the discrete step count.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
CMN_NO_DISCARD cmn_error_e cmn_slider_get_steps(const cmn_slider_t *slider,
                                                uint32_t *out_steps);

/**
 * @brief Sets the movement callback for a slider.
 * @param slider The slider to modify.
 * @param cb Callback function invoked when slider value changes.
 * @param userdata User data passed to `cb`.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
CMN_NO_DISCARD cmn_error_e cmn_slider_set_on_moved(cmn_slider_t *slider,
                                                   cmn_slider_moved_fn cb,
                                                   void *userdata);

/**
 * @brief Programmatically triggers the movement callback of a slider.
 * @param slider The slider to trigger.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
CMN_NO_DISCARD cmn_error_e cmn_slider_trigger_moved(cmn_slider_t *slider);

/**
 * @brief Upcasts a `cmn_slider_t` to a `cmn_widget_t`.
 * @param slider The slider instance.
 * @param out_widget Output pointer receiving the widget handle.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
CMN_NO_DISCARD cmn_error_e cmn_slider_as_widget(cmn_slider_t *slider,
                                                cmn_widget_t **out_widget);

/**
 * @brief Destroys a slider and frees its memory.
 * @param slider Pointer to the slider pointer to destroy.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
CMN_NO_DISCARD cmn_error_e cmn_slider_destroy(cmn_slider_t **slider);

/* --- Progress Bar --- */

/**
 * @brief Creates a new progress bar widget.
 * @param out_progress Pointer to store the created progress bar.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
CMN_NO_DISCARD cmn_error_e cmn_progress_create(cmn_progress_t **out_progress);

/**
 * @brief Sets the normalized value (`[0.0, 1.0]`) of a progress bar.
 * @param progress The progress bar to modify.
 * @param value Normalized completion ratio in `[0.0, 1.0]`.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
CMN_NO_DISCARD cmn_error_e cmn_progress_set_value(cmn_progress_t *progress,
                                                  double value);

/**
 * @brief Gets the normalized value (`[0.0, 1.0]`) of a progress bar.
 * @param progress The progress bar to query.
 * @param out_value Pointer to store the current value.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
CMN_NO_DISCARD cmn_error_e
cmn_progress_get_value(const cmn_progress_t *progress, double *out_value);

/**
 * @brief Configures whether a progress bar is in indeterminate animation mode.
 * @param progress The progress bar to modify.
 * @param indeterminate `CMN_TRUE` for indeterminate mode, `CMN_FALSE` for
 * determinate mode.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
CMN_NO_DISCARD cmn_error_e cmn_progress_set_indeterminate(
    cmn_progress_t *progress, cmn_bool_t indeterminate);

/**
 * @brief Queries whether a progress bar is in indeterminate mode.
 * @param progress The progress bar to query.
 * @param out_indeterminate Pointer receiving `CMN_TRUE` if indeterminate.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
CMN_NO_DISCARD cmn_error_e cmn_progress_get_indeterminate(
    const cmn_progress_t *progress, cmn_bool_t *out_indeterminate);

/**
 * @brief Upcasts a `cmn_progress_t` to a `cmn_widget_t`.
 * @param progress The progress bar instance.
 * @param out_widget Output pointer receiving the widget handle.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
CMN_NO_DISCARD cmn_error_e cmn_progress_as_widget(cmn_progress_t *progress,
                                                  cmn_widget_t **out_widget);

/**
 * @brief Destroys a progress bar and frees its memory.
 * @param progress Pointer to the progress bar pointer to destroy.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
CMN_NO_DISCARD cmn_error_e cmn_progress_destroy(cmn_progress_t **progress);

/* --- UpDown / Stepper --- */

/**
 * @brief Callback function signature for stepper increment/decrement events.
 * @param userdata User data pointer passed when registering the callback.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
typedef cmn_error_e (*cmn_updown_step_fn)(void *userdata);

/**
 * @brief Creates a new stepper / up-down widget.
 * @param out_updown Pointer to store the created up-down widget.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
CMN_NO_DISCARD cmn_error_e cmn_updown_create(cmn_updown_t **out_updown);

/**
 * @brief Sets the current numeric value of an up-down stepper.
 * @param updown The up-down widget to modify.
 * @param value The numeric value to set.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
CMN_NO_DISCARD cmn_error_e cmn_updown_set_value(cmn_updown_t *updown,
                                                double value);

/**
 * @brief Gets the current numeric value of an up-down stepper.
 * @param updown The up-down widget to query.
 * @param out_value Pointer to store the current numeric value.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
CMN_NO_DISCARD cmn_error_e cmn_updown_get_value(const cmn_updown_t *updown,
                                                double *out_value);

/**
 * @brief Sets the step delta of an up-down stepper.
 * @param updown The up-down widget to modify.
 * @param step Positive step increment (`> 0.0`).
 * @return CMN_SUCCESS on success, error code otherwise.
 */
CMN_NO_DISCARD cmn_error_e cmn_updown_set_step(cmn_updown_t *updown,
                                               double step);

/**
 * @brief Gets the step delta of an up-down stepper.
 * @param updown The up-down widget to query.
 * @param out_step Pointer to store the step increment.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
CMN_NO_DISCARD cmn_error_e cmn_updown_get_step(const cmn_updown_t *updown,
                                               double *out_step);

/**
 * @brief Sets the step callback for an up-down stepper.
 * @param updown The up-down widget to modify.
 * @param cb Callback function invoked when stepped up or down.
 * @param userdata User data passed to `cb`.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
CMN_NO_DISCARD cmn_error_e cmn_updown_set_on_step(cmn_updown_t *updown,
                                                  cmn_updown_step_fn cb,
                                                  void *userdata);

/**
 * @brief Programmatically steps an up-down widget (`direction > 0` for up,
 * `< 0` for down) and invokes its callback.
 * @param updown The up-down widget to step.
 * @param direction `+1` to increment, `-1` to decrement.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
CMN_NO_DISCARD cmn_error_e cmn_updown_trigger_step(cmn_updown_t *updown,
                                                   int direction);

/**
 * @brief Upcasts a `cmn_updown_t` to a `cmn_widget_t`.
 * @param updown The up-down instance.
 * @param out_widget Output pointer receiving the widget handle.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
CMN_NO_DISCARD cmn_error_e cmn_updown_as_widget(cmn_updown_t *updown,
                                                cmn_widget_t **out_widget);

/**
 * @brief Destroys an up-down widget and frees its memory.
 * @param updown Pointer to the up-down pointer to destroy.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
CMN_NO_DISCARD cmn_error_e cmn_updown_destroy(cmn_updown_t **updown);

/* --- PopUp --- */

/**
 * @brief Callback function signature for pop-up selection events.
 * @param userdata User data pointer passed when registering the callback.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
typedef cmn_error_e (*cmn_popup_select_fn)(void *userdata);

/**
 * @brief Creates a new drop-down pop-up selector widget.
 * @param out_popup Pointer to store the created pop-up widget.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
CMN_NO_DISCARD cmn_error_e cmn_popup_create(cmn_popup_t **out_popup);

/**
 * @brief Appends an option item to a pop-up selector.
 * @param popup The pop-up widget to modify.
 * @param text The item text string.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
CMN_NO_DISCARD cmn_error_e cmn_popup_add_item(cmn_popup_t *popup,
                                              const char *text);

/**
 * @brief Replaces the text of an existing item in a pop-up selector.
 * @param popup The pop-up widget to modify.
 * @param index Zero-based item index.
 * @param text Replacement UTF-8 text string.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
CMN_NO_DISCARD cmn_error_e cmn_popup_set_item(cmn_popup_t *popup,
                                              uint32_t index, const char *text);

/**
 * @brief Removes all items from a pop-up selector.
 * @param popup The pop-up widget to clear.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
CMN_NO_DISCARD cmn_error_e cmn_popup_clear(cmn_popup_t *popup);

/**
 * @brief Gets the number of items in a pop-up selector.
 * @param popup The pop-up widget to query.
 * @param out_count Pointer to store the item count.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
CMN_NO_DISCARD cmn_error_e cmn_popup_get_count(const cmn_popup_t *popup,
                                               uint32_t *out_count);

/**
 * @brief Sets the selected item index of a pop-up selector.
 * @param popup The pop-up widget to modify.
 * @param index Zero-based index of the item to select.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
CMN_NO_DISCARD cmn_error_e cmn_popup_set_selected(cmn_popup_t *popup,
                                                  uint32_t index);

/**
 * @brief Gets the selected item index of a pop-up selector.
 * @param popup The pop-up widget to query.
 * @param out_index Pointer to store the selected item index.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
CMN_NO_DISCARD cmn_error_e cmn_popup_get_selected(const cmn_popup_t *popup,
                                                  uint32_t *out_index);

/**
 * @brief Gets the text of an item in a pop-up selector.
 * @param popup The pop-up widget to query.
 * @param index Zero-based item index.
 * @param out_text Pointer to store the item text string pointer.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
CMN_NO_DISCARD cmn_error_e cmn_popup_get_item_text(const cmn_popup_t *popup,
                                                   uint32_t index,
                                                   const char **out_text);

/**
 * @brief Sets the selection callback for a pop-up selector.
 * @param popup The pop-up widget to modify.
 * @param cb Callback function invoked on item selection.
 * @param userdata User data passed to `cb`.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
CMN_NO_DISCARD cmn_error_e cmn_popup_set_on_select(cmn_popup_t *popup,
                                                   cmn_popup_select_fn cb,
                                                   void *userdata);

/**
 * @brief Programmatically triggers the selection callback of a pop-up selector.
 * @param popup The pop-up widget to trigger.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
CMN_NO_DISCARD cmn_error_e cmn_popup_trigger_select(cmn_popup_t *popup);

/**
 * @brief Upcasts a `cmn_popup_t` to a `cmn_widget_t`.
 * @param popup The pop-up instance.
 * @param out_widget Output pointer receiving the widget handle.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
CMN_NO_DISCARD cmn_error_e cmn_popup_as_widget(cmn_popup_t *popup,
                                               cmn_widget_t **out_widget);

/**
 * @brief Destroys a pop-up selector and frees its memory.
 * @param popup Pointer to the pop-up pointer to destroy.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
CMN_NO_DISCARD cmn_error_e cmn_popup_destroy(cmn_popup_t **popup);

/* --- Combo --- */

/**
 * @brief Callback function signature for editable combo box change events.
 * @param userdata User data pointer passed when registering the callback.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
typedef cmn_error_e (*cmn_combo_change_fn)(void *userdata);

/**
 * @brief Creates a new editable combo box widget.
 * @param out_combo Pointer to store the created combo box.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
CMN_NO_DISCARD cmn_error_e cmn_combo_create(cmn_combo_t **out_combo);

/**
 * @brief Sets the editable text of a combo box.
 * @param combo The combo box to modify.
 * @param text The new UTF-8 text string.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
CMN_NO_DISCARD cmn_error_e cmn_combo_set_text(cmn_combo_t *combo,
                                              const char *text);

/**
 * @brief Gets the current editable text of a combo box.
 * @param combo The combo box to query.
 * @param out_text Pointer to store the current UTF-8 text string pointer.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
CMN_NO_DISCARD cmn_error_e cmn_combo_get_text(const cmn_combo_t *combo,
                                              const char **out_text);

/**
 * @brief Appends a suggestion item to a combo box.
 * @param combo The combo box to modify.
 * @param text The item text string.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
CMN_NO_DISCARD cmn_error_e cmn_combo_add_item(cmn_combo_t *combo,
                                              const char *text);

/**
 * @brief Removes all suggestion items from a combo box.
 * @param combo The combo box to clear.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
CMN_NO_DISCARD cmn_error_e cmn_combo_clear(cmn_combo_t *combo);

/**
 * @brief Gets the number of suggestion items in a combo box.
 * @param combo The combo box to query.
 * @param out_count Pointer to store the item count.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
CMN_NO_DISCARD cmn_error_e cmn_combo_get_count(const cmn_combo_t *combo,
                                               uint32_t *out_count);

/**
 * @brief Selects a suggestion item by index and updates the combo box text.
 * @param combo The combo box to modify.
 * @param index Zero-based item index.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
CMN_NO_DISCARD cmn_error_e cmn_combo_set_selected(cmn_combo_t *combo,
                                                  uint32_t index);

/**
 * @brief Gets the currently selected item index of a combo box.
 * @param combo The combo box to query.
 * @param out_index Pointer to store the selected item index.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
CMN_NO_DISCARD cmn_error_e cmn_combo_get_selected(const cmn_combo_t *combo,
                                                  uint32_t *out_index);

/**
 * @brief Sets the change callback for a combo box.
 * @param combo The combo box to modify.
 * @param cb Callback function invoked when text or selection changes.
 * @param userdata User data passed to `cb`.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
CMN_NO_DISCARD cmn_error_e cmn_combo_set_on_change(cmn_combo_t *combo,
                                                   cmn_combo_change_fn cb,
                                                   void *userdata);

/**
 * @brief Programmatically triggers the change callback of a combo box.
 * @param combo The combo box to trigger.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
CMN_NO_DISCARD cmn_error_e cmn_combo_trigger_change(cmn_combo_t *combo);

/**
 * @brief Upcasts a `cmn_combo_t` to a `cmn_widget_t`.
 * @param combo The combo box instance.
 * @param out_widget Output pointer receiving the widget handle.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
CMN_NO_DISCARD cmn_error_e cmn_combo_as_widget(cmn_combo_t *combo,
                                               cmn_widget_t **out_widget);

/**
 * @brief Destroys a combo box and frees its memory.
 * @param combo Pointer to the combo box pointer to destroy.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
CMN_NO_DISCARD cmn_error_e cmn_combo_destroy(cmn_combo_t **combo);

/* --- ListBox --- */

/**
 * @brief Callback function signature for list box selection events.
 * @param userdata User data pointer passed when registering the callback.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
typedef cmn_error_e (*cmn_listbox_select_fn)(void *userdata);

/**
 * @brief Creates a new scrollable list box widget.
 * @param out_listbox Pointer to store the created list box.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
CMN_NO_DISCARD cmn_error_e cmn_listbox_create(cmn_listbox_t **out_listbox);

/**
 * @brief Appends an item to a list box.
 * @param listbox The list box to modify.
 * @param text The item text string.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
CMN_NO_DISCARD cmn_error_e cmn_listbox_add_item(cmn_listbox_t *listbox,
                                                const char *text);

/**
 * @brief Removes an item at `index` from a list box.
 * @param listbox The list box to modify.
 * @param index Zero-based index of the item to remove.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
CMN_NO_DISCARD cmn_error_e cmn_listbox_remove_item(cmn_listbox_t *listbox,
                                                   uint32_t index);

/**
 * @brief Clears all items from a list box.
 * @param listbox The list box to clear.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
CMN_NO_DISCARD cmn_error_e cmn_listbox_clear(cmn_listbox_t *listbox);

/**
 * @brief Gets the number of items in a list box.
 * @param listbox The list box to query.
 * @param out_count Pointer to store the item count.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
CMN_NO_DISCARD cmn_error_e cmn_listbox_get_count(const cmn_listbox_t *listbox,
                                                 uint32_t *out_count);

/**
 * @brief Gets the text of an item in a list box.
 * @param listbox The list box to query.
 * @param index Zero-based item index.
 * @param out_text Pointer to store the item text string pointer.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
CMN_NO_DISCARD cmn_error_e cmn_listbox_get_item_text(
    const cmn_listbox_t *listbox, uint32_t index, const char **out_text);

/**
 * @brief Selects an item in a list box.
 * @param listbox The list box to modify.
 * @param index Zero-based item index.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
CMN_NO_DISCARD cmn_error_e cmn_listbox_set_selected(cmn_listbox_t *listbox,
                                                    uint32_t index);

/**
 * @brief Gets the selected item index of a list box.
 * @param listbox The list box to query.
 * @param out_index Pointer to store the selected item index.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
CMN_NO_DISCARD cmn_error_e
cmn_listbox_get_selected(const cmn_listbox_t *listbox, uint32_t *out_index);

/**
 * @brief Configures whether a list box displays per-row checkboxes.
 * @param listbox The list box to modify.
 * @param checkable `CMN_TRUE` to show checkboxes, `CMN_FALSE` otherwise.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
CMN_NO_DISCARD cmn_error_e cmn_listbox_set_checkable(cmn_listbox_t *listbox,
                                                     cmn_bool_t checkable);

/**
 * @brief Queries whether a list box displays per-row checkboxes.
 * @param listbox The list box to query.
 * @param out_checkable Pointer receiving `CMN_TRUE` if checkable.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
CMN_NO_DISCARD cmn_error_e cmn_listbox_get_checkable(
    const cmn_listbox_t *listbox, cmn_bool_t *out_checkable);

/**
 * @brief Sets the checked state of a specific item in a list box.
 * @param listbox The list box to modify.
 * @param index Zero-based item index.
 * @param checked `CMN_TRUE` if checked, `CMN_FALSE` otherwise.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
CMN_NO_DISCARD cmn_error_e cmn_listbox_set_checked(cmn_listbox_t *listbox,
                                                   uint32_t index,
                                                   cmn_bool_t checked);

/**
 * @brief Gets the checked state of a specific item in a list box.
 * @param listbox The list box to query.
 * @param index Zero-based item index.
 * @param out_checked Pointer receiving the item's checked state.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
CMN_NO_DISCARD cmn_error_e cmn_listbox_get_checked(const cmn_listbox_t *listbox,
                                                   uint32_t index,
                                                   cmn_bool_t *out_checked);

/**
 * @brief Sets the selection callback for a list box.
 * @param listbox The list box to modify.
 * @param cb Callback function invoked when selection changes.
 * @param userdata User data passed to `cb`.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
CMN_NO_DISCARD cmn_error_e cmn_listbox_set_on_select(cmn_listbox_t *listbox,
                                                     cmn_listbox_select_fn cb,
                                                     void *userdata);

/**
 * @brief Programmatically triggers the selection callback of a list box.
 * @param listbox The list box to trigger.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
CMN_NO_DISCARD cmn_error_e cmn_listbox_trigger_select(cmn_listbox_t *listbox);

/**
 * @brief Upcasts a `cmn_listbox_t` to a `cmn_widget_t`.
 * @param listbox The list box instance.
 * @param out_widget Output pointer receiving the widget handle.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
CMN_NO_DISCARD cmn_error_e cmn_listbox_as_widget(cmn_listbox_t *listbox,
                                                 cmn_widget_t **out_widget);

/**
 * @brief Destroys a list box and frees its memory.
 * @param listbox Pointer to the list box pointer to destroy.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
CMN_NO_DISCARD cmn_error_e cmn_listbox_destroy(cmn_listbox_t **listbox);

/** @} */

#ifdef __cplusplus
}
#endif /* __cplusplus */

#endif /* CMN_WIDGET_SELECTION_H */
