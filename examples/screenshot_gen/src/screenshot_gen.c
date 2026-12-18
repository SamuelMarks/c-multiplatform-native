/* clang-format off */
#include "screenshot_gen.h"
#include "screenshot_internal.h"
#include "cmn/string_safe.h"
#if defined(_WIN32)
#include <direct.h>
#else
#include <cfs/cfs.h>
#endif
#include <stddef.h>
#include <stdio.h>
#include <string.h>
/* clang-format on */

/**
 * @file screenshot_gen.c
 * @brief Platform detection, scene registry, dispatcher, Web HTML5 exporter,
 * and batch generator.
 */

/**
 * @brief Preserves the first non-success `cmn_error_e` between `prev` and
 * `next`.
 * @param prev Previous error status.
 * @param next New operation error status.
 * @return `prev` if non-success, otherwise `next`.
 */
cmn_error_e cmn_screenshot_combine_teardown_destroy(cmn_error_e prev,
                                                    cmn_error_e next) {
  return (prev != CMN_SUCCESS) ? prev : next;
}

/**
 * @brief Returns the canonical platform suffix string (`"macos"`, `"windows"`,
 * `"linux"`, or `"web"`) for the current target OS.
 * @param out_suffix Pointer to receive the static platform suffix string.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_screenshot_get_platform_suffix(const char **out_suffix) {
  if (out_suffix == NULL) {
    return CMN_ERR_INVAL;
  }
#if defined(_WIN32)
  *out_suffix = "windows";
#elif defined(__APPLE__)
  *out_suffix = "macos";
#elif defined(__EMSCRIPTEN__)
  *out_suffix = "web";
#else
  *out_suffix = "linux";
#endif
  return CMN_SUCCESS;
}

/** @brief Canonical base names for all 24 visual widget and app scenes. */
static const char *const g_scene_names[CMN_SCREENSHOT_SCENE_COUNT] = {
    "button",      "label",        "textbox",     "textview",     "checkbox",
    "radiobutton", "togglebutton", "line",        "slider",       "progress",
    "updown",      "popup",        "combo",       "listbox",      "imageview",
    "tableview",   "view",         "webview",     "panel",        "tabs",
    "splitview",   "inputs",       "hello_world", "password_flow"};

/**
 * @brief Returns the canonical base name for a given scene index (`0`..`23`).
 * @param scene_id Scene index (`0`..`CMN_SCREENSHOT_SCENE_COUNT - 1`).
 * @param out_name Pointer to receive the static scene base name string.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_screenshot_get_scene_name(int scene_id, const char **out_name) {
  if (scene_id < 0 || scene_id >= CMN_SCREENSHOT_SCENE_COUNT ||
      out_name == NULL) {
    return CMN_ERR_INVAL;
  }
  *out_name = g_scene_names[scene_id];
  return CMN_SUCCESS;
}

/**
 * @brief Captures a single visual widget or application scene by index
 * (`0`..`CMN_SCREENSHOT_SCENE_COUNT - 1`) to `filepath`.
 * @param scene_id Scene index (`0`..`CMN_SCREENSHOT_SCENE_COUNT - 1`).
 * @param filepath Destination PNG file path.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_screenshot_capture_scene(int scene_id, const char *filepath) {
  if (scene_id < 0 || scene_id >= CMN_SCREENSHOT_SCENE_COUNT ||
      filepath == NULL || filepath[0] == '\0') {
    return CMN_ERR_INVAL;
  }
  if (scene_id == 0) {
    return cmn_screenshot_capture_buttons_scene(filepath);
  }
  if (scene_id <= 10) {
    return cmn_screenshot_capture_control_scene(scene_id, filepath);
  }
  if (scene_id <= 20) {
    return cmn_screenshot_capture_view_scene(scene_id, filepath);
  }
  if (scene_id == 21) {
    return cmn_screenshot_capture_inputs_scene(filepath);
  }
  if (scene_id == 22) {
    return cmn_screenshot_capture_hello_world_scene(filepath);
  }
  return cmn_screenshot_capture_password_flow_scene(filepath);
}

/**
 * @brief Writes the HTML5 DOM document corresponding to a `cmn_web_widget.c`
 * scene (`0`..`CMN_SCREENSHOT_SCENE_COUNT - 1`) so a real headless browser can
 * render and screenshot the exact Web DOM widgets.
 * @param scene_id Scene index (`0`..`CMN_SCREENSHOT_SCENE_COUNT - 1`).
 * @param html_filepath Destination `.html` file path.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_screenshot_write_web_html(int scene_id,
                                          const char *html_filepath) {
  static const char *const prefix_a =
      "<!DOCTYPE html><html><head><meta charset=\"utf-8\"><style>"
      "body{margin:0;padding:20px 24px;box-sizing:border-box;width:480px;"
      "height:360px;font-family:system-ui,-apple-system,sans-serif;"
      "font-size:14px;background:#fff;color:#111827;}"
      ".fcol{display:flex;flex-direction:column;gap:14px;width:100%;}"
      ".chk{display:flex;align-items:center;gap:8px;}";
  static const char *const prefix_b =
      ".frow{display:flex;flex-direction:row;gap:16px;height:34px;}"
      ".grd{display:grid;grid-template-columns:1fr;gap:10px;width:100%;}"
      ".card{border:1px solid #9ca3af;box-sizing:border-box;}"
      ".tbar{display:flex;background:#f3f4f6;border-bottom:1px solid #d1d5db;}"
      ".tab{padding:7px 14px;font-size:12px;border-right:1px solid #d1d5db;}"
      "input[type=text],input[type=password],textarea,select{width:100%;box-"
      "sizing:border-box;padding:5px 8px;}"
      "button{height:32px;}</style></head><body>";
  static const char *const bodies[CMN_SCREENSHOT_SCENE_COUNT] = {
      /* 0: button */
      "<div class=\"fcol\"><span>Native OS Push Buttons (cmn_button_t)</span>"
      "<div class=\"frow\"><button style=\"flex:1\">Save Changes</button>"
      "<button style=\"flex:1\">Cancel</button></div>"
      "<button>Trigger Action (Click Me)</button>"
      "<span>Status: Button clicked 3 times</span></div>",
      /* 1: label */
      "<div class=\"fcol\"><span>Native OS Text Labels (cmn_label_t)</span>"
      "<span>Primary Heading: Cross-Platform C89 Native UI</span>"
      "<span>Multiline &amp; Ellipsis-Aware Typography Control</span>"
      "<span>Status: UTF-8 &amp; i18n Ready</span></div>",
      /* 2: textbox */
      "<div class=\"fcol\"><span>Single-Line Text &amp; Password Inputs "
      "(cmn_textbox_t)</span>"
      "<input type=\"text\" value=\"https://api.cmn.dev/v1/sync\">"
      "<input type=\"password\" value=\"super_secret_token\">"
      "<span>Supports plain text, password masking &amp; "
      "selection</span></div>",
      /* 3: textview */
      "<div class=\"fcol\"><span>Multi-Line Scrollable Text Editor "
      "(cmn_textview_t)</span>"
      "<textarea readonly "
      "style=\"height:210px;resize:none;overflow-y:scroll;font-family:"
      "monospace\">"
      "[INFO] Initialized cmn v0.1.0 runtime&#10;"
      "[INFO] Loaded SQLite Room database schema&#10;"
      "[SYNC] Fetched 24 records from remote endpoint&#10;"
      "[A11Y] Attached native accessibility tree roles</textarea></div>",
      /* 4: checkbox */
      "<div class=\"fcol\"><span>Two-State &amp; Tri-State Checkboxes "
      "(cmn_checkbox_t)</span>"
      "<label class=\"chk\"><input type=\"checkbox\" checked> Enable automatic "
      "background database sync</label>"
      "<label class=\"chk\"><input type=\"checkbox\"> Send anonymous crash "
      "diagnostics</label>"
      "<label class=\"chk\"><input type=\"checkbox\" id=\"cbm\"> Select all "
      "workspace modules (Tri-State Mixed)</label>"
      "<script>document.getElementById('cbm').indeterminate=true;</script></"
      "div>",
      /* 5: radiobutton */
      "<div class=\"fcol\"><span>Mutually Exclusive Radio Buttons "
      "(cmn_radiobutton_t)</span>"
      "<label class=\"chk\"><input type=\"radio\" name=\"r\" checked> Release "
      "Mode (-O3, LTO Enabled)</label>"
      "<label class=\"chk\"><input type=\"radio\" name=\"r\"> Debug Mode (-g, "
      "AddressSanitizer)</label>"
      "<label class=\"chk\"><input type=\"radio\" name=\"r\"> Minimum Size "
      "(-Os, Strip Symbols)</label></div>",
      /* 6: togglebutton */
      "<div class=\"fcol\"><span>Latching Push Toggle Buttons "
      "(cmn_togglebutton_t)</span>"
      "<button style=\"width:260px;background:#2563eb;color:#fff;border:1px "
      "solid #1d4ed8;border-radius:4px;font-weight:600\">Live Telemetry "
      "Stream: ON</button>"
      "<button style=\"width:260px;background:#f3f4f6;color:#111827;border:1px "
      "solid #9ca3af;border-radius:4px\">Offline Cache Mode: "
      "OFF</button></div>",
      /* 7: line */
      "<div class=\"fcol\"><span>Section 1: Network Configuration</span>"
      "<hr style=\"width:100%;border:none;border-top:1px solid #9ca3af\">"
      "<span>Section 2: Storage &amp; Encryption Settings</span>"
      "<hr style=\"width:100%;border:none;border-top:1px solid "
      "#9ca3af\"></div>",
      /* 8: slider */
      "<div class=\"fcol\"><span>Continuous &amp; Discrete Trackbar Sliders "
      "(cmn_slider_t)</span>"
      "<input type=\"range\" min=\"0\" max=\"100\" value=\"72\">"
      "<input type=\"range\" min=\"0\" max=\"100\" step=\"10\" value=\"40\">"
      "<span>Audio Gain: 72%   |   Thread Pool Scale: 40%</span></div>",
      /* 9: progress */
      "<div class=\"fcol\"><span>Progress Indicators (cmn_progress_t)</span>"
      "<progress max=\"100\" value=\"68\" "
      "style=\"width:100%;height:24px\"></progress>"
      "<progress max=\"100\" value=\"90\" "
      "style=\"width:100%;height:24px\"></progress>"
      "<span>Compiling C89 Targets: 68%  |  Linking Assets: 90%</span></div>",
      /* 10: updown */
      "<div class=\"fcol\"><span>Numeric Up/Down Stepper Control "
      "(cmn_updown_t)</span>"
      "<input type=\"number\" value=\"45\" step=\"5\" "
      "style=\"width:220px;padding:6px\">"
      "<span>Current Stepper Value: 45.0 (Step Increment: 5.0)</span></div>",
      /* 11: popup */
      "<div class=\"fcol\"><span>Drop-Down Selection PopUp (cmn_popup_t)</span>"
      "<select style=\"width:340px\"><option selected>macOS AppKit "
      "(Cocoa)</option>"
      "<option>Linux GTK+ 3</option><option>Windows Win32 (ComCtl32)</option>"
      "<option>WebAssembly (HTML5 DOM)</option></select>"
      "<span>Selected Target Backend: macOS AppKit (Cocoa)</span></div>",
      /* 12: combo */
      "<div class=\"fcol\"><span>Editable ComboBox Control (cmn_combo_t)</span>"
      "<input type=\"text\" value=\"sqlite://local_cache.db\" "
      "style=\"width:360px\">"
      "<span>Allows custom text entry or preset item selection</span></div>",
      /* 13: listbox */
      "<div class=\"fcol\"><span>Scrollable Checkable ListBox "
      "(cmn_listbox_t)</span>"
      "<select multiple size=\"6\" "
      "style=\"height:180px;font-family:monospace\">"
      "<option>[x] Core Signals &amp; Reactive State (cmn/signals.h)</option>"
      "<option selected>[x] CSS Flexbox &amp; Grid Layout Engine "
      "(cmn/layout.h)</option>"
      "<option>[ ] Room SQLite ORM Persistence (cmn/room.h)</option>"
      "<option>[x] UI Automation &amp; Screenshot Testing "
      "(cmn/automation.h)</option></select></div>",
      /* 14: imageview */
      "<div class=\"fcol\"><span>Native Raster &amp; Vector Image Display "
      "(cmn_imageview_t)</span>"
      "<svg xmlns=\"http://www.w3.org/2000/svg\" width=\"260\" height=\"160\" "
      "class=\"card\">"
      "<rect width=\"260\" height=\"160\" fill=\"#2e70c7\"/>"
      "<circle cx=\"200\" cy=\"44\" r=\"22\" fill=\"#f2c238\"/>"
      "<rect y=\"110\" width=\"260\" height=\"50\" fill=\"#38a873\"/></svg>"
      "<span>Scale Mode: CMN_SCALE_ASPECT (160x100 Preview)</span></div>",
      /* 15: tableview */
      "<div class=\"fcol\"><span>Multi-Column Data TableView "
      "(cmn_tableview_t)</span>"
      "<div class=\"card\" "
      "style=\"padding:8px;font-family:monospace;white-space:pre;height:"
      "190px\">"
      "ID              Module          Status          \n"
      "------------------------------------------------\n"
      "  101             auth_service    Running         \n"
      "&gt; 102             sqlite_sync     Synced          \n"
      "  103             ui_renderer     Active          </div></div>",
      /* 16: view */
      "<div class=\"fcol\"><span>Custom 2D Drawing Canvas (cmn_view_t)</span>"
      "<svg width=\"432\" height=\"180\" class=\"card\" "
      "style=\"background:#f5f8fd\">"
      "<rect x=\"20\" y=\"20\" width=\"120\" height=\"44\" fill=\"#337adb\"/>"
      "<circle cx=\"186\" cy=\"42\" r=\"26\" fill=\"#29a66b\"/>"
      "<line x1=\"230\" y1=\"64\" x2=\"360\" y2=\"20\" stroke=\"#e05240\" "
      "stroke-width=\"3\"/>"
      "<text x=\"20\" y=\"156\" font-weight=\"bold\" fill=\"#232a34\">2D "
      "Vector Canvas (cmn_view_t)</text></svg>"
      "<span>Supports custom paint &amp; input callbacks</span></div>",
      /* 17: webview */
      "<div class=\"fcol\"><span>Embedded Browser WebView "
      "(cmn_webview_t)</span>"
      "<div class=\"card\" style=\"height:200px\">"
      "<div style=\"background:#edf0f5;padding:6px "
      "10px;font-size:11px;border-bottom:1px solid #d1d5db\">"
      "URL: https://github.com/SamuelMarks/c-multiplatform-native</div>"
      "<div style=\"padding:12px 14px\">"
      "<div style=\"font-weight:bold;color:#1c529e;margin-bottom:8px\">cmn "
      "Embedded WebView Document</div>"
      "<div>Interactive HTML5/JS bridge inside native C89 "
      "window.</div></div></div></div>",
      /* 18: panel */
      "<div class=\"fcol\"><span>Grouped Panel Sub-Container "
      "(cmn_panel_t)</span>"
      "<div class=\"card\" "
      "style=\"border-radius:6px;background:#f9fafb;padding:12px;height:"
      "180px\">"
      "<div style=\"font-weight:600;font-size:12px;color:#374151\">Panel "
      "Container (cmn_panel_t)</div></div>"
      "<span>Supports bordered grouping and scrollable viewports</span></div>",
      /* 19: tabs */
      "<div class=\"fcol\"><span>Multi-Page Tabbed Container "
      "(cmn_tabs_t)</span>"
      "<div class=\"card\" style=\"border-radius:6px;height:200px\">"
      "<div class=\"tbar\"><div class=\"tab\" "
      "style=\"font-weight:600;background:#fff\">General</div>"
      "<div class=\"tab\">Database</div><div class=\"tab\">Advanced</div></div>"
      "<div style=\"padding:16px\">General Workspace Settings &amp; "
      "Preferences</div></div></div>",
      /* 20: splitview */
      "<div class=\"fcol\"><span>Resizable SplitView Divider "
      "(cmn_splitview_t)</span>"
      "<div class=\"card\" style=\"display:flex;height:200px\">"
      "<div style=\"width:45%;padding:12px;background:#f8fafc;border-right:4px "
      "solid #cbd5e1\">Navigation Tree</div>"
      "<div "
      "style=\"flex:1;padding:12px;background:#f1f5f9;white-space:pre-line\">"
      "Detail Inspector Pane&#10;Split Ratio: 45% / 55%</div></div></div>",
      /* 21: inputs */
      "<div class=\"grd\"><span>Search Filter (cmn_textbox_t):</span>"
      "<input type=\"text\" value=\"SELECT * FROM tasks WHERE id = 1\">"
      "<span>Event Log (Scrollable cmn_textview_t):</span>"
      "<textarea readonly style=\"height:170px;resize:none;overflow-y:scroll\">"
      "[01] Signal initialized (val = 0)&#10;"
      "[02] Route /login -&gt; /welcome&#10;"
      "[03] Room DAO synced 12 SQLite rows&#10;</textarea></div>",
      /* 22: hello_world */
      "<div class=\"fcol\"><span>Hello!, I'm a label</span>"
      "<button style=\"width:160px\">Click Me!</button>"
      "<textarea readonly style=\"height:190px;resize:none;overflow-y:scroll\">"
      "Button click (1)&#10;Button click (2)&#10;"
      "Button click (3)&#10;Button click (4)&#10;</textarea></div>",
      /* 23: password_flow */
      "<div class=\"grd\"><span>Username:</span>"
      "<input type=\"text\" value=\"samuel_marks\">"
      "<span>Password (min 4 chars):</span>"
      "<input type=\"password\" value=\"correct_horse_battery\">"
      "<span>Form Status: Valid (Ready)</span>"
      "<button style=\"width:180px\">Sign in / Sign up</button></div>"};
  static const char *const suffix = "</body></html>";
  FILE *fp = NULL;
  size_t len_a;
  size_t len_b;
  size_t len_body;
  size_t len_suf;
  cmn_error_e rc = CMN_SUCCESS;

  if (scene_id < 0 || scene_id >= CMN_SCREENSHOT_SCENE_COUNT ||
      html_filepath == NULL || html_filepath[0] == '\0') {
    return CMN_ERR_INVAL;
  }

#if defined(_MSC_VER) && (_MSC_VER >= 1400)
  if (fopen_s(&fp, html_filepath, "wb") != 0 || fp == NULL) {
    return CMN_ERR_IO;
  }
#else
  fp = fopen(html_filepath, "wb");
  if (fp == NULL) {
    return CMN_ERR_IO;
  }
#endif
  len_a = strlen(prefix_a);
  len_b = strlen(prefix_b);
  len_body = strlen(bodies[scene_id]);
  len_suf = strlen(suffix);
  if (fwrite(prefix_a, 1u, len_a, fp) != len_a ||
      fwrite(prefix_b, 1u, len_b, fp) != len_b ||
      fwrite(bodies[scene_id], 1u, len_body, fp) != len_body ||
      fwrite(suffix, 1u, len_suf, fp) != len_suf) {
    rc = CMN_ERR_IO;
    goto cleanup;
  }

cleanup:
  if (fclose(fp) != 0 && rc == CMN_SUCCESS) {
    rc = CMN_ERR_IO;
  }
  return rc;
}

#if !defined(_WIN32)
/**
 * @brief Maps a `cfs_errc` status code into `cmn_error_e` via
 * `cfc_error_from_cfs`.
 * @param cfs_err Error code returned by `c-fs`.
 * @return Corresponding `cmn_error_e` status code.
 */
static CMN_NO_DISCARD cmn_error_e map_cfs_error(cfs_errc cfs_err) {
  cfc_error_e cfc_err = CFC_ERR_IO;
  cfc_error_e map_rc;
  if (cfs_err == cfs_errc_file_exists) {
    return CMN_SUCCESS;
  }
  map_rc = cfc_error_from_cfs((int)cfs_err, &cfc_err);
  if (map_rc != CFC_OK) {
    return cmn_error_map_cfc(map_rc);
  }
  return cmn_error_map_cfc(cfc_err);
}

/**
 * @brief Creates directories for `p` and destroys `p`.
 * @param p Initialized `cfs_path` to create and destroy.
 * @param ec Error code output struct.
 * @return `CMN_SUCCESS` on success, or mapped `cmn_error_e` on failure.
 */
static cmn_error_e cfs_mkdir_and_destroy(cfs_path *p, cfs_error_code *ec) {
  cfs_errc cfs_rc = cfs_create_directories(p, ec);
  if (cfs_rc != cfs_errc_success) {
    cfs_path_destroy(p);
    return map_cfs_error(cfs_rc);
  }
  cfs_path_destroy(p);
  return CMN_SUCCESS;
}

/**
 * @brief Ensures `output_dir` exists via `c-fs` and releases temporary path
 * state.
 * @param output_dir Non-NULL target directory path.
 * @return `CMN_SUCCESS` on success, or mapped `cmn_error_e` on path failure.
 */
static cmn_error_e screenshot_dir_init_destroy(const char *output_dir) {
  cfs_path dir_path;
  cfs_error_code cfs_ec;
  cfs_errc cfs_rc;

  memset(&cfs_ec, 0, sizeof(cfs_ec));
  cfs_rc = cfs_path_init_str(&dir_path, output_dir);
  if (cfs_rc != cfs_errc_success) {
    return map_cfs_error(cfs_rc);
  }
  return cfs_mkdir_and_destroy(&dir_path, &cfs_ec);
}
#endif

/**
 * @brief Captures all real native widget and application screenshots for the
 * current host OS into `output_dir` using `_<platform>.png` filenames (or
 * `platform_override` when non-NULL).
 * @param output_dir Directory path where PNG files will be written.
 * @param platform_override Optional platform suffix override (e.g., `"macos"`,
 * `"windows"`, `"linux"`, `"web"`), or `NULL` to auto-detect the host OS.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_screenshot_generate_all(const char *output_dir,
                                        const char *platform_override) {
  const char *plat = platform_override;
  char path_buf[1024];
  cmn_error_e rc;
  int i;

  if (output_dir == NULL || output_dir[0] == '\0') {
    return CMN_ERR_INVAL;
  }

  if (plat == NULL || plat[0] == '\0') {
    rc = cmn_screenshot_get_platform_suffix(&plat);
    if (rc != CMN_SUCCESS) {
      return rc;
    }
  }

#if defined(_WIN32)
  if (_mkdir(output_dir) != 0) {
    path_buf[0] = '\0';
  }
#else
  rc = screenshot_dir_init_destroy(output_dir);
  if (rc != CMN_SUCCESS) {
    return rc;
  }
#endif

  for (i = 0; i < CMN_SCREENSHOT_SCENE_COUNT; ++i) {
    const char *name = NULL;
    rc = cmn_screenshot_get_scene_name(i, &name);
    if (rc != CMN_SUCCESS) {
      return rc;
    }
    rc = cmn_sprintf_s(path_buf, sizeof(path_buf), "%s/%s_%s.png", output_dir,
                       name, plat);
    if (rc != CMN_SUCCESS) {
      return rc;
    }
    rc = cmn_screenshot_capture_scene(i, path_buf);
    if (rc != CMN_SUCCESS) {
      return rc;
    }
  }

  return CMN_SUCCESS;
}
