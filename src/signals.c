/* clang-format off */
#include <stddef.h>
#include "cmn/memory.h"
#include "cmn/signals.h"
/* clang-format on */

/**
 * @file signals.c
 * @brief Thin type-safe reactive signals, computed values, effects, batching,
 * and state registry wrappers delegating directly to `cfc/signals.h` and
 * `cfc/state_registry.h`.
 */

/**
 * @brief Thin wrapper holding a `cfc_signal_t *` handle.
 */
struct cmn_signal_s {
  cfc_signal_t *cfc_sig; /**< Underlying c-frontend-core signal handle. */
};

/**
 * @brief Thin wrapper adapting `cmn_compute_int_fn` to `cfc_computed_t *`.
 */
struct cmn_computed_s {
  cfc_computed_t *cfc_comp;      /**< Underlying cfc computed handle. */
  cmn_compute_int_fn compute_fn; /**< Registered cmn derivation callback. */
  void *userdata;                /**< User context forwarded to compute_fn. */
};

/**
 * @brief Thin wrapper adapting `cmn_effect_fn` to `cfc_effect_t *`.
 */
struct cmn_effect_s {
  cfc_effect_t *cfc_eff;   /**< Underlying cfc effect handle. */
  cmn_effect_fn effect_fn; /**< Registered cmn effect callback. */
  void *userdata;          /**< User context forwarded to effect_fn. */
};

#ifdef CMN_TESTING
/** @brief Non-zero when signal subsystem init/lock fault injection is armed. */
static int g_cmn_mock_signals_init_fail = 0;

/** @brief Non-zero when signal node unregistration fault injection is armed. */
static int g_cmn_mock_signals_unregister_fail = 0;

/**
 * @brief Sets mock failure state for signal subsystem initialization.
 * @param fail Whether to fail (1) or not (0).
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_mock_signals_init_fail_set(int fail) {
  cfc_mock_mutex_op_e op =
      (fail != 0) ? CFC_MOCK_MUTEX_OP_INIT : CFC_MOCK_MUTEX_OP_NONE;
  g_cmn_mock_signals_init_fail = (fail != 0) ? 1 : 0;
  return cmn_error_map_cfc(cfc_mock_mutex_fail_set(op, 0));
}

/**
 * @brief Sets mock failure state for unregistering a node in signals.
 * @param fail Whether to fail (1) or not (0).
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_mock_signals_unregister_fail_set(int fail) {
  g_cmn_mock_signals_unregister_fail = (fail != 0) ? 1 : 0;
  return CMN_SUCCESS;
}
#endif

/**
 * @brief Allocates a `cmn_signal_t` wrapper around a newly created
 * `cfc_signal_t *`.
 * @param initial_val Initial payload value.
 * @param type Payload type discriminator.
 * @param out_sig Non-NULL output pointer receiving the allocated signal handle.
 * @return CMN_SUCCESS on success, or error code.
 */
static CMN_NO_DISCARD cmn_error_e
cmn_signal_create_typed(cfc_signal_payload_u initial_val,
                        cfc_signal_type_e type, cmn_signal_t **out_sig) {
  cmn_signal_t *wrapper = NULL;
  cmn_error_e rc;
  cfc_error_e cfc_rc;

  if (out_sig == NULL) {
    return CMN_ERR_INVAL;
  }
#ifdef CMN_TESTING
  if (g_cmn_mock_signals_init_fail != 0) {
    return CMN_ERR_IO;
  }
#endif

  rc = cmn_calloc(1, sizeof(cmn_signal_t), (void **)&wrapper);
  if (rc != CMN_SUCCESS) {
    return rc;
  }

  cfc_rc = cfc_signal_create(initial_val, type, NULL, &wrapper->cfc_sig);
  if (cfc_rc != CFC_OK) {
    return cmn_error_combine(cmn_error_map_cfc(cfc_rc),
                             cmn_free((void **)&wrapper));
  }

  *out_sig = wrapper;
  return CMN_SUCCESS;
}

/**
 * @brief Creates a new 32-bit integer signal.
 * @param initial_val The initial value of the signal.
 * @param out_sig Pointer to store the created signal.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_signal_int_create(int initial_val, cmn_signal_t **out_sig) {
  cfc_signal_payload_u payload;
  payload.i32_val = (int32_t)initial_val;
  return cmn_signal_create_typed(payload, CFC_SIGNAL_TYPE_INT32, out_sig);
}

/**
 * @brief Gets the current value of an integer signal.
 * @param sig The signal to query.
 * @param out_val Pointer to store the current value.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_signal_int_get(cmn_signal_t *sig, int *out_val) {
  int32_t val32 = 0;
  cfc_error_e cfc_rc;

  if (sig == NULL || sig->cfc_sig == NULL || out_val == NULL) {
    return CMN_ERR_INVAL;
  }
#ifdef CMN_TESTING
  if (g_cmn_mock_signals_init_fail != 0) {
    return CMN_ERR_IO;
  }
#endif

  cfc_rc = cfc_signal_int32_get(sig->cfc_sig, &val32);
  if (cfc_rc != CFC_OK) {
    return cmn_error_map_cfc(cfc_rc);
  }
  *out_val = (int)val32;
  return CMN_SUCCESS;
}

/**
 * @brief Sets a new value for an integer signal, triggering dependents.
 * @param sig The signal to modify.
 * @param new_val The new value to set.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_signal_int_set(cmn_signal_t *sig, int new_val) {
  if (sig == NULL || sig->cfc_sig == NULL) {
    return CMN_ERR_INVAL;
  }
#ifdef CMN_TESTING
  if (g_cmn_mock_signals_init_fail != 0) {
    return CMN_ERR_IO;
  }
#endif

  return cmn_error_map_cfc(
      cfc_signal_int32_set(sig->cfc_sig, (int32_t)new_val));
}

/**
 * @brief Creates a deep-copied owned string signal.
 * @param initial_val Initial NUL-terminated string (or NULL).
 * @param out_sig Pointer to store the created signal.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_signal_string_create(const char *initial_val,
                                     cmn_signal_t **out_sig) {
  cmn_signal_t *wrapper = NULL;
  cmn_error_e rc;
  cfc_error_e cfc_rc;

  if (out_sig == NULL) {
    return CMN_ERR_INVAL;
  }
#ifdef CMN_TESTING
  if (g_cmn_mock_signals_init_fail != 0) {
    return CMN_ERR_IO;
  }
#endif

  rc = cmn_calloc(1, sizeof(cmn_signal_t), (void **)&wrapper);
  if (rc != CMN_SUCCESS) {
    return rc;
  }

  cfc_rc = cfc_signal_string_create(initial_val, &wrapper->cfc_sig);
  if (cfc_rc != CFC_OK) {
    return cmn_error_combine(cmn_error_map_cfc(cfc_rc),
                             cmn_free((void **)&wrapper));
  }

  *out_sig = wrapper;
  return CMN_SUCCESS;
}

/**
 * @brief Gets the current borrowed NUL-terminated string of a string signal.
 * @param sig The string signal to query.
 * @param out_val Pointer to store the borrowed string view.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_signal_string_get(cmn_signal_t *sig, const char **out_val) {
  if (sig == NULL || sig->cfc_sig == NULL || out_val == NULL) {
    return CMN_ERR_INVAL;
  }
  return cmn_error_map_cfc(cfc_signal_string_get(sig->cfc_sig, out_val));
}

/**
 * @brief Deep-copies `new_val` into a string signal and propagates updates.
 * @param sig The string signal to modify.
 * @param new_val New NUL-terminated string (or NULL).
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_signal_string_set(cmn_signal_t *sig, const char *new_val) {
  if (sig == NULL || sig->cfc_sig == NULL) {
    return CMN_ERR_INVAL;
  }
  return cmn_error_map_cfc(cfc_signal_string_set(sig->cfc_sig, new_val));
}

/**
 * @brief Creates a 64-bit floating-point signal.
 * @param initial_val Initial double value.
 * @param out_sig Pointer to store the created signal.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_signal_float64_create(double initial_val,
                                      cmn_signal_t **out_sig) {
  cfc_signal_payload_u payload;
  payload.f64_val = initial_val;
  return cmn_signal_create_typed(payload, CFC_SIGNAL_TYPE_FLOAT64, out_sig);
}

/**
 * @brief Gets the current value of a 64-bit floating-point signal.
 * @param sig The float64 signal to query.
 * @param out_val Pointer to store the current double value.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_signal_float64_get(cmn_signal_t *sig, double *out_val) {
  if (sig == NULL || sig->cfc_sig == NULL || out_val == NULL) {
    return CMN_ERR_INVAL;
  }
  return cmn_error_map_cfc(cfc_signal_float64_get(sig->cfc_sig, out_val));
}

/**
 * @brief Sets a new value for a 64-bit floating-point signal.
 * @param sig The float64 signal to modify.
 * @param new_val New double value.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_signal_float64_set(cmn_signal_t *sig, double new_val) {
  if (sig == NULL || sig->cfc_sig == NULL) {
    return CMN_ERR_INVAL;
  }
  return cmn_error_map_cfc(cfc_signal_float64_set(sig->cfc_sig, new_val));
}

/**
 * @brief Creates a boolean signal.
 * @param initial_val Initial `cmn_bool_t` value.
 * @param out_sig Pointer to store the created signal.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_signal_bool_create(cmn_bool_t initial_val,
                                   cmn_signal_t **out_sig) {
  cfc_signal_payload_u payload;
  payload.bool_val = (initial_val != CMN_FALSE) ? CFC_TRUE : CFC_FALSE;
  return cmn_signal_create_typed(payload, CFC_SIGNAL_TYPE_BOOL, out_sig);
}

/**
 * @brief Gets the current value of a boolean signal.
 * @param sig The boolean signal to query.
 * @param out_val Pointer to store the current `cmn_bool_t` value.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_signal_bool_get(cmn_signal_t *sig, cmn_bool_t *out_val) {
  cfc_bool_e bval = CFC_FALSE;
  cfc_error_e cfc_rc;

  if (sig == NULL || sig->cfc_sig == NULL || out_val == NULL) {
    return CMN_ERR_INVAL;
  }
  cfc_rc = cfc_signal_bool_get(sig->cfc_sig, &bval);
  if (cfc_rc != CFC_OK) {
    return cmn_error_map_cfc(cfc_rc);
  }
  *out_val = (bval != CFC_FALSE) ? CMN_TRUE : CMN_FALSE;
  return CMN_SUCCESS;
}

/**
 * @brief Sets a new value for a boolean signal.
 * @param sig The boolean signal to modify.
 * @param new_val New `cmn_bool_t` value.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_signal_bool_set(cmn_signal_t *sig, cmn_bool_t new_val) {
  if (sig == NULL || sig->cfc_sig == NULL) {
    return CMN_ERR_INVAL;
  }
  return cmn_error_map_cfc(cfc_signal_bool_set(
      sig->cfc_sig, (new_val != CMN_FALSE) ? CFC_TRUE : CFC_FALSE));
}

/**
 * @brief Retrieves the underlying `cfc_signal_t *` handle wrapped by `sig`.
 * @param sig Non-NULL signal handle.
 * @param out_cfc_sig Non-NULL output receiving borrowed `cfc_signal_t *`.
 * @return CMN_SUCCESS on success, or CMN_ERR_INVAL if `sig` or `out_cfc_sig` is
 * NULL or uninitialized.
 */
cmn_error_e cmn_signal_get_cfc(cmn_signal_t *sig, cfc_signal_t **out_cfc_sig) {
  if (sig == NULL || sig->cfc_sig == NULL || out_cfc_sig == NULL) {
    return CMN_ERR_INVAL;
  }
  *out_cfc_sig = sig->cfc_sig;
  return CMN_SUCCESS;
}

/**
 * @brief Destroys a signal and frees its memory.
 * @param sig Pointer to the signal pointer to be destroyed.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_signal_destroy(cmn_signal_t **sig) {
  cfc_error_e cfc_rc;

  if (sig == NULL || *sig == NULL) {
    return CMN_ERR_INVAL;
  }
#ifdef CMN_TESTING
  if (g_cmn_mock_signals_init_fail != 0 ||
      g_cmn_mock_signals_unregister_fail != 0) {
    return CMN_ERR_IO;
  }
#endif

  cfc_rc = cfc_signal_destroy(&(*sig)->cfc_sig);
  return cmn_error_combine(cmn_error_map_cfc(cfc_rc), cmn_free((void **)sig));
}

/**
 * @brief Begins a coalesced signal mutation batch on the default signal graph.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_signal_batch_begin(void) {
  return cmn_error_map_cfc(cfc_signal_batch_begin(NULL));
}

/**
 * @brief Ends a coalesced signal mutation batch, flushing topological updates.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_signal_batch_end(void) {
  return cmn_error_map_cfc(cfc_signal_batch_end(NULL));
}

/**
 * @brief Trampoline bridging `cmn_compute_int_fn` into `cfc_compute_int32_fn`.
 * @param userdata Pointer to `cmn_computed_t` wrapper.
 * @param out_val Output receiving computed `int32_t` value.
 * @return CFC_OK on success, or translated error code.
 */
static CFC_NO_DISCARD cfc_error_e
cmn_computed_int32_trampoline(void *userdata, int32_t *out_val) {
  cmn_computed_t *wrapper = (cmn_computed_t *)userdata;
  int val = 0;
  cmn_error_e rc;

  rc = wrapper->compute_fn(wrapper->userdata, &val);
  if (rc != CMN_SUCCESS) {
    return cmn_error_map_to_cfc(rc);
  }
  *out_val = (int32_t)val;
  return CFC_OK;
}

/**
 * @brief Creates a new computed integer signal.
 * @param compute_fn The function to compute the value.
 * @param userdata User data passed to the compute function.
 * @param out_comp Pointer to store the created computed signal.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_computed_int_create(cmn_compute_int_fn compute_fn,
                                    void *userdata, cmn_computed_t **out_comp) {
  cmn_computed_t *wrapper = NULL;
  cmn_error_e rc;
  cfc_error_e cfc_rc;

  if (compute_fn == NULL || out_comp == NULL) {
    return CMN_ERR_INVAL;
  }
#ifdef CMN_TESTING
  if (g_cmn_mock_signals_init_fail != 0) {
    return CMN_ERR_IO;
  }
#endif

  rc = cmn_calloc(1, sizeof(cmn_computed_t), (void **)&wrapper);
  if (rc != CMN_SUCCESS) {
    return rc;
  }
  wrapper->compute_fn = compute_fn;
  wrapper->userdata = userdata;

  cfc_rc = cfc_computed_int32_create(cmn_computed_int32_trampoline, wrapper,
                                     &wrapper->cfc_comp);
  if (cfc_rc != CFC_OK) {
    return cmn_error_combine(cmn_error_map_cfc(cfc_rc),
                             cmn_free((void **)&wrapper));
  }

  *out_comp = wrapper;
  return CMN_SUCCESS;
}

/**
 * @brief Gets the current value of a computed integer signal.
 * @param comp The computed signal to query.
 * @param out_val Pointer to store the current value.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_computed_int_get(cmn_computed_t *comp, int *out_val) {
  int32_t val32 = 0;
  cfc_error_e cfc_rc;

  if (comp == NULL || comp->cfc_comp == NULL || out_val == NULL) {
    return CMN_ERR_INVAL;
  }
#ifdef CMN_TESTING
  if (g_cmn_mock_signals_init_fail != 0) {
    return CMN_ERR_IO;
  }
#endif

  cfc_rc = cfc_computed_int32_get(comp->cfc_comp, &val32);
  if (cfc_rc != CFC_OK) {
    return cmn_error_map_cfc(cfc_rc);
  }
  *out_val = (int)val32;
  return CMN_SUCCESS;
}

/**
 * @brief Destroys a computed signal and frees its memory.
 * @param comp Pointer to the computed signal pointer to be destroyed.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_computed_destroy(cmn_computed_t **comp) {
  cfc_error_e cfc_rc;

  if (comp == NULL || *comp == NULL) {
    return CMN_ERR_INVAL;
  }
#ifdef CMN_TESTING
  if (g_cmn_mock_signals_init_fail != 0 ||
      g_cmn_mock_signals_unregister_fail != 0) {
    return CMN_ERR_IO;
  }
#endif

  cfc_rc = cfc_computed_destroy(&(*comp)->cfc_comp);
  return cmn_error_combine(cmn_error_map_cfc(cfc_rc), cmn_free((void **)comp));
}

/**
 * @brief Trampoline bridging `cmn_effect_fn` into `cfc_effect_fn`.
 * @param userdata Pointer to `cmn_effect_t` wrapper.
 * @return CFC_OK on success, or translated error code.
 */
static CFC_NO_DISCARD cfc_error_e cmn_effect_trampoline(void *userdata) {
  cmn_effect_t *wrapper = (cmn_effect_t *)userdata;
  return cmn_error_map_to_cfc(wrapper->effect_fn(wrapper->userdata));
}

/**
 * @brief Internal helper creating an effect with an optional UI dispatcher.
 * @param disp_ptr Optional `cfc_ui_dispatcher_t *` (or NULL for synchronous).
 * @param effect_fn Effect callback.
 * @param userdata User data passed to `effect_fn`.
 * @param out_effect Output pointer receiving created effect handle.
 * @return CMN_SUCCESS on success, or error code.
 */
static CMN_NO_DISCARD cmn_error_e cmn_effect_create_internal(
    const cfc_ui_dispatcher_t *disp_ptr, cmn_effect_fn effect_fn,
    void *userdata, cmn_effect_t **out_effect) {
  cmn_effect_t *wrapper = NULL;
  cmn_error_e rc;
  cfc_error_e cfc_rc;

  if (effect_fn == NULL || out_effect == NULL) {
    return CMN_ERR_INVAL;
  }
#ifdef CMN_TESTING
  if (g_cmn_mock_signals_init_fail != 0) {
    return CMN_ERR_IO;
  }
#endif

  rc = cmn_calloc(1, sizeof(cmn_effect_t), (void **)&wrapper);
  if (rc != CMN_SUCCESS) {
    return rc;
  }
  wrapper->effect_fn = effect_fn;
  wrapper->userdata = userdata;

  cfc_rc = cfc_effect_create(cmn_effect_trampoline, NULL, wrapper, disp_ptr,
                             NULL, &wrapper->cfc_eff);
  if (cfc_rc != CFC_OK) {
    return cmn_error_combine(cmn_error_map_cfc(cfc_rc),
                             cmn_free((void **)&wrapper));
  }

  *out_effect = wrapper;
  return CMN_SUCCESS;
}

/**
 * @brief Creates a new reactive effect that runs when its dependencies change.
 * @param effect_fn The function to execute.
 * @param userdata User data passed to the effect function.
 * @param out_effect Pointer to store the created effect.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_effect_create(cmn_effect_fn effect_fn, void *userdata,
                              cmn_effect_t **out_effect) {
  return cmn_effect_create_internal(NULL, effect_fn, userdata, out_effect);
}

/**
 * @brief Creates a reactive effect marshaled onto `app`'s native UI thread via
 * `cmn_app_get_cfc_dispatcher`.
 * @param app Non-NULL application instance providing the UI dispatcher.
 * @param effect_fn The function to execute.
 * @param userdata User data passed to the effect function.
 * @param out_effect Pointer to store the created effect.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_effect_create_with_app(cmn_app_t *app, cmn_effect_fn effect_fn,
                                       void *userdata,
                                       cmn_effect_t **out_effect) {
  cfc_ui_dispatcher_t disp;
  cmn_error_e rc;

  rc = cmn_app_get_cfc_dispatcher(app, &disp);
  if (rc != CMN_SUCCESS) {
    return rc;
  }
  return cmn_effect_create_internal(&disp, effect_fn, userdata, out_effect);
}

/**
 * @brief Destroys an effect and frees its memory.
 * @param effect Pointer to the effect pointer to be destroyed.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_effect_destroy(cmn_effect_t **effect) {
  cfc_error_e cfc_rc;

  if (effect == NULL || *effect == NULL) {
    return CMN_ERR_INVAL;
  }
#ifdef CMN_TESTING
  if (g_cmn_mock_signals_init_fail != 0 ||
      g_cmn_mock_signals_unregister_fail != 0) {
    return CMN_ERR_IO;
  }
#endif

  cfc_rc = cfc_effect_destroy(&(*effect)->cfc_eff);
  return cmn_error_combine(cmn_error_map_cfc(cfc_rc),
                           cmn_free((void **)effect));
}

/**
 * @brief Registers a `cmn_signal_t` under `key` in the global state registry.
 * @param key Non-NULL, non-empty key identifier.
 * @param sig Non-NULL signal handle to register.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_state_registry_register(const char *key, cmn_signal_t *sig) {
  cfc_state_registry_t *reg = NULL;
  cfc_error_e cfc_rc;

  if (key == NULL || sig == NULL || sig->cfc_sig == NULL) {
    return CMN_ERR_INVAL;
  }
  cfc_rc = cfc_state_registry_get_global(&reg);
  if (cfc_rc != CFC_OK) {
    return cmn_error_map_cfc(cfc_rc);
  }
  return cmn_error_map_cfc(
      cfc_state_registry_register_signal(reg, key, sig->cfc_sig));
}

/**
 * @brief Unregisters `key` from the global state registry.
 * @param key Non-NULL, non-empty key identifier.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_state_registry_unregister(const char *key) {
  cfc_state_registry_t *reg = NULL;
  cfc_error_e cfc_rc;

  if (key == NULL) {
    return CMN_ERR_INVAL;
  }
  cfc_rc = cfc_state_registry_get_global(&reg);
  if (cfc_rc != CFC_OK) {
    return cmn_error_map_cfc(cfc_rc);
  }
  return cmn_error_map_cfc(cfc_state_registry_unregister_signal(reg, key));
}

/**
 * @brief Reads an integer value from a signal registered under `key`.
 * @param key Non-NULL, non-empty key identifier.
 * @param out_val Non-NULL output receiving current integer value.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_state_registry_get_int(const char *key, int *out_val) {
  cfc_state_registry_t *reg = NULL;
  cfc_signal_t *cfc_sig = NULL;
  int32_t val32 = 0;
  cfc_error_e cfc_rc;

  if (key == NULL || out_val == NULL) {
    return CMN_ERR_INVAL;
  }
  cfc_rc = cfc_state_registry_get_global(&reg);
  if (cfc_rc != CFC_OK) {
    return cmn_error_map_cfc(cfc_rc);
  }
  cfc_rc = cfc_state_registry_get_signal(reg, key, &cfc_sig);
  if (cfc_rc != CFC_OK) {
    return cmn_error_map_cfc(cfc_rc);
  }
  cfc_rc = cfc_signal_int32_get(cfc_sig, &val32);
  if (cfc_rc != CFC_OK) {
    return cmn_error_map_cfc(cfc_rc);
  }
  *out_val = (int)val32;
  return CMN_SUCCESS;
}

/**
 * @brief Sets an integer value on a signal registered under `key`.
 * @param key Non-NULL, non-empty key identifier.
 * @param val New integer value to assign.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_state_registry_set_int(const char *key, int val) {
  cfc_state_registry_t *reg = NULL;
  cfc_signal_t *cfc_sig = NULL;
  cfc_error_e cfc_rc;

  if (key == NULL) {
    return CMN_ERR_INVAL;
  }
  cfc_rc = cfc_state_registry_get_global(&reg);
  if (cfc_rc != CFC_OK) {
    return cmn_error_map_cfc(cfc_rc);
  }
  cfc_rc = cfc_state_registry_get_signal(reg, key, &cfc_sig);
  if (cfc_rc != CFC_OK) {
    return cmn_error_map_cfc(cfc_rc);
  }
  return cmn_error_map_cfc(cfc_signal_int32_set(cfc_sig, (int32_t)val));
}

/**
 * @brief Resets and shuts down the global state registry singleton.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_state_registry_reset(void) {
  return cmn_error_map_cfc(cfc_state_registry_shutdown_global());
}
