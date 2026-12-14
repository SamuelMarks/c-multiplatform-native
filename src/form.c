/* clang-format off */
#include <stddef.h>
#include <string.h>
#include "cmn_internal.h"
#include "cmn/form.h"
#include "cmn/memory.h"
/* clang-format on */

/**
 * @file form.c
 * @brief Implementation of native widget Control Value Accessors (`cfc_cva_t`),
 * reactive forms (`cfc_form_control_t`, `cfc_form_group_t`,
 * `cfc_form_array_t`), keystroke debounce, `c-orm` metadata validation, and
 * multi-step wizards
 * (`cfc_wizard_t`).
 */

/** @brief Maximum number of inputs allowed in a single `cmn_form_t`. */
#define MAX_FORM_INPUTS 32

/** @brief Maximum number of pages allowed in a `cmn_wizard_t`. */
#define MAX_WIZARD_PAGES 16

/** @brief Maximum number of concurrent CVA widget listener bindings. */
#define CMN_CVA_MAX_SLOTS 64

/**
 * @brief Side-table entry storing CVA view-to-model callbacks by widget
 * pointer without dereferencing destroyed widget memory on unbind.
 */
typedef struct cmn_cva_slot_s {
  void *widget;                /**< Bound widget pointer key (NULL if free). */
  cfc_cva_change_cb on_change; /**< Registered view->model change callback. */
  void *change_ud;             /**< Context pointer for `on_change`. */
  cfc_cva_touch_cb on_touched; /**< Registered view->model blur callback. */
  void *touch_ud;              /**< Context pointer for `on_touched`. */
} cmn_cva_slot_t;

/** @brief Active CVA widget listener side-table. */
static cmn_cva_slot_t g_cva_slots[CMN_CVA_MAX_SLOTS];

/**
 * @brief Concrete reactive form field record inside `cmn_form_t`.
 */
struct cmn_form_field_s {
  void *widget;                 /**< Bound native widget pointer. */
  cmn_widget_kind_e kind;       /**< Bound widget kind discriminant. */
  cfc_form_control_t *cfc_ctrl; /**< Underlying `c-frontend-core` control. */
  cmn_validator_fn validator;   /**< Optional legacy textbox validator. */
  void *userdata;               /**< User context for `validator`. */
  cfc_validator_range_float64_args_t
      slider_range;     /**< Range validator bounds for slider fields. */
  int validators_armed; /**< Non-zero after initial control setup completes. */
};

/**
 * @brief Concrete representation of `cmn_form_t`.
 */
struct cmn_form_s {
  cfc_form_group_t *cfc_group; /**< Owning reactive FormGroup. */
  struct cmn_form_field_s
      fields[MAX_FORM_INPUTS]; /**< Registered widget fields. */
  size_t field_count;          /**< Number of registered widget fields. */
};

/**
 * @brief Per-step binding pairing a `cmn_form_t *` with a `cfc_wizard_t` step.
 */
typedef struct cmn_wizard_page_entry_s {
  cmn_form_t *page_form; /**< Borrowed `cmn_form_t` validated on advance. */
  int armed;             /**< Non-zero after step registration finishes. */
} cmn_wizard_page_entry_t;

/**
 * @brief Concrete representation of `cmn_wizard_t`.
 */
struct cmn_wizard_s {
  cfc_wizard_t *cfc_wizard; /**< Owning `c-frontend-core` wizard engine. */
  cmn_wizard_page_entry_t
      pages[MAX_WIZARD_PAGES]; /**< Registered page records. */
  size_t page_count;           /**< Number of registered wizard pages. */
};

/* ========================================================================== */
/* Native Widget Control Value Accessors (`cfc_cva_t`)                        */
/* ========================================================================== */

/**
 * @brief Finds an existing CVA slot for `widget` or claims an unused slot.
 * @param widget Non-NULL validated widget pointer.
 * @param out_slot Non-NULL output receiving the matched or claimed slot.
 * @return `CFC_OK` on success, or `CFC_ERR_NOMEM` if all slots are occupied.
 */
static CFC_NO_DISCARD cfc_error_e
cmn_cva_find_or_alloc_slot(void *widget, cmn_cva_slot_t **out_slot) {
  size_t i;
  cmn_cva_slot_t *free_slot = NULL;

  for (i = 0u; i < CMN_CVA_MAX_SLOTS; ++i) {
    if (g_cva_slots[i].widget == widget) {
      *out_slot = &g_cva_slots[i];
      return CFC_OK;
    }
    if (free_slot == NULL && g_cva_slots[i].widget == NULL) {
      free_slot = &g_cva_slots[i];
    }
  }
  if (free_slot == NULL) {
    return CFC_ERR_NOMEM;
  }
  free_slot->widget = widget;
  *out_slot = free_slot;
  return CFC_OK;
}

/**
 * @brief Releases `slot` back to the pool once both callbacks are cleared.
 * @param slot Non-NULL CVA slot entry.
 * @return `CFC_OK` always.
 */
static CFC_NO_DISCARD cfc_error_e
cmn_cva_prune_slot_if_empty(cmn_cva_slot_t *slot) {
  if (slot->on_change == NULL && slot->on_touched == NULL) {
    slot->widget = NULL;
  }
  return CFC_OK;
}

/**
 * @brief CVA `register_on_change_fn` implementation for native `cmn` widgets.
 * @param widget Target widget instance pointer.
 * @param cb Change callback (NULL unregisters without dereferencing `widget`).
 * @param userdata Context pointer passed to `cb`.
 * @return `CFC_OK` on success, or mapped widget/capacity error.
 */
static CFC_NO_DISCARD cfc_error_e
cmn_cva_register_on_change(void *widget, cfc_cva_change_cb cb, void *userdata) {
  size_t i;
  cmn_widget_kind_e kind = CMN_WIDGET_KIND_NONE;
  cmn_cva_slot_t *slot = NULL;
  cmn_error_e rc;
  cfc_error_e cfc_rc;

  if (cb == NULL) {
    for (i = 0u; i < CMN_CVA_MAX_SLOTS; ++i) {
      if (g_cva_slots[i].widget == widget) {
        g_cva_slots[i].on_change = NULL;
        g_cva_slots[i].change_ud = NULL;
        return cmn_cva_prune_slot_if_empty(&g_cva_slots[i]);
      }
    }
    return CFC_OK;
  }

  rc = cmn_widget_get_kind(widget, &kind);
  if (rc != CMN_SUCCESS) {
    return cmn_error_map_to_cfc(rc);
  }
  cfc_rc = cmn_cva_find_or_alloc_slot(widget, &slot);
  if (cfc_rc != CFC_OK) {
    return cfc_rc;
  }
  slot->on_change = cb;
  slot->change_ud = userdata;
  return CFC_OK;
}

/**
 * @brief CVA `register_on_touched_fn` implementation for native `cmn` widgets.
 * @param widget Target widget instance pointer.
 * @param cb Touch callback (NULL unregisters without dereferencing `widget`).
 * @param userdata Context pointer passed to `cb`.
 * @return `CFC_OK` on success, or mapped widget/capacity error.
 */
static CFC_NO_DISCARD cfc_error_e
cmn_cva_register_on_touched(void *widget, cfc_cva_touch_cb cb, void *userdata) {
  size_t i;
  cmn_widget_kind_e kind = CMN_WIDGET_KIND_NONE;
  cmn_cva_slot_t *slot = NULL;
  cmn_error_e rc;
  cfc_error_e cfc_rc;

  if (cb == NULL) {
    for (i = 0u; i < CMN_CVA_MAX_SLOTS; ++i) {
      if (g_cva_slots[i].widget == widget) {
        g_cva_slots[i].on_touched = NULL;
        g_cva_slots[i].touch_ud = NULL;
        return cmn_cva_prune_slot_if_empty(&g_cva_slots[i]);
      }
    }
    return CFC_OK;
  }

  rc = cmn_widget_get_kind(widget, &kind);
  if (rc != CMN_SUCCESS) {
    return cmn_error_map_to_cfc(rc);
  }
  cfc_rc = cmn_cva_find_or_alloc_slot(widget, &slot);
  if (cfc_rc != CFC_OK) {
    return cfc_rc;
  }
  slot->on_touched = cb;
  slot->touch_ud = userdata;
  return CFC_OK;
}

/**
 * @brief CVA `set_disabled_state_fn` toggling `cmn_widget_set_enabled`.
 * @param widget Target widget instance pointer.
 * @param is_disabled `CFC_TRUE` to disable, `CFC_FALSE` to enable.
 * @return `CFC_OK` on success, or mapped widget error.
 */
static CFC_NO_DISCARD cfc_error_e
cmn_cva_set_disabled_state(void *widget, cfc_bool_e is_disabled) {
  return cmn_error_map_to_cfc(cmn_widget_set_enabled(
      widget, is_disabled != CFC_FALSE ? CMN_FALSE : CMN_TRUE));
}

/**
 * @brief CVA `write_value_fn` writing a string payload into `cmn_textbox_t`.
 * @param widget Target `cmn_textbox_t *`.
 * @param value String signal payload.
 * @return `CFC_OK` on success, or mapped widget error.
 */
static CFC_NO_DISCARD cfc_error_e
cmn_textbox_cva_write_value(void *widget, cfc_signal_payload_u value) {
  return cmn_error_map_to_cfc(cmn_textbox_set_text(
      (cmn_textbox_t *)widget, value.str_val != NULL ? value.str_val : ""));
}

/**
 * @brief CVA `write_value_fn` writing a boolean payload into `cmn_checkbox_t`.
 * @param widget Target `cmn_checkbox_t *`.
 * @param value Boolean signal payload.
 * @return `CFC_OK` on success, or mapped widget error.
 */
static CFC_NO_DISCARD cfc_error_e
cmn_checkbox_cva_write_value(void *widget, cfc_signal_payload_u value) {
  return cmn_error_map_to_cfc(cmn_checkbox_set_state(
      (cmn_checkbox_t *)widget,
      value.bool_val != CFC_FALSE ? CMN_CHECK_ON : CMN_CHECK_OFF));
}

/**
 * @brief CVA `write_value_fn` writing a `double` payload into `cmn_slider_t`.
 * @param widget Target `cmn_slider_t *`.
 * @param value Float64 signal payload.
 * @return `CFC_OK` on success, or mapped widget error.
 */
static CFC_NO_DISCARD cfc_error_e
cmn_slider_cva_write_value(void *widget, cfc_signal_payload_u value) {
  return cmn_error_map_to_cfc(
      cmn_slider_set_value((cmn_slider_t *)widget, value.f64_val));
}

/**
 * @brief Shared helper validating `widget`'s concrete kind and populating
 * `*out_cva`.
 * @param widget Candidate widget pointer.
 * @param expected_kind Expected `cmn_widget_kind_e`.
 * @param write_fn Type-specific `write_value_fn` callback.
 * @param out_cva Output `cfc_cva_t` descriptor.
 * @return CMN_SUCCESS on success, CMN_ERR_INVAL otherwise.
 */
static CMN_NO_DISCARD cmn_error_e
cmn_cva_init_checked(void *widget, cmn_widget_kind_e expected_kind,
                     cfc_cva_write_value_fn write_fn, cfc_cva_t *out_cva) {
  cmn_widget_kind_e kind = CMN_WIDGET_KIND_NONE;
  cmn_error_e rc;

  if (out_cva == NULL) {
    return CMN_ERR_INVAL;
  }
  rc = cmn_widget_get_kind(widget, &kind);
  if (rc != CMN_SUCCESS) {
    return rc;
  }
  if (kind != expected_kind) {
    return CMN_ERR_INVAL;
  }

  out_cva->widget = widget;
  out_cva->write_value_fn = write_fn;
  out_cva->register_on_change_fn = cmn_cva_register_on_change;
  out_cva->register_on_touched_fn = cmn_cva_register_on_touched;
  out_cva->set_disabled_state_fn = cmn_cva_set_disabled_state;
  return CMN_SUCCESS;
}

/**
 * @brief Populates a `cfc_cva_t` Control Value Accessor bound to a native
 * `cmn_textbox_t` (`CFC_SIGNAL_TYPE_STRING`).
 * @param textbox Non-NULL valid `cmn_textbox_t` widget handle.
 * @param out_cva Non-NULL output receiving the initialized `cfc_cva_t`.
 * @return CMN_SUCCESS on success, CMN_ERR_INVAL otherwise.
 */
cmn_error_e cmn_textbox_get_cva(cmn_textbox_t *textbox, cfc_cva_t *out_cva) {
  return cmn_cva_init_checked(textbox, CMN_WIDGET_KIND_TEXTBOX,
                              cmn_textbox_cva_write_value, out_cva);
}

/**
 * @brief Populates a `cfc_cva_t` Control Value Accessor bound to a native
 * `cmn_checkbox_t` (`CFC_SIGNAL_TYPE_BOOL`).
 * @param checkbox Non-NULL valid `cmn_checkbox_t` widget handle.
 * @param out_cva Non-NULL output receiving the initialized `cfc_cva_t`.
 * @return CMN_SUCCESS on success, CMN_ERR_INVAL otherwise.
 */
cmn_error_e cmn_checkbox_get_cva(cmn_checkbox_t *checkbox, cfc_cva_t *out_cva) {
  return cmn_cva_init_checked(checkbox, CMN_WIDGET_KIND_CHECKBOX,
                              cmn_checkbox_cva_write_value, out_cva);
}

/**
 * @brief Populates a `cfc_cva_t` Control Value Accessor bound to a native
 * `cmn_slider_t` (`CFC_SIGNAL_TYPE_FLOAT64`).
 * @param slider Non-NULL valid `cmn_slider_t` widget handle.
 * @param out_cva Non-NULL output receiving the initialized `cfc_cva_t`.
 * @return CMN_SUCCESS on success, CMN_ERR_INVAL otherwise.
 */
cmn_error_e cmn_slider_get_cva(cmn_slider_t *slider, cfc_cva_t *out_cva) {
  return cmn_cva_init_checked(slider, CMN_WIDGET_KIND_SLIDER,
                              cmn_slider_cva_write_value, out_cva);
}

/**
 * @brief Dispatches a CVA view-to-model value change notification if `widget`
 * has an active `cfc_cva_t` listener registered.
 * @param widget Widget instance pointer.
 * @param value Updated widget payload value.
 * @return CMN_SUCCESS on success, or percolated CVA listener error.
 */
cmn_error_e cmn_cva_fire_change(void *widget, cfc_signal_payload_u value) {
  size_t i;

  for (i = 0u; i < CMN_CVA_MAX_SLOTS; ++i) {
    if (g_cva_slots[i].widget == widget && g_cva_slots[i].on_change != NULL) {
      return cmn_error_map_cfc(
          g_cva_slots[i].on_change(value, g_cva_slots[i].change_ud));
    }
  }
  return CMN_SUCCESS;
}

/**
 * @brief Notifies any bound `cfc_cva_t` listener that `textbox`'s text was
 * edited by the user, propagating the new string into its `cfc_form_control_t`.
 * @param textbox Non-NULL `cmn_textbox_t` widget handle.
 * @return CMN_SUCCESS on success, or percolated widget/CVA error.
 */
cmn_error_e cmn_textbox_notify_change(cmn_textbox_t *textbox) {
  const char *text = NULL;
  cfc_signal_payload_u val;
  cmn_error_e rc;

  rc = cmn_textbox_get_text(textbox, &text);
  if (rc != CMN_SUCCESS) {
    return rc;
  }
  memset(&val, 0, sizeof(val));
  val.str_val = (char *)(size_t)text;
  return cmn_cva_fire_change(textbox, val);
}

/**
 * @brief Notifies any bound `cfc_cva_t` listener that `widget` lost focus
 * (blur), marking its `cfc_form_control_t` as touched.
 * @param widget Non-NULL widget handle (`textbox`, `checkbox`, `slider`, etc.).
 * @return CMN_SUCCESS on success, or percolated widget/CVA error.
 */
cmn_error_e cmn_widget_notify_touched(void *widget) {
  cmn_widget_kind_e kind = CMN_WIDGET_KIND_NONE;
  size_t i;
  cmn_error_e rc;

  rc = cmn_widget_get_kind(widget, &kind);
  if (rc != CMN_SUCCESS) {
    return rc;
  }
  for (i = 0u; i < CMN_CVA_MAX_SLOTS; ++i) {
    if (g_cva_slots[i].widget == widget && g_cva_slots[i].on_touched != NULL) {
      return cmn_error_map_cfc(
          g_cva_slots[i].on_touched(g_cva_slots[i].touch_ud));
    }
  }
  return CMN_SUCCESS;
}

/* ========================================================================== */
/* Reactive Forms (`cmn_form_t` & `cmn_form_field_t`)                         */
/* ========================================================================== */

/**
 * @brief Looks up a `cmn_form_field_t` inside `form` by widget pointer.
 * @param form Non-NULL form handle.
 * @param widget Non-NULL widget pointer to locate.
 * @param out_field Non-NULL output receiving matching `cmn_form_field_t *`.
 * @return CMN_SUCCESS if found, CMN_ERR_NOT_FOUND otherwise.
 */
static CMN_NO_DISCARD cmn_error_e cmn_form_find_field(
    cmn_form_t *form, const void *widget, cmn_form_field_t **out_field) {
  size_t i;

  for (i = 0u; i < form->field_count; ++i) {
    if (form->fields[i].widget == widget) {
      *out_field = &form->fields[i];
      return CMN_SUCCESS;
    }
  }
  return CMN_ERR_NOT_FOUND;
}

/**
 * @brief Synchronous `cfc_validator_fn` trampoline adapting `cmn_validator_fn`
 * onto a `cfc_form_control_t` while reading live `cmn_textbox_get_text`.
 * @param ctrl Underlying `cfc_form_control_t`.
 * @param value Control value payload.
 * @param userdata Pointer to `cmn_form_field_t`.
 * @param out_valid Output validity flag.
 * @param out_error_msg Output error message string pointer.
 * @return `CFC_OK` on evaluation completion, or percolated error.
 */
static CFC_NO_DISCARD cfc_error_e cmn_form_textbox_validator_trampoline(
    cfc_form_control_t *ctrl, cfc_signal_payload_u value, void *userdata,
    cfc_bool_e *out_valid, const char **out_error_msg) {
  const cmn_form_field_t *field = (const cmn_form_field_t *)userdata;
  const char *live_text = value.str_val;
  int is_valid = 1 + (int)((size_t)ctrl * 0u);
  char *err_msg = NULL;
  cmn_error_e rc;

  if (field->validators_armed == 0 || field->validator == NULL) {
    *out_valid = CFC_TRUE;
    return CFC_OK;
  }

  rc = cmn_textbox_get_text((cmn_textbox_t *)field->widget, &live_text);
  if (rc != CMN_SUCCESS) {
    return cmn_error_map_to_cfc(rc);
  }
  rc = field->validator(live_text, field->userdata, &is_valid, &err_msg);
  if (rc != CMN_SUCCESS) {
    return cmn_error_map_to_cfc(rc);
  }

  *out_valid = (is_valid != 0) ? CFC_TRUE : CFC_FALSE;
  if (*out_valid == CFC_FALSE) {
    *out_error_msg = err_msg;
  }
  return CFC_OK;
}

/**
 * @brief Creates a new reactive form instance backed by `cfc_form_group_t`.
 * @param out_form Pointer to store the created form.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_form_create(cmn_form_t **out_form) {
  cmn_form_t *form = NULL;
  cfc_form_container_config_t cfg;
  cmn_error_e rc;
  cfc_error_e cfc_rc;

  if (out_form == NULL) {
    return CMN_ERR_INVAL;
  }

  rc = cmn_calloc(1u, sizeof(cmn_form_t), (void **)&form);
  if (rc != CMN_SUCCESS) {
    return rc;
  }

  memset(&cfg, 0, sizeof(cfg));
  cfg.owns_children = CFC_TRUE;
  cfc_rc = cfc_form_group_create(&cfg, &form->cfc_group);
  if (cfc_rc != CFC_OK) {
    return cmn_error_combine(cmn_error_map_cfc(cfc_rc),
                             cmn_free((void **)&form));
  }

  *out_form = form;
  return CMN_SUCCESS;
}

/**
 * @brief Destroys `*ctrl_ptr` and combines its status with a primary `cfc_rc`
 * failure.
 * @param ctrl_ptr Non-NULL address of `cfc_form_control_t *` to destroy.
 * @param cfc_rc Primary `cfc_error_e` to map and preserve.
 * @return Mapped `cmn_error_e`.
 */
static CMN_NO_DISCARD cmn_error_e
cmn_form_rollback_ctrl(cfc_form_control_t **ctrl_ptr, cfc_error_e cfc_rc) {
  return cmn_error_combine(
      cmn_error_map_cfc(cfc_rc),
      cmn_error_map_cfc(cfc_form_control_destroy(ctrl_ptr)));
}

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
cmn_error_e cmn_form_add_named_input(cmn_form_t *form, const char *name,
                                     cmn_textbox_t *textbox,
                                     cmn_validator_fn validator, void *userdata,
                                     cmn_form_field_t **out_field) {
  cfc_cva_t cva;
  const char *init_text = NULL;
  cfc_signal_payload_u init_val;
  cfc_form_control_t *ctrl = NULL;
  cmn_form_field_t *slot;
  cmn_error_e rc;
  cfc_error_e cfc_rc;

  if (form == NULL || name == NULL || name[0] == '\0') {
    return CMN_ERR_INVAL;
  }
  rc = cmn_textbox_get_cva(textbox, &cva);
  if (rc != CMN_SUCCESS) {
    return rc;
  }
  if (form->field_count >= MAX_FORM_INPUTS) {
    return CMN_ERR_NOMEM;
  }
  rc = cmn_textbox_get_text(textbox, &init_text);
  if (rc != CMN_SUCCESS) {
    return rc;
  }

  memset(&init_val, 0, sizeof(init_val));
  init_val.str_val = (char *)(size_t)init_text;
  cfc_rc =
      cfc_form_control_create(init_val, CFC_SIGNAL_TYPE_STRING, NULL, &ctrl);
  if (cfc_rc != CFC_OK) {
    return cmn_error_map_cfc(cfc_rc);
  }

  cfc_rc = cfc_form_control_bind_cva(ctrl, &cva);
  if (cfc_rc != CFC_OK) {
    return cmn_form_rollback_ctrl(&ctrl, cfc_rc);
  }

  slot = &form->fields[form->field_count];
  memset(slot, 0, sizeof(*slot));
  slot->widget = textbox;
  slot->kind = CMN_WIDGET_KIND_TEXTBOX;
  slot->cfc_ctrl = ctrl;
  slot->validator = validator;
  slot->userdata = userdata;
  slot->validators_armed = 0;

  cfc_rc = cfc_form_control_add_validator(
      ctrl, cmn_form_textbox_validator_trampoline, slot);
  if (cfc_rc != CFC_OK) {
    return cmn_form_rollback_ctrl(&ctrl, cfc_rc);
  }

  cfc_rc = cfc_form_group_add_control(form->cfc_group, name, ctrl);
  if (cfc_rc != CFC_OK) {
    return cmn_form_rollback_ctrl(&ctrl, cfc_rc);
  }

  slot->validators_armed = 1;
  form->field_count += 1u;
  if (out_field != NULL) {
    *out_field = slot;
  }
  return CMN_SUCCESS;
}

/**
 * @brief Adds a text box input and its validator to a form.
 * @param form The form to modify.
 * @param textbox The text box widget to add.
 * @param validator The validation callback (can be NULL).
 * @param userdata User data passed to the validator.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_form_add_input(cmn_form_t *form, cmn_textbox_t *textbox,
                               cmn_validator_fn validator, void *userdata) {
  size_t i;
  char auto_name[5];

  if (form == NULL || textbox == NULL) {
    return CMN_ERR_INVAL;
  }

  for (i = 0u; i < form->field_count; ++i) {
    if (form->fields[i].widget == (void *)textbox) {
      form->fields[i].validator = validator;
      form->fields[i].userdata = userdata;
      return cmn_error_map_cfc(
          cfc_form_control_set_error(form->fields[i].cfc_ctrl, NULL));
    }
  }

  auto_name[0] = '_';
  auto_name[1] = 'f';
  auto_name[2] = (char)('0' + (int)((form->field_count / 10u) % 10u));
  auto_name[3] = (char)('0' + (int)(form->field_count % 10u));
  auto_name[4] = '\0';
  return cmn_form_add_named_input(form, auto_name, textbox, validator, userdata,
                                  NULL);
}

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
cmn_error_e cmn_form_add_checkbox(cmn_form_t *form, const char *name,
                                  cmn_checkbox_t *checkbox, cmn_bool_t required,
                                  cmn_form_field_t **out_field) {
  cfc_cva_t cva;
  cfc_signal_payload_u init_val;
  cfc_form_control_t *ctrl = NULL;
  cmn_form_field_t *slot;
  cmn_error_e rc;
  cfc_error_e cfc_rc;

  if (form == NULL || name == NULL || name[0] == '\0') {
    return CMN_ERR_INVAL;
  }
  rc = cmn_checkbox_get_cva(checkbox, &cva);
  if (rc != CMN_SUCCESS) {
    return rc;
  }
  if (form->field_count >= MAX_FORM_INPUTS) {
    return CMN_ERR_NOMEM;
  }

  memset(&init_val, 0, sizeof(init_val));
  init_val.bool_val = (checkbox->state == CMN_CHECK_ON) ? CFC_TRUE : CFC_FALSE;
  cfc_rc = cfc_form_control_create(init_val, CFC_SIGNAL_TYPE_BOOL, NULL, &ctrl);
  if (cfc_rc != CFC_OK) {
    return cmn_error_map_cfc(cfc_rc);
  }

  cfc_rc = cfc_form_control_bind_cva(ctrl, &cva);
  if (cfc_rc != CFC_OK) {
    return cmn_form_rollback_ctrl(&ctrl, cfc_rc);
  }

  if (required == CMN_TRUE) {
    cfc_rc = cfc_form_control_add_validator(ctrl, cfc_validator_required, NULL);
    if (cfc_rc != CFC_OK) {
      return cmn_form_rollback_ctrl(&ctrl, cfc_rc);
    }
  }

  cfc_rc = cfc_form_group_add_control(form->cfc_group, name, ctrl);
  if (cfc_rc != CFC_OK) {
    return cmn_form_rollback_ctrl(&ctrl, cfc_rc);
  }

  slot = &form->fields[form->field_count];
  memset(slot, 0, sizeof(*slot));
  slot->widget = checkbox;
  slot->kind = CMN_WIDGET_KIND_CHECKBOX;
  slot->cfc_ctrl = ctrl;
  slot->validators_armed = 1;
  form->field_count += 1u;
  if (out_field != NULL) {
    *out_field = slot;
  }
  return CMN_SUCCESS;
}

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
cmn_error_e cmn_form_add_slider(cmn_form_t *form, const char *name,
                                cmn_slider_t *slider, double min_val,
                                double max_val, cmn_form_field_t **out_field) {
  cfc_cva_t cva;
  cfc_signal_payload_u init_val;
  cfc_form_control_t *ctrl = NULL;
  cmn_form_field_t *slot;
  cmn_error_e rc;
  cfc_error_e cfc_rc;

  if (form == NULL || name == NULL || name[0] == '\0' || min_val > max_val) {
    return CMN_ERR_INVAL;
  }
  rc = cmn_slider_get_cva(slider, &cva);
  if (rc != CMN_SUCCESS) {
    return rc;
  }
  if (form->field_count >= MAX_FORM_INPUTS) {
    return CMN_ERR_NOMEM;
  }

  memset(&init_val, 0, sizeof(init_val));
  init_val.f64_val = slider->value;
  cfc_rc =
      cfc_form_control_create(init_val, CFC_SIGNAL_TYPE_FLOAT64, NULL, &ctrl);
  if (cfc_rc != CFC_OK) {
    return cmn_error_map_cfc(cfc_rc);
  }

  cfc_rc = cfc_form_control_bind_cva(ctrl, &cva);
  if (cfc_rc != CFC_OK) {
    return cmn_form_rollback_ctrl(&ctrl, cfc_rc);
  }

  slot = &form->fields[form->field_count];
  memset(slot, 0, sizeof(*slot));
  slot->widget = slider;
  slot->kind = CMN_WIDGET_KIND_SLIDER;
  slot->cfc_ctrl = ctrl;
  slot->slider_range.min_val = min_val;
  slot->slider_range.max_val = max_val;
  slot->validators_armed = 1;

  cfc_rc = cfc_form_control_add_validator(ctrl, cfc_validator_range_float64,
                                          &slot->slider_range);
  if (cfc_rc != CFC_OK) {
    return cmn_form_rollback_ctrl(&ctrl, cfc_rc);
  }

  cfc_rc = cfc_form_group_add_control(form->cfc_group, name, ctrl);
  if (cfc_rc != CFC_OK) {
    return cmn_form_rollback_ctrl(&ctrl, cfc_rc);
  }

  form->field_count += 1u;
  if (out_field != NULL) {
    *out_field = slot;
  }
  return CMN_SUCCESS;
}

/**
 * @brief Creates and attaches a named dynamic `cfc_form_array_t` child node to
 * `form`'s underlying `cfc_form_group_t`.
 * @param form The form to modify.
 * @param name Non-NULL, non-empty unique array key name.
 * @param out_array Non-NULL output receiving borrowed `cfc_form_array_t *`
 * owned by `form`.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_form_add_array(cmn_form_t *form, const char *name,
                               cfc_form_array_t **out_array) {
  cfc_form_container_config_t cfg;
  cfc_form_array_t *arr = NULL;
  cfc_form_node_t node;
  cfc_error_e cfc_rc;

  if (form == NULL || name == NULL || name[0] == '\0' || out_array == NULL) {
    return CMN_ERR_INVAL;
  }

  memset(&cfg, 0, sizeof(cfg));
  cfg.owns_children = CFC_TRUE;
  cfc_rc = cfc_form_array_create(&cfg, &arr);
  if (cfc_rc != CFC_OK) {
    return cmn_error_map_cfc(cfc_rc);
  }

  node.type = CFC_FORM_NODE_ARRAY;
  node.as.array = arr;
  cfc_rc = cfc_form_group_add_node(form->cfc_group, name, node);
  if (cfc_rc != CFC_OK) {
    return cmn_error_combine(cmn_error_map_cfc(cfc_rc),
                             cmn_error_map_cfc(cfc_form_array_destroy(&arr)));
  }

  *out_array = arr;
  return CMN_SUCCESS;
}

/**
 * @brief Retrieves the underlying `cfc_form_control_t *` of a form field.
 * @param field Non-NULL form field handle.
 * @param out_ctrl Non-NULL output receiving borrowed `cfc_form_control_t *`.
 * @return CMN_SUCCESS on success, CMN_ERR_INVAL if arguments are NULL.
 */
cmn_error_e cmn_form_field_get_control(const cmn_form_field_t *field,
                                       cfc_form_control_t **out_ctrl) {
  if (field == NULL || out_ctrl == NULL) {
    return CMN_ERR_INVAL;
  }
  *out_ctrl = field->cfc_ctrl;
  return CMN_SUCCESS;
}

/**
 * @brief Retrieves the underlying `cfc_form_group_t *` of `form`.
 * @param form Non-NULL form handle.
 * @param out_group Non-NULL output receiving borrowed `cfc_form_group_t *`.
 * @return CMN_SUCCESS on success, CMN_ERR_INVAL if arguments are NULL.
 */
cmn_error_e cmn_form_get_cfc_group(const cmn_form_t *form,
                                   cfc_form_group_t **out_group) {
  if (form == NULL || out_group == NULL) {
    return CMN_ERR_INVAL;
  }
  *out_group = form->cfc_group;
  return CMN_SUCCESS;
}

/**
 * @brief Sets the debounce delay for validating a specific input in a form.
 * @param form The form containing the input.
 * @param textbox The text box input to configure.
 * @param delay_ms The debounce delay in milliseconds.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_form_set_debounce(cmn_form_t *form, cmn_textbox_t *textbox,
                                  int delay_ms) {
  cmn_form_field_t *field = NULL;
  cmn_error_e rc;

  if (form == NULL || textbox == NULL || delay_ms < 0) {
    return CMN_ERR_INVAL;
  }
  rc = cmn_form_find_field(form, textbox, &field);
  if (rc != CMN_SUCCESS) {
    return rc;
  }
  return cmn_error_map_cfc(
      cfc_form_control_set_debounce_ms(field->cfc_ctrl, (uint32_t)delay_ms));
}

/**
 * @brief Copies a queried `uint32_t` debounce value into `*out_delay_ms` and
 * maps `cfc_rc`.
 * @param cfc_rc Return status from `cfc_form_control_get_debounce_ms`.
 * @param ms_ptr Pointer to populated `uint32_t` delay value.
 * @param out_delay_ms Destination `int *` output pointer.
 * @return Mapped `cmn_error_e`.
 */
static CMN_NO_DISCARD cmn_error_e cmn_form_store_debounce_result(
    cfc_error_e cfc_rc, const uint32_t *ms_ptr, int *out_delay_ms) {
  *out_delay_ms = (int)(*ms_ptr);
  return cmn_error_map_cfc(cfc_rc);
}

/**
 * @brief Gets the configured debounce delay for a specific input in a form.
 * @param form The form containing the input.
 * @param textbox The text box input to query.
 * @param out_delay_ms Pointer to store the debounce delay in milliseconds.
 * @return CMN_SUCCESS on success, CMN_ERR_NOT_FOUND if absent, error code
 * otherwise.
 */
cmn_error_e cmn_form_get_input_debounce(cmn_form_t *form,
                                        cmn_textbox_t *textbox,
                                        int *out_delay_ms) {
  cmn_form_field_t *field = NULL;
  uint32_t ms = 0u;
  cmn_error_e rc;

  if (form == NULL || textbox == NULL || out_delay_ms == NULL) {
    return CMN_ERR_INVAL;
  }
  rc = cmn_form_find_field(form, textbox, &field);
  if (rc != CMN_SUCCESS) {
    return rc;
  }
  return cmn_form_store_debounce_result(
      cfc_form_control_get_debounce_ms(field->cfc_ctrl, &ms), &ms,
      out_delay_ms);
}

/**
 * @brief Advances pending debounce timers across all fields in `form` by
 * `elapsed_ms` via `cfc_form_control_tick`.
 * @param form Non-NULL form handle.
 * @param elapsed_ms Elapsed milliseconds since previous tick.
 * @return CMN_SUCCESS on success, or percolated validation error.
 */
cmn_error_e cmn_form_tick(cmn_form_t *form, uint32_t elapsed_ms) {
  size_t i;
  cfc_error_e cfc_rc;

  if (form == NULL) {
    return CMN_ERR_INVAL;
  }
  for (i = 0u; i < form->field_count; ++i) {
    cfc_rc = cfc_form_control_tick(form->fields[i].cfc_ctrl, elapsed_ms);
    if (cfc_rc != CFC_OK) {
      return cmn_error_map_cfc(cfc_rc);
    }
  }
  return CMN_SUCCESS;
}

/**
 * @brief Gets the last validation error message for a specific input in a form.
 * @param form The form containing the input.
 * @param textbox The text box input to query.
 * @param out_err_msg Pointer to store the last validation error message (NULL
 * if valid).
 * @return CMN_SUCCESS on success, CMN_ERR_NOT_FOUND if absent, error code
 * otherwise.
 */
cmn_error_e cmn_form_get_input_error(cmn_form_t *form, cmn_textbox_t *textbox,
                                     const char **out_err_msg) {
  cmn_form_field_t *field = NULL;
  cmn_error_e rc;

  if (form == NULL || textbox == NULL || out_err_msg == NULL) {
    return CMN_ERR_INVAL;
  }
  rc = cmn_form_find_field(form, textbox, &field);
  if (rc != CMN_SUCCESS) {
    return rc;
  }
  return cmn_error_map_cfc(
      cfc_form_control_get_error(field->cfc_ctrl, out_err_msg));
}

/**
 * @brief Validates all inputs and controls in the form.
 * @param form The form to validate.
 * @param out_is_valid Pointer to store the overall validity (1 if all valid, 0
 * otherwise).
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_form_validate(cmn_form_t *form, int *out_is_valid) {
  cfc_form_status_e status = CFC_FORM_INVALID;
  cfc_error_e cfc_rc;

  if (form == NULL || out_is_valid == NULL) {
    return CMN_ERR_INVAL;
  }

  cfc_rc = cfc_form_group_validate_all(form->cfc_group, &status);
  if (cfc_rc != CFC_OK) {
    return cmn_error_map_cfc(cfc_rc);
  }
  *out_is_valid = (status == CFC_FORM_VALID) ? 1 : 0;
  return CMN_SUCCESS;
}

/**
 * @brief Validates `form` against a `c-orm` entity table metadata descriptor
 * (`cfc_form_group_validate_orm_meta` / `c_orm_validate`).
 * @param form Non-NULL form handle.
 * @param meta Non-NULL `c-orm` table metadata descriptor.
 * @param out_is_valid Non-NULL output receiving `1` if valid, `0` otherwise.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_form_validate_orm_meta(cmn_form_t *form,
                                       const c_orm_table_meta_t *meta,
                                       int *out_is_valid) {
  size_t i;
  cfc_bool_e cfc_valid = CFC_FALSE;
  cmn_error_e rc;
  cfc_error_e cfc_rc;

  if (form == NULL || meta == NULL || out_is_valid == NULL) {
    return CMN_ERR_INVAL;
  }

  for (i = 0u; i < form->field_count; ++i) {
    if (form->fields[i].kind == CMN_WIDGET_KIND_TEXTBOX) {
      rc = cmn_textbox_notify_change((cmn_textbox_t *)form->fields[i].widget);
      if (rc != CMN_SUCCESS) {
        return rc;
      }
    }
  }

  cfc_rc = cfc_form_group_validate_orm_meta(form->cfc_group, meta, &cfc_valid);
  if (cfc_rc != CFC_OK) {
    return cmn_error_map_cfc(cfc_rc);
  }
  *out_is_valid = (cfc_valid == CFC_TRUE) ? 1 : 0;
  return CMN_SUCCESS;
}

/**
 * @brief Destroys a form and frees its memory.
 * @param form Pointer to the form pointer to be destroyed.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_form_destroy(cmn_form_t **form) {
  cmn_form_t *inst;
  cfc_form_group_t *grp;

  if (form == NULL || *form == NULL) {
    return CMN_ERR_INVAL;
  }
  inst = *form;
  *form = NULL;
  grp = inst->cfc_group;
  inst->cfc_group = NULL;
  return cmn_error_combine(cmn_error_map_cfc(cfc_form_group_destroy(&grp)),
                           cmn_free((void **)&inst));
}

/* ========================================================================== */
/* Multi-Step Forms (Wizards via `cfc_wizard_t`)                              */
/* ========================================================================== */

/**
 * @brief Step proxy validator bridging a `cmn_form_t` page into `cfc_wizard_t`
 * (allowing the same `cmn_form_t` to appear across multiple wizard pages).
 * @param ctrl Proxy step `cfc_form_control_t`.
 * @param value Unused control payload.
 * @param userdata Pointer to `cmn_wizard_page_entry_t`.
 * @param out_valid Output validity flag.
 * @param out_error_msg Unused error message output.
 * @return `CFC_OK` on evaluation completion, or percolated error.
 */
static CFC_NO_DISCARD cfc_error_e cmn_wizard_step_validator_trampoline(
    cfc_form_control_t *ctrl, cfc_signal_payload_u value, void *userdata,
    cfc_bool_e *out_valid, const char **out_error_msg) {
  const cmn_wizard_page_entry_t *entry =
      (const cmn_wizard_page_entry_t *)userdata;
  int page_valid = 1 + (int)((size_t)ctrl * 0u) + (value.i32_val * 0);
  cmn_error_e rc;

  if (entry->armed == 0) {
    *out_valid = CFC_TRUE;
    return CFC_OK;
  }

  rc = cmn_form_validate(entry->page_form, &page_valid);
  if (rc != CMN_SUCCESS) {
    return cmn_error_map_to_cfc(rc);
  }
  *out_valid = (page_valid != 0) ? CFC_TRUE : CFC_FALSE;
  if (*out_valid == CFC_FALSE) {
    *out_error_msg = "Step validation failed";
  }
  return CFC_OK;
}

/**
 * @brief Creates a new multi-step form wizard backed by `cfc_wizard_t`.
 * @param out_wizard Pointer to store the created wizard.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_wizard_create(cmn_wizard_t **out_wizard) {
  cmn_wizard_t *wizard = NULL;
  cfc_wizard_config_t cfg;
  cmn_error_e rc;
  cfc_error_e cfc_rc;

  if (out_wizard == NULL) {
    return CMN_ERR_INVAL;
  }

  rc = cmn_calloc(1u, sizeof(cmn_wizard_t), (void **)&wizard);
  if (rc != CMN_SUCCESS) {
    return rc;
  }

  memset(&cfg, 0, sizeof(cfg));
  cfg.owns_groups = CFC_TRUE;
  cfc_rc = cfc_wizard_create(&cfg, &wizard->cfc_wizard);
  if (cfc_rc != CFC_OK) {
    return cmn_error_combine(cmn_error_map_cfc(cfc_rc),
                             cmn_free((void **)&wizard));
  }

  *out_wizard = wizard;
  return CMN_SUCCESS;
}

/**
 * @brief Adds a form as a page in the wizard.
 * @param wizard The wizard to modify.
 * @param page_form The form representing the page.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_wizard_add_page(cmn_wizard_t *wizard, cmn_form_t *page_form) {
  cfc_form_container_config_t grp_cfg;
  cfc_form_group_t *step_group = NULL;
  cfc_form_control_t *step_ctrl = NULL;
  cfc_signal_payload_u init_val;
  cmn_wizard_page_entry_t *entry;
  char page_id[8];
  cfc_error_e cfc_rc;

  if (wizard == NULL || page_form == NULL) {
    return CMN_ERR_INVAL;
  }
  if (wizard->page_count >= MAX_WIZARD_PAGES) {
    return CMN_ERR_NOMEM;
  }

  memset(&grp_cfg, 0, sizeof(grp_cfg));
  grp_cfg.owns_children = CFC_TRUE;
  cfc_rc = cfc_form_group_create(&grp_cfg, &step_group);
  if (cfc_rc != CFC_OK) {
    return cmn_error_map_cfc(cfc_rc);
  }

  memset(&init_val, 0, sizeof(init_val));
  cfc_rc = cfc_form_control_create(init_val, CFC_SIGNAL_TYPE_INT32, NULL,
                                   &step_ctrl);
  if (cfc_rc != CFC_OK) {
    return cmn_error_combine(
        cmn_error_map_cfc(cfc_rc),
        cmn_error_map_cfc(cfc_form_group_destroy(&step_group)));
  }

  entry = &wizard->pages[wizard->page_count];
  entry->page_form = page_form;
  entry->armed = 0;

  cfc_rc = cfc_form_control_add_validator(
      step_ctrl, cmn_wizard_step_validator_trampoline, entry);
  if (cfc_rc != CFC_OK) {
    return cmn_error_combine(
        cmn_form_rollback_ctrl(&step_ctrl, cfc_rc),
        cmn_error_map_cfc(cfc_form_group_destroy(&step_group)));
  }

  cfc_rc = cfc_form_group_add_control(step_group, "step", step_ctrl);
  if (cfc_rc != CFC_OK) {
    return cmn_error_combine(
        cmn_form_rollback_ctrl(&step_ctrl, cfc_rc),
        cmn_error_map_cfc(cfc_form_group_destroy(&step_group)));
  }

  page_id[0] = '_';
  page_id[1] = 'p';
  page_id[2] = (char)('0' + (int)((wizard->page_count / 10u) % 10u));
  page_id[3] = (char)('0' + (int)(wizard->page_count % 10u));
  page_id[4] = '\0';
  cfc_rc = cfc_wizard_add_page(wizard->cfc_wizard, page_id, step_group);
  if (cfc_rc != CFC_OK) {
    return cmn_error_combine(
        cmn_error_map_cfc(cfc_rc),
        cmn_error_map_cfc(cfc_form_group_destroy(&step_group)));
  }

  entry->armed = 1;
  wizard->page_count += 1u;
  return CMN_SUCCESS;
}

/**
 * @brief Gets the active form page of the wizard.
 * @param wizard The wizard to query.
 * @param out_form Pointer to store the current page form.
 * @return CMN_SUCCESS on success, CMN_ERR_NOT_FOUND if wizard has no pages,
 * error code otherwise.
 */
cmn_error_e cmn_wizard_get_current_page(cmn_wizard_t *wizard,
                                        cmn_form_t **out_form) {
  size_t cur_idx = 0u;
  cfc_error_e cfc_rc;

  if (wizard == NULL || out_form == NULL) {
    return CMN_ERR_INVAL;
  }
  cfc_rc =
      cfc_wizard_get_current_page(wizard->cfc_wizard, &cur_idx, NULL, NULL);
  if (cfc_rc != CFC_OK) {
    return cmn_error_map_cfc(cfc_rc);
  }
  *out_form = wizard->pages[cur_idx].page_form;
  return CMN_SUCCESS;
}

/**
 * @brief Maps wizard navigation boundary/validation statuses to
 * `CMN_ERR_INVAL` while percolating I/O and OOM errors unchanged.
 * @param cfc_rc Return status from `cfc_wizard_*`.
 * @return Mapped `cmn_error_e`.
 */
static CMN_NO_DISCARD cmn_error_e cmn_wizard_map_nav_err(cfc_error_e cfc_rc) {
  if (cfc_rc == CFC_ERR_VALIDATION || cfc_rc == CFC_ERR_EMPTY_STACK ||
      cfc_rc == CFC_ERR_NOT_FOUND) {
    return CMN_ERR_INVAL;
  }
  return cmn_error_map_cfc(cfc_rc);
}

/**
 * @brief Advances the wizard to the next page if the current page is valid.
 * @param wizard The wizard to advance.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_wizard_next(cmn_wizard_t *wizard) {
  size_t cur_idx = 0u;
  cfc_error_e cfc_rc;

  if (wizard == NULL) {
    return CMN_ERR_INVAL;
  }
  cfc_rc =
      cfc_wizard_get_current_page(wizard->cfc_wizard, &cur_idx, NULL, NULL);
  if (cfc_rc != CFC_OK) {
    return cmn_wizard_map_nav_err(cfc_rc);
  }
  if (cur_idx + 1u >= wizard->page_count) {
    return CMN_ERR_INVAL;
  }
  return cmn_wizard_map_nav_err(cfc_wizard_next(wizard->cfc_wizard));
}

/**
 * @brief Moves the wizard back to the previous page.
 * @param wizard The wizard to move back.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_wizard_prev(cmn_wizard_t *wizard) {
  if (wizard == NULL) {
    return CMN_ERR_INVAL;
  }
  return cmn_wizard_map_nav_err(cfc_wizard_prev(wizard->cfc_wizard));
}

/**
 * @brief Retrieves the underlying `cfc_wizard_t *` handle.
 * @param wizard Non-NULL wizard handle.
 * @param out_cfc_wizard Non-NULL output receiving borrowed `cfc_wizard_t *`.
 * @return CMN_SUCCESS on success, CMN_ERR_INVAL if arguments are NULL.
 */
cmn_error_e cmn_wizard_get_cfc(const cmn_wizard_t *wizard,
                               cfc_wizard_t **out_cfc_wizard) {
  if (wizard == NULL || out_cfc_wizard == NULL) {
    return CMN_ERR_INVAL;
  }
  *out_cfc_wizard = wizard->cfc_wizard;
  return CMN_SUCCESS;
}

/**
 * @brief Destroys a wizard and frees its memory.
 * @param wizard Pointer to the wizard pointer to be destroyed.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_wizard_destroy(cmn_wizard_t **wizard) {
  cmn_wizard_t *inst;
  cfc_wizard_t *inner;

  if (wizard == NULL || *wizard == NULL) {
    return CMN_ERR_INVAL;
  }
  inst = *wizard;
  *wizard = NULL;
  inner = inst->cfc_wizard;
  inst->cfc_wizard = NULL;
  return cmn_error_combine(cmn_error_map_cfc(cfc_wizard_destroy(&inner)),
                           cmn_free((void **)&inst));
}
