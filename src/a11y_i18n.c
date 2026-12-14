/* clang-format off */
#include <stddef.h>
#include <string.h>
#include "cmn_internal.h"
#include "cmn/a11y_i18n.h"
/* clang-format on */

/**
 * @file a11y_i18n.c
 * @brief Implementation of internationalization (i18n), typed preferences /
 * encrypted secret datastore wrappers over `c-frontend-core`, and fallback
 * accessibility logic.
 */

/* ========================================================================== */
/* Internationalization (i18n)                                                */
/* ========================================================================== */

/**
 * @brief Checks if an ASCII locale tag has primary language `"ar"`.
 * @param locale Non-NULL locale identifier.
 * @return 1 if primary language subtag is `"ar"` (case-insensitive), 0
 * otherwise.
 */
static int is_arabic_primary_locale(const char *locale) {
  char c0 = locale[0];
  char c1 = locale[1];

  if (c0 >= 'A' && c0 <= 'Z') {
    c0 = (char)(c0 + ('a' - 'A'));
  }
  if (c1 >= 'A' && c1 <= 'Z') {
    c1 = (char)(c1 + ('a' - 'A'));
  }
  return (c0 == 'a' && c1 == 'r' &&
          (locale[2] == '\0' || locale[2] == '-' || locale[2] == '_'))
             ? 1
             : 0;
}

/**
 * @brief Retrieves the process-wide default `cfc_i18n_t` engine backing
 * `cmn_i18n_*`, lazily creating it on first access.
 * @param out_i18n Non-NULL output pointer receiving the borrowed `cfc_i18n_t
 * *`.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_i18n_get_cfc(cfc_i18n_t **out_i18n) {
  return cmn_error_map_cfc(cfc_i18n_get_default(out_i18n));
}

/**
 * @brief Resets and destroys the process-wide default `cfc_i18n_t` instance.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_i18n_reset(void) {
  return cmn_error_map_cfc(cfc_i18n_reset_default());
}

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
cmn_error_e cmn_i18n_init(const char *locale, const char *catalog_path) {
  cfc_i18n_t *i18n = NULL;
  const char *default_greeting;
  const char *p;
  cfc_error_e cfc_rc;

  if (locale == NULL || locale[0] == '\0' || catalog_path == NULL) {
    return CMN_ERR_INVAL;
  }

  cfc_rc = cfc_i18n_get_default(&i18n);
  if (cfc_rc != CFC_OK) {
    return cmn_error_map_cfc(cfc_rc);
  }

  cfc_rc = cfc_i18n_set_locale(i18n, locale);
  if (cfc_rc != CFC_OK) {
    return cmn_error_map_cfc(cfc_rc);
  }

  default_greeting =
      is_arabic_primary_locale(locale) ? "مرحبا بالعالم" : "Hello, World!";
  cfc_rc = cfc_i18n_set(i18n, locale, "hello_world", default_greeting);
  if (cfc_rc != CFC_OK) {
    return cmn_error_map_cfc(cfc_rc);
  }

  p = catalog_path;
  while (*p == ' ' || *p == '\t' || *p == '\r' || *p == '\n') {
    p++;
  }
  if (*p == '\0') {
    return CMN_SUCCESS;
  }
  if (*p == '{') {
    return cmn_error_map_cfc(cfc_i18n_load_catalog_json(i18n, locale, p));
  }
  return cmn_error_map_cfc(cfc_i18n_load_catalog_file(i18n, locale, p));
}

/**
 * @brief Switches the active BCP-47 locale and reactively updates any attached
 * locale / RTL layout observers.
 * @param locale Non-NULL, non-empty BCP-47 locale tag.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_i18n_set_locale(const char *locale) {
  cfc_i18n_t *i18n = NULL;
  cfc_error_e cfc_rc;

  cfc_rc = cfc_i18n_get_default(&i18n);
  if (cfc_rc != CFC_OK) {
    return cmn_error_map_cfc(cfc_rc);
  }
  return cmn_error_map_cfc(cfc_i18n_set_locale(i18n, locale));
}

/**
 * @brief Retrieves the currently active BCP-47 locale identifier.
 * @param out_locale Non-NULL output pointer receiving the borrowed locale tag.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_i18n_get_locale(const char **out_locale) {
  cfc_i18n_t *i18n = NULL;
  cfc_error_e cfc_rc;

  cfc_rc = cfc_i18n_get_default(&i18n);
  if (cfc_rc != CFC_OK) {
    return cmn_error_map_cfc(cfc_rc);
  }
  return cmn_error_map_cfc(cfc_i18n_get_locale(i18n, out_locale));
}

/**
 * @brief Retrieves the reactive `CFC_SIGNAL_TYPE_BOOL` signal tracking whether
 * the active locale uses Right-To-Left (RTL) directionality.
 * @param out_signal Non-NULL output pointer receiving the borrowed signal.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_i18n_get_rtl_signal(cfc_signal_t **out_signal) {
  cfc_i18n_t *i18n = NULL;
  cfc_error_e cfc_rc;

  cfc_rc = cfc_i18n_get_default(&i18n);
  if (cfc_rc != CFC_OK) {
    return cmn_error_map_cfc(cfc_rc);
  }
  return cmn_error_map_cfc(cfc_i18n_get_rtl_signal(i18n, out_signal));
}

/**
 * @brief Parses a UTF-8 JSON catalog object string via `cdd-c` (flat or nested
 * dot-flattened objects) and merges its entries into `locale`'s catalog.
 * @param locale Non-NULL, non-empty BCP-47 locale tag.
 * @param json_str Non-NULL UTF-8 JSON object text.
 * @return CMN_SUCCESS on success, CMN_ERR_PARSE on malformed JSON, or error
 * code.
 */
cmn_error_e cmn_i18n_load_catalog_json(const char *locale,
                                       const char *json_str) {
  cfc_i18n_t *i18n = NULL;
  cfc_error_e cfc_rc;

  cfc_rc = cfc_i18n_get_default(&i18n);
  if (cfc_rc != CFC_OK) {
    return cmn_error_map_cfc(cfc_rc);
  }
  return cmn_error_map_cfc(cfc_i18n_load_catalog_json(i18n, locale, json_str));
}

/**
 * @brief Reads a UTF-8 JSON catalog file from disk via `c-fs` + `cdd-c` and
 * merges its entries into `locale`'s catalog.
 * @param locale Non-NULL, non-empty BCP-47 locale tag.
 * @param file_path Non-NULL, non-empty filesystem path.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_i18n_load_catalog_file(const char *locale,
                                       const char *file_path) {
  cfc_i18n_t *i18n = NULL;
  cfc_error_e cfc_rc;

  cfc_rc = cfc_i18n_get_default(&i18n);
  if (cfc_rc != CFC_OK) {
    return cmn_error_map_cfc(cfc_rc);
  }
  return cmn_error_map_cfc(cfc_i18n_load_catalog_file(i18n, locale, file_path));
}

/**
 * @brief Registers or updates a translation key-value pair in the active
 * locale's catalog.
 * @param key Non-NULL, non-empty translation key.
 * @param value Non-NULL translated UTF-8 string value.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_i18n_set(const char *key, const char *value) {
  cfc_i18n_t *i18n = NULL;
  cfc_error_e cfc_rc;

  cfc_rc = cfc_i18n_get_default(&i18n);
  if (cfc_rc != CFC_OK) {
    return cmn_error_map_cfc(cfc_rc);
  }
  return cmn_error_map_cfc(cfc_i18n_set(i18n, NULL, key, value));
}

/**
 * @brief Retrieves a translated string for `key` across the active and fallback
 * locale chain, falling back to `key` itself if absent.
 * @param key Non-NULL, non-empty translation key.
 * @param out_str Non-NULL output pointer receiving the translated string.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_i18n_get(const char *key, const char **out_str) {
  cfc_i18n_t *i18n = NULL;
  cfc_error_e cfc_rc;

  cfc_rc = cfc_i18n_get_default(&i18n);
  if (cfc_rc != CFC_OK) {
    return cmn_error_map_cfc(cfc_rc);
  }
  return cmn_error_map_cfc(cfc_i18n_get_or_key(i18n, key, out_str));
}

/**
 * @brief Checks if a BCP-47 locale identifier uses Right-To-Left (RTL) script
 * directionality.
 * @param locale Non-NULL BCP-47 locale identifier.
 * @param out_is_rtl Non-NULL output pointer receiving `1` if RTL, `0` if LTR.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_i18n_is_rtl(const char *locale, int *out_is_rtl) {
  cfc_bool_e rtl = CFC_FALSE;
  cfc_error_e cfc_rc;

  if (out_is_rtl == NULL) {
    return CMN_ERR_INVAL;
  }
  cfc_rc = cfc_i18n_is_rtl_locale(locale, &rtl);
  if (cfc_rc != CFC_OK) {
    return cmn_error_map_cfc(cfc_rc);
  }
  *out_is_rtl = (rtl != CFC_FALSE) ? 1 : 0;
  return CMN_SUCCESS;
}

/**
 * @brief Selects a localized plural form from `forms` according to CLDR
 * cardinal plural rules for `locale` and `count`.
 * @param locale BCP-47 locale tag (NULL or `""` defaults to `"en-US"`).
 * @param count Signed item count.
 * @param forms Non-NULL CLDR 6-slot plural table (`forms->other` required).
 * @param out_selected Non-NULL output pointer receiving the selected form.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_i18n_pluralize(const char *locale, int64_t count,
                               const cfc_i18n_plural_forms_t *forms,
                               const char **out_selected) {
  return cmn_error_map_cfc(
      cfc_i18n_pluralize(locale, count, forms, out_selected));
}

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
cmn_error_e cmn_i18n_interpolate(const char *template_str,
                                 const cfc_i18n_arg_t *args, size_t num_args,
                                 char *out_buf, size_t out_cap) {
  return cmn_error_map_cfc(
      cfc_i18n_interpolate(template_str, args, num_args, out_buf, out_cap));
}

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
cmn_error_e cmn_i18n_tr_interpolate(const char *catalog_key,
                                    const cfc_i18n_arg_t *args, size_t num_args,
                                    char *out_buf, size_t out_cap) {
  cfc_i18n_t *i18n = NULL;
  cfc_error_e cfc_rc;

  cfc_rc = cfc_i18n_get_default(&i18n);
  if (cfc_rc != CFC_OK) {
    return cmn_error_map_cfc(cfc_rc);
  }
  return cmn_error_map_cfc(cfc_i18n_tr_interpolate(i18n, catalog_key, args,
                                                   num_args, out_buf, out_cap));
}

/* ========================================================================== */
/* Typed Preferences & Encrypted Secret Datastore                             */
/* ========================================================================== */

/**
 * @brief Opens and hydrates a preferences and encrypted-secret datastore.
 * @param config Optional backend configuration (NULL opens an in-memory store).
 * @param out_prefs Non-NULL output pointer receiving the opened store handle.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_preferences_open(const cfc_preferences_config_t *config,
                                 cmn_preferences_t **out_prefs) {
  return cmn_error_map_cfc(cfc_preferences_open(config, out_prefs));
}

/**
 * @brief Explicitly flushes in-memory preferences and secrets to the configured
 * persistent backend.
 * @param prefs Non-NULL preferences handle.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_preferences_flush(cmn_preferences_t *prefs) {
  return cmn_error_map_cfc(cfc_preferences_flush(prefs));
}

/**
 * @brief Flushes pending changes, destroys owned reactive signals, scrubs
 * secret ciphertexts, closes the store, and sets `*prefs = NULL`.
 * @param prefs Non-NULL address of a `cmn_preferences_t *` pointer.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_preferences_close(cmn_preferences_t **prefs) {
  return cmn_error_map_cfc(cfc_preferences_close(prefs));
}

/**
 * @brief Stores a NUL-terminated UTF-8 string preference under `key`.
 * @param prefs Non-NULL preferences handle.
 * @param key Non-NULL, non-empty preference key.
 * @param value Non-NULL UTF-8 string value.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_preferences_set_string(cmn_preferences_t *prefs,
                                       const char *key, const char *value) {
  return cmn_error_map_cfc(cfc_preferences_set_string(prefs, key, value));
}

/**
 * @brief Reads a heap-allocated copy of a string preference stored under `key`
 * (caller frees `*out_value` via `cmn_free`).
 * @param prefs Non-NULL preferences handle.
 * @param key Non-NULL, non-empty preference key.
 * @param out_value Non-NULL output pointer receiving a newly allocated copy.
 * @return CMN_SUCCESS on success, CMN_ERR_NOT_FOUND if absent, or error code.
 */
cmn_error_e cmn_preferences_get_string(const cmn_preferences_t *prefs,
                                       const char *key, char **out_value) {
  return cmn_error_map_cfc(cfc_preferences_get_string(prefs, key, out_value));
}

/**
 * @brief Stores a signed 32-bit integer preference under `key`.
 * @param prefs Non-NULL preferences handle.
 * @param key Non-NULL, non-empty preference key.
 * @param value Signed 32-bit integer value.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_preferences_set_int32(cmn_preferences_t *prefs, const char *key,
                                      int32_t value) {
  return cmn_error_map_cfc(cfc_preferences_set_int32(prefs, key, value));
}

/**
 * @brief Reads a signed 32-bit integer preference stored under `key`.
 * @param prefs Non-NULL preferences handle.
 * @param key Non-NULL, non-empty preference key.
 * @param out_value Non-NULL output pointer receiving the `int32_t` value.
 * @return CMN_SUCCESS on success, CMN_ERR_NOT_FOUND if absent, or error code.
 */
cmn_error_e cmn_preferences_get_int32(const cmn_preferences_t *prefs,
                                      const char *key, int32_t *out_value) {
  return cmn_error_map_cfc(cfc_preferences_get_int32(prefs, key, out_value));
}

/**
 * @brief Stores a signed 64-bit integer preference under `key`.
 * @param prefs Non-NULL preferences handle.
 * @param key Non-NULL, non-empty preference key.
 * @param value Signed 64-bit integer value.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_preferences_set_int64(cmn_preferences_t *prefs, const char *key,
                                      int64_t value) {
  return cmn_error_map_cfc(cfc_preferences_set_int64(prefs, key, value));
}

/**
 * @brief Reads a signed 64-bit integer preference stored under `key`.
 * @param prefs Non-NULL preferences handle.
 * @param key Non-NULL, non-empty preference key.
 * @param out_value Non-NULL output pointer receiving the `int64_t` value.
 * @return CMN_SUCCESS on success, CMN_ERR_NOT_FOUND if absent, or error code.
 */
cmn_error_e cmn_preferences_get_int64(const cmn_preferences_t *prefs,
                                      const char *key, int64_t *out_value) {
  return cmn_error_map_cfc(cfc_preferences_get_int64(prefs, key, out_value));
}

/**
 * @brief Stores an IEEE-754 double-precision float preference under `key`.
 * @param prefs Non-NULL preferences handle.
 * @param key Non-NULL, non-empty preference key.
 * @param value Double-precision value.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_preferences_set_float64(cmn_preferences_t *prefs,
                                        const char *key, double value) {
  return cmn_error_map_cfc(cfc_preferences_set_float64(prefs, key, value));
}

/**
 * @brief Reads an IEEE-754 double-precision float preference stored under
 * `key`.
 * @param prefs Non-NULL preferences handle.
 * @param key Non-NULL, non-empty preference key.
 * @param out_value Non-NULL output pointer receiving the `double` value.
 * @return CMN_SUCCESS on success, CMN_ERR_NOT_FOUND if absent, or error code.
 */
cmn_error_e cmn_preferences_get_float64(const cmn_preferences_t *prefs,
                                        const char *key, double *out_value) {
  return cmn_error_map_cfc(cfc_preferences_get_float64(prefs, key, out_value));
}

/**
 * @brief Stores a boolean preference (`CMN_TRUE` / `CMN_FALSE`) under `key`.
 * @param prefs Non-NULL preferences handle.
 * @param key Non-NULL, non-empty preference key.
 * @param value Boolean value.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_preferences_set_bool(cmn_preferences_t *prefs, const char *key,
                                     cmn_bool_t value) {
  return cmn_error_map_cfc(cfc_preferences_set_bool(
      prefs, key, (value != CMN_FALSE) ? CFC_TRUE : CFC_FALSE));
}

/**
 * @brief Reads a boolean preference stored under `key`.
 * @param prefs Non-NULL preferences handle.
 * @param key Non-NULL, non-empty preference key.
 * @param out_value Non-NULL output pointer receiving `CMN_TRUE` or `CMN_FALSE`.
 * @return CMN_SUCCESS on success, CMN_ERR_NOT_FOUND if absent, or error code.
 */
cmn_error_e cmn_preferences_get_bool(const cmn_preferences_t *prefs,
                                     const char *key, cmn_bool_t *out_value) {
  cfc_bool_e val = CFC_FALSE;
  cfc_error_e cfc_rc;

  if (out_value == NULL) {
    return CMN_ERR_INVAL;
  }
  cfc_rc = cfc_preferences_get_bool(prefs, key, &val);
  if (cfc_rc != CFC_OK) {
    return cmn_error_map_cfc(cfc_rc);
  }
  *out_value = (val != CFC_FALSE) ? CMN_TRUE : CMN_FALSE;
  return CMN_SUCCESS;
}

/**
 * @brief Checks whether `key` exists in `prefs`.
 * @param prefs Non-NULL preferences handle.
 * @param key Non-NULL, non-empty preference key.
 * @param out_exists Non-NULL output pointer receiving `CMN_TRUE` or
 * `CMN_FALSE`.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_preferences_has_key(const cmn_preferences_t *prefs,
                                    const char *key, cmn_bool_t *out_exists) {
  cfc_bool_e exists = CFC_FALSE;
  cfc_error_e cfc_rc;

  if (out_exists == NULL) {
    return CMN_ERR_INVAL;
  }
  cfc_rc = cfc_preferences_has_key(prefs, key, &exists);
  if (cfc_rc != CFC_OK) {
    return cmn_error_map_cfc(cfc_rc);
  }
  *out_exists = (exists != CFC_FALSE) ? CMN_TRUE : CMN_FALSE;
  return CMN_SUCCESS;
}

/**
 * @brief Removes `key` from `prefs`, resetting any active `observe_key` signal
 * to its default payload.
 * @param prefs Non-NULL preferences handle.
 * @param key Non-NULL, non-empty preference key.
 * @return CMN_SUCCESS on success, CMN_ERR_NOT_FOUND if absent, or error code.
 */
cmn_error_e cmn_preferences_remove_key(cmn_preferences_t *prefs,
                                       const char *key) {
  return cmn_error_map_cfc(cfc_preferences_remove_key(prefs, key));
}

/**
 * @brief Removes all entries from `prefs` and resets all active `observe_key`
 * signals to their default payloads.
 * @param prefs Non-NULL preferences handle.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_preferences_clear_all(cmn_preferences_t *prefs) {
  return cmn_error_map_cfc(cfc_preferences_clear_all(prefs));
}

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
cmn_error_e cmn_preferences_observe_key(cmn_preferences_t *prefs,
                                        const char *key,
                                        cfc_signal_payload_u default_payload,
                                        cfc_signal_type_e type,
                                        cfc_signal_t **out_signal) {
  return cmn_error_map_cfc(cfc_preferences_observe_key(
      prefs, key, default_payload, type, out_signal));
}

/**
 * @brief Configures an explicit 32-byte (256-bit) master key for authenticated
 * ChaCha20-HMAC-SHA256 secret encryption (pass `NULL, 0` to clear).
 * @param prefs Non-NULL preferences handle.
 * @param key 32-byte key buffer (or NULL when `key_len == 0`).
 * @param key_len Must be `32` (or `0` when `key == NULL`).
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_preferences_set_encryption_key(cmn_preferences_t *prefs,
                                               const unsigned char *key,
                                               size_t key_len) {
  return cmn_error_map_cfc(
      cfc_preferences_set_encryption_key(prefs, key, key_len));
}

/**
 * @brief Encrypts `plaintext` with authenticated ChaCha20-HMAC-SHA256
 * Encrypt-then-MAC (`c_orm_oauth2_encrypt_token`) and stores it under `key`.
 * @param prefs Non-NULL preferences handle.
 * @param key Non-NULL, non-empty secret key (e.g., `"oauth2_refresh_token"`).
 * @param plaintext Non-NULL NUL-terminated secret string.
 * @return CMN_SUCCESS on success, CMN_ERR_CRYPTO on crypto failure, or error
 * code.
 */
cmn_error_e cmn_preferences_set_secret(cmn_preferences_t *prefs,
                                       const char *key, const char *plaintext) {
  return cmn_error_map_cfc(cfc_preferences_set_secret(prefs, key, plaintext));
}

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
cmn_error_e cmn_preferences_get_secret(const cmn_preferences_t *prefs,
                                       const char *key, char **out_plaintext) {
  return cmn_error_map_cfc(
      cfc_preferences_get_secret(prefs, key, out_plaintext));
}

/**
 * @brief Scrubs `len` bytes at `buf` with zeroes using a compiler/LTO-resistant
 * volatile write barrier.
 * @param buf Buffer to scrub (may be NULL only when `len == 0`).
 * @param len Number of bytes to zero.
 * @return CMN_SUCCESS on success, or CMN_ERR_INVAL if `buf == NULL && len > 0`.
 */
cmn_error_e cmn_secure_zero(void *buf, size_t len) {
  return cmn_error_map_cfc(cfc_secure_zero(buf, len));
}

#if !defined(_WIN32) && !defined(__APPLE__) && !defined(__linux__) &&          \
    !defined(__unix__) && !defined(__CYGWIN__) && !defined(__EMSCRIPTEN__) &&  \
    !defined(__ANDROID__) && !defined(__DOS__) && !defined(__MSDOS__) &&       \
    !defined(MSDOS) && !defined(__WATCOMC__)

/**
 * @brief Sets the accessibility role for a widget.
 * @param widget The widget to modify.
 * @param role The accessibility role to set.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_a11y_set_role(void *widget, cmn_a11y_role_e role) {
  if (widget == NULL || role == CMN_A11Y_ROLE_NONE) {
    return CMN_ERR_INVAL;
  }
  ((cmn_widget_header_t *)widget)->a11y_role = role;
  return CMN_SUCCESS;
}

/**
 * @brief Sets the accessibility label (screen reader description) for a widget.
 * @param widget The widget to modify.
 * @param label The accessibility label string.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_a11y_set_label(void *widget, const char *label) {
  if (widget == NULL || label == NULL) {
    return CMN_ERR_INVAL;
  }
  return CMN_SUCCESS;
}

/**
 * @brief Sets the keyboard navigation tab index for a widget.
 * @param widget The widget to modify.
 * @param index The tab index.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_a11y_set_tabindex(void *widget, int index) {
  if (widget == NULL) {
    return CMN_ERR_INVAL;
  }
  ((cmn_widget_header_t *)widget)->a11y_tabindex = index;
  return CMN_SUCCESS;
}

#endif
