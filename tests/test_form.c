/* clang-format off */
#include <stddef.h>
#include <stdio.h>
#include <string.h>
#include "greatest.h"
#include "cmn/form.h"
#include "cmn/memory.h"
#include "cmn/widget.h"
/* clang-format on */

/**
 * @file test_form.c
 * @brief Behavioral unit tests for reactive forms, native widget Control Value
 * Accessors (`cfc_cva_t`), keystroke debounce (`tick`), `c-orm` metadata
 * validation, error inspection, and multi-step wizards.
 */

/** @brief Static default error message buffer for `validator_not_empty`. */
static char g_default_empty_err[] = "Field cannot be empty";

/**
 * @brief Validator requiring non-empty text and setting an error message on
 * failure.
 * @param val Input text string.
 * @param userdata Optional custom error message override.
 * @param out_is_valid Output validity flag.
 * @param out_err_msg Output error message pointer.
 * @return CMN_SUCCESS on success.
 */
static cmn_error_e validator_not_empty(const char *val, void *userdata,
                                       int *out_is_valid, char **out_err_msg) {
  if (val != NULL && strlen(val) > 0) {
    *out_is_valid = 1;
    if (out_err_msg != NULL) {
      *out_err_msg = (char *)userdata;
    }
  } else {
    *out_is_valid = 0;
    if (out_err_msg != NULL) {
      *out_err_msg =
          (userdata != NULL) ? (char *)userdata : g_default_empty_err;
    }
  }
  return CMN_SUCCESS;
}

/**
 * @brief Validator that simulates an internal I/O failure.
 * @param val Unused input text.
 * @param userdata Unused user data.
 * @param out_is_valid Unused output flag.
 * @param out_err_msg Unused error message.
 * @return CMN_ERR_IO.
 */
static cmn_error_e validator_error(const char *val, void *userdata,
                                   int *out_is_valid, char **out_err_msg) {
  if (out_is_valid != NULL) {
    *out_is_valid = (val == NULL && userdata != NULL) ? -1 : 0;
  }
  if (out_err_msg != NULL) {
    *out_err_msg = NULL;
  }
  return CMN_ERR_IO;
}

/**
 * @brief Tests `cmn_form_set_debounce`, `cmn_form_get_input_debounce`, and
 * `cmn_form_tick` keystroke debounce progression.
 * @return Greatest test result code.
 */
TEST test_form_debounce(void) {
  cmn_form_t *form1 = NULL;
  cmn_form_field_t *field = NULL;
  cfc_form_control_t *ctrl = NULL;
  cfc_form_status_e st = CFC_FORM_VALID;
  cmn_textbox_t *tb1 = NULL;
  cmn_textbox_t *tb2 = NULL;
  int delay_ms = -1;

  ASSERT_EQ(CMN_SUCCESS, cmn_textbox_create(&tb1));
  ASSERT_EQ(CMN_SUCCESS, cmn_textbox_create(&tb2));
  ASSERT_EQ(CMN_SUCCESS, cmn_form_create(&form1));

  ASSERT_EQ(CMN_SUCCESS,
            cmn_form_add_named_input(form1, "user", tb1, validator_not_empty,
                                     NULL, &field));
  ASSERT(field != NULL);
  ASSERT_EQ(CMN_SUCCESS, cmn_form_field_get_control(field, &ctrl));
  ASSERT(ctrl != NULL);

  /* Duplicate registration via cmn_form_add_input updates in-place */
  ASSERT_EQ(CMN_SUCCESS,
            cmn_form_add_input(form1, tb1, validator_not_empty, NULL));

  ASSERT_EQ(CMN_SUCCESS, cmn_form_set_debounce(form1, tb1, 300));
  ASSERT_EQ(CMN_SUCCESS, cmn_form_get_input_debounce(form1, tb1, &delay_ms));
  ASSERT_EQ(300, delay_ms);

  /* Keystroke edit enters PENDING until 300ms elapses across ticks */
  ASSERT_EQ(CMN_SUCCESS, cmn_textbox_set_text(tb1, ""));
  ASSERT_EQ(CMN_SUCCESS, cmn_textbox_notify_change(tb1));
  ASSERT_EQ(CFC_OK, cfc_form_control_get_status(ctrl, &st));
  ASSERT_EQ(CFC_FORM_PENDING, st);

  ASSERT_EQ(CMN_SUCCESS, cmn_form_tick(form1, 100u));
  ASSERT_EQ(CFC_OK, cfc_form_control_get_status(ctrl, &st));
  ASSERT_EQ(CFC_FORM_PENDING, st);

  ASSERT_EQ(CMN_SUCCESS, cmn_form_tick(form1, 200u));
  ASSERT_EQ(CFC_OK, cfc_form_control_get_status(ctrl, &st));
  ASSERT_EQ(CFC_FORM_INVALID, st);

  /* Validator error percolates out of cmn_form_tick */
  ASSERT_EQ(CMN_SUCCESS, cmn_form_add_input(form1, tb1, validator_error, NULL));
  ASSERT_EQ(CMN_SUCCESS, cmn_textbox_set_text(tb1, "x"));
  ASSERT_EQ(CMN_SUCCESS, cmn_textbox_notify_change(tb1));
  ASSERT_EQ(CMN_ERR_IO, cmn_form_tick(form1, 300u));

  ASSERT_EQ(CMN_ERR_NOT_FOUND, cmn_form_set_debounce(form1, tb2, 500));
  ASSERT_EQ(CMN_ERR_NOT_FOUND,
            cmn_form_get_input_debounce(form1, tb2, &delay_ms));

  ASSERT_EQ(CMN_SUCCESS, cmn_form_destroy(&form1));
  ASSERT_EQ(CMN_SUCCESS, cmn_textbox_destroy(&tb1));
  ASSERT_EQ(CMN_SUCCESS, cmn_textbox_destroy(&tb2));
  PASS();
}

/**
 * @brief Tests form and wizard OOM rollback and capacity limits
 * (`MAX_FORM_INPUTS = 32`, `MAX_WIZARD_PAGES = 16`, `CMN_CVA_MAX_SLOTS = 64`).
 * @return Greatest test result code.
 */
TEST test_form_oom_and_limits(void) {
  cmn_form_t *form1 = NULL;
  cmn_form_t *form2 = NULL;
  cmn_form_t *form3 = NULL;
  cmn_wizard_t *wizard = NULL;
  cmn_textbox_t *tbs[65];
  cmn_checkbox_t *cb = NULL;
  cmn_slider_t *sl = NULL;
  cfc_form_array_t *arr = NULL;
  cmn_form_field_t *fld = NULL;
  int i;

  for (i = 0; i < 65; i++) {
    ASSERT_EQ(CMN_SUCCESS, cmn_textbox_create(&tbs[i]));
  }
  ASSERT_EQ(CMN_SUCCESS, cmn_checkbox_create(&cb));
  ASSERT_EQ(CMN_SUCCESS, cmn_slider_create(&sl));

  for (i = 0; i < 16; ++i) {
    cmn_error_e rc;
    ASSERT_EQ(CMN_SUCCESS, cmn_mock_alloc_set(1, i));
    rc = cmn_form_create(&form1);
    ASSERT_EQ(CMN_SUCCESS, cmn_mock_alloc_set(0, 0));
    if (rc == CMN_SUCCESS) {
      ASSERT_EQ(CMN_SUCCESS, cmn_form_destroy(&form1));
      break;
    }
    ASSERT_EQ(CMN_ERR_NOMEM, rc);
  }

  for (i = 0; i < 16; ++i) {
    cmn_error_e rc;
    ASSERT_EQ(CMN_SUCCESS, cmn_mock_alloc_set(1, i));
    rc = cmn_wizard_create(&wizard);
    ASSERT_EQ(CMN_SUCCESS, cmn_mock_alloc_set(0, 0));
    if (rc == CMN_SUCCESS) {
      ASSERT_EQ(CMN_SUCCESS, cmn_wizard_destroy(&wizard));
      break;
    }
    ASSERT_EQ(CMN_ERR_NOMEM, rc);
  }

  ASSERT_EQ(CMN_SUCCESS, cmn_form_create(&form1));
  ASSERT_EQ(CMN_SUCCESS, cmn_wizard_create(&wizard));

  /* OOM across named input, checkbox, slider, array, and wizard page */
  for (i = 0; i < 24; ++i) {
    cmn_error_e rc;
    ASSERT_EQ(CMN_SUCCESS, cmn_mock_alloc_set(1, i));
    rc = cmn_form_add_named_input(form1, "oom_in", tbs[0], validator_not_empty,
                                  NULL, &fld);
    ASSERT_EQ(CMN_SUCCESS, cmn_mock_alloc_set(0, 0));
    if (rc == CMN_SUCCESS) {
      break;
    }
    ASSERT_EQ(CMN_ERR_NOMEM, rc);
  }

  for (i = 0; i < 24; ++i) {
    cmn_error_e rc;
    ASSERT_EQ(CMN_SUCCESS, cmn_mock_alloc_set(1, i));
    rc = cmn_form_add_checkbox(form1, "oom_cb", cb, CMN_TRUE, &fld);
    ASSERT_EQ(CMN_SUCCESS, cmn_mock_alloc_set(0, 0));
    if (rc == CMN_SUCCESS) {
      break;
    }
    ASSERT_EQ(CMN_ERR_NOMEM, rc);
  }

  for (i = 0; i < 24; ++i) {
    cmn_error_e rc;
    ASSERT_EQ(CMN_SUCCESS, cmn_mock_alloc_set(1, i));
    rc = cmn_form_add_slider(form1, "oom_sl", sl, 0.0, 1.0, &fld);
    ASSERT_EQ(CMN_SUCCESS, cmn_mock_alloc_set(0, 0));
    if (rc == CMN_SUCCESS) {
      break;
    }
    ASSERT_EQ(CMN_ERR_NOMEM, rc);
  }

  for (i = 0; i < 24; ++i) {
    cmn_error_e rc;
    ASSERT_EQ(CMN_SUCCESS, cmn_mock_alloc_set(1, i));
    rc = cmn_form_add_array(form1, "oom_arr", &arr);
    ASSERT_EQ(CMN_SUCCESS, cmn_mock_alloc_set(0, 0));
    if (rc == CMN_SUCCESS) {
      break;
    }
    ASSERT_EQ(CMN_ERR_NOMEM, rc);
  }
  /* Duplicate array name returns CMN_ERR_CONFLICT */
  ASSERT_EQ(CMN_ERR_CONFLICT, cmn_form_add_array(form1, "oom_arr", &arr));

  /* Duplicate control name on input, checkbox, slider returns CMN_ERR_CONFLICT
   */
  ASSERT_EQ(CMN_ERR_CONFLICT, cmn_form_add_named_input(form1, "oom_in", tbs[1],
                                                       NULL, NULL, NULL));
  ASSERT_EQ(CMN_ERR_CONFLICT,
            cmn_form_add_checkbox(form1, "oom_cb", cb, CMN_FALSE, NULL));
  ASSERT_EQ(CMN_ERR_CONFLICT,
            cmn_form_add_slider(form1, "oom_sl", sl, 0.0, 1.0, NULL));

  for (i = 0; i < 32; ++i) {
    cmn_error_e rc;
    ASSERT_EQ(CMN_SUCCESS, cmn_mock_alloc_set(1, i));
    rc = cmn_wizard_add_page(wizard, form1);
    ASSERT_EQ(CMN_SUCCESS, cmn_mock_alloc_set(0, 0));
    if (rc == CMN_SUCCESS) {
      break;
    }
    ASSERT_EQ(CMN_ERR_NOMEM, rc);
  }

  ASSERT_EQ(CMN_SUCCESS, cmn_wizard_destroy(&wizard));
  ASSERT_EQ(CMN_SUCCESS, cmn_form_destroy(&form1));

  /* MAX_FORM_INPUTS = 32 across add_input / checkbox / slider, and CVA slots =
   * 64 */
  ASSERT_EQ(CMN_SUCCESS, cmn_form_create(&form1));
  ASSERT_EQ(CMN_SUCCESS, cmn_form_create(&form2));
  ASSERT_EQ(CMN_SUCCESS, cmn_form_create(&form3));
  ASSERT_EQ(CMN_SUCCESS, cmn_wizard_create(&wizard));

  for (i = 0; i < 32; i++) {
    ASSERT_EQ(CMN_SUCCESS,
              cmn_form_add_input(form1, tbs[i], validator_not_empty, NULL));
  }
  ASSERT_EQ(CMN_ERR_NOMEM,
            cmn_form_add_input(form1, tbs[32], validator_not_empty, NULL));
  ASSERT_EQ(CMN_ERR_NOMEM,
            cmn_form_add_checkbox(form1, "full_cb", cb, CMN_FALSE, NULL));
  ASSERT_EQ(CMN_ERR_NOMEM,
            cmn_form_add_slider(form1, "full_sl", sl, 0.0, 1.0, NULL));

  /* Fill remaining 32 CVA slots in form2 (total 64 slots occupied) */
  for (i = 32; i < 64; i++) {
    ASSERT_EQ(CMN_SUCCESS,
              cmn_form_add_input(form2, tbs[i], validator_not_empty, NULL));
  }
  /* 65th concurrent CVA slot returns CMN_ERR_NOMEM */
  ASSERT_EQ(CMN_ERR_NOMEM, cmn_form_add_input(form3, tbs[64], NULL, NULL));
  {
    cfc_cva_t full_cva;
    ASSERT_EQ(CMN_SUCCESS, cmn_textbox_get_cva(tbs[64], &full_cva));
    ASSERT_EQ(CFC_ERR_NOMEM, full_cva.register_on_touched_fn(
                                 tbs[64], (cfc_cva_touch_cb)1, NULL));
  }
  ASSERT_EQ(CMN_ERR_NOMEM,
            cmn_form_add_checkbox(form3, "cva_full_cb", cb, CMN_FALSE, NULL));
  ASSERT_EQ(CMN_ERR_NOMEM,
            cmn_form_add_slider(form3, "cva_full_sl", sl, 0.0, 1.0, NULL));

  for (i = 0; i < 16; i++) {
    ASSERT_EQ(CMN_SUCCESS, cmn_wizard_add_page(wizard, form1));
  }
  ASSERT_EQ(CMN_ERR_NOMEM, cmn_wizard_add_page(wizard, form1));

  ASSERT_EQ(CMN_SUCCESS, cmn_wizard_destroy(&wizard));
  ASSERT_EQ(CMN_SUCCESS, cmn_form_destroy(&form3));
  ASSERT_EQ(CMN_SUCCESS, cmn_form_destroy(&form2));
  ASSERT_EQ(CMN_SUCCESS, cmn_form_destroy(&form1));
  ASSERT_EQ(CMN_SUCCESS, cmn_slider_destroy(&sl));
  ASSERT_EQ(CMN_SUCCESS, cmn_checkbox_destroy(&cb));
  for (i = 0; i < 65; i++) {
    ASSERT_EQ(CMN_SUCCESS, cmn_textbox_destroy(&tbs[i]));
  }
  PASS();
}

/** @brief No-op CVA change callback for partial slot branch testing. */
static cfc_error_e dummy_cva_change_cb(cfc_signal_payload_u new_val,
                                       void *userdata) {
  int zero = ((new_val.i32_val == 0) + (userdata == NULL)) * 0;
  return (cfc_error_e)((int)CFC_OK + zero);
}

/** @brief No-op CVA touch callback for partial slot branch testing. */
static cfc_error_e dummy_cva_touch_cb(void *userdata) {
  int zero = (userdata == NULL) * 0;
  return (cfc_error_e)((int)CFC_OK + zero);
}

/**
 * @brief Tests native widget `cfc_cva_t` (`textbox`, `checkbox`, `slider`),
 * touched/disabled propagation, widget-before-control teardown safety, and
 * `cmn_form_validate_orm_meta`.
 * @return Greatest test result code.
 */
TEST test_form_cva_and_orm_validation(void) {
  cmn_form_t *form = NULL;
  cfc_form_group_t *grp = NULL;
  cmn_form_field_t *f_tb = NULL;
  cmn_form_field_t *f_cb = NULL;
  cmn_form_field_t *f_sl = NULL;
  cfc_form_control_t *c_tb = NULL;
  cfc_form_control_t *c_cb = NULL;
  cfc_form_control_t *c_sl = NULL;
  cmn_textbox_t *tb = NULL;
  cmn_textbox_t *tb_early = NULL;
  cmn_checkbox_t *cb = NULL;
  cmn_checkbox_t *cb_opt = NULL;
  cmn_slider_t *sl = NULL;
  cmn_slider_t *sl_opt = NULL;
  cmn_button_t *btn = NULL;
  cfc_cva_t cva;
  cfc_signal_payload_u sval;
  cfc_bool_e touched = CFC_FALSE;
  cmn_bool_t enabled = CMN_TRUE;
  cmn_check_state_e cstate = CMN_CHECK_OFF;
  double sl_val = 0.0;
  const char *tb_text = NULL;
  int is_valid = 0;

  struct orm_user_s {
    int32_t id;
    char *username;
    unsigned char accepted;
  };
  c_orm_table_meta_t meta;
  c_orm_column_meta_t cols[3];
  c_orm_table_meta_t bad_meta;

  ASSERT_EQ(CMN_SUCCESS, cmn_textbox_create(&tb));
  ASSERT_EQ(CMN_SUCCESS, cmn_textbox_create(&tb_early));
  ASSERT_EQ(CMN_SUCCESS, cmn_checkbox_create(&cb));
  ASSERT_EQ(CMN_SUCCESS, cmn_checkbox_create(&cb_opt));
  ASSERT_EQ(CMN_SUCCESS, cmn_slider_create(&sl));
  ASSERT_EQ(CMN_SUCCESS, cmn_slider_create(&sl_opt));
  ASSERT_EQ(CMN_SUCCESS, cmn_button_create(&btn));

  /* Unbound notifications succeed cleanly as no-ops */
  ASSERT_EQ(CMN_SUCCESS, cmn_textbox_notify_change(tb));
  ASSERT_EQ(CMN_SUCCESS, cmn_widget_notify_touched(tb));
  ASSERT_EQ(CMN_ERR_INVAL, cmn_widget_notify_touched(NULL));

  /* Direct CVA checks (NULL, wrong widget kind, NULL str_val write, callbacks)
   */
  ASSERT_EQ(CMN_ERR_INVAL, cmn_textbox_get_cva(NULL, &cva));
  ASSERT_EQ(CMN_ERR_INVAL, cmn_textbox_get_cva(tb, NULL));
  ASSERT_EQ(CMN_ERR_INVAL, cmn_textbox_get_cva((cmn_textbox_t *)btn, &cva));
  ASSERT_EQ(CMN_ERR_INVAL, cmn_checkbox_get_cva((cmn_checkbox_t *)btn, &cva));
  ASSERT_EQ(CMN_ERR_INVAL, cmn_slider_get_cva((cmn_slider_t *)btn, &cva));

  ASSERT_EQ(CMN_SUCCESS, cmn_textbox_get_cva(tb, &cva));
  memset(&sval, 0, sizeof(sval));
  sval.str_val = NULL;
  ASSERT_EQ(CFC_OK, cva.write_value_fn(tb, sval));
  ASSERT_EQ(CFC_ERR_INVAL,
            cva.register_on_change_fn(
                NULL,
                cva.register_on_change_fn != NULL ? (cfc_cva_change_cb)1 : NULL,
                NULL));
  ASSERT_EQ(CFC_ERR_INVAL,
            cva.register_on_touched_fn(NULL, (cfc_cva_touch_cb)1, NULL));

  /* Partial CVA registration/unregistration slot states */
  ASSERT_EQ(CFC_OK, cva.register_on_change_fn(tb, dummy_cva_change_cb, NULL));
  ASSERT_EQ(CMN_SUCCESS, cmn_widget_notify_touched(tb));
  ASSERT_EQ(CFC_OK, cva.register_on_touched_fn(tb, dummy_cva_touch_cb, NULL));
  ASSERT_EQ(CFC_OK, cva.register_on_touched_fn(tb, NULL, NULL));
  ASSERT_EQ(CFC_OK, cva.register_on_touched_fn(tb, dummy_cva_touch_cb, NULL));
  ASSERT_EQ(CFC_OK, cva.register_on_change_fn(tb, NULL, NULL));
  ASSERT_EQ(CMN_SUCCESS, cmn_textbox_notify_change(tb));
  ASSERT_EQ(CFC_OK, cva.register_on_touched_fn(tb, NULL, NULL));
  ASSERT_EQ(CFC_OK, cva.register_on_change_fn(tb, NULL, NULL));
  ASSERT_EQ(CFC_OK, cva.register_on_touched_fn(tb, NULL, NULL));

  /* Bind checkbox (initially ON), optional checkbox (OFF), slider, textbox */
  ASSERT_EQ(CMN_SUCCESS, cmn_checkbox_set_state(cb, CMN_CHECK_ON));
  ASSERT_EQ(CMN_SUCCESS, cmn_slider_set_value(sl, 0.5));
  ASSERT_EQ(CMN_SUCCESS, cmn_form_create(&form));
  ASSERT_EQ(CMN_SUCCESS, cmn_form_get_cfc_group(form, &grp));
  ASSERT(grp != NULL);

  ASSERT_EQ(CMN_SUCCESS,
            cmn_form_add_named_input(form, "username", tb, validator_not_empty,
                                     NULL, &f_tb));
  ASSERT_EQ(CMN_SUCCESS,
            cmn_form_add_checkbox(form, "accepted", cb, CMN_TRUE, &f_cb));
  ASSERT_EQ(CMN_SUCCESS,
            cmn_form_add_checkbox(form, "opt_cb", cb_opt, CMN_FALSE, NULL));
  ASSERT_EQ(CMN_SUCCESS,
            cmn_form_add_slider(form, "volume", sl, 0.2, 0.8, &f_sl));
  ASSERT_EQ(CMN_SUCCESS,
            cmn_form_add_slider(form, "opt_sl", sl_opt, 0.0, 1.0, NULL));
  ASSERT_EQ(CMN_SUCCESS, cmn_form_add_named_input(form, "early", tb_early, NULL,
                                                  NULL, NULL));

  ASSERT_EQ(CMN_SUCCESS, cmn_form_field_get_control(f_tb, &c_tb));
  ASSERT_EQ(CMN_SUCCESS, cmn_form_field_get_control(f_cb, &c_cb));
  ASSERT_EQ(CMN_SUCCESS, cmn_form_field_get_control(f_sl, &c_sl));

  /* Model -> View updates via cfc_form_control_set_value */
  {
    char alice_buf[] = "alice";
    memset(&sval, 0, sizeof(sval));
    sval.str_val = alice_buf;
    ASSERT_EQ(CFC_OK, cfc_form_control_set_value(c_tb, sval));
  }
  ASSERT_EQ(CMN_SUCCESS, cmn_textbox_get_text(tb, &tb_text));
  ASSERT_STR_EQ("alice", tb_text);

  memset(&sval, 0, sizeof(sval));
  sval.bool_val = CFC_FALSE;
  ASSERT_EQ(CFC_OK, cfc_form_control_set_value(c_cb, sval));
  ASSERT_EQ(CMN_SUCCESS, cmn_checkbox_get_state(cb, &cstate));
  ASSERT_EQ(CMN_CHECK_OFF, cstate);

  memset(&sval, 0, sizeof(sval));
  sval.f64_val = 0.75;
  ASSERT_EQ(CFC_OK, cfc_form_control_set_value(c_sl, sval));
  ASSERT_EQ(CMN_SUCCESS, cmn_slider_get_value(sl, &sl_val));
  ASSERT_IN_RANGE(0.75, sl_val, 0.0001);

  /* View -> Model updates via native widget triggers & touch/disable */
  ASSERT_EQ(CMN_SUCCESS, cmn_checkbox_trigger_toggle(cb));
  ASSERT_EQ(CMN_SUCCESS, cmn_slider_set_value(sl, 0.1));
  ASSERT_EQ(CMN_SUCCESS, cmn_slider_trigger_moved(sl));
  /* Slider 0.1 < 0.2 -> form invalid */
  ASSERT_EQ(CMN_SUCCESS, cmn_form_validate(form, &is_valid));
  ASSERT_EQ(0, is_valid);

  ASSERT_EQ(CMN_SUCCESS, cmn_slider_set_value(sl, 0.6));
  ASSERT_EQ(CMN_SUCCESS, cmn_slider_trigger_moved(sl));
  ASSERT_EQ(CMN_SUCCESS, cmn_form_validate(form, &is_valid));
  ASSERT_EQ(1, is_valid);

  ASSERT_EQ(CMN_SUCCESS, cmn_widget_notify_touched(tb));
  ASSERT_EQ(CFC_OK, cfc_form_control_is_touched(c_tb, &touched));
  ASSERT_EQ(CFC_TRUE, touched);

  ASSERT_EQ(CFC_OK, cfc_form_control_disable(c_tb));
  ASSERT_EQ(CMN_SUCCESS, cmn_widget_get_enabled(tb, &enabled));
  ASSERT_EQ(CMN_FALSE, enabled);
  ASSERT_EQ(CFC_OK, cfc_form_control_enable(c_tb));
  ASSERT_EQ(CMN_SUCCESS, cmn_widget_get_enabled(tb, &enabled));
  ASSERT_EQ(CMN_TRUE, enabled);

  /* c-orm table metadata validation */
  memset(&meta, 0, sizeof(meta));
  memset(cols, 0, sizeof(cols));
  cols[0].name = "id";
  cols[0].type = C_ORM_TYPE_INT32;
  cols[0].offset = offsetof(struct orm_user_s, id);
  cols[0].is_pk = 1;
  cols[1].name = "username";
  cols[1].type = C_ORM_TYPE_STRING;
  cols[1].offset = offsetof(struct orm_user_s, username);
  cols[1].is_nullable = 0;
  cols[2].name = "accepted";
  cols[2].type = C_ORM_TYPE_BOOL;
  cols[2].offset = offsetof(struct orm_user_s, accepted);

  meta.name = "users";
  meta.columns = cols;
  meta.num_columns = 3u;
  meta.struct_size = sizeof(struct orm_user_s);

  ASSERT_EQ(CMN_SUCCESS, cmn_form_validate_orm_meta(form, &meta, &is_valid));
  ASSERT_EQ(1, is_valid);

  ASSERT_EQ(CMN_SUCCESS, cmn_textbox_set_text(tb, ""));
  ASSERT_EQ(CMN_SUCCESS, cmn_form_validate_orm_meta(form, &meta, &is_valid));
  ASSERT_EQ(0, is_valid);

  ASSERT_EQ(CMN_SUCCESS, cmn_mock_textbox_get_text_set(1));
  ASSERT_EQ(CMN_ERR_IO, cmn_form_validate_orm_meta(form, &meta, &is_valid));
  ASSERT_EQ(CMN_ERR_IO, cmn_textbox_notify_change(tb));
  ASSERT_EQ(CMN_ERR_IO,
            cmn_form_add_named_input(form, "fail_get", tb, NULL, NULL, NULL));
  ASSERT_EQ(CMN_SUCCESS, cmn_mock_textbox_get_text_set(0));

  memset(&bad_meta, 0, sizeof(bad_meta));
  ASSERT_EQ(CMN_ERR_INVAL,
            cmn_form_validate_orm_meta(form, &bad_meta, &is_valid));

  /* Destroy tb_early BEFORE cmn_form_destroy (ASan lifecycle safety check) */
  ASSERT_EQ(CMN_SUCCESS, cmn_textbox_destroy(&tb_early));

  ASSERT_EQ(CMN_SUCCESS, cmn_form_destroy(&form));
  ASSERT_EQ(CMN_SUCCESS, cmn_button_destroy(&btn));
  ASSERT_EQ(CMN_SUCCESS, cmn_slider_destroy(&sl_opt));
  ASSERT_EQ(CMN_SUCCESS, cmn_slider_destroy(&sl));
  ASSERT_EQ(CMN_SUCCESS, cmn_checkbox_destroy(&cb_opt));
  ASSERT_EQ(CMN_SUCCESS, cmn_checkbox_destroy(&cb));
  ASSERT_EQ(CMN_SUCCESS, cmn_textbox_destroy(&tb));
  PASS();
}

/**
 * @brief Tests validator error percolation in `cmn_form_validate` and
 * `cmn_wizard_next`.
 * @return Greatest test result code.
 */
TEST test_form_validate_errors(void) {
  cmn_form_t *form1 = NULL;
  cmn_wizard_t *wizard = NULL;
  cfc_wizard_t *cfc_wiz = NULL;
  cmn_textbox_t *tb1 = NULL;
  int is_valid = 0;

  ASSERT_EQ(CMN_SUCCESS, cmn_textbox_create(&tb1));
  ASSERT_EQ(CMN_SUCCESS, cmn_form_create(&form1));
  ASSERT_EQ(CMN_SUCCESS, cmn_form_add_input(form1, tb1, validator_error, NULL));

  ASSERT_EQ(CMN_ERR_IO, cmn_form_validate(form1, &is_valid));

  ASSERT_EQ(CMN_SUCCESS, cmn_wizard_create(&wizard));
  ASSERT_EQ(CMN_SUCCESS, cmn_wizard_get_cfc(wizard, &cfc_wiz));
  ASSERT(cfc_wiz != NULL);
  ASSERT_EQ(CMN_SUCCESS, cmn_wizard_add_page(wizard, form1));
  ASSERT_EQ(CMN_SUCCESS, cmn_wizard_add_page(wizard, form1));
  ASSERT_EQ(CMN_ERR_IO, cmn_wizard_next(wizard));

  ASSERT_EQ(CMN_SUCCESS, cmn_wizard_destroy(&wizard));
  ASSERT_EQ(CMN_SUCCESS, cmn_form_destroy(&form1));
  ASSERT_EQ(CMN_SUCCESS, cmn_textbox_destroy(&tb1));
  PASS();
}

/**
 * @brief Tests form validation, error message storage
 * (`cmn_form_get_input_error`), and wizard page validation gating.
 * @return Greatest test result code.
 */
TEST test_form_validation(void) {
  cmn_form_t *form1 = NULL;
  cmn_form_t *form2 = NULL;
  cmn_form_t *cur_page = NULL;
  cmn_wizard_t *wizard = NULL;
  cmn_textbox_t *tb1 = NULL;
  cmn_textbox_t *tb2 = NULL;
  cmn_textbox_t *tb_unregistered = NULL;
  const char *err_msg = NULL;
  int is_valid = 0;

  ASSERT_EQ(CMN_SUCCESS, cmn_textbox_create(&tb1));
  ASSERT_EQ(CMN_SUCCESS, cmn_textbox_create(&tb2));
  ASSERT_EQ(CMN_SUCCESS, cmn_textbox_create(&tb_unregistered));
  ASSERT_EQ(CMN_SUCCESS, cmn_form_create(&form1));
  ASSERT_EQ(CMN_SUCCESS, cmn_form_create(&form2));

  ASSERT_EQ(CMN_SUCCESS,
            cmn_form_add_input(form1, tb1, validator_not_empty, NULL));
  ASSERT_EQ(CMN_SUCCESS, cmn_form_add_input(form1, tb2, NULL, NULL));
  ASSERT_EQ(CMN_SUCCESS,
            cmn_form_add_input(form2, tb2, validator_not_empty, NULL));

  /* form1 tb1 is empty, should be invalid and populate error message */
  ASSERT_EQ(CMN_SUCCESS, cmn_form_validate(form1, &is_valid));
  ASSERT_EQ(0, is_valid);
  ASSERT_EQ(CMN_SUCCESS, cmn_form_get_input_error(form1, tb1, &err_msg));
  ASSERT_STR_EQ("Field cannot be empty", err_msg);
  ASSERT_EQ(CMN_ERR_NOT_FOUND,
            cmn_form_get_input_error(form1, tb_unregistered, &err_msg));

  /* Populate tb1 and re-validate */
  ASSERT_EQ(CMN_SUCCESS, cmn_textbox_set_text(tb1, "valid_user"));
  ASSERT_EQ(CMN_SUCCESS, cmn_form_validate(form1, &is_valid));
  ASSERT_EQ(1, is_valid);
  ASSERT_EQ(CMN_SUCCESS, cmn_form_get_input_error(form1, tb1, &err_msg));
  ASSERT_EQ((const char *)NULL, err_msg);

  /* Reset tb1 to empty to test wizard gating */
  ASSERT_EQ(CMN_SUCCESS, cmn_textbox_set_text(tb1, ""));

  ASSERT_EQ(CMN_SUCCESS, cmn_wizard_create(&wizard));
  ASSERT_EQ(CMN_ERR_NOT_FOUND, cmn_wizard_get_current_page(wizard, &cur_page));
  ASSERT_EQ(CMN_ERR_INVAL, cmn_wizard_next(wizard));
  ASSERT_EQ(CMN_ERR_INVAL, cmn_wizard_prev(wizard));

  ASSERT_EQ(CMN_SUCCESS, cmn_wizard_add_page(wizard, form1));
  ASSERT_EQ(CMN_SUCCESS, cmn_wizard_add_page(wizard, form2));

  ASSERT_EQ(CMN_SUCCESS, cmn_wizard_get_current_page(wizard, &cur_page));
  ASSERT_EQ(form1, cur_page);

  /* Without text, form1 is invalid, so next fails */
  ASSERT_EQ(CMN_ERR_INVAL, cmn_wizard_next(wizard));
  ASSERT_EQ(CMN_SUCCESS, cmn_wizard_get_current_page(wizard, &cur_page));
  ASSERT_EQ(form1, cur_page);

  ASSERT_EQ(CMN_ERR_INVAL, cmn_wizard_prev(wizard));

  ASSERT_EQ(CMN_SUCCESS, cmn_wizard_destroy(&wizard));
  ASSERT_EQ(CMN_SUCCESS, cmn_form_destroy(&form1));
  ASSERT_EQ(CMN_SUCCESS, cmn_form_destroy(&form2));
  ASSERT_EQ(CMN_SUCCESS, cmn_textbox_destroy(&tb_unregistered));
  ASSERT_EQ(CMN_SUCCESS, cmn_textbox_destroy(&tb1));
  ASSERT_EQ(CMN_SUCCESS, cmn_textbox_destroy(&tb2));

  PASS();
}

/**
 * @brief Tests `cmn_form_validate` when `cmn_textbox_get_text` fails.
 * @return Greatest test result code.
 */
TEST test_form_validate_get_text_error(void) {
  cmn_form_t *form1 = NULL;
  cmn_textbox_t *tb1 = NULL;
  int is_valid = 0;

  ASSERT_EQ(CMN_SUCCESS, cmn_textbox_create(&tb1));
  ASSERT_EQ(CMN_SUCCESS, cmn_form_create(&form1));
  ASSERT_EQ(CMN_SUCCESS,
            cmn_form_add_input(form1, tb1, validator_not_empty, NULL));

  ASSERT_EQ(CMN_SUCCESS, cmn_mock_textbox_get_text_set(1));
  ASSERT_EQ(CMN_ERR_IO, cmn_form_validate(form1, &is_valid));
  ASSERT_EQ(CMN_SUCCESS, cmn_mock_textbox_get_text_set(0));

  ASSERT_EQ(CMN_SUCCESS, cmn_form_destroy(&form1));
  ASSERT_EQ(CMN_SUCCESS, cmn_textbox_destroy(&tb1));
  PASS();
}

/**
 * @brief Validator that always succeeds.
 * @param val Unused input text.
 * @param userdata Unused user data.
 * @param out_is_valid Output validity flag set to 1.
 * @param out_err_msg Unused error message.
 * @return CMN_SUCCESS on success.
 */
static cmn_error_e validator_always_valid(const char *val, void *userdata,
                                          int *out_is_valid,
                                          char **out_err_msg) {
  if (out_err_msg != NULL) {
    *out_err_msg = (char *)userdata;
  }
  *out_is_valid = (val != NULL) ? 1 : 2;
  return CMN_SUCCESS;
}

/**
 * @brief Tests `cmn_wizard_next`, `cmn_wizard_prev`, and
 * `cmn_wizard_get_current_page`.
 * @return Greatest test result code.
 */
TEST test_form_wizard_navigation(void) {
  cmn_form_t *form1 = NULL;
  cmn_form_t *form2 = NULL;
  cmn_form_t *cur_page = NULL;
  cmn_wizard_t *wizard = NULL;
  cmn_textbox_t *tb1 = NULL;

  ASSERT_EQ(CMN_SUCCESS, cmn_textbox_create(&tb1));
  ASSERT_EQ(CMN_SUCCESS, cmn_form_create(&form1));
  ASSERT_EQ(CMN_SUCCESS, cmn_form_create(&form2));
  ASSERT_EQ(CMN_SUCCESS,
            cmn_form_add_input(form1, tb1, validator_always_valid, NULL));

  ASSERT_EQ(CMN_SUCCESS, cmn_wizard_create(&wizard));
  ASSERT_EQ(CMN_SUCCESS, cmn_wizard_add_page(wizard, form1));
  ASSERT_EQ(CMN_SUCCESS, cmn_wizard_add_page(wizard, form2));

  ASSERT_EQ(CMN_SUCCESS, cmn_wizard_next(wizard));
  ASSERT_EQ(CMN_SUCCESS, cmn_wizard_get_current_page(wizard, &cur_page));
  ASSERT_EQ(form2, cur_page);

  /* Already on last page */
  ASSERT_EQ(CMN_ERR_INVAL, cmn_wizard_next(wizard));

  /* Prev returns to form1 */
  ASSERT_EQ(CMN_SUCCESS, cmn_wizard_prev(wizard));
  ASSERT_EQ(CMN_SUCCESS, cmn_wizard_get_current_page(wizard, &cur_page));
  ASSERT_EQ(form1, cur_page);

  ASSERT_EQ(CMN_SUCCESS, cmn_wizard_destroy(&wizard));
  ASSERT_EQ(CMN_SUCCESS, cmn_form_destroy(&form1));
  ASSERT_EQ(CMN_SUCCESS, cmn_form_destroy(&form2));
  ASSERT_EQ(CMN_SUCCESS, cmn_textbox_destroy(&tb1));
  PASS();
}

/**
 * @brief Tests NULL and invalid argument checks across all form, CVA, and
 * wizard APIs.
 * @return Greatest test result code.
 */
TEST test_form_nulls(void) {
  cmn_form_t *form = NULL;
  cmn_form_t *cur_page = NULL;
  cfc_form_group_t *grp = NULL;
  cfc_form_control_t *ctrl = NULL;
  cfc_form_array_t *arr = NULL;
  cmn_form_field_t *fld = NULL;
  cmn_wizard_t *wizard = NULL;
  cfc_wizard_t *cfc_wiz = NULL;
  cmn_textbox_t *tb = NULL;
  cmn_checkbox_t *cb = NULL;
  cmn_slider_t *sl = NULL;
  c_orm_table_meta_t dummy_meta;
  const char *err_msg = NULL;
  int is_valid = 0;
  int delay_ms = 0;

  memset(&dummy_meta, 0, sizeof(dummy_meta));

  ASSERT_EQ(CMN_SUCCESS, cmn_form_create(&form));
  ASSERT_EQ(CMN_SUCCESS, cmn_wizard_create(&wizard));
  ASSERT_EQ(CMN_SUCCESS, cmn_textbox_create(&tb));
  ASSERT_EQ(CMN_SUCCESS, cmn_checkbox_create(&cb));
  ASSERT_EQ(CMN_SUCCESS, cmn_slider_create(&sl));

  ASSERT_EQ(CMN_ERR_INVAL, cmn_form_create(NULL));

  ASSERT_EQ(CMN_ERR_INVAL,
            cmn_form_add_input(NULL, tb, validator_not_empty, NULL));
  ASSERT_EQ(CMN_ERR_INVAL,
            cmn_form_add_input(form, NULL, validator_not_empty, NULL));

  ASSERT_EQ(CMN_ERR_INVAL,
            cmn_form_add_named_input(NULL, "k", tb, NULL, NULL, NULL));
  ASSERT_EQ(CMN_ERR_INVAL,
            cmn_form_add_named_input(form, NULL, tb, NULL, NULL, NULL));
  ASSERT_EQ(CMN_ERR_INVAL,
            cmn_form_add_named_input(form, "", tb, NULL, NULL, NULL));
  ASSERT_EQ(CMN_ERR_INVAL,
            cmn_form_add_named_input(form, "k", NULL, NULL, NULL, NULL));

  ASSERT_EQ(CMN_ERR_INVAL,
            cmn_form_add_checkbox(NULL, "k", cb, CMN_FALSE, NULL));
  ASSERT_EQ(CMN_ERR_INVAL,
            cmn_form_add_checkbox(form, NULL, cb, CMN_FALSE, NULL));
  ASSERT_EQ(CMN_ERR_INVAL,
            cmn_form_add_checkbox(form, "", cb, CMN_FALSE, NULL));
  ASSERT_EQ(CMN_ERR_INVAL,
            cmn_form_add_checkbox(form, "k", NULL, CMN_FALSE, NULL));

  ASSERT_EQ(CMN_ERR_INVAL, cmn_form_add_slider(NULL, "k", sl, 0.0, 1.0, NULL));
  ASSERT_EQ(CMN_ERR_INVAL, cmn_form_add_slider(form, NULL, sl, 0.0, 1.0, NULL));
  ASSERT_EQ(CMN_ERR_INVAL, cmn_form_add_slider(form, "", sl, 0.0, 1.0, NULL));
  ASSERT_EQ(CMN_ERR_INVAL, cmn_form_add_slider(form, "k", sl, 0.9, 0.2, NULL));
  ASSERT_EQ(CMN_ERR_INVAL,
            cmn_form_add_slider(form, "k", NULL, 0.0, 1.0, NULL));

  ASSERT_EQ(CMN_ERR_INVAL, cmn_form_add_array(NULL, "k", &arr));
  ASSERT_EQ(CMN_ERR_INVAL, cmn_form_add_array(form, NULL, &arr));
  ASSERT_EQ(CMN_ERR_INVAL, cmn_form_add_array(form, "", &arr));
  ASSERT_EQ(CMN_ERR_INVAL, cmn_form_add_array(form, "k", NULL));

  ASSERT_EQ(CMN_ERR_INVAL, cmn_form_field_get_control(NULL, &ctrl));
  ASSERT_EQ(CMN_SUCCESS,
            cmn_form_add_named_input(form, "f0", tb, NULL, NULL, &fld));
  ASSERT_EQ(CMN_ERR_INVAL, cmn_form_field_get_control(fld, NULL));

  ASSERT_EQ(CMN_ERR_INVAL, cmn_form_get_cfc_group(NULL, &grp));
  ASSERT_EQ(CMN_ERR_INVAL, cmn_form_get_cfc_group(form, NULL));

  ASSERT_EQ(CMN_ERR_INVAL, cmn_form_set_debounce(NULL, tb, 500));
  ASSERT_EQ(CMN_ERR_INVAL, cmn_form_set_debounce(form, NULL, 500));
  ASSERT_EQ(CMN_ERR_INVAL, cmn_form_set_debounce(form, tb, -1));
  ASSERT_EQ(CMN_ERR_INVAL, cmn_form_tick(NULL, 100u));

  ASSERT_EQ(CMN_ERR_INVAL, cmn_form_get_input_debounce(NULL, tb, &delay_ms));
  ASSERT_EQ(CMN_ERR_INVAL, cmn_form_get_input_debounce(form, NULL, &delay_ms));
  ASSERT_EQ(CMN_ERR_INVAL, cmn_form_get_input_debounce(form, tb, NULL));

  ASSERT_EQ(CMN_ERR_INVAL, cmn_form_get_input_error(NULL, tb, &err_msg));
  ASSERT_EQ(CMN_ERR_INVAL, cmn_form_get_input_error(form, NULL, &err_msg));
  ASSERT_EQ(CMN_ERR_INVAL, cmn_form_get_input_error(form, tb, NULL));

  ASSERT_EQ(CMN_ERR_INVAL, cmn_form_validate(NULL, &is_valid));
  ASSERT_EQ(CMN_ERR_INVAL, cmn_form_validate(form, NULL));

  ASSERT_EQ(CMN_ERR_INVAL,
            cmn_form_validate_orm_meta(NULL, &dummy_meta, &is_valid));
  ASSERT_EQ(CMN_ERR_INVAL, cmn_form_validate_orm_meta(form, NULL, &is_valid));
  ASSERT_EQ(CMN_ERR_INVAL, cmn_form_validate_orm_meta(form, &dummy_meta, NULL));

  ASSERT_EQ(CMN_ERR_INVAL, cmn_form_destroy(NULL));
  {
    cmn_form_t *null_form = NULL;
    ASSERT_EQ(CMN_ERR_INVAL, cmn_form_destroy(&null_form));
  }

  ASSERT_EQ(CMN_ERR_INVAL, cmn_wizard_create(NULL));

  ASSERT_EQ(CMN_ERR_INVAL, cmn_wizard_add_page(NULL, form));
  ASSERT_EQ(CMN_ERR_INVAL, cmn_wizard_add_page(wizard, NULL));

  ASSERT_EQ(CMN_ERR_INVAL, cmn_wizard_get_current_page(NULL, &cur_page));
  ASSERT_EQ(CMN_ERR_INVAL, cmn_wizard_get_current_page(wizard, NULL));

  ASSERT_EQ(CMN_ERR_INVAL, cmn_wizard_next(NULL));
  ASSERT_EQ(CMN_ERR_INVAL, cmn_wizard_prev(NULL));
  ASSERT_EQ(CMN_ERR_INVAL, cmn_wizard_get_cfc(NULL, &cfc_wiz));
  ASSERT_EQ(CMN_ERR_INVAL, cmn_wizard_get_cfc(wizard, NULL));

  ASSERT_EQ(CMN_ERR_INVAL, cmn_wizard_destroy(NULL));
  {
    cmn_wizard_t *null_wiz = NULL;
    ASSERT_EQ(CMN_ERR_INVAL, cmn_wizard_destroy(&null_wiz));
  }

  ASSERT_EQ(CMN_SUCCESS, cmn_form_destroy(&form));
  ASSERT_EQ(CMN_SUCCESS, cmn_wizard_destroy(&wizard));
  ASSERT_EQ(CMN_SUCCESS, cmn_slider_destroy(&sl));
  ASSERT_EQ(CMN_SUCCESS, cmn_checkbox_destroy(&cb));
  ASSERT_EQ(CMN_SUCCESS, cmn_textbox_destroy(&tb));
  PASS();
}

/**
 * @brief Verifies `cleanup:` rollback on duplicate field names across
 * `cmn_form_add_named_input`, `cmn_form_add_checkbox`, and
 * `cmn_form_add_slider`.
 * @return Greatest test result code.
 */
TEST test_form_duplicate_field_rollback(void) {
  cmn_form_t *form = NULL;
  cmn_textbox_t *tb1 = NULL;
  cmn_textbox_t *tb2 = NULL;
  cmn_checkbox_t *cb = NULL;
  cmn_slider_t *sl = NULL;
  int is_valid = 0;

  ASSERT_EQ(CMN_SUCCESS, cmn_form_create(&form));
  ASSERT_EQ(CMN_SUCCESS, cmn_textbox_create(&tb1));
  ASSERT_EQ(CMN_SUCCESS, cmn_textbox_create(&tb2));
  ASSERT_EQ(CMN_SUCCESS, cmn_checkbox_create(&cb));
  ASSERT_EQ(CMN_SUCCESS, cmn_slider_create(&sl));

  ASSERT_EQ(CMN_SUCCESS,
            cmn_form_add_named_input(form, "dup_key", tb1, NULL, NULL, NULL));
  ASSERT_EQ(CMN_ERR_CONFLICT,
            cmn_form_add_named_input(form, "dup_key", tb2, NULL, NULL, NULL));
  ASSERT_EQ(CMN_ERR_CONFLICT,
            cmn_form_add_checkbox(form, "dup_key", cb, CMN_TRUE, NULL));
  ASSERT_EQ(CMN_ERR_CONFLICT,
            cmn_form_add_slider(form, "dup_key", sl, 0.0, 1.0, NULL));

  /* Subsequent distinct field names still bind cleanly to the scrubbed slot */
  ASSERT_EQ(CMN_SUCCESS,
            cmn_form_add_named_input(form, "ok_tb", tb2, NULL, NULL, NULL));
  ASSERT_EQ(CMN_SUCCESS,
            cmn_form_add_checkbox(form, "ok_cb", cb, CMN_FALSE, NULL));
  ASSERT_EQ(CMN_SUCCESS,
            cmn_form_add_slider(form, "ok_sl", sl, 0.0, 1.0, NULL));
  ASSERT_EQ(CMN_SUCCESS, cmn_form_validate(form, &is_valid));
  ASSERT_EQ(1, is_valid);

  ASSERT_EQ(CMN_SUCCESS, cmn_form_destroy(&form));
  ASSERT_EQ(CMN_SUCCESS, cmn_slider_destroy(&sl));
  ASSERT_EQ(CMN_SUCCESS, cmn_checkbox_destroy(&cb));
  ASSERT_EQ(CMN_SUCCESS, cmn_textbox_destroy(&tb2));
  ASSERT_EQ(CMN_SUCCESS, cmn_textbox_destroy(&tb1));
  PASS();
}

/**
 * @brief Test suite for form, CVA, and wizard validation.
 */
SUITE(form_suite) {
  RUN_TEST(test_form_nulls);
  RUN_TEST(test_form_validation);
  RUN_TEST(test_form_debounce);
  RUN_TEST(test_form_oom_and_limits);
  RUN_TEST(test_form_cva_and_orm_validation);
  RUN_TEST(test_form_validate_errors);
  RUN_TEST(test_form_validate_get_text_error);
  RUN_TEST(test_form_wizard_navigation);
  RUN_TEST(test_form_duplicate_field_rollback);
}
