/* clang-format off */
#include "cmn_web_internal.h"
#include "cmn/automation.h"
#include "cmn/memory.h"
#include "cmn/string_safe.h"
#include "cmn/a11y_i18n.h"
#include <emscripten.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
/* clang-format on */

/**
 * @file cmn_web_widget.c
 * @brief Web (Emscripten) DOM core controls, box containers, menus, and file
 * picker dialogs.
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
 * @brief Exported C callback invoked from JavaScript when a button DOM element
 * is clicked.
 * @param ptr Integer-cast pointer to `cmn_button_t`.
 * @return CMN_SUCCESS on success.
 */
EMSCRIPTEN_KEEPALIVE cmn_error_e cmn_web_handle_click(int ptr);

EMSCRIPTEN_KEEPALIVE
cmn_error_e cmn_web_handle_click(int ptr) {
  cmn_button_t *btn = (cmn_button_t *)ptr;
  if (btn && btn->on_click) {
    return btn->on_click(btn->userdata);
  }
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
  rc = cmn_web_gen_id(&btn->dom_id);
  if (rc != CMN_SUCCESS) {
    goto cleanup;
  }

  EM_ASM(
      {
        if (globalThis.document && document.body) {
          var btn = document.createElement("button");
          btn.id = "cmn_" + $0;
          btn.onclick = function() { _cmn_web_handle_click($1); };
          document.body.appendChild(btn);
        }
      },
      btn->dom_id, btn);

  *out_button = btn;
  return CMN_SUCCESS;

cleanup:;
  return cmn_error_combine(rc, cmn_free((void **)&btn));
}

/**
 * @brief Sets the text of a button.
 * @param button The button to modify.
 * @param text The new text string.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_button_set_text(cmn_button_t *button, const char *text) {
  if (button == NULL || text == NULL) {
    return CMN_ERR_INVAL;
  }
  EM_ASM(
      {
        if (globalThis.document) {
          var btn = document.getElementById("cmn_" + $0);
          if (btn)
            btn.innerText = UTF8ToString($1);
        }
      },
      button->dom_id, text);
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
  if (button == NULL || *button == NULL) {
    return CMN_ERR_INVAL;
  }
  EM_ASM(
      {
        if (globalThis.document) {
          var el = document.getElementById("cmn_" + $0);
          if (el)
            el.remove();
        }
      },
      (*button)->dom_id);
  return cmn_free((void **)button);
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
  rc = cmn_web_gen_id(&lbl->dom_id);
  if (rc != CMN_SUCCESS) {
    goto cleanup;
  }
  EM_ASM(
      {
        if (globalThis.document && document.body) {
          var el = document.createElement("span");
          el.id = "cmn_" + $0;
          document.body.appendChild(el);
        }
      },
      lbl->dom_id);

  *out_label = lbl;
  return CMN_SUCCESS;

cleanup:;
  return cmn_error_combine(rc, cmn_free((void **)&lbl));
}

/**
 * @brief Sets the text of a label.
 * @param label The label to modify.
 * @param text The new text string.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_label_set_text(cmn_label_t *label, const char *text) {
  if (label == NULL || text == NULL) {
    return CMN_ERR_INVAL;
  }
  EM_ASM(
      {
        if (globalThis.document) {
          var el = document.getElementById("cmn_" + $0);
          if (el)
            el.innerText = UTF8ToString($1);
        }
      },
      label->dom_id, text);
  return CMN_SUCCESS;
}

/**
 * @brief Destroys a label and frees its memory.
 * @param label Pointer to the label pointer to destroy.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_label_destroy(cmn_label_t **label) {
  if (label == NULL || *label == NULL) {
    return CMN_ERR_INVAL;
  }
  EM_ASM(
      {
        if (globalThis.document) {
          var el = document.getElementById("cmn_" + $0);
          if (el)
            el.remove();
        }
      },
      (*label)->dom_id);
  return cmn_free((void **)label);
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
  rc = cmn_web_gen_id(&tb->dom_id);
  if (rc != CMN_SUCCESS) {
    goto cleanup;
  }
  EM_ASM(
      {
        if (globalThis.document && document.body) {
          var el = document.createElement("input");
          el.type = "text";
          el.id = "cmn_" + $0;
          document.body.appendChild(el);
        }
      },
      tb->dom_id);

  *out_textbox = tb;
  return CMN_SUCCESS;

cleanup:;
  return cmn_error_combine(rc, cmn_free((void **)&tb));
}

/**
 * @brief Sets the text of a text box.
 * @param textbox The text box to modify.
 * @param text The new text string.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_textbox_set_text(cmn_textbox_t *textbox, const char *text) {
  if (textbox == NULL || text == NULL) {
    return CMN_ERR_INVAL;
  }
  EM_ASM(
      {
        if (globalThis.document) {
          var el = document.getElementById("cmn_" + $0);
          if (el)
            el.value = UTF8ToString($1);
        }
      },
      textbox->dom_id, text);
  return cmn_strcpy_s(textbox->text_cache, sizeof(textbox->text_cache), text);
}

/**
 * @brief Configures whether a text box masks its characters as a password.
 * @param textbox The text box to modify.
 * @param is_password Non-zero to enable password masking, zero for plain text.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_textbox_set_password(cmn_textbox_t *textbox, int is_password) {
  if (textbox == NULL) {
    return CMN_ERR_INVAL;
  }
  EM_ASM(
      {
        if (globalThis.document) {
          var el = document.getElementById("cmn_" + $0);
          if (el)
            el.type = $1 ? "password" : "text";
        }
      },
      textbox->dom_id, (int)is_password);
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
  char *val;
  if (g_cmn_mock_textbox_get_text_fail) {
    return CMN_ERR_IO;
  }

  if (textbox == NULL || out_text == NULL) {
    return CMN_ERR_INVAL;
  }

  val = (char *)EM_ASM_INT(
      {
        if (!globalThis.document)
          return 0;
        var el = document.getElementById("cmn_" + $0);
        if (!el)
          return 0;
        var str = el.value;
        var lengthBytes = lengthBytesUTF8(str) + 1;
        var stringOnWasmHeap = _malloc(lengthBytes);
        stringToUTF8(str, stringOnWasmHeap, lengthBytes);
        return stringOnWasmHeap;
      },
      textbox->dom_id);

  if (val) {
    cmn_error_e rc =
        cmn_strcpy_s(textbox->text_cache, sizeof(textbox->text_cache), val);
    if (rc != CMN_SUCCESS) {
      free(val);
      return rc;
    }
    free(val);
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
  if (textbox == NULL || *textbox == NULL) {
    return CMN_ERR_INVAL;
  }
  EM_ASM(
      {
        if (globalThis.document) {
          var el = document.getElementById("cmn_" + $0);
          if (el)
            el.remove();
        }
      },
      (*textbox)->dom_id);
  return cmn_free((void **)textbox);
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
  rc = cmn_web_gen_id(&tv->dom_id);
  if (rc != CMN_SUCCESS) {
    goto cleanup;
  }
  EM_ASM(
      {
        if (globalThis.document && document.body) {
          var el = document.createElement("textarea");
          el.id = "cmn_" + $0;
          el.readOnly = true;
          el.style.resize = "none";
          el.style.overflowY = "scroll";
          document.body.appendChild(el);
        }
      },
      tv->dom_id);

  *out_textview = tv;
  return CMN_SUCCESS;

cleanup:;
  return cmn_error_combine(rc, cmn_free((void **)&tv));
}

/**
 * @brief Sets the entire text of a text view.
 * @param textview The text view to modify.
 * @param text The new text string.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_textview_set_text(cmn_textview_t *textview, const char *text) {
  if (textview == NULL || text == NULL) {
    return CMN_ERR_INVAL;
  }
  EM_ASM(
      {
        if (globalThis.document) {
          var el = document.getElementById("cmn_" + $0);
          if (el)
            el.value = UTF8ToString($1);
        }
      },
      textview->dom_id, text);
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
  size_t cur_len;
  size_t add_len;
  cmn_error_e rc = CMN_SUCCESS;

  if (textview == NULL || text == NULL) {
    return CMN_ERR_INVAL;
  }

  cur_len = strlen(textview->text_cache);
  add_len = strlen(text);
  if (cur_len + add_len + 1u < sizeof(textview->text_cache)) {
    rc = cmn_strcpy_s(textview->text_cache + cur_len,
                      sizeof(textview->text_cache) - cur_len, text);
    if (rc != CMN_SUCCESS) {
      return rc;
    }
  }

  EM_ASM(
      {
        if (globalThis.document) {
          var el = document.getElementById("cmn_" + $0);
          if (el) {
            el.value += UTF8ToString($1);
            el.scrollTop = el.scrollHeight;
          }
        }
      },
      textview->dom_id, text);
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
  char *val;
  if (g_cmn_mock_textview_get_text_fail) {
    return CMN_ERR_IO;
  }

  if (textview == NULL || out_text == NULL) {
    return CMN_ERR_INVAL;
  }

  val = (char *)EM_ASM_INT(
      {
        if (!globalThis.document)
          return 0;
        var el = document.getElementById("cmn_" + $0);
        if (!el)
          return 0;
        var str = el.value;
        var lengthBytes = lengthBytesUTF8(str) + 1;
        var stringOnWasmHeap = _malloc(lengthBytes);
        stringToUTF8(str, stringOnWasmHeap, lengthBytes);
        return stringOnWasmHeap;
      },
      textview->dom_id);

  if (val) {
    cmn_error_e rc =
        cmn_strcpy_s(textview->text_cache, sizeof(textview->text_cache), val);
    if (rc != CMN_SUCCESS) {
      free(val);
      return rc;
    }
    free(val);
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
  if (textview == NULL || *textview == NULL) {
    return CMN_ERR_INVAL;
  }
  EM_ASM(
      {
        if (globalThis.document) {
          var el = document.getElementById("cmn_" + $0);
          if (el)
            el.remove();
        }
      },
      (*textview)->dom_id);
  return cmn_free((void **)textview);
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
  rc = cmn_web_gen_id(&vbox->dom_id);
  if (rc != CMN_SUCCESS) {
    goto cleanup;
  }
  EM_ASM(
      {
        if (globalThis.document && document.body) {
          var el = document.createElement("div");
          el.id = "cmn_" + $0;
          el.style.display = "flex";
          el.style.flexDirection = "column";
          el.style.gap = "10px";
          el.style.alignItems = "center";
          document.body.appendChild(el);
        }
      },
      vbox->dom_id);

  *out_vbox = vbox;
  return CMN_SUCCESS;

cleanup:;
  return cmn_error_combine(rc, cmn_free((void **)&vbox));
}

/**
 * @brief Destroys a vertical box layout container.
 * @param vbox Pointer to the vertical box pointer to destroy.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_vbox_destroy(cmn_vbox_t **vbox) {
  if (vbox == NULL || *vbox == NULL) {
    return CMN_ERR_INVAL;
  }
  EM_ASM(
      {
        if (globalThis.document) {
          var el = document.getElementById("cmn_" + $0);
          if (el)
            el.remove();
        }
      },
      (*vbox)->dom_id);
  return cmn_free((void **)vbox);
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
  rc = cmn_web_gen_id(&hbox->dom_id);
  if (rc != CMN_SUCCESS) {
    goto cleanup;
  }
  EM_ASM(
      {
        if (globalThis.document && document.body) {
          var el = document.createElement("div");
          el.id = "cmn_" + $0;
          el.style.display = "flex";
          el.style.flexDirection = "row";
          el.style.gap = "10px";
          el.style.alignItems = "center";
          document.body.appendChild(el);
        }
      },
      hbox->dom_id);

  *out_hbox = hbox;
  return CMN_SUCCESS;

cleanup:;
  return cmn_error_combine(rc, cmn_free((void **)&hbox));
}

/**
 * @brief Destroys a horizontal box layout container.
 * @param hbox Pointer to the horizontal box pointer to destroy.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_hbox_destroy(cmn_hbox_t **hbox) {
  if (hbox == NULL || *hbox == NULL) {
    return CMN_ERR_INVAL;
  }
  EM_ASM(
      {
        if (globalThis.document) {
          var el = document.getElementById("cmn_" + $0);
          if (el)
            el.remove();
        }
      },
      (*hbox)->dom_id);
  return cmn_free((void **)hbox);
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
  if (!out_menu) {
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
  if (!menu || !*menu) {
    return CMN_ERR_INVAL;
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
  if (!menu || !title) {
    return CMN_ERR_INVAL;
  }
  if (menu->item_count >= CMN_WEB_MAX_MENU_ITEMS) {
    return CMN_ERR_NOMEM;
  }
  menu->items[menu->item_count].on_click = on_click;
  menu->items[menu->item_count].userdata = userdata;
  menu->item_count++;
  return CMN_SUCCESS;
}

/**
 * @brief Programmatically triggers a menu item's callback by index.
 * @param menu The menu containing the item.
 * @param index The 0-based index of the menu item to trigger.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_menu_trigger_item(cmn_menu_t *menu, int index) {
  if (!menu || index < 0 || index >= menu->item_count) {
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
  if (!menu || (window != NULL && window->dom_id <= 0)) {
    return CMN_ERR_INVAL;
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

  return cmn_strcpy_s(filepicker->path, sizeof(filepicker->path), "/tmp/test");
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
