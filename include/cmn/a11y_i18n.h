#ifndef CMN_A11Y_I18N_H
#define CMN_A11Y_I18N_H

/* clang-format off */
#include <stddef.h>
#include "cmn/error.h"
#include "cmn/types.h"
#include "cfc/i18n.h"
#include "cfc/preferences.h"
/* clang-format on */

#ifdef __cplusplus
extern "C" {
#endif /* __cplusplus */

/**
 * @file a11y_i18n.h
 * @brief Accessibility (a11y), Internationalization (i18n), and Preferences /
 * Encrypted Secret Datastore support powered by `c-frontend-core`.
 */

/**
 * @defgroup cmn_a11y_i18n Accessibility, Internationalization, and Preferences
 * @brief Native OS accessibility bridges, BCP-47 internationalization (`cdd-c`
 * JSON catalogs, CLDR pluralization, `{{key}}` interpolation), and typed
 * preferences / ChaCha20-HMAC-SHA256 encrypted secrets.
 * @{
 */

/* ========================================================================== */
/* Internationalization (i18n)                                                */
/* ========================================================================== */

/**
 * @brief Retrieves the process-wide default `cfc_i18n_t` engine backing
 * `cmn_i18n_*`, lazily creating it on first access.
 * @param out_i18n Non-NULL output pointer receiving the borrowed `cfc_i18n_t
 * *`.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
CMN_NO_DISCARD cmn_error_e cmn_i18n_get_cfc(cfc_i18n_t **out_i18n);

/**
 * @brief Resets and destroys the process-wide default `cfc_i18n_t` instance.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
CMN_NO_DISCARD cmn_error_e cmn_i18n_reset(void);

/**
 * @brief Initializes the i18n subsystem with an active BCP-47 locale and an
 * optional JSON catalog string (`{...}`) or UTF-8 catalog file path.
 *
 * Automatically seeds `"hello_world"` for the target locale (`"مرحبا بالعالم"`
 * for Arabic locales, `"Hello, World!"` otherwise) before merging
 * `catalog_path`.
 *
 * @param locale Non-NULL, non-empty BCP-47 locale identifier (e.g., `"en-US"`,
 * `"ar-SA"`).
 * @param catalog_path UTF-8 JSON catalog object string (`{"greeting":"Hi"}`),
 * filesystem path to a `.json` catalog file, or `""` for no extra catalog.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
CMN_NO_DISCARD cmn_error_e cmn_i18n_init(const char *locale,
                                         const char *catalog_path);

/**
 * @brief Switches the active BCP-47 locale and reactively updates any attached
 * locale / RTL layout observers.
 * @param locale Non-NULL, non-empty BCP-47 locale tag.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
CMN_NO_DISCARD cmn_error_e cmn_i18n_set_locale(const char *locale);

/**
 * @brief Retrieves the currently active BCP-47 locale identifier.
 * @param out_locale Non-NULL output pointer receiving the borrowed locale tag.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
CMN_NO_DISCARD cmn_error_e cmn_i18n_get_locale(const char **out_locale);

/**
 * @brief Retrieves the reactive `CFC_SIGNAL_TYPE_BOOL` signal tracking whether
 * the active locale uses Right-To-Left (RTL) directionality.
 * @param out_signal Non-NULL output pointer receiving the borrowed signal.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
CMN_NO_DISCARD cmn_error_e cmn_i18n_get_rtl_signal(cfc_signal_t **out_signal);

/**
 * @brief Parses a UTF-8 JSON catalog object string via `cdd-c` (flat or nested
 * dot-flattened objects) and merges its entries into `locale`'s catalog.
 * @param locale Non-NULL, non-empty BCP-47 locale tag.
 * @param json_str Non-NULL UTF-8 JSON object text.
 * @return CMN_SUCCESS on success, CMN_ERR_PARSE on malformed JSON, or error
 * code.
 */
CMN_NO_DISCARD cmn_error_e cmn_i18n_load_catalog_json(const char *locale,
                                                      const char *json_str);

/**
 * @brief Reads a UTF-8 JSON catalog file from disk via `c-fs` + `cdd-c` and
 * merges its entries into `locale`'s catalog.
 * @param locale Non-NULL, non-empty BCP-47 locale tag.
 * @param file_path Non-NULL, non-empty filesystem path.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
CMN_NO_DISCARD cmn_error_e cmn_i18n_load_catalog_file(const char *locale,
                                                      const char *file_path);

/**
 * @brief Registers or updates a translation key-value pair in the active
 * locale's catalog.
 * @param key Non-NULL, non-empty translation key.
 * @param value Non-NULL translated UTF-8 string value.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
CMN_NO_DISCARD cmn_error_e cmn_i18n_set(const char *key, const char *value);

/**
 * @brief Retrieves a translated string for `key` across the active and fallback
 * locale chain, falling back to `key` itself if absent.
 * @param key Non-NULL, non-empty translation key.
 * @param out_str Non-NULL output pointer receiving the translated string.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
CMN_NO_DISCARD cmn_error_e cmn_i18n_get(const char *key, const char **out_str);

/**
 * @brief Checks if a BCP-47 locale identifier uses Right-To-Left (RTL) script
 * directionality.
 * @param locale Non-NULL BCP-47 locale identifier.
 * @param out_is_rtl Non-NULL output pointer receiving `1` if RTL, `0` if LTR.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
CMN_NO_DISCARD cmn_error_e cmn_i18n_is_rtl(const char *locale, int *out_is_rtl);

/**
 * @brief Selects a localized plural form from `forms` according to CLDR
 * cardinal plural rules for `locale` and `count`.
 * @param locale BCP-47 locale tag (NULL or `""` defaults to `"en-US"`).
 * @param count Signed item count.
 * @param forms Non-NULL CLDR 6-slot plural table (`forms->other` required).
 * @param out_selected Non-NULL output pointer receiving the selected form.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
CMN_NO_DISCARD cmn_error_e cmn_i18n_pluralize(
    const char *locale, int64_t count, const cfc_i18n_plural_forms_t *forms,
    const char **out_selected);

/**
 * @brief Substitutes `{{key}}` placeholders inside `template_str` using `args`
 * into `out_buf`.
 * @param template_str Non-NULL UTF-8 template string.
 * @param args Array of `num_args` named placeholder arguments (NULL allowed if
 * `num_args == 0`).
 * @param num_args Number of placeholder arguments.
 * @param out_buf Non-NULL destination character buffer.
 * @param out_cap Destination buffer capacity in bytes (including NUL).
 * @return CMN_SUCCESS on success, error code otherwise.
 */
CMN_NO_DISCARD cmn_error_e cmn_i18n_interpolate(const char *template_str,
                                                const cfc_i18n_arg_t *args,
                                                size_t num_args, char *out_buf,
                                                size_t out_cap);

/**
 * @brief Looks up `catalog_key` in the active i18n catalog chain and
 * interpolates `{{key}}` placeholders into `out_buf`.
 * @param catalog_key Non-NULL, non-empty translation catalog key.
 * @param args Array of `num_args` named placeholder arguments (NULL allowed if
 * `num_args == 0`).
 * @param num_args Number of placeholder arguments.
 * @param out_buf Non-NULL destination character buffer.
 * @param out_cap Destination buffer capacity in bytes (including NUL).
 * @return CMN_SUCCESS on success, error code otherwise.
 */
CMN_NO_DISCARD cmn_error_e cmn_i18n_tr_interpolate(const char *catalog_key,
                                                   const cfc_i18n_arg_t *args,
                                                   size_t num_args,
                                                   char *out_buf,
                                                   size_t out_cap);

/* ========================================================================== */
/* Typed Preferences & Encrypted Secret Datastore                             */
/* ========================================================================== */

/**
 * @brief Opaque preferences and authenticated encrypted-secret store handle
 * backed by `cfc_preferences_t` (supporting in-memory, Room SQLite, `c-fs` +
 * `cdd-c` atomic JSON file, and Web Storage backends).
 */
typedef cfc_preferences_t cmn_preferences_t;

/**
 * @brief Opens and hydrates a preferences and encrypted-secret datastore.
 * @param config Optional backend configuration (NULL opens an in-memory store).
 * @param out_prefs Non-NULL output pointer receiving the opened store handle.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
CMN_NO_DISCARD cmn_error_e cmn_preferences_open(
    const cfc_preferences_config_t *config, cmn_preferences_t **out_prefs);

/**
 * @brief Explicitly flushes in-memory preferences and secrets to the configured
 * persistent backend.
 * @param prefs Non-NULL preferences handle.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
CMN_NO_DISCARD cmn_error_e cmn_preferences_flush(cmn_preferences_t *prefs);

/**
 * @brief Flushes pending changes, destroys owned reactive signals, scrubs
 * secret ciphertexts, closes the store, and sets `*prefs = NULL`.
 * @param prefs Non-NULL address of a `cmn_preferences_t *` pointer.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
CMN_NO_DISCARD cmn_error_e cmn_preferences_close(cmn_preferences_t **prefs);

/**
 * @brief Stores a NUL-terminated UTF-8 string preference under `key`.
 * @param prefs Non-NULL preferences handle.
 * @param key Non-NULL, non-empty preference key.
 * @param value Non-NULL UTF-8 string value.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
CMN_NO_DISCARD cmn_error_e cmn_preferences_set_string(cmn_preferences_t *prefs,
                                                      const char *key,
                                                      const char *value);

/**
 * @brief Reads a heap-allocated copy of a string preference stored under `key`
 * (caller frees `*out_value` via `cmn_free`).
 * @param prefs Non-NULL preferences handle.
 * @param key Non-NULL, non-empty preference key.
 * @param out_value Non-NULL output pointer receiving a newly allocated copy.
 * @return CMN_SUCCESS on success, CMN_ERR_NOT_FOUND if absent, or error code.
 */
CMN_NO_DISCARD cmn_error_e cmn_preferences_get_string(
    const cmn_preferences_t *prefs, const char *key, char **out_value);

/**
 * @brief Stores a signed 32-bit integer preference under `key`.
 * @param prefs Non-NULL preferences handle.
 * @param key Non-NULL, non-empty preference key.
 * @param value Signed 32-bit integer value.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
CMN_NO_DISCARD cmn_error_e cmn_preferences_set_int32(cmn_preferences_t *prefs,
                                                     const char *key,
                                                     int32_t value);

/**
 * @brief Reads a signed 32-bit integer preference stored under `key`.
 * @param prefs Non-NULL preferences handle.
 * @param key Non-NULL, non-empty preference key.
 * @param out_value Non-NULL output pointer receiving the `int32_t` value.
 * @return CMN_SUCCESS on success, CMN_ERR_NOT_FOUND if absent, or error code.
 */
CMN_NO_DISCARD cmn_error_e cmn_preferences_get_int32(
    const cmn_preferences_t *prefs, const char *key, int32_t *out_value);

/**
 * @brief Stores a signed 64-bit integer preference under `key`.
 * @param prefs Non-NULL preferences handle.
 * @param key Non-NULL, non-empty preference key.
 * @param value Signed 64-bit integer value.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
CMN_NO_DISCARD cmn_error_e cmn_preferences_set_int64(cmn_preferences_t *prefs,
                                                     const char *key,
                                                     int64_t value);

/**
 * @brief Reads a signed 64-bit integer preference stored under `key`.
 * @param prefs Non-NULL preferences handle.
 * @param key Non-NULL, non-empty preference key.
 * @param out_value Non-NULL output pointer receiving the `int64_t` value.
 * @return CMN_SUCCESS on success, CMN_ERR_NOT_FOUND if absent, or error code.
 */
CMN_NO_DISCARD cmn_error_e cmn_preferences_get_int64(
    const cmn_preferences_t *prefs, const char *key, int64_t *out_value);

/**
 * @brief Stores an IEEE-754 double-precision float preference under `key`.
 * @param prefs Non-NULL preferences handle.
 * @param key Non-NULL, non-empty preference key.
 * @param value Double-precision value.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
CMN_NO_DISCARD cmn_error_e cmn_preferences_set_float64(cmn_preferences_t *prefs,
                                                       const char *key,
                                                       double value);

/**
 * @brief Reads an IEEE-754 double-precision float preference stored under
 * `key`.
 * @param prefs Non-NULL preferences handle.
 * @param key Non-NULL, non-empty preference key.
 * @param out_value Non-NULL output pointer receiving the `double` value.
 * @return CMN_SUCCESS on success, CMN_ERR_NOT_FOUND if absent, or error code.
 */
CMN_NO_DISCARD cmn_error_e cmn_preferences_get_float64(
    const cmn_preferences_t *prefs, const char *key, double *out_value);

/**
 * @brief Stores a boolean preference (`CMN_TRUE` / `CMN_FALSE`) under `key`.
 * @param prefs Non-NULL preferences handle.
 * @param key Non-NULL, non-empty preference key.
 * @param value Boolean value.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
CMN_NO_DISCARD cmn_error_e cmn_preferences_set_bool(cmn_preferences_t *prefs,
                                                    const char *key,
                                                    cmn_bool_t value);

/**
 * @brief Reads a boolean preference stored under `key`.
 * @param prefs Non-NULL preferences handle.
 * @param key Non-NULL, non-empty preference key.
 * @param out_value Non-NULL output pointer receiving `CMN_TRUE` or `CMN_FALSE`.
 * @return CMN_SUCCESS on success, CMN_ERR_NOT_FOUND if absent, or error code.
 */
CMN_NO_DISCARD cmn_error_e cmn_preferences_get_bool(
    const cmn_preferences_t *prefs, const char *key, cmn_bool_t *out_value);

/**
 * @brief Checks whether `key` exists in `prefs`.
 * @param prefs Non-NULL preferences handle.
 * @param key Non-NULL, non-empty preference key.
 * @param out_exists Non-NULL output pointer receiving `CMN_TRUE` or
 * `CMN_FALSE`.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
CMN_NO_DISCARD cmn_error_e cmn_preferences_has_key(
    const cmn_preferences_t *prefs, const char *key, cmn_bool_t *out_exists);

/**
 * @brief Removes `key` from `prefs`, resetting any active `observe_key` signal
 * to its default payload.
 * @param prefs Non-NULL preferences handle.
 * @param key Non-NULL, non-empty preference key.
 * @return CMN_SUCCESS on success, CMN_ERR_NOT_FOUND if absent, or error code.
 */
CMN_NO_DISCARD cmn_error_e cmn_preferences_remove_key(cmn_preferences_t *prefs,
                                                      const char *key);

/**
 * @brief Removes all entries from `prefs` and resets all active `observe_key`
 * signals to their default payloads.
 * @param prefs Non-NULL preferences handle.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
CMN_NO_DISCARD cmn_error_e cmn_preferences_clear_all(cmn_preferences_t *prefs);

/**
 * @brief Returns a borrowed live `cfc_signal_t *` observing `key` (owned by
 * `prefs` and automatically updated on `set_*`, `remove_key`, and `clear_all`).
 * @param prefs Non-NULL preferences handle.
 * @param key Non-NULL, non-empty preference key.
 * @param default_payload Fallback value emitted when `key` is absent/removed.
 * @param type Observed signal payload type.
 * @param out_signal Non-NULL output pointer receiving the borrowed signal.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
CMN_NO_DISCARD cmn_error_e
cmn_preferences_observe_key(cmn_preferences_t *prefs, const char *key,
                            cfc_signal_payload_u default_payload,
                            cfc_signal_type_e type, cfc_signal_t **out_signal);

/**
 * @brief Configures an explicit 32-byte (256-bit) master key for authenticated
 * ChaCha20-HMAC-SHA256 secret encryption (pass `NULL, 0` to clear).
 * @param prefs Non-NULL preferences handle.
 * @param key 32-byte key buffer (or NULL when `key_len == 0`).
 * @param key_len Must be `32` (or `0` when `key == NULL`).
 * @return CMN_SUCCESS on success, error code otherwise.
 */
CMN_NO_DISCARD cmn_error_e cmn_preferences_set_encryption_key(
    cmn_preferences_t *prefs, const unsigned char *key, size_t key_len);

/**
 * @brief Encrypts `plaintext` with authenticated ChaCha20-HMAC-SHA256
 * Encrypt-then-MAC (`c_orm_oauth2_encrypt_token`) and stores it under `key`.
 * @param prefs Non-NULL preferences handle.
 * @param key Non-NULL, non-empty secret key (e.g., `"oauth2_refresh_token"`).
 * @param plaintext Non-NULL NUL-terminated secret string.
 * @return CMN_SUCCESS on success, CMN_ERR_CRYPTO on crypto failure, or error
 * code.
 */
CMN_NO_DISCARD cmn_error_e cmn_preferences_set_secret(cmn_preferences_t *prefs,
                                                      const char *key,
                                                      const char *plaintext);

/**
 * @brief Authenticates and decrypts a secret stored under `key` into a newly
 * allocated string `*out_plaintext` (scrub via `cmn_secure_zero` before freeing
 * via `cmn_free`).
 * @param prefs Non-NULL preferences handle.
 * @param key Non-NULL, non-empty secret key.
 * @param out_plaintext Non-NULL output pointer receiving decrypted heap string.
 * @return CMN_SUCCESS on success, CMN_ERR_NOT_FOUND if absent, CMN_ERR_CRYPTO
 * on MAC verification failure, or error code.
 */
CMN_NO_DISCARD cmn_error_e cmn_preferences_get_secret(
    const cmn_preferences_t *prefs, const char *key, char **out_plaintext);

/**
 * @brief Scrubs `len` bytes at `buf` with zeroes using a compiler/LTO-resistant
 * volatile write barrier.
 * @param buf Buffer to scrub (may be NULL only when `len == 0`).
 * @param len Number of bytes to zero.
 * @return CMN_SUCCESS on success, or CMN_ERR_INVAL if `buf == NULL && len > 0`.
 */
CMN_NO_DISCARD cmn_error_e cmn_secure_zero(void *buf, size_t len);

/* ========================================================================== */
/* Accessibility (a11y)                                                       */
/* ========================================================================== */

/**
 * @brief Accessibility roles for UI widgets.
 */
typedef enum cmn_a11y_role_e {
  /** @brief No specific accessibility role. */
  CMN_A11Y_ROLE_NONE = 0,
  /** @brief Button role. */
  CMN_A11Y_ROLE_BUTTON = 1,
  /** @brief Static label/text role. */
  CMN_A11Y_ROLE_LABEL = 2,
  /** @brief Main window role. */
  CMN_A11Y_ROLE_WINDOW = 3,
  /** @brief Modal or non-modal dialog role. */
  CMN_A11Y_ROLE_DIALOG = 4
} cmn_a11y_role_e;

/**
 * @brief Sets the accessibility role for a widget.
 * @param widget The widget to modify.
 * @param role The accessibility role to set.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
CMN_NO_DISCARD cmn_error_e cmn_a11y_set_role(void *widget,
                                             cmn_a11y_role_e role);

/**
 * @brief Sets the accessibility label (screen reader description) for a widget.
 * @param widget The widget to modify.
 * @param label The accessibility label string.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
CMN_NO_DISCARD cmn_error_e cmn_a11y_set_label(void *widget, const char *label);

/**
 * @brief Sets the keyboard navigation tab index for a widget.
 * @param widget The widget to modify.
 * @param index The tab index.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
CMN_NO_DISCARD cmn_error_e cmn_a11y_set_tabindex(void *widget, int index);

/** @} */

#ifdef __cplusplus
}
#endif /* __cplusplus */

#endif /* CMN_A11Y_I18N_H */
