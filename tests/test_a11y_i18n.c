/* clang-format off */
#include <stdio.h>
#include <string.h>
#include "greatest.h"
#include "cmn/a11y_i18n.h"
#include "cmn/app.h"
#include "cmn/layout.h"
#include "cmn/memory.h"
#include "cmn/room.h"
#include "cmn/widget.h"
/* clang-format on */

/**
 * @file test_a11y_i18n.c
 * @brief Unit tests for internationalization (`cfc_i18n_t`), reactive RTL
 * layout flipping, typed preferences / ChaCha20-HMAC-SHA256 encrypted secrets
 * (`cfc_preferences_t`), and native widget accessibility (`a11y`).
 */

/**
 * @brief Writes a temporary UTF-8 file to disk for catalog test loading.
 * @param path Destination path.
 * @param content NUL-terminated UTF-8 payload.
 * @return CMN_SUCCESS on success, CMN_ERR_IO otherwise.
 */
static cmn_error_e write_temp_file_helper(const char *path,
                                          const char *content) {
  FILE *fp = NULL;
  size_t len = strlen(content);
  size_t written;

#if defined(_MSC_VER) && (_MSC_VER >= 1400)
  if (fopen_s(&fp, path, "wb") != 0) {
    fp = NULL;
  }
#else
  fp = fopen(path, "wb");
#endif
  if (fp == NULL) {
    return CMN_ERR_IO;
  }
  written = fwrite(content, 1u, len, fp);
  if (fclose(fp) != 0 || written != len) {
    return CMN_ERR_IO;
  }
  return CMN_SUCCESS;
}

/**
 * @brief Tests `cmn_i18n_init`, `cmn_i18n_set`, `cmn_i18n_get`, JSON string and
 * file catalogs (`cdd-c` + `c-fs`), locale switching, and OOM fault paths.
 * @return Greatest test result code.
 */
TEST test_i18n_catalogs_and_oom(void) {
  const char *catalog_file = "cmn_test_i18n_fr.json";
  cfc_i18n_t *cfc_inst = NULL;
  cfc_signal_t *rtl_sig = NULL;
  const char *loc = NULL;
  const char *str = NULL;
  char buf[64];
  int i;

  ASSERT_EQ(CMN_SUCCESS, cmn_i18n_reset());

  /* Argument validation */
  ASSERT_EQ(CMN_ERR_INVAL, cmn_i18n_get_cfc(NULL));
  ASSERT_EQ(CMN_ERR_INVAL, cmn_i18n_init(NULL, "{}"));
  ASSERT_EQ(CMN_ERR_INVAL, cmn_i18n_init("", "{}"));
  ASSERT_EQ(CMN_ERR_INVAL, cmn_i18n_init("en-US", NULL));
  ASSERT_EQ(CMN_ERR_INVAL, cmn_i18n_set(NULL, "val"));
  ASSERT_EQ(CMN_ERR_INVAL, cmn_i18n_set("key", NULL));
  ASSERT_EQ(CMN_ERR_INVAL, cmn_i18n_set("", "val"));
  ASSERT_EQ(CMN_ERR_INVAL, cmn_i18n_get(NULL, &str));
  ASSERT_EQ(CMN_ERR_INVAL, cmn_i18n_get("hello_world", NULL));
  ASSERT_EQ(CMN_ERR_INVAL, cmn_i18n_set_locale(NULL));
  ASSERT_EQ(CMN_ERR_INVAL, cmn_i18n_get_locale(NULL));
  ASSERT_EQ(CMN_ERR_INVAL, cmn_i18n_get_rtl_signal(NULL));

  /* OOM on lazy singleton creation for each i18n entry point */
  ASSERT_EQ(CMN_SUCCESS, cmn_i18n_reset());
  ASSERT_EQ(CMN_SUCCESS, cmn_mock_alloc_set(1, 0));
  ASSERT_EQ(CMN_ERR_NOMEM, cmn_i18n_set_locale("en-US"));
  ASSERT_EQ(CMN_SUCCESS, cmn_mock_alloc_set(0, 0));

  ASSERT_EQ(CMN_SUCCESS, cmn_i18n_reset());
  ASSERT_EQ(CMN_SUCCESS, cmn_mock_alloc_set(1, 0));
  ASSERT_EQ(CMN_ERR_NOMEM, cmn_i18n_get_locale(&loc));
  ASSERT_EQ(CMN_SUCCESS, cmn_mock_alloc_set(0, 0));

  ASSERT_EQ(CMN_SUCCESS, cmn_i18n_reset());
  ASSERT_EQ(CMN_SUCCESS, cmn_mock_alloc_set(1, 0));
  ASSERT_EQ(CMN_ERR_NOMEM, cmn_i18n_get_rtl_signal(&rtl_sig));
  ASSERT_EQ(CMN_SUCCESS, cmn_mock_alloc_set(0, 0));

  ASSERT_EQ(CMN_SUCCESS, cmn_i18n_reset());
  ASSERT_EQ(CMN_SUCCESS, cmn_mock_alloc_set(1, 0));
  ASSERT_EQ(CMN_ERR_NOMEM, cmn_i18n_load_catalog_json("en-US", "{}"));
  ASSERT_EQ(CMN_SUCCESS, cmn_mock_alloc_set(0, 0));

  ASSERT_EQ(CMN_SUCCESS, cmn_i18n_reset());
  ASSERT_EQ(CMN_SUCCESS, cmn_mock_alloc_set(1, 0));
  ASSERT_EQ(CMN_ERR_NOMEM, cmn_i18n_load_catalog_file("en-US", catalog_file));
  ASSERT_EQ(CMN_SUCCESS, cmn_mock_alloc_set(0, 0));

  ASSERT_EQ(CMN_SUCCESS, cmn_i18n_reset());
  ASSERT_EQ(CMN_SUCCESS, cmn_mock_alloc_set(1, 0));
  ASSERT_EQ(CMN_ERR_NOMEM, cmn_i18n_set("k", "v"));
  ASSERT_EQ(CMN_SUCCESS, cmn_mock_alloc_set(0, 0));

  ASSERT_EQ(CMN_SUCCESS, cmn_i18n_reset());
  ASSERT_EQ(CMN_SUCCESS, cmn_mock_alloc_set(1, 0));
  ASSERT_EQ(CMN_ERR_NOMEM, cmn_i18n_get("k", &str));
  ASSERT_EQ(CMN_SUCCESS, cmn_mock_alloc_set(0, 0));

  ASSERT_EQ(CMN_SUCCESS, cmn_i18n_reset());
  ASSERT_EQ(CMN_SUCCESS, cmn_mock_alloc_set(1, 0));
  ASSERT_EQ(CMN_ERR_NOMEM,
            cmn_i18n_tr_interpolate("k", NULL, 0u, buf, sizeof(buf)));
  ASSERT_EQ(CMN_SUCCESS, cmn_mock_alloc_set(0, 0));

  /* OOM sweep across cmn_i18n_init (covers get_default, set_locale, and set) */
  for (i = 0; i < 20; ++i) {
    cmn_error_e oom_rc;
    ASSERT_EQ(CMN_SUCCESS, cmn_i18n_reset());
    ASSERT_EQ(CMN_SUCCESS, cmn_mock_alloc_set(1, i));
    oom_rc = cmn_i18n_init("de-DE", "{\"hello\":\"Hallo\"}");
    ASSERT_EQ(CMN_SUCCESS, cmn_mock_alloc_set(0, 0));
    if (oom_rc == CMN_SUCCESS) {
      break;
    }
    ASSERT_EQ(CMN_ERR_NOMEM, oom_rc);
  }
  /* Also cover set_locale / set failure when default i18n already exists */
  ASSERT_EQ(CMN_SUCCESS, cmn_i18n_reset());
  ASSERT_EQ(CMN_SUCCESS, cmn_i18n_init("en-US", ""));
  for (i = 0; i < 12; ++i) {
    cmn_error_e oom_rc;
    ASSERT_EQ(CMN_SUCCESS, cmn_mock_alloc_set(1, i));
    oom_rc = cmn_i18n_init("ja-JP", "");
    ASSERT_EQ(CMN_SUCCESS, cmn_mock_alloc_set(0, 0));
    if (oom_rc == CMN_SUCCESS) {
      break;
    }
    ASSERT_EQ(CMN_ERR_NOMEM, oom_rc);
  }

  /* Primary Arabic subtag combinations & whitespace-only catalog_path */
  ASSERT_EQ(CMN_SUCCESS, cmn_i18n_reset());
  ASSERT_EQ(CMN_SUCCESS, cmn_i18n_init("00", " \t\r\n"));
  ASSERT_EQ(CMN_SUCCESS, cmn_i18n_get("hello_world", &str));
  ASSERT_STR_EQ("Hello, World!", str);

  ASSERT_EQ(CMN_SUCCESS, cmn_i18n_init("az", ""));
  ASSERT_EQ(CMN_SUCCESS, cmn_i18n_get("hello_world", &str));
  ASSERT_STR_EQ("Hello, World!", str);

  ASSERT_EQ(CMN_SUCCESS, cmn_i18n_init("artist", ""));
  ASSERT_EQ(CMN_SUCCESS, cmn_i18n_get("hello_world", &str));
  ASSERT_STR_EQ("Hello, World!", str);

  ASSERT_EQ(CMN_SUCCESS, cmn_i18n_init("AR", ""));
  ASSERT_EQ(CMN_SUCCESS, cmn_i18n_get("hello_world", &str));
  ASSERT_STR_EQ("مرحبا بالعالم", str);

  ASSERT_EQ(CMN_SUCCESS, cmn_i18n_init("ar-SA", "{}"));
  ASSERT_EQ(CMN_SUCCESS, cmn_i18n_get("hello_world", &str));
  ASSERT_STR_EQ("مرحبا بالعالم", str);

  ASSERT_EQ(CMN_SUCCESS, cmn_i18n_init("ar_EG", "{}"));
  ASSERT_EQ(CMN_SUCCESS, cmn_i18n_get("hello_world", &str));
  ASSERT_STR_EQ("مرحبا بالعالم", str);

  /* Flat and nested cdd-c JSON catalogs & strict parse error reporting */
  ASSERT_EQ(CMN_SUCCESS,
            cmn_i18n_init("en-US",
                          "  {\"greeting\":\"Hello\",\"auth\":{\"login\":\"Sign"
                          " In\"}}"));
  ASSERT_EQ(CMN_SUCCESS, cmn_i18n_get_cfc(&cfc_inst));
  ASSERT_NEQ(NULL, cfc_inst);
  ASSERT_EQ(CMN_SUCCESS, cmn_i18n_get_rtl_signal(&rtl_sig));
  ASSERT_NEQ(NULL, rtl_sig);
  ASSERT_EQ(CMN_SUCCESS, cmn_i18n_get_locale(&loc));
  ASSERT_STR_EQ("en-US", loc);

  ASSERT_EQ(CMN_SUCCESS, cmn_i18n_get("hello_world", &str));
  ASSERT_STR_EQ("Hello, World!", str);
  ASSERT_EQ(CMN_SUCCESS, cmn_i18n_get("greeting", &str));
  ASSERT_STR_EQ("Hello", str);
  ASSERT_EQ(CMN_SUCCESS, cmn_i18n_get("auth.login", &str));
  ASSERT_STR_EQ("Sign In", str);

  ASSERT_EQ(CMN_SUCCESS, cmn_i18n_set("greeting", "Hello Updated"));
  ASSERT_EQ(CMN_SUCCESS, cmn_i18n_get("greeting", &str));
  ASSERT_STR_EQ("Hello Updated", str);

  ASSERT_EQ(CMN_SUCCESS, cmn_i18n_get("unknown_key", &str));
  ASSERT_STR_EQ("unknown_key", str);

  ASSERT_EQ(CMN_ERR_PARSE, cmn_i18n_init("en-US", "{\"unclosed_key"));
  ASSERT_EQ(CMN_ERR_PARSE, cmn_i18n_load_catalog_json("en-US", "{\"broken\":"));

  /* File-based JSON catalog loading via c-fs + cdd-c */
  ASSERT_EQ(CMN_SUCCESS,
            write_temp_file_helper(
                catalog_file,
                "{\"nav\":{\"home\":\"Accueil\"},\"farewell\":\"Au revoir\"}"));
  ASSERT_EQ(CMN_SUCCESS, cmn_i18n_init("fr-FR", catalog_file));
  ASSERT_EQ(CMN_SUCCESS, cmn_i18n_get("nav.home", &str));
  ASSERT_STR_EQ("Accueil", str);
  ASSERT_EQ(CMN_SUCCESS, cmn_i18n_load_catalog_file("fr-CA", catalog_file));
  ASSERT_EQ(CMN_SUCCESS, cmn_i18n_set_locale("fr-CA"));
  ASSERT_EQ(CMN_SUCCESS, cmn_i18n_get("farewell", &str));
  ASSERT_STR_EQ("Au revoir", str);
  if (remove(catalog_file) != 0) {
    FAILm("Failed to remove temporary catalog file");
  }

  ASSERT_EQ(CMN_ERR_NOT_FOUND,
            cmn_i18n_init("fr-FR", "cmn_nonexistent_catalog_9999.json"));
  ASSERT_EQ(
      CMN_ERR_NOT_FOUND,
      cmn_i18n_load_catalog_file("fr-FR", "cmn_nonexistent_catalog_9999.json"));

  PASS();
}

/**
 * @brief Tests BCP-47 RTL detection, CLDR pluralization, `{{key}}` template
 * interpolation, and reactive RTL layout flipping on `cmn_flex_t` and
 * `cmn_grid_t`.
 * @return Greatest test result code.
 */
TEST test_i18n_rtl_pluralize_interpolate_and_reactive_layout(void) {
  int is_rtl = -1;
  cfc_i18n_plural_forms_t forms;
  const char *selected = NULL;
  cfc_i18n_arg_t args[2];
  char out_buf[128];
  cmn_flex_t *flex = NULL;
  cmn_button_t *b1 = NULL;
  cmn_button_t *b2 = NULL;
  cmn_flex_item_style_t fs1;
  cmn_flex_item_style_t fs2;
  cmn_layout_rtl_binding_t *binding = NULL;
  cmn_rect_t r1;
  cmn_rect_t r2;

  /* BCP-47 RTL detection (primary tags + explicit script subtags) */
  ASSERT_EQ(CMN_ERR_INVAL, cmn_i18n_is_rtl(NULL, &is_rtl));
  ASSERT_EQ(CMN_ERR_INVAL, cmn_i18n_is_rtl("en-US", NULL));

  ASSERT_EQ(CMN_SUCCESS, cmn_i18n_is_rtl("en-US", &is_rtl));
  ASSERT_EQ(0, is_rtl);
  ASSERT_EQ(CMN_SUCCESS, cmn_i18n_is_rtl("artist", &is_rtl));
  ASSERT_EQ(0, is_rtl);
  ASSERT_EQ(CMN_SUCCESS, cmn_i18n_is_rtl("ar-Latn", &is_rtl));
  ASSERT_EQ(0, is_rtl);
  ASSERT_EQ(CMN_SUCCESS, cmn_i18n_is_rtl("az-Arab", &is_rtl));
  ASSERT_EQ(1, is_rtl);
  ASSERT_EQ(CMN_SUCCESS, cmn_i18n_is_rtl("ar", &is_rtl));
  ASSERT_EQ(1, is_rtl);
  ASSERT_EQ(CMN_SUCCESS, cmn_i18n_is_rtl("ar-SA", &is_rtl));
  ASSERT_EQ(1, is_rtl);
  ASSERT_EQ(CMN_SUCCESS, cmn_i18n_is_rtl("ar_EG", &is_rtl));
  ASSERT_EQ(1, is_rtl);
  ASSERT_EQ(CMN_SUCCESS, cmn_i18n_is_rtl("he-IL", &is_rtl));
  ASSERT_EQ(1, is_rtl);
  ASSERT_EQ(CMN_SUCCESS, cmn_i18n_is_rtl("fa-IR", &is_rtl));
  ASSERT_EQ(1, is_rtl);
  ASSERT_EQ(CMN_SUCCESS, cmn_i18n_is_rtl("ur-PK", &is_rtl));
  ASSERT_EQ(1, is_rtl);

  /* CLDR 6-category pluralization */
  memset(&forms, 0, sizeof(forms));
  forms.zero = "no messages";
  forms.one = "1 message";
  forms.two = "2 messages (dual)";
  forms.few = "a few messages";
  forms.many = "many messages";
  forms.other = "{{count}} messages";

  ASSERT_EQ(CMN_ERR_INVAL, cmn_i18n_pluralize("en-US", 1, NULL, &selected));
  ASSERT_EQ(CMN_SUCCESS,
            cmn_i18n_pluralize("en-US", (int64_t)0, &forms, &selected));
  ASSERT_STR_EQ("no messages", selected);
  ASSERT_EQ(CMN_SUCCESS,
            cmn_i18n_pluralize("en-US", (int64_t)1, &forms, &selected));
  ASSERT_STR_EQ("1 message", selected);
  ASSERT_EQ(CMN_SUCCESS,
            cmn_i18n_pluralize("en-US", (int64_t)5, &forms, &selected));
  ASSERT_STR_EQ("{{count}} messages", selected);

  ASSERT_EQ(CMN_SUCCESS,
            cmn_i18n_pluralize("ar-SA", (int64_t)2, &forms, &selected));
  ASSERT_STR_EQ("2 messages (dual)", selected);
  ASSERT_EQ(CMN_SUCCESS,
            cmn_i18n_pluralize("ar-SA", (int64_t)5, &forms, &selected));
  ASSERT_STR_EQ("a few messages", selected);
  ASSERT_EQ(CMN_SUCCESS,
            cmn_i18n_pluralize("ar-SA", (int64_t)15, &forms, &selected));
  ASSERT_STR_EQ("many messages", selected);

  /* {{key}} template interpolation and catalog tr_interpolate */
  args[0].key = "user";
  args[0].value = "Amira";
  args[1].key = "count";
  args[1].value = "7";

  ASSERT_EQ(CMN_ERR_INVAL,
            cmn_i18n_interpolate(NULL, args, 2u, out_buf, sizeof(out_buf)));
  ASSERT_EQ(CMN_ERR_PARSE, cmn_i18n_interpolate("Hello {{unclosed", args, 2u,
                                                out_buf, sizeof(out_buf)));
  ASSERT_EQ(CMN_ERR_OVERFLOW,
            cmn_i18n_interpolate("Hello {{user}}!", args, 2u, out_buf, 6u));
  ASSERT_EQ(CMN_SUCCESS,
            cmn_i18n_interpolate("Welcome, {{user}} ({{count}})!", args, 2u,
                                 out_buf, sizeof(out_buf)));
  ASSERT_STR_EQ("Welcome, Amira (7)!", out_buf);

  ASSERT_EQ(CMN_SUCCESS,
            cmn_i18n_init("en-US",
                          "{\"banner\":\"Hi {{user}}, you have {{count}} new "
                          "items.\"}"));
  ASSERT_EQ(CMN_SUCCESS, cmn_i18n_tr_interpolate("banner", args, 2u, out_buf,
                                                 sizeof(out_buf)));
  ASSERT_STR_EQ("Hi Amira, you have 7 new items.", out_buf);
  ASSERT_EQ(CMN_ERR_NOT_FOUND,
            cmn_i18n_tr_interpolate("missing_banner", args, 2u, out_buf,
                                    sizeof(out_buf)));

  /* Reactive RTL layout flipping via cmn_layout_bind_i18n_rtl */
  ASSERT_EQ(CMN_SUCCESS, cmn_flex_create(&flex));
  ASSERT_EQ(CMN_SUCCESS, cmn_button_create(&b1));
  ASSERT_EQ(CMN_SUCCESS, cmn_button_create(&b2));
  ASSERT_EQ(CMN_SUCCESS, cmn_flex_item_style_init(&fs1));
  fs1.flex_basis = 100;
  ASSERT_EQ(CMN_SUCCESS, cmn_flex_item_style_init(&fs2));
  fs2.flex_basis = 150;
  ASSERT_EQ(CMN_SUCCESS, cmn_flex_add_child(flex, b1, &fs1));
  ASSERT_EQ(CMN_SUCCESS, cmn_flex_add_child(flex, b2, &fs2));
  ASSERT_EQ(CMN_SUCCESS, cmn_flex_set_gap(flex, 0, 10));
  ASSERT_EQ(CMN_SUCCESS, cmn_flex_compute_layout(flex, 500, 80));

  ASSERT_EQ(CMN_SUCCESS, cmn_layout_bind_i18n_rtl(flex, &binding));
  ASSERT_EQ(CMN_SUCCESS, cmn_flex_get_child_rect(flex, b1, &r1));
  ASSERT_EQ(CMN_SUCCESS, cmn_flex_get_child_rect(flex, b2, &r2));
  ASSERT_EQ(0, r1.x);
  ASSERT_EQ(110, r2.x);

  /* Switch to Arabic RTL -> b1 mirrors to [400, 500], b2 mirrors to [240, 390]
   */
  ASSERT_EQ(CMN_SUCCESS, cmn_i18n_set_locale("ar-SA"));
  ASSERT_EQ(CMN_SUCCESS, cmn_flex_get_child_rect(flex, b1, &r1));
  ASSERT_EQ(CMN_SUCCESS, cmn_flex_get_child_rect(flex, b2, &r2));
  ASSERT_EQ(400, r1.x);
  ASSERT_EQ(240, r2.x);

  /* Switch back to English LTR -> b1 returns to 0, b2 returns to 110 */
  ASSERT_EQ(CMN_SUCCESS, cmn_i18n_set_locale("en-US"));
  ASSERT_EQ(CMN_SUCCESS, cmn_flex_get_child_rect(flex, b1, &r1));
  ASSERT_EQ(CMN_SUCCESS, cmn_flex_get_child_rect(flex, b2, &r2));
  ASSERT_EQ(0, r1.x);
  ASSERT_EQ(110, r2.x);

  ASSERT_EQ(CMN_SUCCESS, cmn_layout_rtl_binding_destroy(&binding));
  ASSERT_EQ(NULL, binding);
  ASSERT_EQ(CMN_SUCCESS, cmn_button_destroy(&b1));
  ASSERT_EQ(CMN_SUCCESS, cmn_button_destroy(&b2));
  ASSERT_EQ(CMN_SUCCESS, cmn_flex_destroy(&flex));
  PASS();
}

/**
 * @brief Tests `cmn_preferences_*` across in-memory, `c-fs` + `cdd-c` JSON
 * file, Room SQLite, reactive `observe_key` signals, and authenticated
 * ChaCha20-HMAC-SHA256 encrypted secrets.
 * @return Greatest test result code.
 */
TEST test_preferences_and_encrypted_secrets(void) {
  const char *json_prefs_path = "cmn_test_prefs_store.json";
  static const unsigned char master_key_a[32] = {
      0x10u, 0x11u, 0x12u, 0x13u, 0x14u, 0x15u, 0x16u, 0x17u,
      0x18u, 0x19u, 0x1Au, 0x1Bu, 0x1Cu, 0x1Du, 0x1Eu, 0x1Fu,
      0x20u, 0x21u, 0x22u, 0x23u, 0x24u, 0x25u, 0x26u, 0x27u,
      0x28u, 0x29u, 0x2Au, 0x2Bu, 0x2Cu, 0x2Du, 0x2Eu, 0x2Fu};
  static const unsigned char master_key_b[32] = {
      0x90u, 0x91u, 0x92u, 0x93u, 0x94u, 0x95u, 0x96u, 0x97u,
      0x98u, 0x99u, 0x9Au, 0x9Bu, 0x9Cu, 0x9Du, 0x9Eu, 0x9Fu,
      0xA0u, 0xA1u, 0xA2u, 0xA3u, 0xA4u, 0xA5u, 0xA6u, 0xA7u,
      0xA8u, 0xA9u, 0xAAu, 0xABu, 0xACu, 0xADu, 0xAEu, 0xAFu};
  cmn_preferences_t *prefs = NULL;
  cfc_preferences_config_t cfg;
  cmn_room_db_t *room_db = NULL;
  cfc_room_db_t *cfc_db = NULL;
  cfc_signal_t *theme_sig = NULL;
  cfc_signal_payload_u def_pay;
  const char *sig_str = NULL;
  char *str_val = NULL;
  char *secret_val = NULL;
  int32_t i32_val = 0;
  int64_t i64_val = (int64_t)0;
  double f64_val = 0.0;
  cmn_bool_t b_val = CMN_FALSE;
  cmn_bool_t exists = CMN_FALSE;
  char default_theme[] = "light";

  ASSERT_EQ(CMN_ERR_INVAL, cmn_preferences_open(NULL, NULL));
  ASSERT_EQ(CMN_ERR_INVAL, cmn_preferences_close(NULL));
  ASSERT_EQ(CMN_ERR_INVAL, cmn_secure_zero(NULL, 4u));

  /* 1. In-memory typed preferences + reactive observe_key */
  ASSERT_EQ(CMN_SUCCESS, cmn_preferences_open(NULL, &prefs));
  ASSERT_NEQ(NULL, prefs);

  ASSERT_EQ(CMN_ERR_INVAL, cmn_preferences_get_bool(prefs, "flag", NULL));
  ASSERT_EQ(CMN_ERR_NOT_FOUND, cmn_preferences_get_bool(prefs, "flag", &b_val));
  ASSERT_EQ(CMN_ERR_INVAL, cmn_preferences_has_key(prefs, "flag", NULL));
  ASSERT_EQ(CMN_ERR_INVAL, cmn_preferences_has_key(NULL, "flag", &exists));

  ASSERT_EQ(CMN_SUCCESS, cmn_preferences_has_key(prefs, "theme", &exists));
  ASSERT_EQ(CMN_FALSE, exists);

  memset(&def_pay, 0, sizeof(def_pay));
  def_pay.str_val = default_theme;
  ASSERT_EQ(CMN_SUCCESS,
            cmn_preferences_observe_key(prefs, "theme", def_pay,
                                        CFC_SIGNAL_TYPE_STRING, &theme_sig));
  ASSERT_EQ(CFC_OK, cfc_signal_string_get(theme_sig, &sig_str));
  ASSERT_STR_EQ("light", sig_str);

  ASSERT_EQ(CMN_SUCCESS, cmn_preferences_set_string(prefs, "theme", "dark"));
  ASSERT_EQ(CFC_OK, cfc_signal_string_get(theme_sig, &sig_str));
  ASSERT_STR_EQ("dark", sig_str);
  ASSERT_EQ(CMN_SUCCESS, cmn_preferences_has_key(prefs, "theme", &exists));
  ASSERT_EQ(CMN_TRUE, exists);
  ASSERT_EQ(CMN_SUCCESS, cmn_preferences_get_string(prefs, "theme", &str_val));
  ASSERT_STR_EQ("dark", str_val);
  ASSERT_EQ(CMN_SUCCESS, cmn_free((void **)&str_val));

  ASSERT_EQ(CMN_SUCCESS, cmn_preferences_set_int32(prefs, "font_px", 16));
  ASSERT_EQ(CMN_SUCCESS, cmn_preferences_get_int32(prefs, "font_px", &i32_val));
  ASSERT_EQ(16, i32_val);

  ASSERT_EQ(CMN_SUCCESS,
            cmn_preferences_set_int64(prefs, "last_sync_ms", (int64_t)1700000));
  ASSERT_EQ(CMN_SUCCESS,
            cmn_preferences_get_int64(prefs, "last_sync_ms", &i64_val));
  ASSERT_EQ((int64_t)1700000, i64_val);

  ASSERT_EQ(CMN_SUCCESS, cmn_preferences_set_float64(prefs, "zoom", 1.25));
  ASSERT_EQ(CMN_SUCCESS, cmn_preferences_get_float64(prefs, "zoom", &f64_val));
  ASSERT(f64_val > 1.24 && f64_val < 1.26);

  ASSERT_EQ(CMN_SUCCESS, cmn_preferences_set_bool(prefs, "compact", CMN_TRUE));
  ASSERT_EQ(CMN_SUCCESS, cmn_preferences_get_bool(prefs, "compact", &b_val));
  ASSERT_EQ(CMN_TRUE, b_val);
  ASSERT_EQ(CMN_SUCCESS, cmn_preferences_set_bool(prefs, "compact", CMN_FALSE));
  ASSERT_EQ(CMN_SUCCESS, cmn_preferences_get_bool(prefs, "compact", &b_val));
  ASSERT_EQ(CMN_FALSE, b_val);

  ASSERT_EQ(CMN_SUCCESS, cmn_preferences_remove_key(prefs, "theme"));
  ASSERT_EQ(CFC_OK, cfc_signal_string_get(theme_sig, &sig_str));
  ASSERT_STR_EQ("light", sig_str);

  ASSERT_EQ(CMN_SUCCESS, cmn_preferences_clear_all(prefs));
  ASSERT_EQ(CMN_ERR_NOT_FOUND,
            cmn_preferences_get_int32(prefs, "font_px", &i32_val));
  ASSERT_EQ(CMN_SUCCESS, cmn_preferences_flush(prefs));
  ASSERT_EQ(CMN_SUCCESS, cmn_preferences_close(&prefs));
  ASSERT_EQ(NULL, prefs);

  /* 2. c-fs + cdd-c JSON file backend + ChaCha20-HMAC-SHA256 encrypted OAuth2
   * secret */
  if (remove(json_prefs_path) != 0) {
    exists = CMN_FALSE;
  }
  memset(&cfg, 0, sizeof(cfg));
  cfg.backend = CFC_PREFS_BACKEND_CFS_JSON;
  cfg.file_path = json_prefs_path;
  cfg.auto_flush = CFC_TRUE;

  ASSERT_EQ(CMN_SUCCESS, cmn_preferences_open(&cfg, &prefs));
  ASSERT_EQ(CMN_SUCCESS,
            cmn_preferences_set_encryption_key(prefs, master_key_a, 32u));
  ASSERT_EQ(CMN_SUCCESS, cmn_preferences_set_string(prefs, "locale", "ar-SA"));
  ASSERT_EQ(CMN_SUCCESS,
            cmn_preferences_set_secret(prefs, "oauth2_refresh_token",
                                       "rt_live_super_secret_98765"));
  ASSERT_EQ(CMN_SUCCESS, cmn_preferences_close(&prefs));

  /* Re-open JSON store -> verify plaintext string + MAC-verified secret */
  ASSERT_EQ(CMN_SUCCESS, cmn_preferences_open(&cfg, &prefs));
  ASSERT_EQ(CMN_SUCCESS, cmn_preferences_get_string(prefs, "locale", &str_val));
  ASSERT_STR_EQ("ar-SA", str_val);
  ASSERT_EQ(CMN_SUCCESS, cmn_free((void **)&str_val));

  /* Wrong software master key fails HMAC-SHA256 verification on non-DPAPI
   * builds (MSVC uses OS-level Win32 DPAPI user-bound key protection). */
  ASSERT_EQ(CMN_SUCCESS,
            cmn_preferences_set_encryption_key(prefs, master_key_b, 32u));
#if !defined(_MSC_VER)
  ASSERT_EQ(CMN_ERR_CRYPTO, cmn_preferences_get_secret(
                                prefs, "oauth2_refresh_token", &secret_val));
#endif

  /* Correct master key decrypts cleanly */
  ASSERT_EQ(CMN_SUCCESS,
            cmn_preferences_set_encryption_key(prefs, master_key_a, 32u));
  ASSERT_EQ(CMN_SUCCESS, cmn_preferences_get_secret(
                             prefs, "oauth2_refresh_token", &secret_val));
  ASSERT_STR_EQ("rt_live_super_secret_98765", secret_val);
  ASSERT_EQ(CMN_SUCCESS, cmn_secure_zero(secret_val, strlen(secret_val)));
  ASSERT_EQ(CMN_SUCCESS, cmn_free((void **)&secret_val));
  ASSERT_EQ(CMN_SUCCESS, cmn_preferences_close(&prefs));
  if (remove(json_prefs_path) != 0) {
    FAILm("Failed to remove temporary JSON preferences file");
  }

  /* 3. Room SQLite backend persistence */
  ASSERT_EQ(CMN_SUCCESS, cmn_room_db_create(":memory:", &room_db));
  ASSERT_EQ(CMN_SUCCESS, cmn_room_db_get_cfc(room_db, &cfc_db));
  memset(&cfg, 0, sizeof(cfg));
  cfg.backend = CFC_PREFS_BACKEND_ROOM_SQLITE;
  cfg.room_db = cfc_db;
  cfg.auto_flush = CFC_TRUE;

  ASSERT_EQ(CMN_SUCCESS, cmn_preferences_open(&cfg, &prefs));
  ASSERT_EQ(CMN_SUCCESS, cmn_preferences_set_int32(prefs, "schema_v", 42));
  ASSERT_EQ(CMN_SUCCESS, cmn_preferences_close(&prefs));

  ASSERT_EQ(CMN_SUCCESS, cmn_preferences_open(&cfg, &prefs));
  ASSERT_EQ(CMN_SUCCESS,
            cmn_preferences_get_int32(prefs, "schema_v", &i32_val));
  ASSERT_EQ(42, i32_val);
  ASSERT_EQ(CMN_SUCCESS, cmn_preferences_close(&prefs));
  ASSERT_EQ(CMN_SUCCESS, cmn_room_db_destroy(&room_db));

  PASS();
}

/**
 * @brief Tests `cmn_a11y_set_role`, `cmn_a11y_set_label`, and
 * `cmn_a11y_set_tabindex` across all widget kinds and invalid handles.
 * @return Greatest test result code.
 */
TEST test_a11y_set(void) {
  cmn_app_t *app = NULL;
  cmn_window_t *win = NULL;
  cmn_button_t *btn = NULL;
  cmn_label_t *lbl = NULL;
  cmn_textbox_t *tb = NULL;
  cmn_textview_t *tv = NULL;
  cmn_vbox_t *vbox = NULL;
  cmn_hbox_t *hbox = NULL;
  cmn_menu_t *menu = NULL;

  ASSERT_EQ(CMN_SUCCESS, cmn_app_create(&app));
  ASSERT_EQ(CMN_SUCCESS, cmn_window_create(app, &win));
  ASSERT_EQ(CMN_SUCCESS, cmn_button_create(&btn));
  ASSERT_EQ(CMN_SUCCESS, cmn_label_create(&lbl));
  ASSERT_EQ(CMN_SUCCESS, cmn_textbox_create(&tb));
  ASSERT_EQ(CMN_SUCCESS, cmn_textview_create(&tv));
  ASSERT_EQ(CMN_SUCCESS, cmn_vbox_create(&vbox));
  ASSERT_EQ(CMN_SUCCESS, cmn_hbox_create(&hbox));
  ASSERT_EQ(CMN_SUCCESS, cmn_menu_create(&menu));

  ASSERT_EQ(CMN_ERR_INVAL, cmn_a11y_set_role(NULL, CMN_A11Y_ROLE_BUTTON));
  ASSERT_EQ(CMN_ERR_INVAL, cmn_a11y_set_role(btn, CMN_A11Y_ROLE_NONE));
  ASSERT_EQ(CMN_ERR_INVAL, cmn_a11y_set_role(btn, (cmn_a11y_role_e)99));
  ASSERT_EQ(CMN_ERR_INVAL, cmn_a11y_set_role(app, CMN_A11Y_ROLE_BUTTON));
  ASSERT_EQ(CMN_ERR_INVAL, cmn_a11y_set_role(menu, CMN_A11Y_ROLE_BUTTON));

  ASSERT_EQ(CMN_SUCCESS, cmn_a11y_set_role(btn, CMN_A11Y_ROLE_BUTTON));
  ASSERT_EQ(CMN_SUCCESS, cmn_a11y_set_role(lbl, CMN_A11Y_ROLE_LABEL));
  ASSERT_EQ(CMN_SUCCESS, cmn_a11y_set_role(win, CMN_A11Y_ROLE_WINDOW));
  ASSERT_EQ(CMN_SUCCESS, cmn_a11y_set_role(win, CMN_A11Y_ROLE_DIALOG));

  ASSERT_EQ(CMN_ERR_INVAL, cmn_a11y_set_label(NULL, "label"));
  ASSERT_EQ(CMN_ERR_INVAL, cmn_a11y_set_label(btn, NULL));
  ASSERT_EQ(CMN_ERR_INVAL, cmn_a11y_set_label(app, "label"));
  ASSERT_EQ(CMN_ERR_INVAL, cmn_a11y_set_label(menu, "label"));

  ASSERT_EQ(CMN_SUCCESS, cmn_a11y_set_label(win, "Main Window"));
  ASSERT_EQ(CMN_SUCCESS, cmn_a11y_set_label(btn, "Submit Button"));
  ASSERT_EQ(CMN_SUCCESS, cmn_a11y_set_label(lbl, "Username Label"));
  ASSERT_EQ(CMN_SUCCESS, cmn_a11y_set_label(tb, "Username Input"));
  ASSERT_EQ(CMN_SUCCESS, cmn_a11y_set_label(tv, "Log Output"));
  ASSERT_EQ(CMN_SUCCESS, cmn_a11y_set_label(vbox, "Vertical Container"));
  ASSERT_EQ(CMN_SUCCESS, cmn_a11y_set_label(hbox, "Horizontal Container"));

  ASSERT_EQ(CMN_ERR_INVAL, cmn_a11y_set_tabindex(NULL, 1));
  ASSERT_EQ(CMN_ERR_INVAL, cmn_a11y_set_tabindex(app, 1));
  ASSERT_EQ(CMN_SUCCESS, cmn_a11y_set_tabindex(win, 0));
  ASSERT_EQ(CMN_SUCCESS, cmn_a11y_set_tabindex(btn, 1));
  ASSERT_EQ(CMN_SUCCESS, cmn_a11y_set_tabindex(lbl, 2));
  ASSERT_EQ(CMN_SUCCESS, cmn_a11y_set_tabindex(tb, 3));
  ASSERT_EQ(CMN_SUCCESS, cmn_a11y_set_tabindex(tv, 4));
  ASSERT_EQ(CMN_SUCCESS, cmn_a11y_set_tabindex(vbox, 5));
  ASSERT_EQ(CMN_SUCCESS, cmn_a11y_set_tabindex(hbox, 6));

  ASSERT_EQ(CMN_SUCCESS, cmn_menu_destroy(&menu));
  ASSERT_EQ(CMN_SUCCESS, cmn_hbox_destroy(&hbox));
  ASSERT_EQ(CMN_SUCCESS, cmn_vbox_destroy(&vbox));
  ASSERT_EQ(CMN_SUCCESS, cmn_textview_destroy(&tv));
  ASSERT_EQ(CMN_SUCCESS, cmn_textbox_destroy(&tb));
  ASSERT_EQ(CMN_SUCCESS, cmn_label_destroy(&lbl));
  ASSERT_EQ(CMN_SUCCESS, cmn_button_destroy(&btn));
  ASSERT_EQ(CMN_SUCCESS, cmn_window_destroy(&win));
  ASSERT_EQ(CMN_SUCCESS, cmn_app_destroy(&app));
  PASS();
}

/**
 * @brief Test suite for a11y, i18n, and preferences functionality.
 */
SUITE(a11y_i18n_suite) {
  RUN_TEST(test_i18n_catalogs_and_oom);
  RUN_TEST(test_i18n_rtl_pluralize_interpolate_and_reactive_layout);
  RUN_TEST(test_preferences_and_encrypted_secrets);
  RUN_TEST(test_a11y_set);
}
