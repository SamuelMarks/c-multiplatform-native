#ifndef CMN_FORM_H
#define CMN_FORM_H

/* clang-format off */
#include <stddef.h>
#include "cmn/error.h"
#include "cmn/types.h"
#include "cmn/widget.h"
#include "c_orm_meta.h"
#include "cfc/cva.h"
#include "cfc/form_array.h"
#include "cfc/form_control.h"
#include "cfc/form_group.h"
#include "cfc/form_validators.h"
#include "cfc/form_wizard.h"
/* clang-format on */

#ifdef __cplusplus
extern "C" {
#endif /* __cplusplus */

/**
 * @file form.h
 * @brief Reactive form management, native widget Control Value Accessors
 * (`cfc_cva_t`), validation, keystroke debounce, `c-orm` metadata validation,
 * and multi-step wizard workflows backed by `c-frontend-core`.
 */

/**
 * @defgroup cmn_form Forms, CVA, and Validation
 * @brief Reactive Forms, Native Widget CVA Adapters, and Wizard module.
 * @{
 */

/** @brief Opaque handle representing a bound reactive form field. */
typedef struct cmn_form_field_s cmn_form_field_t;

/**
 * @brief Callback function type for validating a form input's text.
 * @param text The current text value of the input.
 * @param userdata User data passed during validator registration.
 * @param out_is_valid Pointer to store whether the input is valid (1) or not
 * (0).
 * @param out_err_msg Pointer to store an error message if invalid (can be
 * NULL).
 * @return CMN_SUCCESS on success, error code otherwise.
 */
typedef cmn_error_e (*cmn_validator_fn)(const char *text, void *userdata,
                                        int *out_is_valid, char **out_err_msg);

/* --- Native Widget Control Value Accessors (`cfc_cva_t`) --- */

/**
 * @brief Populates a `cfc_cva_t` Control Value Accessor bound to a native
 * `cmn_textbox_t` (`CFC_SIGNAL_TYPE_STRING`).
 * @param textbox Non-NULL valid `cmn_textbox_t` widget handle.
 * @param out_cva Non-NULL output receiving the initialized `cfc_cva_t`.
 * @return CMN_SUCCESS on success, CMN_ERR_INVAL otherwise.
 */
CMN_NO_DISCARD cmn_error_e cmn_textbox_get_cva(cmn_textbox_t *textbox,
                                               cfc_cva_t *out_cva);

/**
 * @brief Populates a `cfc_cva_t` Control Value Accessor bound to a native
 * `cmn_checkbox_t` (`CFC_SIGNAL_TYPE_BOOL`).
 * @param checkbox Non-NULL valid `cmn_checkbox_t` widget handle.
 * @param out_cva Non-NULL output receiving the initialized `cfc_cva_t`.
 * @return CMN_SUCCESS on success, CMN_ERR_INVAL otherwise.
 */
CMN_NO_DISCARD cmn_error_e cmn_checkbox_get_cva(cmn_checkbox_t *checkbox,
                                                cfc_cva_t *out_cva);

/**
 * @brief Populates a `cfc_cva_t` Control Value Accessor bound to a native
 * `cmn_slider_t` (`CFC_SIGNAL_TYPE_FLOAT64`).
 * @param slider Non-NULL valid `cmn_slider_t` widget handle.
 * @param out_cva Non-NULL output receiving the initialized `cfc_cva_t`.
 * @return CMN_SUCCESS on success, CMN_ERR_INVAL otherwise.
 */
CMN_NO_DISCARD cmn_error_e cmn_slider_get_cva(cmn_slider_t *slider,
                                              cfc_cva_t *out_cva);

/**
 * @brief Notifies any bound `cfc_cva_t` listener that `textbox`'s text was
 * edited by the user, propagating the new string into its `cfc_form_control_t`.
 * @param textbox Non-NULL `cmn_textbox_t` widget handle.
 * @return CMN_SUCCESS on success, or percolated widget/CVA error.
 */
CMN_NO_DISCARD cmn_error_e cmn_textbox_notify_change(cmn_textbox_t *textbox);

/**
 * @brief Notifies any bound `cfc_cva_t` listener that `widget` lost focus
 * (blur), marking its `cfc_form_control_t` as touched.
 * @param widget Non-NULL widget handle (`textbox`, `checkbox`, `slider`, etc.).
 * @return CMN_SUCCESS on success, or percolated widget/CVA error.
 */
CMN_NO_DISCARD cmn_error_e cmn_widget_notify_touched(void *widget);

/* --- Reactive Forms (`cmn_form_t` & `cmn_form_field_t`) --- */

/**
 * @brief Creates a new reactive form instance backed by `cfc_form_group_t`.
 * @param out_form Pointer to store the created form.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
CMN_NO_DISCARD cmn_error_e cmn_form_create(cmn_form_t **out_form);

/**
 * @brief Adds a text box input and its validator to a form.
 * @param form The form to modify.
 * @param textbox The text box widget to add.
 * @param validator The validation callback (can be NULL).
 * @param userdata User data passed to the validator.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
CMN_NO_DISCARD cmn_error_e cmn_form_add_input(cmn_form_t *form,
                                              cmn_textbox_t *textbox,
                                              cmn_validator_fn validator,
                                              void *userdata);

/**
 * @brief Adds a named text box input (matching e.g. a `c-orm` column name) to
 * `form` and optionally returns its `cmn_form_field_t *` handle.
 * @param form The form to modify.
 * @param name Non-NULL, non-empty unique field name within `form`.
 * @param textbox The text box widget to bind via `cfc_cva_t`.
 * @param validator Optional validation callback (may be NULL).
 * @param userdata User data passed to `validator`.
 * @param out_field Optional output receiving borrowed `cmn_form_field_t *`
 * (may be NULL).
 * @return CMN_SUCCESS on success, error code otherwise.
 */
CMN_NO_DISCARD cmn_error_e cmn_form_add_named_input(
    cmn_form_t *form, const char *name, cmn_textbox_t *textbox,
    cmn_validator_fn validator, void *userdata, cmn_form_field_t **out_field);

/**
 * @brief Adds a named `cmn_checkbox_t` field bound via `cfc_cva_t` to `form`.
 * @param form The form to modify.
 * @param name Non-NULL, non-empty unique field name within `form`.
 * @param checkbox Non-NULL checkbox widget handle.
 * @param required `CMN_TRUE` to attach `cfc_validator_required` (must be
 * checked).
 * @param out_field Optional output receiving borrowed `cmn_form_field_t *`.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
CMN_NO_DISCARD cmn_error_e cmn_form_add_checkbox(cmn_form_t *form,
                                                 const char *name,
                                                 cmn_checkbox_t *checkbox,
                                                 cmn_bool_t required,
                                                 cmn_form_field_t **out_field);

/**
 * @brief Adds a named `cmn_slider_t` field bound via `cfc_cva_t` with inclusive
 * `[min_val, max_val]` validation (`cfc_validator_range_float64`).
 * @param form The form to modify.
 * @param name Non-NULL, non-empty unique field name within `form`.
 * @param slider Non-NULL slider widget handle.
 * @param min_val Minimum allowed inclusive slider value.
 * @param max_val Maximum allowed inclusive slider value.
 * @param out_field Optional output receiving borrowed `cmn_form_field_t *`.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
CMN_NO_DISCARD cmn_error_e cmn_form_add_slider(cmn_form_t *form,
                                               const char *name,
                                               cmn_slider_t *slider,
                                               double min_val, double max_val,
                                               cmn_form_field_t **out_field);

/**
 * @brief Creates and attaches a named dynamic `cfc_form_array_t` child node to
 * `form`'s underlying `cfc_form_group_t`.
 * @param form The form to modify.
 * @param name Non-NULL, non-empty unique array key name.
 * @param out_array Non-NULL output receiving borrowed `cfc_form_array_t *`
 * owned by `form`.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
CMN_NO_DISCARD cmn_error_e cmn_form_add_array(cmn_form_t *form,
                                              const char *name,
                                              cfc_form_array_t **out_array);

/**
 * @brief Retrieves the underlying `cfc_form_control_t *` of a form field.
 * @param field Non-NULL form field handle.
 * @param out_ctrl Non-NULL output receiving borrowed `cfc_form_control_t *`.
 * @return CMN_SUCCESS on success, CMN_ERR_INVAL if arguments are NULL.
 */
CMN_NO_DISCARD cmn_error_e cmn_form_field_get_control(
    const cmn_form_field_t *field, cfc_form_control_t **out_ctrl);

/**
 * @brief Retrieves the underlying `cfc_form_group_t *` of `form`.
 * @param form Non-NULL form handle.
 * @param out_group Non-NULL output receiving borrowed `cfc_form_group_t *`.
 * @return CMN_SUCCESS on success, CMN_ERR_INVAL if arguments are NULL.
 */
CMN_NO_DISCARD cmn_error_e cmn_form_get_cfc_group(const cmn_form_t *form,
                                                  cfc_form_group_t **out_group);

/**
 * @brief Sets the debounce delay for validating a specific input in a form.
 * @param form The form containing the input.
 * @param textbox The text box input to configure.
 * @param delay_ms The debounce delay in milliseconds.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
CMN_NO_DISCARD cmn_error_e cmn_form_set_debounce(cmn_form_t *form,
                                                 cmn_textbox_t *textbox,
                                                 int delay_ms);

/**
 * @brief Gets the configured debounce delay for a specific input in a form.
 * @param form The form containing the input.
 * @param textbox The text box input to query.
 * @param out_delay_ms Pointer to store the debounce delay in milliseconds.
 * @return CMN_SUCCESS on success, CMN_ERR_NOT_FOUND if absent, error code
 * otherwise.
 */
CMN_NO_DISCARD cmn_error_e cmn_form_get_input_debounce(cmn_form_t *form,
                                                       cmn_textbox_t *textbox,
                                                       int *out_delay_ms);

/**
 * @brief Advances pending debounce timers across all fields in `form` by
 * `elapsed_ms` via `cfc_form_control_tick`.
 * @param form Non-NULL form handle.
 * @param elapsed_ms Elapsed milliseconds since previous tick.
 * @return CMN_SUCCESS on success, or percolated validation error.
 */
CMN_NO_DISCARD cmn_error_e cmn_form_tick(cmn_form_t *form, uint32_t elapsed_ms);

/**
 * @brief Gets the last validation error message for a specific input in a form.
 * @param form The form containing the input.
 * @param textbox The text box input to query.
 * @param out_err_msg Pointer to store the last validation error message (NULL
 * if valid).
 * @return CMN_SUCCESS on success, CMN_ERR_NOT_FOUND if absent, error code
 * otherwise.
 */
CMN_NO_DISCARD cmn_error_e cmn_form_get_input_error(cmn_form_t *form,
                                                    cmn_textbox_t *textbox,
                                                    const char **out_err_msg);

/**
 * @brief Validates all inputs and controls in the form.
 * @param form The form to validate.
 * @param out_is_valid Pointer to store the overall validity (1 if all valid, 0
 * otherwise).
 * @return CMN_SUCCESS on success, error code otherwise.
 */
CMN_NO_DISCARD cmn_error_e cmn_form_validate(cmn_form_t *form,
                                             int *out_is_valid);

/**
 * @brief Validates `form` against a `c-orm` entity table metadata descriptor
 * (`cfc_form_group_validate_orm_meta` / `c_orm_validate`).
 * @param form Non-NULL form handle.
 * @param meta Non-NULL `c-orm` table metadata descriptor.
 * @param out_is_valid Non-NULL output receiving `1` if valid, `0` otherwise.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
CMN_NO_DISCARD cmn_error_e cmn_form_validate_orm_meta(
    cmn_form_t *form, const c_orm_table_meta_t *meta, int *out_is_valid);

/**
 * @brief Destroys a form and frees its memory.
 * @param form Pointer to the form pointer to be destroyed.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
CMN_NO_DISCARD cmn_error_e cmn_form_destroy(cmn_form_t **form);

/* --- Multi-step Forms (Wizards) --- */

/**
 * @brief Creates a new multi-step form wizard backed by `cfc_wizard_t`.
 * @param out_wizard Pointer to store the created wizard.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
CMN_NO_DISCARD cmn_error_e cmn_wizard_create(cmn_wizard_t **out_wizard);

/**
 * @brief Adds a form as a page in the wizard.
 * @param wizard The wizard to modify.
 * @param page_form The form representing the page.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
CMN_NO_DISCARD cmn_error_e cmn_wizard_add_page(cmn_wizard_t *wizard,
                                               cmn_form_t *page_form);

/**
 * @brief Gets the active form page of the wizard.
 * @param wizard The wizard to query.
 * @param out_form Pointer to store the current page form.
 * @return CMN_SUCCESS on success, CMN_ERR_NOT_FOUND if wizard has no pages,
 * error code otherwise.
 */
CMN_NO_DISCARD cmn_error_e cmn_wizard_get_current_page(cmn_wizard_t *wizard,
                                                       cmn_form_t **out_form);

/**
 * @brief Advances the wizard to the next page if the current page is valid.
 * @param wizard The wizard to advance.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
CMN_NO_DISCARD cmn_error_e cmn_wizard_next(cmn_wizard_t *wizard);

/**
 * @brief Moves the wizard back to the previous page.
 * @param wizard The wizard to move back.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
CMN_NO_DISCARD cmn_error_e cmn_wizard_prev(cmn_wizard_t *wizard);

/**
 * @brief Retrieves the underlying `cfc_wizard_t *` handle.
 * @param wizard Non-NULL wizard handle.
 * @param out_cfc_wizard Non-NULL output receiving borrowed `cfc_wizard_t *`.
 * @return CMN_SUCCESS on success, CMN_ERR_INVAL if arguments are NULL.
 */
CMN_NO_DISCARD cmn_error_e cmn_wizard_get_cfc(const cmn_wizard_t *wizard,
                                              cfc_wizard_t **out_cfc_wizard);

/**
 * @brief Destroys a wizard and frees its memory.
 * @param wizard Pointer to the wizard pointer to be destroyed.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
CMN_NO_DISCARD cmn_error_e cmn_wizard_destroy(cmn_wizard_t **wizard);

/** @} */

#ifdef __cplusplus
}
#endif /* __cplusplus */

#endif /* CMN_FORM_H */
