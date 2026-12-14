#ifndef CMN_SIGNALS_H
#define CMN_SIGNALS_H

/* clang-format off */
#include "cmn/app.h"
#include "cmn/error.h"
#include "cmn/types.h"
#include "cfc/signals.h"
#include "cfc/state_registry.h"
/* clang-format on */

#ifdef __cplusplus
extern "C" {
#endif /* __cplusplus */

/**
 * @file signals.h
 * @brief Reactive Signals, Computed Values, Side-Effects, Transaction Batching,
 * and Keyed State Registry backed by `c-frontend-core` (`cfc/signals.h`,
 * `cfc/state_registry.h`).
 */

/**
 * @defgroup cmn_signals Reactive Signals
 * @brief Reactive Signals module.
 * @{
 */

/* --- Integer Signals --- */

/**
 * @brief Creates a new 32-bit integer signal.
 * @param initial_val The initial value of the signal.
 * @param out_sig Pointer to store the created signal.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
CMN_NO_DISCARD cmn_error_e cmn_signal_int_create(int initial_val,
                                                 cmn_signal_t **out_sig);

/**
 * @brief Gets the current value of an integer signal.
 * @param sig The signal to query.
 * @param out_val Pointer to store the current value.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
CMN_NO_DISCARD cmn_error_e cmn_signal_int_get(cmn_signal_t *sig, int *out_val);

/**
 * @brief Sets a new value for an integer signal, triggering dependents.
 * @param sig The signal to modify.
 * @param new_val The new value to set.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
CMN_NO_DISCARD cmn_error_e cmn_signal_int_set(cmn_signal_t *sig, int new_val);

/* --- String, Float64 & Boolean Signals --- */

/**
 * @brief Creates a deep-copied owned string signal.
 * @param initial_val Initial NUL-terminated string (or NULL).
 * @param out_sig Pointer to store the created signal.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
CMN_NO_DISCARD cmn_error_e cmn_signal_string_create(const char *initial_val,
                                                    cmn_signal_t **out_sig);

/**
 * @brief Gets the current borrowed NUL-terminated string of a string signal.
 * @param sig The string signal to query.
 * @param out_val Pointer to store the borrowed string view.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
CMN_NO_DISCARD cmn_error_e cmn_signal_string_get(cmn_signal_t *sig,
                                                 const char **out_val);

/**
 * @brief Deep-copies `new_val` into a string signal and propagates updates.
 * @param sig The string signal to modify.
 * @param new_val New NUL-terminated string (or NULL).
 * @return CMN_SUCCESS on success, error code otherwise.
 */
CMN_NO_DISCARD cmn_error_e cmn_signal_string_set(cmn_signal_t *sig,
                                                 const char *new_val);

/**
 * @brief Creates a 64-bit floating-point signal.
 * @param initial_val Initial double value.
 * @param out_sig Pointer to store the created signal.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
CMN_NO_DISCARD cmn_error_e cmn_signal_float64_create(double initial_val,
                                                     cmn_signal_t **out_sig);

/**
 * @brief Gets the current value of a 64-bit floating-point signal.
 * @param sig The float64 signal to query.
 * @param out_val Pointer to store the current double value.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
CMN_NO_DISCARD cmn_error_e cmn_signal_float64_get(cmn_signal_t *sig,
                                                  double *out_val);

/**
 * @brief Sets a new value for a 64-bit floating-point signal.
 * @param sig The float64 signal to modify.
 * @param new_val New double value.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
CMN_NO_DISCARD cmn_error_e cmn_signal_float64_set(cmn_signal_t *sig,
                                                  double new_val);

/**
 * @brief Creates a boolean signal.
 * @param initial_val Initial `cmn_bool_t` value.
 * @param out_sig Pointer to store the created signal.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
CMN_NO_DISCARD cmn_error_e cmn_signal_bool_create(cmn_bool_t initial_val,
                                                  cmn_signal_t **out_sig);

/**
 * @brief Gets the current value of a boolean signal.
 * @param sig The boolean signal to query.
 * @param out_val Pointer to store the current `cmn_bool_t` value.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
CMN_NO_DISCARD cmn_error_e cmn_signal_bool_get(cmn_signal_t *sig,
                                               cmn_bool_t *out_val);

/**
 * @brief Sets a new value for a boolean signal.
 * @param sig The boolean signal to modify.
 * @param new_val New `cmn_bool_t` value.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
CMN_NO_DISCARD cmn_error_e cmn_signal_bool_set(cmn_signal_t *sig,
                                               cmn_bool_t new_val);

/**
 * @brief Retrieves the underlying `cfc_signal_t *` handle wrapped by `sig`.
 * @param sig Non-NULL signal handle.
 * @param out_cfc_sig Non-NULL output receiving borrowed `cfc_signal_t *`.
 * @return CMN_SUCCESS on success, or CMN_ERR_INVAL if `sig` or `out_cfc_sig` is
 * NULL or uninitialized.
 */
CMN_NO_DISCARD cmn_error_e cmn_signal_get_cfc(cmn_signal_t *sig,
                                              cfc_signal_t **out_cfc_sig);

/**
 * @brief Destroys a signal and frees its memory.
 * @param sig Pointer to the signal pointer to be destroyed.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
CMN_NO_DISCARD cmn_error_e cmn_signal_destroy(cmn_signal_t **sig);

/* --- Transaction Batching --- */

/**
 * @brief Begins a coalesced signal mutation batch on the default signal graph.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
CMN_NO_DISCARD cmn_error_e cmn_signal_batch_begin(void);

/**
 * @brief Ends a coalesced signal mutation batch, flushing topological updates.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
CMN_NO_DISCARD cmn_error_e cmn_signal_batch_end(void);

/* --- Computed Signals --- */

/**
 * @brief Callback function type for computing a derived integer signal value.
 * @param userdata User data passed during creation.
 * @param out_val Pointer to store the computed value.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
typedef cmn_error_e (*cmn_compute_int_fn)(void *userdata, int *out_val);

/**
 * @brief Creates a new computed integer signal.
 * @param compute_fn The function to compute the value.
 * @param userdata User data passed to the compute function.
 * @param out_comp Pointer to store the created computed signal.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
CMN_NO_DISCARD cmn_error_e cmn_computed_int_create(
    cmn_compute_int_fn compute_fn, void *userdata, cmn_computed_t **out_comp);

/**
 * @brief Gets the current value of a computed integer signal.
 * @param comp The computed signal to query.
 * @param out_val Pointer to store the current value.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
CMN_NO_DISCARD cmn_error_e cmn_computed_int_get(cmn_computed_t *comp,
                                                int *out_val);

/**
 * @brief Destroys a computed signal and frees its memory.
 * @param comp Pointer to the computed signal pointer to be destroyed.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
CMN_NO_DISCARD cmn_error_e cmn_computed_destroy(cmn_computed_t **comp);

/* --- Effects --- */

/**
 * @brief Callback function type for a reactive effect.
 * @param userdata User data passed during creation.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
typedef cmn_error_e (*cmn_effect_fn)(void *userdata);

/**
 * @brief Creates a new reactive effect that runs when its dependencies change.
 * @param effect_fn The function to execute.
 * @param userdata User data passed to the effect function.
 * @param out_effect Pointer to store the created effect.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
CMN_NO_DISCARD cmn_error_e cmn_effect_create(cmn_effect_fn effect_fn,
                                             void *userdata,
                                             cmn_effect_t **out_effect);

/**
 * @brief Creates a reactive effect marshaled onto `app`'s native UI thread via
 * `cmn_app_get_cfc_dispatcher`.
 * @param app Non-NULL application instance providing the UI dispatcher.
 * @param effect_fn The function to execute.
 * @param userdata User data passed to the effect function.
 * @param out_effect Pointer to store the created effect.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
CMN_NO_DISCARD cmn_error_e
cmn_effect_create_with_app(cmn_app_t *app, cmn_effect_fn effect_fn,
                           void *userdata, cmn_effect_t **out_effect);

/**
 * @brief Destroys an effect and frees its memory.
 * @param effect Pointer to the effect pointer to be destroyed.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
CMN_NO_DISCARD cmn_error_e cmn_effect_destroy(cmn_effect_t **effect);

/* --- Keyed State Registry (`cfc_state_registry_t`) --- */

/**
 * @brief Registers a `cmn_signal_t` under `key` in the global state registry.
 * @param key Non-NULL, non-empty key identifier.
 * @param sig Non-NULL signal handle to register.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
CMN_NO_DISCARD cmn_error_e cmn_state_registry_register(const char *key,
                                                       cmn_signal_t *sig);

/**
 * @brief Unregisters `key` from the global state registry.
 * @param key Non-NULL, non-empty key identifier.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
CMN_NO_DISCARD cmn_error_e cmn_state_registry_unregister(const char *key);

/**
 * @brief Reads an integer value from a signal registered under `key`.
 * @param key Non-NULL, non-empty key identifier.
 * @param out_val Non-NULL output receiving current integer value.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
CMN_NO_DISCARD cmn_error_e cmn_state_registry_get_int(const char *key,
                                                      int *out_val);

/**
 * @brief Sets an integer value on a signal registered under `key`.
 * @param key Non-NULL, non-empty key identifier.
 * @param val New integer value to assign.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
CMN_NO_DISCARD cmn_error_e cmn_state_registry_set_int(const char *key, int val);

/**
 * @brief Resets and shuts down the global state registry singleton.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
CMN_NO_DISCARD cmn_error_e cmn_state_registry_reset(void);

#ifdef CMN_TESTING
/**
 * @brief Sets mock failure state for signal subsystem initialization.
 * @param fail Whether to fail (1) or not (0).
 * @return CMN_SUCCESS on success, error code otherwise.
 */
CMN_NO_DISCARD cmn_error_e cmn_mock_signals_init_fail_set(int fail);

/**
 * @brief Sets mock failure state for unregistering a node in signals.
 * @param fail Whether to fail (1) or not (0).
 * @return CMN_SUCCESS on success, error code otherwise.
 */
CMN_NO_DISCARD cmn_error_e cmn_mock_signals_unregister_fail_set(int fail);
#endif

/** @} */

#ifdef __cplusplus
}
#endif /* __cplusplus */

#endif /* CMN_SIGNALS_H */
