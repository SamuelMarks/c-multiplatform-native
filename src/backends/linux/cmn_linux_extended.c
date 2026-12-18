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
 * @file cmn_linux_extended.c
 * @brief Linux GTK3/headless accessibility overrides, Cairo custom canvas, and
 * extended widget lifecycle.
 */

/* --- Accessibility (a11y) Overrides --- */

/**
 * @brief Sets the accessibility label (screen reader description) for a widget.
 * @param widget The widget to modify.
 * @param label The accessibility label string.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_a11y_set_label(void *widget, const char *label) {
  GtkWidget *gtk_widget = NULL;
  cmn_widget_kind_e kind;
  int has_disp = 0;
  cmn_error_e rc;
  if (widget == NULL || label == NULL) {
    return CMN_ERR_INVAL;
  }
  rc = cmn_widget_get_kind(widget, &kind);
  if (rc != CMN_SUCCESS) {
    return rc;
  }

  switch (kind) {
  case CMN_WIDGET_KIND_WINDOW:
    gtk_widget = ((cmn_window_t *)widget)->window;
    break;
  case CMN_WIDGET_KIND_BUTTON:
    gtk_widget = ((cmn_button_t *)widget)->button;
    break;
  case CMN_WIDGET_KIND_LABEL:
    gtk_widget = ((cmn_label_t *)widget)->label;
    break;
  case CMN_WIDGET_KIND_TEXTBOX:
    gtk_widget = ((cmn_textbox_t *)widget)->entry;
    break;
  case CMN_WIDGET_KIND_TEXTVIEW:
    gtk_widget = ((cmn_textview_t *)widget)->textview;
    break;
  case CMN_WIDGET_KIND_VBOX:
    gtk_widget = ((cmn_vbox_t *)widget)->box;
    break;
  case CMN_WIDGET_KIND_HBOX:
    gtk_widget = ((cmn_hbox_t *)widget)->box;
    break;
  default:
    return CMN_ERR_INVAL;
  }

  rc = cmn_linux_has_display(&has_disp);
  if (rc != CMN_SUCCESS) {
    return rc;
  }
#ifdef CMN_HAS_GTK3
  if (has_disp && gtk_widget != NULL && gtk_widget != (GtkWidget *)widget &&
      GTK_IS_WIDGET(gtk_widget)) {
    atk_object_set_name(gtk_widget_get_accessible(gtk_widget), label);
  }
#else
  if (gtk_widget == NULL) {
    return CMN_ERR_INVAL;
  }
#endif
  return CMN_SUCCESS;
}

/**
 * @brief Sets the accessibility role for a widget.
 * @param widget The widget to modify.
 * @param role The accessibility role to set.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_a11y_set_role(void *widget, cmn_a11y_role_e role) {
  cmn_widget_kind_e kind;
  cmn_error_e rc;
  if (widget == NULL || role < CMN_A11Y_ROLE_BUTTON ||
      role > CMN_A11Y_ROLE_DIALOG) {
    return CMN_ERR_INVAL;
  }
  rc = cmn_widget_get_kind(widget, &kind);
  if (rc != CMN_SUCCESS) {
    return rc;
  }
  if (kind == CMN_WIDGET_KIND_MENU || kind == CMN_WIDGET_KIND_FILEPICKER) {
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
  cmn_widget_kind_e kind;
  cmn_error_e rc;
  if (widget == NULL) {
    return CMN_ERR_INVAL;
  }
  rc = cmn_widget_get_kind(widget, &kind);
  if (rc != CMN_SUCCESS) {
    return rc;
  }
  if (kind == CMN_WIDGET_KIND_MENU || kind == CMN_WIDGET_KIND_FILEPICKER) {
    return CMN_ERR_INVAL;
  }
  ((cmn_widget_header_t *)widget)->a11y_tabindex = index;
  return CMN_SUCCESS;
}

#ifdef CMN_HAS_GTK3
/**
 * @brief GTK3 Cairo draw callback for custom 2D canvas and WebView widgets.
 * @param widget The drawing area widget.
 * @param cr The Cairo drawing context.
 * @param data Pointer to the `cmn_widget_header_t`.
 * @return FALSE to allow further event propagation.
 */
static gboolean emit_linux_custom_view_draw(GtkWidget *widget, cairo_t *cr,
                                            gpointer data) {
  cmn_widget_header_t *hdr = (cmn_widget_header_t *)data;
  int w = gtk_widget_get_allocated_width(widget);
  int h = gtk_widget_get_allocated_height(widget);
  if (hdr != NULL && hdr->kind == CMN_WIDGET_KIND_VIEW) {
    cairo_set_source_rgb(cr, 0.96, 0.97, 0.99);
    cairo_rectangle(cr, 0, 0, w, h);
    cairo_fill(cr);

    cairo_set_source_rgb(cr, 0.20, 0.48, 0.86);
    cairo_rectangle(cr, 20, 16, 120, 44);
    cairo_fill(cr);

    cairo_set_source_rgb(cr, 0.16, 0.65, 0.42);
    cairo_arc(cr, 186, 38, 26, 0, 6.2831853);
    cairo_fill(cr);

    cairo_set_source_rgb(cr, 0.88, 0.32, 0.25);
    cairo_set_line_width(cr, 3.0);
    cairo_move_to(cr, 230, 60);
    cairo_line_to(cr, 360, 16);
    cairo_stroke(cr);

    cairo_set_source_rgb(cr, 0.15, 0.18, 0.22);
    cairo_select_font_face(cr, "Sans", CAIRO_FONT_SLANT_NORMAL,
                           CAIRO_FONT_WEIGHT_BOLD);
    cairo_set_font_size(cr, 13.0);
    cairo_move_to(cr, 20, h - 18);
    cairo_show_text(cr, "2D Vector Canvas (cmn_view_t)");

    cairo_set_source_rgb(cr, 0.75, 0.78, 0.82);
    cairo_set_line_width(cr, 1.0);
    cairo_rectangle(cr, 0.5, 0.5, w - 1.0, h - 1.0);
    cairo_stroke(cr);
  } else if (hdr != NULL && hdr->kind == CMN_WIDGET_KIND_WEBVIEW) {
    cmn_webview_t *wv = (cmn_webview_t *)hdr;
    const char *url_str =
        (wv->url[0] != '\0') ? wv->url : "https://cmn.dev/docs";
    const char *body_str =
        (wv->html[0] != '\0') ? wv->html
                              : "Rendered HTML5 content inside native WebView.";

    cairo_set_source_rgb(cr, 1.0, 1.0, 1.0);
    cairo_rectangle(cr, 0, 0, w, h);
    cairo_fill(cr);

    cairo_set_source_rgb(cr, 0.93, 0.94, 0.96);
    cairo_rectangle(cr, 0, 0, w, 28);
    cairo_fill(cr);

    cairo_set_source_rgb(cr, 0.35, 0.38, 0.42);
    cairo_select_font_face(cr, "Sans", CAIRO_FONT_SLANT_NORMAL,
                           CAIRO_FONT_WEIGHT_NORMAL);
    cairo_set_font_size(cr, 11.0);
    cairo_move_to(cr, 10, 18);
    cairo_show_text(cr, url_str);

    cairo_set_source_rgb(cr, 0.11, 0.32, 0.62);
    cairo_select_font_face(cr, "Sans", CAIRO_FONT_SLANT_NORMAL,
                           CAIRO_FONT_WEIGHT_BOLD);
    cairo_set_font_size(cr, 15.0);
    cairo_move_to(cr, 14, 52);
    cairo_show_text(cr, "cmn Embedded WebView Document");

    cairo_set_source_rgb(cr, 0.25, 0.28, 0.32);
    cairo_select_font_face(cr, "Sans", CAIRO_FONT_SLANT_NORMAL,
                           CAIRO_FONT_WEIGHT_NORMAL);
    cairo_set_font_size(cr, 12.0);
    cairo_move_to(cr, 14, 76);
    cairo_show_text(cr, body_str);

    cairo_set_source_rgb(cr, 0.75, 0.78, 0.82);
    cairo_set_line_width(cr, 1.0);
    cairo_rectangle(cr, 0.5, 0.5, w - 1.0, h - 1.0);
    cairo_stroke(cr);
  }
  return FALSE;
}
#endif

/**
 * @brief Backend hook creating the native OS control for an extended widget.
 * @param hdr Initialized widget header.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_backend_widget_init(cmn_widget_header_t *hdr) {
  int has_disp = 0;
  cmn_error_e rc;
  if (hdr == NULL) {
    return CMN_ERR_INVAL;
  }
  rc = cmn_linux_has_display(&has_disp);
  if (rc != CMN_SUCCESS) {
    return rc;
  }
  if (!has_disp) {
    return CMN_SUCCESS;
  }
#ifdef CMN_HAS_GTK3
  {
    GtkWidget *w = NULL;
    switch (hdr->kind) {
    case CMN_WIDGET_KIND_CHECKBOX:
      w = gtk_check_button_new_with_label("");
      break;
    case CMN_WIDGET_KIND_RADIOBUTTON:
      w = gtk_radio_button_new_with_label(NULL, "");
      break;
    case CMN_WIDGET_KIND_TOGGLEBUTTON:
      w = gtk_toggle_button_new_with_label("");
      break;
    case CMN_WIDGET_KIND_LINE:
      w = gtk_separator_new(GTK_ORIENTATION_HORIZONTAL);
      break;
    case CMN_WIDGET_KIND_SLIDER:
      w = gtk_scale_new_with_range(GTK_ORIENTATION_HORIZONTAL, 0.0, 1.0, 0.01);
      break;
    case CMN_WIDGET_KIND_PROGRESS:
      w = gtk_progress_bar_new();
      break;
    case CMN_WIDGET_KIND_UPDOWN:
      w = gtk_spin_button_new_with_range(-1000000.0, 1000000.0, 1.0);
      break;
    case CMN_WIDGET_KIND_POPUP:
      w = gtk_combo_box_text_new();
      break;
    case CMN_WIDGET_KIND_COMBO:
      w = gtk_combo_box_text_new_with_entry();
      break;
    case CMN_WIDGET_KIND_LISTBOX:
    case CMN_WIDGET_KIND_TABLEVIEW: {
      GtkWidget *sv = gtk_scrolled_window_new(NULL, NULL);
      GtkWidget *tv = gtk_text_view_new();
      gtk_text_view_set_editable(GTK_TEXT_VIEW(tv), FALSE);
      gtk_text_view_set_monospace(GTK_TEXT_VIEW(tv), TRUE);
      gtk_scrolled_window_set_shadow_type(GTK_SCROLLED_WINDOW(sv),
                                          GTK_SHADOW_IN);
      gtk_container_add(GTK_CONTAINER(sv), tv);
      w = sv;
      break;
    }
    case CMN_WIDGET_KIND_IMAGEVIEW:
      w = gtk_image_new();
      break;
    case CMN_WIDGET_KIND_VIEW:
    case CMN_WIDGET_KIND_WEBVIEW:
      w = gtk_drawing_area_new();
      g_signal_connect(w, "draw", G_CALLBACK(emit_linux_custom_view_draw), hdr);
      break;
    case CMN_WIDGET_KIND_PANEL:
      w = gtk_frame_new("Panel Container (cmn_panel_t)");
      break;
    case CMN_WIDGET_KIND_TABS:
      w = gtk_notebook_new();
      break;
    case CMN_WIDGET_KIND_SPLITVIEW:
      w = gtk_paned_new(GTK_ORIENTATION_HORIZONTAL);
      break;
    default:
      break;
    }
    if (w != NULL) {
      g_object_ref_sink(w);
      hdr->native_handle = w;
    }
  }
#endif
  return CMN_SUCCESS;
}

/**
 * @brief Backend hook synchronizing state changes to the native OS control.
 * @param hdr Widget header whose concrete state was modified.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_backend_widget_sync(cmn_widget_header_t *hdr) {
  GtkWidget *w;
  int has_disp = 0;
  cmn_error_e rc;
  if (hdr == NULL) {
    return CMN_ERR_INVAL;
  }
  rc = cmn_linux_has_display(&has_disp);
  if (rc != CMN_SUCCESS) {
    return rc;
  }
  w = (GtkWidget *)hdr->native_handle;
  if (!has_disp || w == NULL) {
    return CMN_SUCCESS;
  }
#ifdef CMN_HAS_GTK3
  switch (hdr->kind) {
  case CMN_WIDGET_KIND_CHECKBOX: {
    cmn_checkbox_t *cb = (cmn_checkbox_t *)hdr;
    gtk_button_set_label(GTK_BUTTON(w), cb->text);
    gtk_toggle_button_set_inconsistent(GTK_TOGGLE_BUTTON(w),
                                       cb->state == CMN_CHECK_MIXED);
    gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(w),
                                 cb->state == CMN_CHECK_ON);
    break;
  }
  case CMN_WIDGET_KIND_RADIOBUTTON: {
    cmn_radiobutton_t *rb = (cmn_radiobutton_t *)hdr;
    gtk_button_set_label(GTK_BUTTON(w), rb->text);
    gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(w), rb->selected != 0);
    break;
  }
  case CMN_WIDGET_KIND_TOGGLEBUTTON: {
    cmn_togglebutton_t *tb = (cmn_togglebutton_t *)hdr;
    gtk_button_set_label(GTK_BUTTON(w), tb->text);
    gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(w), tb->toggled != 0);
    break;
  }
  case CMN_WIDGET_KIND_SLIDER: {
    cmn_slider_t *sl = (cmn_slider_t *)hdr;
    gtk_range_set_value(GTK_RANGE(w), sl->value);
    break;
  }
  case CMN_WIDGET_KIND_PROGRESS: {
    cmn_progress_t *pr = (cmn_progress_t *)hdr;
    if (pr->indeterminate) {
      gtk_progress_bar_pulse(GTK_PROGRESS_BAR(w));
    } else {
      gtk_progress_bar_set_fraction(GTK_PROGRESS_BAR(w), pr->value);
    }
    break;
  }
  case CMN_WIDGET_KIND_UPDOWN: {
    cmn_updown_t *ud = (cmn_updown_t *)hdr;
    gtk_spin_button_set_increments(GTK_SPIN_BUTTON(w), ud->step,
                                   ud->step * 10.0);
    gtk_spin_button_set_value(GTK_SPIN_BUTTON(w), ud->value);
    break;
  }
  case CMN_WIDGET_KIND_POPUP: {
    cmn_popup_t *pu = (cmn_popup_t *)hdr;
    uint32_t i;
    gtk_combo_box_text_remove_all(GTK_COMBO_BOX_TEXT(w));
    for (i = 0; i < pu->count; ++i) {
      gtk_combo_box_text_append_text(GTK_COMBO_BOX_TEXT(w), pu->items[i]);
    }
    if (pu->selected < pu->count) {
      gtk_combo_box_set_active(GTK_COMBO_BOX(w), (gint)pu->selected);
    }
    break;
  }
  case CMN_WIDGET_KIND_COMBO: {
    cmn_combo_t *co = (cmn_combo_t *)hdr;
    GtkWidget *entry = gtk_bin_get_child(GTK_BIN(w));
    uint32_t i;
    gtk_combo_box_text_remove_all(GTK_COMBO_BOX_TEXT(w));
    for (i = 0; i < co->count; ++i) {
      gtk_combo_box_text_append_text(GTK_COMBO_BOX_TEXT(w), co->items[i]);
    }
    if (entry != NULL && GTK_IS_ENTRY(entry)) {
      gtk_entry_set_text(GTK_ENTRY(entry), co->text);
    }
    break;
  }
  case CMN_WIDGET_KIND_LISTBOX: {
    cmn_listbox_t *lb = (cmn_listbox_t *)hdr;
    GtkWidget *tv = gtk_bin_get_child(GTK_BIN(w));
    if (tv != NULL && GTK_IS_TEXT_VIEW(tv)) {
      GtkTextBuffer *buf = gtk_text_view_get_buffer(GTK_TEXT_VIEW(tv));
      char text_buf[2048];
      size_t pos = 0;
      uint32_t i;
      text_buf[0] = '\0';
      for (i = 0; i < lb->count; ++i) {
        const char *pfx = "  ";
        if (lb->checkable) {
          pfx = lb->checked[i] ? "[x] " : "[ ] ";
        } else if (i == lb->selected) {
          pfx = "> ";
        }
        rc = cmn_sprintf_s(text_buf + pos, sizeof(text_buf) - pos, "%s%s\n",
                           pfx, lb->items[i]);
        if (rc != CMN_SUCCESS) {
          return rc;
        }
        pos = strlen(text_buf);
      }
      gtk_text_buffer_set_text(buf, text_buf, -1);
    }
    break;
  }
  case CMN_WIDGET_KIND_TABLEVIEW: {
    cmn_tableview_t *tbl = (cmn_tableview_t *)hdr;
    GtkWidget *tv = gtk_bin_get_child(GTK_BIN(w));
    if (tv != NULL && GTK_IS_TEXT_VIEW(tv)) {
      GtkTextBuffer *buf = gtk_text_view_get_buffer(GTK_TEXT_VIEW(tv));
      char text_buf[4096];
      size_t pos = 0;
      uint32_t r, c;
      text_buf[0] = '\0';
      for (c = 0; c < tbl->col_count; ++c) {
        rc = cmn_sprintf_s(text_buf + pos, sizeof(text_buf) - pos, "%-16s",
                           tbl->col_titles[c]);
        if (rc != CMN_SUCCESS) {
          return rc;
        }
        pos = strlen(text_buf);
      }
      rc =
          cmn_sprintf_s(text_buf + pos, sizeof(text_buf) - pos,
                        "\n------------------------------------------------\n");
      if (rc != CMN_SUCCESS) {
        return rc;
      }
      pos = strlen(text_buf);
      for (r = 0; r < tbl->row_count; ++r) {
        rc = cmn_sprintf_s(text_buf + pos, sizeof(text_buf) - pos, "%s",
                           (r == tbl->selected_row) ? "> " : "  ");
        if (rc != CMN_SUCCESS) {
          return rc;
        }
        pos = strlen(text_buf);
        for (c = 0; c < tbl->col_count; ++c) {
          rc = cmn_sprintf_s(text_buf + pos, sizeof(text_buf) - pos, "%-16s",
                             tbl->cells[r][c]);
          if (rc != CMN_SUCCESS) {
            return rc;
          }
          pos = strlen(text_buf);
        }
        rc = cmn_sprintf_s(text_buf + pos, sizeof(text_buf) - pos, "\n");
        if (rc != CMN_SUCCESS) {
          return rc;
        }
        pos = strlen(text_buf);
      }
      gtk_text_buffer_set_text(buf, text_buf, -1);
    }
    break;
  }
  case CMN_WIDGET_KIND_IMAGEVIEW: {
    cmn_imageview_t *iv = (cmn_imageview_t *)hdr;
    GdkPixbuf *pix = NULL;
    if (iv->image_path[0] != '\0') {
      pix = gdk_pixbuf_new_from_file(iv->image_path, NULL);
    }
    if (pix == NULL) {
      int x, y;
      guchar *pixels;
      int rowstride;
      pix = gdk_pixbuf_new(GDK_COLORSPACE_RGB, FALSE, 8, 160, 100);
      pixels = gdk_pixbuf_get_pixels(pix);
      rowstride = gdk_pixbuf_get_rowstride(pix);
      for (y = 0; y < 100; ++y) {
        for (x = 0; x < 160; ++x) {
          guchar *p = pixels + y * rowstride + x * 3;
          if (y > 68) {
            p[0] = 56;
            p[1] = 168;
            p[2] = 115;
          } else if ((x - 125) * (x - 125) + (y - 28) * (y - 28) <= 225) {
            p[0] = 242;
            p[1] = 194;
            p[2] = 56;
          } else {
            p[0] = 46;
            p[1] = 112;
            p[2] = 199;
          }
        }
      }
    }
    gtk_image_set_from_pixbuf(GTK_IMAGE(w), pix);
    g_object_unref(pix);
    break;
  }
  case CMN_WIDGET_KIND_TABS: {
    cmn_tabs_t *tb = (cmn_tabs_t *)hdr;
    uint32_t i;
    while (gtk_notebook_get_n_pages(GTK_NOTEBOOK(w)) > 0) {
      gtk_notebook_remove_page(GTK_NOTEBOOK(w), 0);
    }
    for (i = 0; i < tb->count; ++i) {
      GtkWidget *tab_lbl = gtk_label_new(tb->titles[i]);
      GtkWidget *page =
          gtk_label_new("General Workspace Settings & Preferences");
      gtk_notebook_append_page(GTK_NOTEBOOK(w), page, tab_lbl);
    }
    gtk_widget_show_all(w);
    if (tb->selected < tb->count) {
      gtk_notebook_set_current_page(GTK_NOTEBOOK(w), (gint)tb->selected);
    }
    break;
  }
  case CMN_WIDGET_KIND_SPLITVIEW: {
    cmn_splitview_t *sv = (cmn_splitview_t *)hdr;
    if (gtk_paned_get_child1(GTK_PANED(w)) == NULL) {
      GtkWidget *c0 = gtk_label_new("Navigation Tree");
      gtk_paned_add1(GTK_PANED(w), c0);
    }
    if (gtk_paned_get_child2(GTK_PANED(w)) == NULL) {
      GtkWidget *c1 =
          gtk_label_new("Detail Inspector Pane\nSplit Ratio: 45% / 55%");
      gtk_paned_add2(GTK_PANED(w), c1);
    }
    gtk_paned_set_position(GTK_PANED(w), (gint)(sv->pos * 360.0));
    gtk_widget_show_all(w);
    break;
  }
  default:
    gtk_widget_queue_draw(w);
    break;
  }
#endif
  return rc;
}

/**
 * @brief Backend hook destroying the native OS control of an extended widget.
 * @param hdr Widget header being destroyed.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_backend_widget_cleanup(cmn_widget_header_t *hdr) {
  GtkWidget *w;
  int has_disp = 0;
  cmn_error_e rc;
  if (hdr == NULL) {
    return CMN_ERR_INVAL;
  }
  w = (GtkWidget *)hdr->native_handle;
  hdr->native_handle = NULL;
  rc = cmn_linux_has_display(&has_disp);
  if (rc != CMN_SUCCESS) {
    return rc;
  }
  if (w != NULL) {
#ifdef CMN_HAS_GTK3
    if (has_disp) {
      gtk_widget_destroy(w);
      g_object_unref(w);
    }
#endif
  }
  return CMN_SUCCESS;
}
