/* clang-format off */
#include "cmn_win32_internal.h"
#include "handle_map.h"
#include "cmn/automation.h"
#include "cmn/memory.h"
#include "cmn/string_safe.h"
#include "cmn/a11y_i18n.h"
#if !defined(_MSC_VER) || (_MSC_VER >= 1500)
#include <shobjidl.h>
#endif
#include <commdlg.h>
#include <commctrl.h>
#include <string.h>
/* clang-format on */

/**
 * @file cmn_win32_widget.c
 * @brief Win32 core controls, box containers, menus, and file picker dialogs.
 */

/** @brief Mock flag to force `cmn_textbox_get_text` failure. */
static int g_cmn_mock_textbox_get_text_fail = 0;

/**
 * @brief Sets mock failure state for cmn_textbox_get_text.
 * @param fail Whether to fail (1) or not (0).
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_mock_textbox_get_text_set(int fail) {
  g_cmn_mock_textbox_get_text_fail = fail;
  return CMN_SUCCESS;
}

/** @brief Monotonically increasing Win32 menu item command ID counter. */
static int g_menu_item_id_counter = 1000;

/**
 * @brief Polymorphic destructor adapter for `cmn_vbox_t`.
 * @param ptr Address of the vbox pointer.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
static cmn_error_e destroy_vbox_adapter(void **ptr) {
  return cmn_vbox_destroy((cmn_vbox_t **)ptr);
}

/**
 * @brief Polymorphic destructor adapter for `cmn_hbox_t`.
 * @param ptr Address of the hbox pointer.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
static cmn_error_e destroy_hbox_adapter(void **ptr) {
  return cmn_hbox_destroy((cmn_hbox_t **)ptr);
}

/**
 * @brief Polymorphic destructor adapter for `cmn_button_t`.
 * @param ptr Address of the button pointer.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
static cmn_error_e destroy_button_adapter(void **ptr) {
  return cmn_button_destroy((cmn_button_t **)ptr);
}

/**
 * @brief Polymorphic destructor adapter for `cmn_label_t`.
 * @param ptr Address of the label pointer.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
static cmn_error_e destroy_label_adapter(void **ptr) {
  return cmn_label_destroy((cmn_label_t **)ptr);
}

/**
 * @brief Polymorphic destructor adapter for `cmn_textbox_t`.
 * @param ptr Address of the textbox pointer.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
static cmn_error_e destroy_textbox_adapter(void **ptr) {
  return cmn_textbox_destroy((cmn_textbox_t **)ptr);
}

/**
 * @brief Polymorphic destructor adapter for `cmn_textview_t`.
 * @param ptr Address of the textview pointer.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
static cmn_error_e destroy_textview_adapter(void **ptr) {
  return cmn_textview_destroy((cmn_textview_t **)ptr);
}

/**
 * @brief Polymorphic destructor adapter for `cmn_menu_t`.
 * @param ptr Address of the menu pointer.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
static cmn_error_e destroy_menu_adapter(void **ptr) {
  return cmn_menu_destroy((cmn_menu_t **)ptr);
}

/**
 * @brief Polymorphic destructor adapter for `cmn_filepicker_t`.
 * @param ptr Address of the filepicker pointer.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
static cmn_error_e destroy_filepicker_adapter(void **ptr) {
  return cmn_filepicker_destroy((cmn_filepicker_t **)ptr);
}

/**
 * @brief Converts a UTF-16 wide character string to a UTF-8 C buffer.
 * @param utf16 Input UTF-16 string.
 * @param utf8 Output UTF-8 buffer.
 * @param utf8_size Capacity of `utf8` in bytes.
 * @return CMN_SUCCESS on success.
 */
static cmn_error_e utf16_to_utf8(const WCHAR *utf16, char *utf8,
                                 int utf8_size) {
  WideCharToMultiByte(CP_UTF8, 0, utf16, -1, utf8, utf8_size, NULL, NULL);
  return CMN_SUCCESS;
}

/* --- Button --- */

/**
 * @brief Creates a new button widget.
 * @param out_button Pointer to store the created button.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_button_create(cmn_button_t **out_button) {
  cmn_error_e rc;
  cmn_button_t *btn = NULL;
  int slot = -1;
  int i;

  if (out_button == NULL) {
    return CMN_ERR_INVAL;
  }
  *out_button = NULL;
  rc = cmn_calloc(1, sizeof(cmn_button_t), (void **)&btn);
  if (rc != CMN_SUCCESS) {
    return rc;
  }

  rc = cmn_widget_header_init(&btn->base, CMN_WIDGET_KIND_BUTTON,
                              destroy_button_adapter);
  if (rc != CMN_SUCCESS) {
    goto cleanup;
  }
  rc = cmn_win32_register_window_class();
  if (rc != CMN_SUCCESS) {
    goto cleanup;
  }

  for (i = 0; i < CMN_WIN32_MAX_BUTTONS; ++i) {
    if (g_cmn_win32_button_map[i] == NULL) {
      slot = i;
      g_cmn_win32_button_map[i] = btn;
      break;
    }
  }
  btn->cmd_id = (slot >= 0) ? (100 + slot) : 0;

  btn->hwnd =
      CreateWindowExW(0, L"BUTTON", L"", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
                      0, 0, 100, 30, g_cmn_win32_parking_hwnd,
                      (HMENU)(INT_PTR)btn->cmd_id, GetModuleHandle(NULL), NULL);
  rc = cmn_win32_check_map_rc(cmn_handle_map_add((void *)btn->hwnd, btn));
  if (rc != CMN_SUCCESS) {
    goto cleanup;
  }

  *out_button = btn;
  return CMN_SUCCESS;

cleanup:
  if (slot >= 0) {
    g_cmn_win32_button_map[slot] = NULL;
  }
  if (btn->hwnd != NULL) {
    DestroyWindow(btn->hwnd);
    btn->hwnd = NULL;
  }
  return cmn_error_combine(rc, cmn_free((void **)&btn));
}

/**
 * @brief Sets the text of a button.
 * @param button The button to modify.
 * @param text The new text string.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_button_set_text(cmn_button_t *button, const char *text) {
  WCHAR wtext[256];
  cmn_error_e rc;
  if (button == NULL || text == NULL) {
    return CMN_ERR_INVAL;
  }
  rc = cmn_win32_utf8_to_utf16(text, wtext, 256);
  if (rc != CMN_SUCCESS) {
    return rc;
  }
  SetWindowTextW(button->hwnd, wtext);
  return CMN_SUCCESS;
}

/**
 * @brief Sets the click callback for a button.
 * @param button The button to modify.
 * @param on_click The callback function.
 * @param userdata User data to pass to the callback.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_button_set_on_click(cmn_button_t *button,
                                    cmn_button_click_fn on_click,
                                    void *userdata) {
  if (button == NULL || on_click == NULL) {
    return CMN_ERR_INVAL;
  }
  button->on_click = on_click;
  button->userdata = userdata;
  return CMN_SUCCESS;
}

/**
 * @brief Programmatically triggers a button's click event.
 * @param button The button to click.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_button_trigger_click(cmn_button_t *button) {
  if (button == NULL) {
    return CMN_ERR_INVAL;
  }
  if (button->on_click) {
    return button->on_click(button->userdata);
  }
  return CMN_SUCCESS;
}

/**
 * @brief Destroys a button and frees its memory.
 * @param button Pointer to the button pointer to destroy.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_button_destroy(cmn_button_t **button) {
  HWND hwnd;
  if (button == NULL || *button == NULL) {
    return CMN_ERR_INVAL;
  }
  if ((*button)->cmd_id >= 100 &&
      (*button)->cmd_id < 100 + CMN_WIN32_MAX_BUTTONS) {
    g_cmn_win32_button_map[(*button)->cmd_id - 100] = NULL;
  }
  hwnd = (*button)->hwnd;
  (*button)->hwnd = NULL;
  DestroyWindow(hwnd);
  return cmn_error_combine(
      cmn_win32_check_map_rc(cmn_handle_map_remove((void *)hwnd)),
      cmn_free((void **)button));
}

/* --- Label --- */

/**
 * @brief Creates a new label widget.
 * @param out_label Pointer to store the created label.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_label_create(cmn_label_t **out_label) {
  cmn_error_e rc;
  cmn_label_t *lbl = NULL;

  if (out_label == NULL) {
    return CMN_ERR_INVAL;
  }
  *out_label = NULL;
  rc = cmn_calloc(1, sizeof(cmn_label_t), (void **)&lbl);
  if (rc != CMN_SUCCESS) {
    return rc;
  }

  rc = cmn_widget_header_init(&lbl->base, CMN_WIDGET_KIND_LABEL,
                              destroy_label_adapter);
  if (rc != CMN_SUCCESS) {
    goto cleanup;
  }
  rc = cmn_win32_register_window_class();
  if (rc != CMN_SUCCESS) {
    goto cleanup;
  }
  lbl->hwnd = CreateWindowExW(
      0, L"STATIC", L"", WS_CHILD | WS_VISIBLE | SS_LEFT | SS_NOPREFIX, 0, 0,
      100, 30, g_cmn_win32_parking_hwnd, NULL, GetModuleHandle(NULL), NULL);
  rc = cmn_win32_check_map_rc(cmn_handle_map_add((void *)lbl->hwnd, lbl));
  if (rc != CMN_SUCCESS) {
    goto cleanup;
  }

  *out_label = lbl;
  return CMN_SUCCESS;

cleanup:
  if (lbl->hwnd != NULL) {
    DestroyWindow(lbl->hwnd);
    lbl->hwnd = NULL;
  }
  return cmn_error_combine(rc, cmn_free((void **)&lbl));
}

/**
 * @brief Sets the text of a label.
 * @param label The label to modify.
 * @param text The new text string.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_label_set_text(cmn_label_t *label, const char *text) {
  WCHAR wtext[256];
  cmn_error_e rc;
  if (label == NULL || text == NULL) {
    return CMN_ERR_INVAL;
  }
  rc = cmn_win32_utf8_to_utf16(text, wtext, 256);
  if (rc != CMN_SUCCESS) {
    return rc;
  }
  SetWindowTextW(label->hwnd, wtext);
  return CMN_SUCCESS;
}

/**
 * @brief Destroys a label and frees its memory.
 * @param label Pointer to the label pointer to destroy.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_label_destroy(cmn_label_t **label) {
  HWND hwnd;
  if (label == NULL || *label == NULL) {
    return CMN_ERR_INVAL;
  }
  hwnd = (*label)->hwnd;
  (*label)->hwnd = NULL;
  DestroyWindow(hwnd);
  return cmn_error_combine(
      cmn_win32_check_map_rc(cmn_handle_map_remove((void *)hwnd)),
      cmn_free((void **)label));
}

/* --- TextBox --- */

/**
 * @brief Creates a new text box widget.
 * @param out_textbox Pointer to store the created text box.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_textbox_create(cmn_textbox_t **out_textbox) {
  cmn_error_e rc;
  cmn_textbox_t *tb = NULL;

  if (out_textbox == NULL) {
    return CMN_ERR_INVAL;
  }
  *out_textbox = NULL;
  rc = cmn_calloc(1, sizeof(cmn_textbox_t), (void **)&tb);
  if (rc != CMN_SUCCESS) {
    return rc;
  }

  rc = cmn_widget_header_init(&tb->base, CMN_WIDGET_KIND_TEXTBOX,
                              destroy_textbox_adapter);
  if (rc != CMN_SUCCESS) {
    goto cleanup;
  }
  rc = cmn_win32_register_window_class();
  if (rc != CMN_SUCCESS) {
    goto cleanup;
  }
  tb->hwnd = CreateWindowExW(
      0, L"EDIT", L"", WS_CHILD | WS_VISIBLE | WS_BORDER | ES_AUTOHSCROLL, 0, 0,
      100, 30, g_cmn_win32_parking_hwnd, NULL, GetModuleHandle(NULL), NULL);
  rc = cmn_win32_check_map_rc(cmn_handle_map_add((void *)tb->hwnd, tb));
  if (rc != CMN_SUCCESS) {
    goto cleanup;
  }

  *out_textbox = tb;
  return CMN_SUCCESS;

cleanup:
  if (tb->hwnd != NULL) {
    DestroyWindow(tb->hwnd);
    tb->hwnd = NULL;
  }
  return cmn_error_combine(rc, cmn_free((void **)&tb));
}

/**
 * @brief Sets the text of a text box.
 * @param textbox The text box to modify.
 * @param text The new text string.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_textbox_set_text(cmn_textbox_t *textbox, const char *text) {
  cmn_error_e rc;
  WCHAR wtext[256];
  if (textbox == NULL || text == NULL) {
    return CMN_ERR_INVAL;
  }
  rc = cmn_win32_utf8_to_utf16(text, wtext, 256);
  if (rc != CMN_SUCCESS) {
    return rc;
  }
  if (textbox->hwnd) {
    SetWindowTextW(textbox->hwnd, wtext);
  }
  return cmn_strcpy_s(textbox->text_cache, sizeof(textbox->text_cache), text);
}

/**
 * @brief Configures whether a text box masks its characters as a password.
 * @param textbox The text box to modify.
 * @param is_password Non-zero to enable password masking, zero for plain text.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_textbox_set_password(cmn_textbox_t *textbox, int is_password) {
  LONG style;
  if (textbox == NULL) {
    return CMN_ERR_INVAL;
  }
  if (textbox->hwnd) {
    style = GetWindowLongW(textbox->hwnd, GWL_STYLE);
    if (is_password) {
      SetWindowLongW(textbox->hwnd, GWL_STYLE, style | ES_PASSWORD);
      SendMessageW(textbox->hwnd, EM_SETPASSWORDCHAR, (WPARAM)0x25CF, 0);
    } else {
      SetWindowLongW(textbox->hwnd, GWL_STYLE, style & ~ES_PASSWORD);
      SendMessageW(textbox->hwnd, EM_SETPASSWORDCHAR, 0, 0);
    }
    InvalidateRect(textbox->hwnd, NULL, TRUE);
  }
  return CMN_SUCCESS;
}

/**
 * @brief Gets the current text of a text box.
 * @param textbox The text box to query.
 * @param out_text Pointer to store the text string pointer.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_textbox_get_text(cmn_textbox_t *textbox,
                                 const char **out_text) {
  cmn_error_e rc;
  if (g_cmn_mock_textbox_get_text_fail) {
    return CMN_ERR_IO;
  }

  if (textbox == NULL || out_text == NULL) {
    return CMN_ERR_INVAL;
  }

  if (textbox->hwnd) {
    WCHAR wtext[1024];
    GetWindowTextW(textbox->hwnd, wtext, 1024);
    rc = utf16_to_utf8(wtext, textbox->text_cache, sizeof(textbox->text_cache));
    if (rc != CMN_SUCCESS) {
      return rc;
    }
  }

  *out_text = textbox->text_cache;
  return CMN_SUCCESS;
}

/**
 * @brief Destroys a text box and frees its memory.
 * @param textbox Pointer to the text box pointer to destroy.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_textbox_destroy(cmn_textbox_t **textbox) {
  HWND hwnd;
  if (textbox == NULL || *textbox == NULL) {
    return CMN_ERR_INVAL;
  }
  hwnd = (*textbox)->hwnd;
  (*textbox)->hwnd = NULL;
  DestroyWindow(hwnd);
  return cmn_error_combine(
      cmn_win32_check_map_rc(cmn_handle_map_remove((void *)hwnd)),
      cmn_free((void **)textbox));
}

/* --- TextView --- */

/** @brief Mock flag to force `cmn_textview_get_text` failure. */
static int g_cmn_mock_textview_get_text_fail = 0;

/**
 * @brief Sets mock failure state for cmn_textview_get_text.
 * @param fail Whether to fail (1) or not (0).
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_mock_textview_get_text_set(int fail) {
  g_cmn_mock_textview_get_text_fail = fail;
  return CMN_SUCCESS;
}

/**
 * @brief Creates a new multi-line scrollable text view widget.
 * @param out_textview Pointer to store the created text view.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_textview_create(cmn_textview_t **out_textview) {
  cmn_error_e rc;
  cmn_textview_t *tv = NULL;

  if (out_textview == NULL) {
    return CMN_ERR_INVAL;
  }
  *out_textview = NULL;
  rc = cmn_calloc(1, sizeof(cmn_textview_t), (void **)&tv);
  if (rc != CMN_SUCCESS) {
    return rc;
  }

  rc = cmn_widget_header_init(&tv->base, CMN_WIDGET_KIND_TEXTVIEW,
                              destroy_textview_adapter);
  if (rc != CMN_SUCCESS) {
    goto cleanup;
  }
  rc = cmn_win32_register_window_class();
  if (rc != CMN_SUCCESS) {
    goto cleanup;
  }
  tv->hwnd = CreateWindowExW(0, L"EDIT", L"",
                             WS_CHILD | WS_VISIBLE | WS_BORDER | ES_MULTILINE |
                                 WS_VSCROLL | ES_AUTOVSCROLL | ES_READONLY,
                             0, 0, 100, 100, g_cmn_win32_parking_hwnd, NULL,
                             GetModuleHandle(NULL), NULL);
  rc = cmn_win32_check_map_rc(cmn_handle_map_add((void *)tv->hwnd, tv));
  if (rc != CMN_SUCCESS) {
    goto cleanup;
  }

  *out_textview = tv;
  return CMN_SUCCESS;

cleanup:
  if (tv->hwnd != NULL) {
    DestroyWindow(tv->hwnd);
    tv->hwnd = NULL;
  }
  return cmn_error_combine(rc, cmn_free((void **)&tv));
}

/**
 * @brief Sets the entire text of a text view.
 * @param textview The text view to modify.
 * @param text The new text string.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_textview_set_text(cmn_textview_t *textview, const char *text) {
  cmn_error_e rc;
  WCHAR wtext[4096];
  if (textview == NULL || text == NULL) {
    return CMN_ERR_INVAL;
  }
  rc = cmn_win32_utf8_to_utf16(text, wtext, 4096);
  if (rc != CMN_SUCCESS) {
    return rc;
  }
  if (textview->hwnd) {
    SetWindowTextW(textview->hwnd, wtext);
  }
  return cmn_strcpy_s(textview->text_cache, sizeof(textview->text_cache), text);
}

/**
 * @brief Appends text to the end of a text view and scrolls to the bottom.
 * @param textview The text view to modify.
 * @param text The text string to append.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_textview_append_text(cmn_textview_t *textview,
                                     const char *text) {
  WCHAR wtext[4096];
  char crlf_buf[4096];
  size_t cur_len;
  size_t add_len;
  size_t i;
  size_t j = 0;
  cmn_error_e rc;
  if (textview == NULL || text == NULL) {
    return CMN_ERR_INVAL;
  }

  cur_len = strlen(textview->text_cache);
  add_len = strlen(text);
  if (cur_len + add_len + 1 < sizeof(textview->text_cache)) {
    rc = cmn_strcpy_s(textview->text_cache + cur_len,
                      sizeof(textview->text_cache) - cur_len, text);
    if (rc != CMN_SUCCESS) {
      return rc;
    }
  }

  for (i = 0; textview->text_cache[i] != '\0' && j + 2 < sizeof(crlf_buf);
       ++i) {
    if (textview->text_cache[i] == '\n' &&
        (i == 0 || textview->text_cache[i - 1] != '\r')) {
      crlf_buf[j++] = '\r';
    }
    crlf_buf[j++] = textview->text_cache[i];
  }
  crlf_buf[j] = '\0';

  rc = cmn_win32_utf8_to_utf16(crlf_buf, wtext, 4096);
  if (rc != CMN_SUCCESS) {
    return rc;
  }
  if (textview->hwnd) {
    SetWindowTextW(textview->hwnd, wtext);
  }
  return CMN_SUCCESS;
}

/**
 * @brief Gets the current text of a text view.
 * @param textview The text view to query.
 * @param out_text Pointer to store the text string pointer.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_textview_get_text(cmn_textview_t *textview,
                                  const char **out_text) {
  if (g_cmn_mock_textview_get_text_fail) {
    return CMN_ERR_IO;
  }

  if (textview == NULL || out_text == NULL) {
    return CMN_ERR_INVAL;
  }

  *out_text = textview->text_cache;
  return CMN_SUCCESS;
}

/**
 * @brief Destroys a text view and frees its memory.
 * @param textview Pointer to the text view pointer to destroy.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_textview_destroy(cmn_textview_t **textview) {
  HWND hwnd;
  if (textview == NULL || *textview == NULL) {
    return CMN_ERR_INVAL;
  }
  hwnd = (*textview)->hwnd;
  (*textview)->hwnd = NULL;
  DestroyWindow(hwnd);
  return cmn_error_combine(
      cmn_win32_check_map_rc(cmn_handle_map_remove((void *)hwnd)),
      cmn_free((void **)textview));
}

/* --- Layout Containers --- */

/**
 * @brief Creates a vertical box layout container.
 * @param out_vbox Pointer to store the created vertical box.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_vbox_create(cmn_vbox_t **out_vbox) {
  cmn_error_e rc;
  cmn_vbox_t *vbox = NULL;

  if (out_vbox == NULL) {
    return CMN_ERR_INVAL;
  }
  *out_vbox = NULL;
  rc = cmn_calloc(1, sizeof(cmn_vbox_t), (void **)&vbox);
  if (rc != CMN_SUCCESS) {
    return rc;
  }

  rc = cmn_widget_header_init(&vbox->base, CMN_WIDGET_KIND_VBOX,
                              destroy_vbox_adapter);
  if (rc != CMN_SUCCESS) {
    goto cleanup;
  }
  rc = cmn_win32_register_window_class();
  if (rc != CMN_SUCCESS) {
    goto cleanup;
  }
  vbox->hwnd = CreateWindowExW(0, CMN_WND_CLASS, L"", WS_CHILD | WS_VISIBLE, 0,
                               0, 460, 320, g_cmn_win32_parking_hwnd, NULL,
                               GetModuleHandle(NULL), NULL);
  rc = cmn_win32_check_map_rc(cmn_handle_map_add((void *)vbox->hwnd, vbox));
  if (rc != CMN_SUCCESS) {
    goto cleanup;
  }

  *out_vbox = vbox;
  return CMN_SUCCESS;

cleanup:
  if (vbox->hwnd != NULL) {
    DestroyWindow(vbox->hwnd);
    vbox->hwnd = NULL;
  }
  return cmn_error_combine(rc, cmn_free((void **)&vbox));
}

/**
 * @brief Destroys a vertical box layout container.
 * @param vbox Pointer to the vertical box pointer to destroy.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_vbox_destroy(cmn_vbox_t **vbox) {
  HWND hwnd;
  if (vbox == NULL || *vbox == NULL) {
    return CMN_ERR_INVAL;
  }
  hwnd = (*vbox)->hwnd;
  (*vbox)->hwnd = NULL;
  DestroyWindow(hwnd);
  return cmn_error_combine(
      cmn_win32_check_map_rc(cmn_handle_map_remove((void *)hwnd)),
      cmn_free((void **)vbox));
}

/**
 * @brief Creates a horizontal box layout container.
 * @param out_hbox Pointer to store the created horizontal box.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_hbox_create(cmn_hbox_t **out_hbox) {
  cmn_error_e rc;
  cmn_hbox_t *hbox = NULL;

  if (out_hbox == NULL) {
    return CMN_ERR_INVAL;
  }
  *out_hbox = NULL;
  rc = cmn_calloc(1, sizeof(cmn_hbox_t), (void **)&hbox);
  if (rc != CMN_SUCCESS) {
    return rc;
  }

  rc = cmn_widget_header_init(&hbox->base, CMN_WIDGET_KIND_HBOX,
                              destroy_hbox_adapter);
  if (rc != CMN_SUCCESS) {
    goto cleanup;
  }
  rc = cmn_win32_register_window_class();
  if (rc != CMN_SUCCESS) {
    goto cleanup;
  }
  hbox->hwnd = CreateWindowExW(0, CMN_WND_CLASS, L"", WS_CHILD | WS_VISIBLE, 0,
                               0, 410, 36, g_cmn_win32_parking_hwnd, NULL,
                               GetModuleHandle(NULL), NULL);
  rc = cmn_win32_check_map_rc(cmn_handle_map_add((void *)hbox->hwnd, hbox));
  if (rc != CMN_SUCCESS) {
    goto cleanup;
  }

  *out_hbox = hbox;
  return CMN_SUCCESS;

cleanup:
  if (hbox->hwnd != NULL) {
    DestroyWindow(hbox->hwnd);
    hbox->hwnd = NULL;
  }
  return cmn_error_combine(rc, cmn_free((void **)&hbox));
}

/**
 * @brief Destroys a horizontal box layout container.
 * @param hbox Pointer to the horizontal box pointer to destroy.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_hbox_destroy(cmn_hbox_t **hbox) {
  HWND hwnd;
  if (hbox == NULL || *hbox == NULL) {
    return CMN_ERR_INVAL;
  }
  hwnd = (*hbox)->hwnd;
  (*hbox)->hwnd = NULL;
  DestroyWindow(hwnd);
  return cmn_error_combine(
      cmn_win32_check_map_rc(cmn_handle_map_remove((void *)hwnd)),
      cmn_free((void **)hbox));
}

/* --- Menus --- */

/**
 * @brief Creates a new menu.
 * @param out_menu Pointer to store the created menu.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_menu_create(cmn_menu_t **out_menu) {
  cmn_error_e rc;
  cmn_menu_t *m = NULL;
  if (out_menu == NULL) {
    return CMN_ERR_INVAL;
  }
  *out_menu = NULL;
  rc = cmn_calloc(1, sizeof(cmn_menu_t), (void **)&m);
  if (rc != CMN_SUCCESS) {
    return rc;
  }

  rc = cmn_widget_header_init(&m->base, CMN_WIDGET_KIND_MENU,
                              destroy_menu_adapter);
  if (rc != CMN_SUCCESS) {
    goto cleanup;
  }
  m->hmenu = CreateMenu();
  *out_menu = m;
  return CMN_SUCCESS;

cleanup:;
  return cmn_error_combine(rc, cmn_free((void **)&m));
}

/**
 * @brief Destroys a menu and frees its memory.
 * @param menu Pointer to the menu pointer to destroy.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_menu_destroy(cmn_menu_t **menu) {
  if (menu == NULL || *menu == NULL) {
    return CMN_ERR_INVAL;
  }
  if ((*menu)->hmenu) {
    DestroyMenu((*menu)->hmenu);
  }
  return cmn_free((void **)menu);
}

/**
 * @brief Adds an item to a menu.
 * @param menu The menu to add the item to.
 * @param title The text of the menu item.
 * @param on_click The callback function when the item is clicked.
 * @param userdata User data passed to the callback.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_menu_add_item(cmn_menu_t *menu, const char *title,
                              cmn_error_e (*on_click)(void *), void *userdata) {
  WCHAR wtitle[256];
  int id;
  cmn_error_e rc;
  if (menu == NULL || title == NULL) {
    return CMN_ERR_INVAL;
  }
  if (menu->item_count >= CMN_WIN32_MAX_MENU_ITEMS) {
    return CMN_ERR_NOMEM;
  }

  rc = cmn_win32_utf8_to_utf16(title, wtitle, 256);
  if (rc != CMN_SUCCESS) {
    return rc;
  }

  menu->items[menu->item_count].on_click = on_click;
  menu->items[menu->item_count].userdata = userdata;
  menu->item_count++;

  id = g_menu_item_id_counter++;
  if (id - 1000 < CMN_WIN32_MAX_GLOBAL_MENU_ITEMS) {
    g_cmn_win32_menu_item_map[id - 1000].on_click = on_click;
    g_cmn_win32_menu_item_map[id - 1000].userdata = userdata;
  }

  AppendMenuW(menu->hmenu, MF_STRING, (UINT_PTR)id, wtitle);
  return CMN_SUCCESS;
}

/**
 * @brief Programmatically triggers a menu item's callback by index.
 * @param menu The menu containing the item.
 * @param index The 0-based index of the menu item to trigger.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_menu_trigger_item(cmn_menu_t *menu, int index) {
  if (menu == NULL || index < 0 || index >= menu->item_count) {
    return CMN_ERR_INVAL;
  }
  if (menu->items[index].on_click != NULL) {
    return menu->items[index].on_click(menu->items[index].userdata);
  }
  return CMN_SUCCESS;
}

/**
 * @brief Sets the main menu bar for a window.
 * @param window The window to set the menu on.
 * @param menu The menu to attach.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_window_set_menu(cmn_window_t *window, cmn_menu_t *menu) {
  if (menu == NULL) {
    return CMN_ERR_INVAL;
  }
  if (window != NULL) {
    SetMenu(window->hwnd, menu->hmenu);
  }
  return CMN_SUCCESS;
}

/* --- File Picker --- */

/**
 * @brief Creates a new file picker dialog.
 * @param out_filepicker Pointer to store the created file picker.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_filepicker_create(cmn_filepicker_t **out_filepicker) {
  cmn_error_e rc;
  cmn_filepicker_t *fp = NULL;
  if (out_filepicker == NULL) {
    return CMN_ERR_INVAL;
  }
  *out_filepicker = NULL;
  rc = cmn_calloc(1, sizeof(cmn_filepicker_t), (void **)&fp);
  if (rc != CMN_SUCCESS) {
    return rc;
  }
  rc = cmn_widget_header_init(&fp->base, CMN_WIDGET_KIND_FILEPICKER,
                              destroy_filepicker_adapter);
  if (rc != CMN_SUCCESS) {
    goto cleanup;
  }
  fp->path[0] = '\0';
  *out_filepicker = fp;
  return CMN_SUCCESS;

cleanup:;
  return cmn_error_combine(rc, cmn_free((void **)&fp));
}

/** @brief Mock flag to bypass `cmn_filepicker_show_dialog`. */
static int g_cmn_mock_filepicker_show_dialog_bypass = 0;

/**
 * @brief Sets mock bypass state for cmn_filepicker_show_dialog.
 * @param bypass 1 to bypass, 0 for normal behavior.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_mock_filepicker_show_dialog_set(int bypass) {
  g_cmn_mock_filepicker_show_dialog_bypass = bypass;
  return CMN_SUCCESS;
}

/**
 * @brief Shows the file picker dialog and waits for user selection.
 * @param filepicker The file picker to show.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_filepicker_show_dialog(cmn_filepicker_t *filepicker) {
  if (filepicker == NULL) {
    return CMN_ERR_INVAL;
  }

  if (g_cmn_mock_filepicker_show_dialog_bypass) {
    return CMN_SUCCESS;
  }

#ifdef CMN_TESTING
  return cmn_strcpy_s(filepicker->path, sizeof(filepicker->path), "/tmp/test");
#elif defined(__IFileOpenDialog_INTERFACE_DEFINED__)
  {
    IFileOpenDialog *pFileOpen;
    HRESULT hr = CoCreateInstance(&CLSID_FileOpenDialog, NULL, CLSCTX_ALL,
                                  &IID_IFileOpenDialog, (void **)&pFileOpen);

    if (SUCCEEDED(hr)) {
      hr = pFileOpen->lpVtbl->Show(pFileOpen, NULL);
      if (SUCCEEDED(hr)) {
        IShellItem *pItem;
        hr = pFileOpen->lpVtbl->GetResult(pFileOpen, &pItem);
        if (SUCCEEDED(hr)) {
          PWSTR pszFilePath;
          hr = pItem->lpVtbl->GetDisplayName(pItem, SIGDN_FILESYSPATH,
                                             &pszFilePath);
          if (SUCCEEDED(hr)) {
            int len = WideCharToMultiByte(CP_UTF8, 0, pszFilePath, -1, NULL, 0,
                                          NULL, NULL);
            if (len > 0 && len < MAX_PATH) {
              WideCharToMultiByte(CP_UTF8, 0, pszFilePath, -1, filepicker->path,
                                  len, NULL, NULL);
            }
            CoTaskMemFree(pszFilePath);
          }
          pItem->lpVtbl->Release(pItem);
        }
      }
      pFileOpen->lpVtbl->Release(pFileOpen);
    }
  }
  return CMN_SUCCESS;
#else
  {
    OPENFILENAMEW ofn;
    WCHAR szFile[MAX_PATH];
    memset(&ofn, 0, sizeof(ofn));
    szFile[0] = L'\0';
    ofn.lStructSize = sizeof(ofn);
    ofn.lpstrFile = szFile;
    ofn.nMaxFile = MAX_PATH;
    ofn.Flags = OFN_PATHMUSTEXIST | OFN_FILEMUSTEXIST;
    if (GetOpenFileNameW(&ofn)) {
      int len =
          WideCharToMultiByte(CP_UTF8, 0, szFile, -1, NULL, 0, NULL, NULL);
      if (len > 0 && len < MAX_PATH) {
        WideCharToMultiByte(CP_UTF8, 0, szFile, -1, filepicker->path, len, NULL,
                            NULL);
      }
    }
  }
  return CMN_SUCCESS;
#endif
}

/**
 * @brief Gets the selected file path from the file picker.
 * @param filepicker The file picker to query.
 * @param out_path Pointer to store the selected file path string.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_filepicker_get_path(cmn_filepicker_t *filepicker,
                                    const char **out_path) {
  if (filepicker == NULL || out_path == NULL) {
    return CMN_ERR_INVAL;
  }
  *out_path = filepicker->path;
  return CMN_SUCCESS;
}

/**
 * @brief Destroys a file picker and frees its memory.
 * @param filepicker Pointer to the file picker pointer to destroy.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_filepicker_destroy(cmn_filepicker_t **filepicker) {
  if (filepicker == NULL || *filepicker == NULL) {
    return CMN_ERR_INVAL;
  }
  return cmn_free((void **)filepicker);
}
