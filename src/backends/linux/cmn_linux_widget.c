/* clang-format off */
#include "cmn_linux_internal.h"
#include "handle_map.h"
#include "cmn/automation.h"
#include "cmn/memory.h"
#include "cmn/string_safe.h"
#include "cmn/a11y_i18n.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
/* clang-format on */

/**
 * @file cmn_linux_widget.c
 * @brief Linux GTK3/headless core controls, box containers, menus, and file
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
 * @brief GTK3 signal callback for button click events.
 * @param widget The GTK button widget.
 * @param data Pointer to `cmn_button_t`.
 * @return CMN_SUCCESS on success.
 */
static cmn_error_e on_button_clicked(GtkWidget *widget, gpointer data) {
  cmn_button_t *btn = (cmn_button_t *)data;
  if (widget == NULL || btn == NULL) {
    return CMN_ERR_INVAL;
  }
  if (btn->on_click) {
    return btn->on_click(btn->userdata);
  }
  return CMN_SUCCESS;
}

/**
 * @brief Creates a new button widget.
 * @param out_button Pointer to store the created button.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_button_create(cmn_button_t **out_button) {
  cmn_error_e rc;
  cmn_button_t *btn = NULL;
  int has_disp = 0;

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
  rc = cmn_linux_has_display(&has_disp);
  if (rc != CMN_SUCCESS) {
    goto cleanup;
  }
#ifdef CMN_HAS_GTK3
  if (has_disp) {
    btn->button = gtk_button_new();
    g_signal_connect(btn->button, "clicked", G_CALLBACK(on_button_clicked),
                     btn);
  } else {
    btn->button = (GtkWidget *)btn;
  }
#else
  btn->button = (GtkWidget *)btn;
#endif
  rc = cmn_linux_check_map_rc(cmn_handle_map_add(btn->button, btn));
  if (rc != CMN_SUCCESS) {
    goto cleanup;
  }

  *out_button = btn;
  return CMN_SUCCESS;

cleanup: {
#ifdef CMN_HAS_GTK3
  if (has_disp && btn->button != NULL && btn->button != (GtkWidget *)btn) {
    gtk_widget_destroy(btn->button);
    btn->button = NULL;
  }
#endif
  return cmn_error_combine(rc, cmn_free((void **)&btn));
}
}

/**
 * @brief Sets the text of a button.
 * @param button The button to modify.
 * @param text The new text string.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_button_set_text(cmn_button_t *button, const char *text) {
  int has_disp = 0;
  cmn_error_e rc;
  if (button == NULL || text == NULL) {
    return CMN_ERR_INVAL;
  }
  rc = cmn_linux_has_display(&has_disp);
  if (rc != CMN_SUCCESS) {
    return rc;
  }
#ifdef CMN_HAS_GTK3
  if (has_disp && button->button != (GtkWidget *)button) {
    gtk_button_set_label(GTK_BUTTON(button->button), text);
  }
#endif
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
  return on_button_clicked(button->button, button);
}

/**
 * @brief Destroys a button and frees its memory.
 * @param button Pointer to the button pointer to destroy.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_button_destroy(cmn_button_t **button) {
  GtkWidget *native_w;
  const void *self_ptr;
  if (button == NULL || *button == NULL) {
    return CMN_ERR_INVAL;
  }
  native_w = (*button)->button;
  self_ptr = *button;
  return cmn_error_combine(
      cmn_linux_destroy_native_gtk_widget(native_w, self_ptr),
      cmn_free((void **)button));
}

/**
 * @brief Creates a new label widget.
 * @param out_label Pointer to store the created label.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_label_create(cmn_label_t **out_label) {
  cmn_error_e rc;
  cmn_label_t *lbl = NULL;
  int has_disp = 0;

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
  rc = cmn_linux_has_display(&has_disp);
  if (rc != CMN_SUCCESS) {
    goto cleanup;
  }
#ifdef CMN_HAS_GTK3
  if (has_disp) {
    lbl->label = gtk_label_new("");
    gtk_widget_set_halign(lbl->label, GTK_ALIGN_START);
    gtk_label_set_xalign(GTK_LABEL(lbl->label), 0.0f);
  } else {
    lbl->label = (GtkWidget *)lbl;
  }
#else
  lbl->label = (GtkWidget *)lbl;
#endif
  rc = cmn_linux_check_map_rc(cmn_handle_map_add(lbl->label, lbl));
  if (rc != CMN_SUCCESS) {
    goto cleanup;
  }
  *out_label = lbl;
  return CMN_SUCCESS;

cleanup: {
#ifdef CMN_HAS_GTK3
  if (has_disp && lbl->label != NULL && lbl->label != (GtkWidget *)lbl) {
    gtk_widget_destroy(lbl->label);
    lbl->label = NULL;
  }
#endif
  return cmn_error_combine(rc, cmn_free((void **)&lbl));
}
}

/**
 * @brief Sets the text of a label.
 * @param label The label to modify.
 * @param text The new text string.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_label_set_text(cmn_label_t *label, const char *text) {
  int has_disp = 0;
  cmn_error_e rc;
  if (label == NULL || text == NULL) {
    return CMN_ERR_INVAL;
  }
  rc = cmn_linux_has_display(&has_disp);
  if (rc != CMN_SUCCESS) {
    return rc;
  }
#ifdef CMN_HAS_GTK3
  if (has_disp && label->label != (GtkWidget *)label) {
    gtk_label_set_text(GTK_LABEL(label->label), text);
  }
#endif
  return CMN_SUCCESS;
}

/**
 * @brief Destroys a label and frees its memory.
 * @param label Pointer to the label pointer to destroy.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_label_destroy(cmn_label_t **label) {
  GtkWidget *native_w;
  const void *self_ptr;
  if (label == NULL || *label == NULL) {
    return CMN_ERR_INVAL;
  }
  native_w = (*label)->label;
  self_ptr = *label;
  return cmn_error_combine(
      cmn_linux_destroy_native_gtk_widget(native_w, self_ptr),
      cmn_free((void **)label));
}

/**
 * @brief Creates a new text box widget.
 * @param out_textbox Pointer to store the created text box.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_textbox_create(cmn_textbox_t **out_textbox) {
  cmn_error_e rc;
  cmn_textbox_t *tb = NULL;
  int has_disp = 0;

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
  rc = cmn_linux_has_display(&has_disp);
  if (rc != CMN_SUCCESS) {
    goto cleanup;
  }
#ifdef CMN_HAS_GTK3
  if (has_disp) {
    tb->entry = gtk_entry_new();
  } else {
    tb->entry = (GtkWidget *)tb;
  }
#else
  tb->entry = (GtkWidget *)tb;
#endif
  rc = cmn_linux_check_map_rc(cmn_handle_map_add(tb->entry, tb));
  if (rc != CMN_SUCCESS) {
    goto cleanup;
  }
  *out_textbox = tb;
  return CMN_SUCCESS;

cleanup: {
#ifdef CMN_HAS_GTK3
  if (has_disp && tb->entry != NULL && tb->entry != (GtkWidget *)tb) {
    gtk_widget_destroy(tb->entry);
    tb->entry = NULL;
  }
#endif
  return cmn_error_combine(rc, cmn_free((void **)&tb));
}
}

/**
 * @brief Sets the text of a text box.
 * @param textbox The text box to modify.
 * @param text The new text string.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_textbox_set_text(cmn_textbox_t *textbox, const char *text) {
  int has_disp = 0;
  cmn_error_e rc;
  if (textbox == NULL || text == NULL) {
    return CMN_ERR_INVAL;
  }
  rc = cmn_linux_has_display(&has_disp);
  if (rc != CMN_SUCCESS) {
    return rc;
  }
#ifdef CMN_HAS_GTK3
  if (has_disp && textbox->entry != (GtkWidget *)textbox) {
    gtk_entry_set_text(GTK_ENTRY(textbox->entry), text);
  }
#endif
  return cmn_strcpy_s(textbox->text_cache, sizeof(textbox->text_cache), text);
}

/**
 * @brief Configures whether a text box masks its characters as a password.
 * @param textbox The text box to modify.
 * @param is_password Non-zero to enable password masking, zero for plain text.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_textbox_set_password(cmn_textbox_t *textbox, int is_password) {
  int has_disp = 0;
  cmn_error_e rc;
  if (textbox == NULL) {
    return CMN_ERR_INVAL;
  }
  rc = cmn_linux_has_display(&has_disp);
  if (rc != CMN_SUCCESS) {
    return rc;
  }
#ifdef CMN_HAS_GTK3
  if (has_disp && textbox->entry != (GtkWidget *)textbox) {
    gtk_entry_set_visibility(GTK_ENTRY(textbox->entry),
                             is_password ? FALSE : TRUE);
  }
#else
  if (is_password) {
    return CMN_SUCCESS;
  }
#endif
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
  int has_disp = 0;
  cmn_error_e rc;

  if (g_cmn_mock_textbox_get_text_fail) {
    return CMN_ERR_IO;
  }

  if (textbox == NULL || out_text == NULL) {
    return CMN_ERR_INVAL;
  }

  rc = cmn_linux_has_display(&has_disp);
  if (rc != CMN_SUCCESS) {
    return rc;
  }
#ifdef CMN_HAS_GTK3
  if (has_disp && textbox->entry != (GtkWidget *)textbox) {
    const char *val = gtk_entry_get_text(GTK_ENTRY(textbox->entry));
    if (val) {
      rc = cmn_strcpy_s(textbox->text_cache, sizeof(textbox->text_cache), val);
      if (rc != CMN_SUCCESS) {
        return rc;
      }
    } else {
      textbox->text_cache[0] = '\0';
    }
  }
#endif

  *out_text = textbox->text_cache;
  return CMN_SUCCESS;
}

/**
 * @brief Destroys a text box and frees its memory.
 * @param textbox Pointer to the text box pointer to destroy.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_textbox_destroy(cmn_textbox_t **textbox) {
  GtkWidget *native_w;
  const void *self_ptr;
  if (textbox == NULL || *textbox == NULL) {
    return CMN_ERR_INVAL;
  }
  native_w = (*textbox)->entry;
  self_ptr = *textbox;
  return cmn_error_combine(
      cmn_linux_destroy_native_gtk_widget(native_w, self_ptr),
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
  int has_disp = 0;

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
  rc = cmn_linux_has_display(&has_disp);
  if (rc != CMN_SUCCESS) {
    goto cleanup;
  }
#ifdef CMN_HAS_GTK3
  if (has_disp) {
    tv->scrolled_window = gtk_scrolled_window_new(NULL, NULL);
    gtk_scrolled_window_set_policy(GTK_SCROLLED_WINDOW(tv->scrolled_window),
                                   GTK_POLICY_AUTOMATIC, GTK_POLICY_AUTOMATIC);
    gtk_scrolled_window_set_shadow_type(
        GTK_SCROLLED_WINDOW(tv->scrolled_window), GTK_SHADOW_ETCHED_IN);
    gtk_widget_set_size_request(tv->scrolled_window, 400, 140);

    tv->textview = gtk_text_view_new();
    gtk_text_view_set_left_margin(GTK_TEXT_VIEW(tv->textview), 6);
    gtk_text_view_set_right_margin(GTK_TEXT_VIEW(tv->textview), 6);
    gtk_text_view_set_top_margin(GTK_TEXT_VIEW(tv->textview), 4);
    gtk_text_view_set_bottom_margin(GTK_TEXT_VIEW(tv->textview), 4);
    gtk_text_view_set_editable(GTK_TEXT_VIEW(tv->textview), FALSE);
    gtk_text_view_set_cursor_visible(GTK_TEXT_VIEW(tv->textview), FALSE);

    gtk_container_add(GTK_CONTAINER(tv->scrolled_window), tv->textview);
  } else {
    tv->scrolled_window = (GtkWidget *)tv;
    tv->textview = (GtkWidget *)tv;
  }
#else
  tv->scrolled_window = (GtkWidget *)tv;
  tv->textview = (GtkWidget *)tv;
#endif
  rc = cmn_linux_check_map_rc(cmn_handle_map_add(tv->scrolled_window, tv));
  if (rc != CMN_SUCCESS) {
    goto cleanup;
  }

  *out_textview = tv;
  return CMN_SUCCESS;

cleanup: {
#ifdef CMN_HAS_GTK3
  if (has_disp && tv->scrolled_window != NULL &&
      tv->scrolled_window != (GtkWidget *)tv) {
    gtk_widget_destroy(tv->scrolled_window);
    tv->scrolled_window = NULL;
    tv->textview = NULL;
  }
#endif
  return cmn_error_combine(rc, cmn_free((void **)&tv));
}
}

/**
 * @brief Sets the entire text of a text view.
 * @param textview The text view to modify.
 * @param text The new text string.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_textview_set_text(cmn_textview_t *textview, const char *text) {
  int has_disp = 0;
  cmn_error_e rc;
  if (textview == NULL || text == NULL) {
    return CMN_ERR_INVAL;
  }
  rc = cmn_linux_has_display(&has_disp);
  if (rc != CMN_SUCCESS) {
    return rc;
  }
#ifdef CMN_HAS_GTK3
  if (has_disp && textview->textview != (GtkWidget *)textview) {
    GtkTextBuffer *buffer =
        gtk_text_view_get_buffer(GTK_TEXT_VIEW(textview->textview));
    gtk_text_buffer_set_text(buffer, text, -1);
  }
#endif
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
  int has_disp = 0;
  size_t cur_len;
  size_t add_len;
  cmn_error_e rc;

  if (textview == NULL || text == NULL) {
    return CMN_ERR_INVAL;
  }

  cur_len = strlen(textview->text_cache);
  add_len = strlen(text);
  rc = cmn_linux_has_display(&has_disp);
  if (rc != CMN_SUCCESS) {
    return rc;
  }
  if (cur_len + add_len + 1u < sizeof(textview->text_cache)) {
    rc = cmn_strcpy_s(textview->text_cache + cur_len,
                      sizeof(textview->text_cache) - cur_len, text);
    if (rc != CMN_SUCCESS) {
      return rc;
    }
  }

#ifdef CMN_HAS_GTK3
  if (has_disp && textview->textview != (GtkWidget *)textview) {
    GtkTextBuffer *buffer =
        gtk_text_view_get_buffer(GTK_TEXT_VIEW(textview->textview));
    GtkTextIter end_iter;
    GtkTextMark *mark;
    gtk_text_buffer_get_end_iter(buffer, &end_iter);
    gtk_text_buffer_insert(buffer, &end_iter, text, -1);

    mark = gtk_text_buffer_get_insert(buffer);
    gtk_text_view_scroll_to_mark(GTK_TEXT_VIEW(textview->textview), mark, 0.0,
                                 TRUE, 0.0, 1.0);
  }
#endif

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
  int has_disp = 0;
  cmn_error_e rc;

  if (g_cmn_mock_textview_get_text_fail) {
    return CMN_ERR_IO;
  }

  if (textview == NULL || out_text == NULL) {
    return CMN_ERR_INVAL;
  }

  rc = cmn_linux_has_display(&has_disp);
  if (rc != CMN_SUCCESS) {
    return rc;
  }
#ifdef CMN_HAS_GTK3
  if (has_disp && textview->textview != (GtkWidget *)textview) {
    GtkTextBuffer *buffer =
        gtk_text_view_get_buffer(GTK_TEXT_VIEW(textview->textview));
    GtkTextIter start, end;
    char *val;
    gtk_text_buffer_get_start_iter(buffer, &start);
    gtk_text_buffer_get_end_iter(buffer, &end);
    val = gtk_text_buffer_get_text(buffer, &start, &end, FALSE);

    if (val) {
      rc =
          cmn_strcpy_s(textview->text_cache, sizeof(textview->text_cache), val);
      if (rc != CMN_SUCCESS) {
        g_free(val);
        return rc;
      }
      g_free(val);
    } else {
      textview->text_cache[0] = '\0';
    }
  }
#endif

  *out_text = textview->text_cache;
  return CMN_SUCCESS;
}

/**
 * @brief Destroys a text view and frees its memory.
 * @param textview Pointer to the text view pointer to destroy.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_textview_destroy(cmn_textview_t **textview) {
  GtkWidget *native_w;
  const void *self_ptr;
  if (textview == NULL || *textview == NULL) {
    return CMN_ERR_INVAL;
  }
  native_w = (*textview)->scrolled_window;
  self_ptr = *textview;
  return cmn_error_combine(
      cmn_linux_destroy_native_gtk_widget(native_w, self_ptr),
      cmn_free((void **)textview));
}

/**
 * @brief Creates a vertical box layout container.
 * @param out_vbox Pointer to store the created vertical box.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_vbox_create(cmn_vbox_t **out_vbox) {
  cmn_error_e rc;
  cmn_vbox_t *vbox = NULL;
  int has_disp = 0;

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
  rc = cmn_linux_has_display(&has_disp);
  if (rc != CMN_SUCCESS) {
    goto cleanup;
  }
#ifdef CMN_HAS_GTK3
  if (has_disp) {
    vbox->box = gtk_box_new(GTK_ORIENTATION_VERTICAL, 10);
  } else {
    vbox->box = (GtkWidget *)vbox;
  }
#else
  vbox->box = (GtkWidget *)vbox;
#endif
  rc = cmn_linux_check_map_rc(cmn_handle_map_add(vbox->box, vbox));
  if (rc != CMN_SUCCESS) {
    goto cleanup;
  }
  *out_vbox = vbox;
  return CMN_SUCCESS;

cleanup: {
#ifdef CMN_HAS_GTK3
  if (has_disp && vbox->box != NULL && vbox->box != (GtkWidget *)vbox) {
    gtk_widget_destroy(vbox->box);
    vbox->box = NULL;
  }
#endif
  return cmn_error_combine(rc, cmn_free((void **)&vbox));
}
}

/**
 * @brief Destroys a vertical box layout container.
 * @param vbox Pointer to the vertical box pointer to destroy.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_vbox_destroy(cmn_vbox_t **vbox) {
  GtkWidget *native_w;
  const void *self_ptr;
  if (vbox == NULL || *vbox == NULL) {
    return CMN_ERR_INVAL;
  }
  native_w = (*vbox)->box;
  self_ptr = *vbox;
  return cmn_error_combine(
      cmn_linux_destroy_native_gtk_widget(native_w, self_ptr),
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
  int has_disp = 0;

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
  rc = cmn_linux_has_display(&has_disp);
  if (rc != CMN_SUCCESS) {
    goto cleanup;
  }
#ifdef CMN_HAS_GTK3
  if (has_disp) {
    hbox->box = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 10);
  } else {
    hbox->box = (GtkWidget *)hbox;
  }
#else
  hbox->box = (GtkWidget *)hbox;
#endif
  rc = cmn_linux_check_map_rc(cmn_handle_map_add(hbox->box, hbox));
  if (rc != CMN_SUCCESS) {
    goto cleanup;
  }
  *out_hbox = hbox;
  return CMN_SUCCESS;

cleanup: {
#ifdef CMN_HAS_GTK3
  if (has_disp && hbox->box != NULL && hbox->box != (GtkWidget *)hbox) {
    gtk_widget_destroy(hbox->box);
    hbox->box = NULL;
  }
#endif
  return cmn_error_combine(rc, cmn_free((void **)&hbox));
}
}

/**
 * @brief Destroys a horizontal box layout container.
 * @param hbox Pointer to the horizontal box pointer to destroy.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_hbox_destroy(cmn_hbox_t **hbox) {
  GtkWidget *native_w;
  const void *self_ptr;
  if (hbox == NULL || *hbox == NULL) {
    return CMN_ERR_INVAL;
  }
  native_w = (*hbox)->box;
  self_ptr = *hbox;
  return cmn_error_combine(
      cmn_linux_destroy_native_gtk_widget(native_w, self_ptr),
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
  int has_disp = 0;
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
  rc = cmn_linux_has_display(&has_disp);
  if (rc != CMN_SUCCESS) {
    goto cleanup;
  }
#ifdef CMN_HAS_GTK3
  if (has_disp) {
    m->gtk_menu = gtk_menu_new();
    m->gtk_menu_bar = gtk_menu_bar_new();
  }
#endif
  *out_menu = m;
  return CMN_SUCCESS;

cleanup: { return cmn_error_combine(rc, cmn_free((void **)&m)); }
}

/**
 * @brief Destroys a menu and frees its memory.
 * @param menu Pointer to the menu pointer to destroy.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_menu_destroy(cmn_menu_t **menu) {
  int has_disp = 0;
  cmn_error_e rc;
  if (menu == NULL || *menu == NULL) {
    return CMN_ERR_INVAL;
  }
  rc = cmn_linux_has_display(&has_disp);
  if (rc != CMN_SUCCESS) {
    return cmn_error_combine(rc, cmn_free((void **)menu));
  }
#ifdef CMN_HAS_GTK3
  if (has_disp) {
    if ((*menu)->gtk_menu != NULL) {
      gtk_widget_destroy((*menu)->gtk_menu);
      (*menu)->gtk_menu = NULL;
    }
    if ((*menu)->gtk_menu_bar != NULL) {
      gtk_widget_destroy((*menu)->gtk_menu_bar);
      (*menu)->gtk_menu_bar = NULL;
    }
  }
#endif
  return cmn_free((void **)menu);
}

#ifdef CMN_HAS_GTK3
/**
 * @brief GTK3 menu item activation callback adapter.
 * @param item The activated GTK menu item.
 * @param user_data Pointer to `struct linux_menu_item_cb`.
 * @return CMN_SUCCESS on success.
 */
static cmn_error_e linux_menu_item_activate(GtkMenuItem *item,
                                            gpointer user_data) {
  struct linux_menu_item_cb *cb = (struct linux_menu_item_cb *)user_data;
  if (item == NULL || cb == NULL) {
    return CMN_ERR_INVAL;
  }
  if (cb->on_click) {
    return cb->on_click(cb->userdata);
  }
  return CMN_SUCCESS;
}
#endif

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
  int has_disp = 0;
  cmn_error_e rc;
  if (menu == NULL || title == NULL) {
    return CMN_ERR_INVAL;
  }
  if (menu->item_count >= CMN_LINUX_MAX_MENU_ITEMS) {
    return CMN_ERR_NOMEM;
  }

  rc = cmn_linux_has_display(&has_disp);
  if (rc != CMN_SUCCESS) {
    return rc;
  }

  menu->items[menu->item_count].on_click = on_click;
  menu->items[menu->item_count].userdata = userdata;

#ifdef CMN_HAS_GTK3
  if (has_disp && menu->gtk_menu != NULL) {
    GtkWidget *item = gtk_menu_item_new_with_label(title);
    if (on_click) {
      g_signal_connect(item, "activate", G_CALLBACK(linux_menu_item_activate),
                       &menu->items[menu->item_count]);
    }
    gtk_menu_shell_append(GTK_MENU_SHELL(menu->gtk_menu), item);
    gtk_widget_show(item);
  }
#endif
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
  if (menu == NULL || (window != NULL && window->window == NULL)) {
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
  fp->path = NULL;
  *out_filepicker = fp;
  return CMN_SUCCESS;

cleanup: { return cmn_error_combine(rc, cmn_free((void **)&fp)); }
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
  int has_disp = 0;
  cmn_error_e rc;

  if (filepicker == NULL) {
    return CMN_ERR_INVAL;
  }

  if (g_cmn_mock_filepicker_show_dialog_bypass) {
    return CMN_SUCCESS;
  }

  rc = cmn_linux_has_display(&has_disp);
  if (rc != CMN_SUCCESS) {
    return rc;
  }
  if (filepicker->path != NULL) {
    rc = cmn_free((void **)&filepicker->path);
    if (rc != CMN_SUCCESS) {
      return rc;
    }
  }

#ifdef CMN_HAS_GTK3
  if (has_disp) {
    GtkWidget *dialog = gtk_file_chooser_dialog_new(
        "Open File", NULL, GTK_FILE_CHOOSER_ACTION_OPEN, "_Cancel",
        GTK_RESPONSE_CANCEL, "_Open", GTK_RESPONSE_ACCEPT, NULL);
#ifndef CMN_TESTING
    gint res = gtk_dialog_run(GTK_DIALOG(dialog));
    if (res == GTK_RESPONSE_ACCEPT) {
      char *gpath = gtk_file_chooser_get_filename(GTK_FILE_CHOOSER(dialog));
      if (gpath != NULL) {
        size_t len = strlen(gpath) + 1u;
        rc = cmn_malloc(len, (void **)&filepicker->path);
        if (rc != CMN_SUCCESS) {
          g_free(gpath);
          gtk_widget_destroy(dialog);
          return rc;
        }
        rc = cmn_strcpy_s(filepicker->path, len, gpath);
        if (rc != CMN_SUCCESS) {
          g_free(gpath);
          gtk_widget_destroy(dialog);
          return rc;
        }
        g_free(gpath);
      }
    }
#endif
    gtk_widget_destroy(dialog);
  }
#endif

#ifdef CMN_TESTING
  if (filepicker->path == NULL) {
    rc = cmn_malloc(16u, (void **)&filepicker->path);
    if (rc != CMN_SUCCESS) {
      return rc;
    }
    rc = cmn_strcpy_s(filepicker->path, 16u, "/tmp/test");
    if (rc != CMN_SUCCESS) {
      return rc;
    }
  }
#endif

  return CMN_SUCCESS;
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
  *out_path = filepicker->path ? filepicker->path : "";
  return CMN_SUCCESS;
}

/**
 * @brief Destroys a file picker and frees its memory.
 * @param filepicker Pointer to the file picker pointer to destroy.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_filepicker_destroy(cmn_filepicker_t **filepicker) {
  void *path_ptr;
  if (filepicker == NULL || *filepicker == NULL) {
    return CMN_ERR_INVAL;
  }
  path_ptr = (*filepicker)->path;
  (*filepicker)->path = NULL;
  return cmn_error_combine((path_ptr != NULL) ? cmn_free(&path_ptr)
                                              : CMN_SUCCESS,
                           cmn_free((void **)filepicker));
}
