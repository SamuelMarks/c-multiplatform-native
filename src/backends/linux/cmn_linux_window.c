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
 * @file cmn_linux_window.c
 * @brief Linux GTK3/headless display initialization, windowing, dialogs, and
 * screenshot capture.
 */

/**
 * @brief Flag tracking whether GTK has been initialized (0: unprobed, 1: active
 * display connection, -1: headless fallback).
 */
static int g_linux_gtk_initialized = 0;

/**
 * @brief Normalizes handle map status codes when the global handle map is
 * uninitialized.
 * @param rc Status code returned by handle map helper.
 * @return CMN_SUCCESS unless an unexpected internal failure occurred.
 */
cmn_error_e cmn_linux_check_map_rc(cmn_error_e rc) {
  return (rc == CMN_ERR_NOMEM || rc == CMN_ERR_IO) ? rc : CMN_SUCCESS;
}

/**
 * @brief Ensures GTK3 is initialized before creating any GTK widget.
 * @return CMN_SUCCESS on success.
 */
static cmn_error_e ensure_gtk_init(void) {
#ifdef CMN_HAS_GTK3
  if (g_linux_gtk_initialized == 0) {
    int has_disp_env = 0;
#if defined(_MSC_VER) && (_MSC_VER >= 1400)
    size_t disp_len = 0;
    size_t wayland_len = 0;
    if ((getenv_s(&disp_len, NULL, 0, "DISPLAY") == 0 && disp_len > 0) ||
        (getenv_s(&wayland_len, NULL, 0, "WAYLAND_DISPLAY") == 0 &&
         wayland_len > 0)) {
      has_disp_env = 1;
    }
#else
    if (getenv("DISPLAY") != NULL || getenv("WAYLAND_DISPLAY") != NULL) {
      has_disp_env = 1;
    }
#endif
    if (has_disp_env) {
      int argc = 0;
      char **argv = NULL;
      g_linux_gtk_initialized = gtk_init_check(&argc, &argv) ? 1 : -1;
    } else {
      g_linux_gtk_initialized = -1;
    }
  }
#else
  g_linux_gtk_initialized = -1;
#endif
  return CMN_SUCCESS;
}

/**
 * @brief Queries whether an active GTK3 display connection is available.
 * @param out_has_display Pointer receiving 1 if display is available, 0
 * otherwise.
 * @return CMN_SUCCESS on success, CMN_ERR_INVAL if `out_has_display` is NULL.
 */
cmn_error_e cmn_linux_has_display(int *out_has_display) {
  cmn_error_e rc;
  if (out_has_display == NULL) {
    return CMN_ERR_INVAL;
  }
  rc = ensure_gtk_init();
  if (rc != CMN_SUCCESS) {
    return rc;
  }
  *out_has_display = (g_linux_gtk_initialized > 0) ? 1 : 0;
  return CMN_SUCCESS;
}

/**
 * @brief Destroys a GTK widget handle (when display is active and non-sentinel)
 * and removes its entry from the global handle map.
 * @param native_w Native GTK widget or headless sentinel pointer.
 * @param self_ptr Owning `cmn` widget struct pointer for sentinel detection.
 * @return CMN_SUCCESS on success, or handle-map error code.
 */
cmn_error_e cmn_linux_destroy_native_gtk_widget(GtkWidget *native_w,
                                                const void *self_ptr) {
  int has_disp = 0;
  cmn_error_e rc;
  rc = cmn_linux_has_display(&has_disp);
  if (rc != CMN_SUCCESS) {
    return cmn_error_combine(
        rc, cmn_linux_check_map_rc(cmn_handle_map_remove(native_w)));
  }
#ifdef CMN_HAS_GTK3
  if (has_disp && native_w != NULL && (const void *)native_w != self_ptr) {
    gtk_widget_destroy(native_w);
  }
#else
  if (self_ptr == NULL) {
    return CMN_ERR_INVAL;
  }
#endif
  return cmn_linux_check_map_rc(cmn_handle_map_remove(native_w));
}

/**
 * @brief Writes a minimal valid 1x1 RGBA PNG file for headless screenshot
 * capture.
 * @param out_filepath Destination file path.
 * @return CMN_SUCCESS on success, CMN_ERR_IO if writing fails.
 */
static cmn_error_e linux_write_headless_png(const char *out_filepath) {
  static const unsigned char minimal_png[67] = {
      0x89u, 0x50u, 0x4Eu, 0x47u, 0x0Du, 0x0Au, 0x1Au, 0x0Au, 0x00u, 0x00u,
      0x00u, 0x0Du, 0x49u, 0x48u, 0x44u, 0x52u, 0x00u, 0x00u, 0x00u, 0x01u,
      0x00u, 0x00u, 0x00u, 0x01u, 0x08u, 0x06u, 0x00u, 0x00u, 0x00u, 0x1Fu,
      0x15u, 0xC4u, 0x89u, 0x00u, 0x00u, 0x00u, 0x0Au, 0x49u, 0x44u, 0x41u,
      0x54u, 0x78u, 0x9Cu, 0x63u, 0x00u, 0x01u, 0x00u, 0x00u, 0x05u, 0x00u,
      0x01u, 0x0Du, 0x0Au, 0x2Du, 0xB4u, 0x00u, 0x00u, 0x00u, 0x00u, 0x49u,
      0x45u, 0x4Eu, 0x44u, 0xAEu, 0x42u, 0x60u, 0x82u};
  FILE *fp = NULL;
  size_t written;
#if defined(_MSC_VER) && (_MSC_VER >= 1400)
  if (fopen_s(&fp, out_filepath, "wb") != 0) {
    fp = NULL;
  }
#else
  fp = fopen(out_filepath, "wb");
#endif
  if (fp == NULL) {
    return CMN_ERR_IO;
  }
  written = fwrite(minimal_png, 1u, sizeof(minimal_png), fp);
  if (fclose(fp) != 0 || written != sizeof(minimal_png)) {
    return CMN_ERR_IO;
  }
  return CMN_SUCCESS;
}

/**
 * @brief Polymorphic destructor adapter for `cmn_window_t`.
 * @param ptr Address of the window pointer.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
static cmn_error_e destroy_window_adapter(void **ptr) {
  return cmn_window_destroy((cmn_window_t **)ptr);
}

#ifdef CMN_HAS_GTK3
/**
 * @brief GTK3 signal callback for window destruction.
 * @param widget The GTK widget being destroyed.
 * @param data Unused user data pointer.
 * @return CMN_SUCCESS on success.
 */
static cmn_error_e on_window_destroy(GtkWidget *widget, gpointer data) {
  if (widget == NULL && data != NULL) {
    return CMN_ERR_INVAL;
  }
#ifndef CMN_TESTING
  gtk_main_quit();
#endif
  return CMN_SUCCESS;
}
#endif

/**
 * @brief Creates a new window for the given application.
 * @param app The application instance.
 * @param out_window Pointer to store the created window.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_window_create(cmn_app_t *app, cmn_window_t **out_window) {
  cmn_error_e rc;
  cmn_window_t *win = NULL;
  int has_disp = 0;

  if (app == NULL || out_window == NULL) {
    return CMN_ERR_INVAL;
  }
  *out_window = NULL;

  rc = cmn_calloc(1, sizeof(cmn_window_t), (void **)&win);
  if (rc != CMN_SUCCESS) {
    return rc;
  }

  rc = cmn_widget_header_init(&win->base, CMN_WIDGET_KIND_WINDOW,
                              destroy_window_adapter);
  if (rc != CMN_SUCCESS) {
    goto cleanup;
  }
  rc = cmn_linux_has_display(&has_disp);
  if (rc != CMN_SUCCESS) {
    goto cleanup;
  }

#ifdef CMN_HAS_GTK3
  if (has_disp) {
    win->window = gtk_window_new(GTK_WINDOW_TOPLEVEL);
    gtk_window_set_default_size(GTK_WINDOW(win->window), 480, 360);
    gtk_container_set_border_width(GTK_CONTAINER(win->window), 0);
    {
      GtkWidget *hbar = gtk_header_bar_new();
      gtk_header_bar_set_show_close_button(GTK_HEADER_BAR(hbar), TRUE);
      gtk_header_bar_set_title(GTK_HEADER_BAR(hbar), "");
      gtk_window_set_titlebar(GTK_WINDOW(win->window), hbar);
    }
    g_signal_connect(win->window, "destroy", G_CALLBACK(on_window_destroy),
                     NULL);
  } else {
    win->window = (GtkWidget *)win;
  }
#else
  win->window = (GtkWidget *)win;
#endif

  rc = cmn_linux_check_map_rc(cmn_handle_map_add(win->window, win));
  if (rc != CMN_SUCCESS) {
    goto cleanup;
  }
  *out_window = win;
  return CMN_SUCCESS;

cleanup: {
#ifdef CMN_HAS_GTK3
  if (has_disp && win->window != NULL && win->window != (GtkWidget *)win) {
    gtk_widget_destroy(win->window);
    win->window = NULL;
  }
#endif
  return cmn_error_combine(rc, cmn_free((void **)&win));
}
}

/**
 * @brief Sets the title of a window.
 * @param window The window to modify.
 * @param title The new title string (UTF-8).
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_window_set_title(cmn_window_t *window, const char *title) {
  int has_disp = 0;
  cmn_error_e rc;
  if (window == NULL || title == NULL) {
    return CMN_ERR_INVAL;
  }
  rc = cmn_linux_has_display(&has_disp);
  if (rc != CMN_SUCCESS) {
    return rc;
  }
#ifdef CMN_HAS_GTK3
  if (has_disp && window->window != (GtkWidget *)window) {
    gtk_window_set_title(GTK_WINDOW(window->window), title);
  }
#endif
  return CMN_SUCCESS;
}

/**
 * @brief Sets the style of a window (e.g., frameless, transparent).
 * @param window The window to modify.
 * @param style Bitmask of `cmn_window_style_e` flags.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_window_set_style(cmn_window_t *window,
                                 cmn_window_style_e style) {
  int has_disp = 0;
  cmn_error_e rc;
  if (window == NULL) {
    return CMN_ERR_INVAL;
  }
  rc = cmn_linux_has_display(&has_disp);
  if (rc != CMN_SUCCESS) {
    return rc;
  }
#ifdef CMN_HAS_GTK3
  if (has_disp && window->window != (GtkWidget *)window) {
    if (style & CMN_WINDOW_STYLE_FRAMELESS) {
      gtk_window_set_decorated(GTK_WINDOW(window->window), FALSE);
    } else {
      gtk_window_set_decorated(GTK_WINDOW(window->window), TRUE);
    }
  }
#else
  if (style == CMN_WINDOW_STYLE_DEFAULT) {
    return CMN_SUCCESS;
  }
#endif
  return CMN_SUCCESS;
}

/**
 * @brief Sets the fullscreen state of a window.
 * @param window The window to modify.
 * @param is_fullscreen `true` (non-zero) for fullscreen, `false` (0) for
 * windowed.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_window_set_fullscreen(cmn_window_t *window,
                                      cmn_bool_t is_fullscreen) {
  int has_disp = 0;
  cmn_error_e rc;
  if (window == NULL) {
    return CMN_ERR_INVAL;
  }
  rc = cmn_linux_has_display(&has_disp);
  if (rc != CMN_SUCCESS) {
    return rc;
  }
#ifdef CMN_HAS_GTK3
  if (has_disp && window->window != (GtkWidget *)window) {
    if (is_fullscreen) {
      gtk_window_fullscreen(GTK_WINDOW(window->window));
    } else {
      gtk_window_unfullscreen(GTK_WINDOW(window->window));
    }
  }
#else
  if (is_fullscreen) {
    return CMN_SUCCESS;
  }
#endif
  return CMN_SUCCESS;
}

/**
 * @brief Maximizes a window.
 * @param window The window to maximize.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_window_maximize(cmn_window_t *window) {
  int has_disp = 0;
  cmn_error_e rc;
  if (window == NULL) {
    return CMN_ERR_INVAL;
  }
  rc = cmn_linux_has_display(&has_disp);
  if (rc != CMN_SUCCESS) {
    return rc;
  }
#ifdef CMN_HAS_GTK3
  if (has_disp && window->window != (GtkWidget *)window) {
    gtk_window_maximize(GTK_WINDOW(window->window));
  }
#endif
  return CMN_SUCCESS;
}

/**
 * @brief Minimizes a window.
 * @param window The window to minimize.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_window_minimize(cmn_window_t *window) {
  int has_disp = 0;
  cmn_error_e rc;
  if (window == NULL) {
    return CMN_ERR_INVAL;
  }
  rc = cmn_linux_has_display(&has_disp);
  if (rc != CMN_SUCCESS) {
    return rc;
  }
#ifdef CMN_HAS_GTK3
  if (has_disp && window->window != (GtkWidget *)window) {
    gtk_window_iconify(GTK_WINDOW(window->window));
  }
#endif
  return CMN_SUCCESS;
}

/**
 * @brief Gets the number of available displays/monitors.
 * @param out_count Pointer to store the display count.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_display_get_count(int *out_count) {
  int has_disp = 0;
  cmn_error_e rc;
  if (out_count == NULL) {
    return CMN_ERR_INVAL;
  }
  rc = cmn_linux_has_display(&has_disp);
  if (rc != CMN_SUCCESS) {
    return rc;
  }
#ifdef CMN_HAS_GTK3
  if (has_disp) {
    GdkDisplay *display = gdk_display_get_default();
    if (display) {
      int n_mon = gdk_display_get_n_monitors(display);
      *out_count = (n_mon > 0) ? n_mon : 1;
      return CMN_SUCCESS;
    }
  }
#endif
  *out_count = 1;
  return CMN_SUCCESS;
}

/**
 * @brief Centers a window on a specific display.
 * @param window The window to center.
 * @param display_index The 0-based index of the display.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_window_center_on_display(cmn_window_t *window,
                                         int display_index) {
  int count = 1;
  int has_disp = 0;
  cmn_error_e rc;
  if (window == NULL) {
    return CMN_ERR_INVAL;
  }
  rc = cmn_display_get_count(&count);
  if (rc != CMN_SUCCESS) {
    return rc;
  }
  if (display_index < 0 || display_index >= count) {
    return CMN_ERR_INVAL;
  }
  rc = cmn_linux_has_display(&has_disp);
  if (rc != CMN_SUCCESS) {
    return rc;
  }
#ifdef CMN_HAS_GTK3
  if (has_disp && window->window != (GtkWidget *)window) {
    gtk_window_set_position(GTK_WINDOW(window->window), GTK_WIN_POS_CENTER);
  }
#endif
  return CMN_SUCCESS;
}

/**
 * @brief Gets the DPI scale factor for a window.
 * @param window The window to query.
 * @param out_scale Pointer to store the DPI scale factor (e.g., 1.0f, 2.0f).
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_window_get_dpi_scale(cmn_window_t *window, float *out_scale) {
  int has_disp = 0;
  cmn_error_e rc;
  if (window == NULL || out_scale == NULL) {
    return CMN_ERR_INVAL;
  }
  rc = cmn_linux_has_display(&has_disp);
  if (rc != CMN_SUCCESS) {
    return rc;
  }
#ifdef CMN_HAS_GTK3
  if (has_disp && window->window != (GtkWidget *)window) {
    int sf = gtk_widget_get_scale_factor(window->window);
    *out_scale = (sf > 0) ? (float)sf : 1.0f;
    return CMN_SUCCESS;
  }
#endif
  *out_scale = 1.0f;
  return CMN_SUCCESS;
}

#ifdef CMN_HAS_GTK3
/**
 * @brief Resolves a widget handle to its underlying `GtkWidget`.
 * @param node Widget pointer.
 * @param kind Widget kind discriminant.
 * @param out_widget Output pointer receiving the resolved `GtkWidget *` or
 * `NULL`.
 * @return CMN_SUCCESS on success.
 */
static cmn_error_e linux_resolve_widget(void *node, cmn_widget_kind_e kind,
                                        GtkWidget **out_widget) {
  switch (kind) {
  case CMN_WIDGET_KIND_BUTTON:
    *out_widget = ((cmn_button_t *)node)->button;
    return CMN_SUCCESS;
  case CMN_WIDGET_KIND_LABEL:
    *out_widget = ((cmn_label_t *)node)->label;
    return CMN_SUCCESS;
  case CMN_WIDGET_KIND_TEXTBOX:
    *out_widget = ((cmn_textbox_t *)node)->entry;
    return CMN_SUCCESS;
  case CMN_WIDGET_KIND_TEXTVIEW:
    *out_widget = ((cmn_textview_t *)node)->scrolled_window;
    return CMN_SUCCESS;
  case CMN_WIDGET_KIND_VBOX:
    *out_widget = ((cmn_vbox_t *)node)->box;
    return CMN_SUCCESS;
  case CMN_WIDGET_KIND_HBOX:
    *out_widget = ((cmn_hbox_t *)node)->box;
    return CMN_SUCCESS;
  default:
    if (kind == CMN_WIDGET_KIND_WINDOW || kind == CMN_WIDGET_KIND_MENU ||
        kind == CMN_WIDGET_KIND_FILEPICKER ||
        kind == CMN_WIDGET_KIND_COLORPICKER || kind == CMN_WIDGET_KIND_FLEX ||
        kind == CMN_WIDGET_KIND_GRID) {
      *out_widget = NULL;
      return CMN_SUCCESS;
    }
    *out_widget = (GtkWidget *)((cmn_widget_header_t *)node)->native_handle;
    return CMN_SUCCESS;
  }
}

/**
 * @brief Recursively attaches and positions child `GtkWidget` controls inside
 * `fixed_container` according to the computed Flexbox (`cmn_flex_t`) or Grid
 * (`cmn_grid_t`) layout hierarchy.
 * @param fixed_container The target `GtkFixed` container widget.
 * @param node Current layout container or leaf widget pointer.
 * @param offset_x Cumulative horizontal offset from window origin.
 * @param offset_y Cumulative vertical offset from window origin.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
static cmn_error_e linux_apply_layout_tree(GtkWidget *fixed_container,
                                           void *node, int offset_x,
                                           int offset_y) {
  cmn_widget_kind_e kind = CMN_WIDGET_KIND_NONE;
  size_t i;
  cmn_error_e rc;

  if (fixed_container == NULL || node == NULL) {
    return CMN_ERR_INVAL;
  }
  rc = cmn_widget_get_kind(node, &kind);
  if (rc != CMN_SUCCESS) {
    return rc;
  }

  if (kind == CMN_WIDGET_KIND_FLEX) {
    cmn_flex_t *flex = (cmn_flex_t *)node;
    for (i = 0; i < flex->child_count; ++i) {
      cmn_rect_t r = flex->children[i].computed_rect;
      rc = linux_apply_layout_tree(fixed_container, flex->children[i].widget,
                                   offset_x + r.x, offset_y + r.y);
      if (rc != CMN_SUCCESS) {
        return rc;
      }
    }
    return CMN_SUCCESS;
  } else if (kind == CMN_WIDGET_KIND_GRID) {
    cmn_grid_t *grid = (cmn_grid_t *)node;
    for (i = 0; i < grid->child_count; ++i) {
      cmn_rect_t r = grid->children[i].computed_rect;
      rc = linux_apply_layout_tree(fixed_container, grid->children[i].widget,
                                   offset_x + r.x, offset_y + r.y);
      if (rc != CMN_SUCCESS) {
        return rc;
      }
    }
    return CMN_SUCCESS;
  } else {
    GtkWidget *c_widget = NULL;
    GtkWidget *old_parent = NULL;
    cmn_rect_t r = ((cmn_widget_header_t *)node)->bounds;
    int w = (r.width > 0) ? r.width : 200;
    int h = (r.height > 0) ? r.height
                           : (kind == CMN_WIDGET_KIND_TEXTVIEW ? 140 : 28);

    rc = linux_resolve_widget(node, kind, &c_widget);
    if (rc != CMN_SUCCESS) {
      return rc;
    }

    if (kind == CMN_WIDGET_KIND_TEXTBOX && c_widget != NULL) {
      gtk_editable_select_region(GTK_EDITABLE(c_widget), 0, 0);
    }

    if (c_widget != NULL) {
      old_parent = gtk_widget_get_parent(c_widget);
      gtk_widget_set_size_request(c_widget, w, h);
      if (old_parent == fixed_container) {
        gtk_fixed_move(GTK_FIXED(fixed_container), c_widget, offset_x,
                       offset_y);
      } else {
        if (old_parent != NULL) {
          g_object_ref(c_widget);
          gtk_container_remove(GTK_CONTAINER(old_parent), c_widget);
          gtk_fixed_put(GTK_FIXED(fixed_container), c_widget, offset_x,
                        offset_y);
          g_object_unref(c_widget);
        } else {
          gtk_fixed_put(GTK_FIXED(fixed_container), c_widget, offset_x,
                        offset_y);
        }
      }
      if (kind >= CMN_WIDGET_KIND_CHECKBOX) {
        rc = cmn_backend_widget_sync((cmn_widget_header_t *)node);
        if (rc != CMN_SUCCESS) {
          return rc;
        }
      }
    }
  }
  return CMN_SUCCESS;
}
#endif

/**
 * @brief Shows a window on the screen.
 * @param window The window to show.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_window_show(cmn_window_t *window) {
  int has_disp = 0;
  cmn_error_e rc;
  if (window == NULL) {
    return CMN_ERR_INVAL;
  }
  rc = cmn_linux_has_display(&has_disp);
  if (rc != CMN_SUCCESS) {
    return rc;
  }
#ifdef CMN_HAS_GTK3
  if (has_disp && window->window != (GtkWidget *)window) {
    if (window->base.layout_root != NULL) {
      int win_w =
          (window->base.bounds.width > 0) ? window->base.bounds.width : 480;
      int win_h =
          (window->base.bounds.height > 0) ? window->base.bounds.height : 360;
      GtkWidget *child = gtk_bin_get_child(GTK_BIN(window->window));
      gtk_window_set_default_size(GTK_WINDOW(window->window), win_w, win_h);
      if (child == NULL || !GTK_IS_FIXED(child)) {
        if (child != NULL) {
          gtk_container_remove(GTK_CONTAINER(window->window), child);
        }
        child = gtk_fixed_new();
        gtk_container_add(GTK_CONTAINER(window->window), child);
      }
      gtk_widget_set_size_request(child, win_w, win_h);
      rc = linux_apply_layout_tree(child, window->base.layout_root, 0, 0);
      if (rc != CMN_SUCCESS) {
        return rc;
      }
    }
    gtk_widget_show_all(window->window);
  }
#endif
  return CMN_SUCCESS;
}

/**
 * @brief Destroys a window and frees its memory.
 * @param window Pointer to the window pointer to destroy.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_window_destroy(cmn_window_t **window) {
  GtkWidget *native_w;
  const void *self_ptr;
  if (window == NULL || *window == NULL) {
    return CMN_ERR_INVAL;
  }
  native_w = (*window)->window;
  self_ptr = *window;
  return cmn_error_combine(
      cmn_linux_destroy_native_gtk_widget(native_w, self_ptr),
      cmn_free((void **)window));
}

/**
 * @brief Shows a modal dialog attached to a parent window.
 * @param parent The parent window.
 * @param modal The modal window to show.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_dialog_show_modal(cmn_window_t *parent, cmn_window_t *modal) {
  int has_disp = 0;
  cmn_error_e rc;
  if (parent == NULL || modal == NULL) {
    return CMN_ERR_INVAL;
  }
  rc = cmn_linux_has_display(&has_disp);
  if (rc != CMN_SUCCESS) {
    return rc;
  }
#ifdef CMN_HAS_GTK3
  if (has_disp && parent->window != (GtkWidget *)parent &&
      modal->window != (GtkWidget *)modal) {
    gtk_window_set_transient_for(GTK_WINDOW(modal->window),
                                 GTK_WINDOW(parent->window));
    gtk_window_set_modal(GTK_WINDOW(modal->window), TRUE);
    gtk_widget_show_all(modal->window);
  }
#endif
  return CMN_SUCCESS;
}

/**
 * @brief Shows a native message box alert.
 * @param title The title of the message box.
 * @param msg The message body of the message box.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_message_box_show(const char *title, const char *msg) {
  int has_disp = 0;
  cmn_error_e rc;
  if (title == NULL || msg == NULL) {
    return CMN_ERR_INVAL;
  }
  rc = cmn_linux_has_display(&has_disp);
  if (rc != CMN_SUCCESS) {
    return rc;
  }
#ifdef CMN_HAS_GTK3
  if (has_disp) {
    GtkWidget *dialog = gtk_message_dialog_new(
        NULL, GTK_DIALOG_MODAL | GTK_DIALOG_DESTROY_WITH_PARENT,
        GTK_MESSAGE_INFO, GTK_BUTTONS_OK, "%s", msg);
    gtk_window_set_title(GTK_WINDOW(dialog), title);
#ifndef CMN_TESTING
    gtk_dialog_run(GTK_DIALOG(dialog));
#endif
    gtk_widget_destroy(dialog);
  }
#endif
  return CMN_SUCCESS;
}

/**
 * @brief Sets the parent container of a child widget using validated handles.
 * @param parent The parent container or window (`cmn_container_t *`,
 * `cmn_window_t *`, `cmn_vbox_t *`, or `cmn_hbox_t *`).
 * @param child The child widget (`cmn_widget_t *` or any concrete widget).
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_widget_set_parent(void *parent, void *child) {
  GtkWidget *p_widget = NULL;
  GtkWidget *c_widget = NULL;
  cmn_widget_kind_e parent_kind;
  cmn_widget_kind_e child_kind;
  int has_disp = 0;
  cmn_error_e rc;

  if (parent == NULL || child == NULL) {
    return CMN_ERR_INVAL;
  }

  rc = cmn_widget_get_kind(parent, &parent_kind);
  if (rc != CMN_SUCCESS) {
    return rc;
  }
  rc = cmn_widget_get_kind(child, &child_kind);
  if (rc != CMN_SUCCESS) {
    return rc;
  }

  switch (parent_kind) {
  case CMN_WIDGET_KIND_WINDOW:
    p_widget = ((cmn_window_t *)parent)->window;
    break;
  case CMN_WIDGET_KIND_VBOX:
    p_widget = ((cmn_vbox_t *)parent)->box;
    break;
  case CMN_WIDGET_KIND_HBOX:
    p_widget = ((cmn_hbox_t *)parent)->box;
    break;
  case CMN_WIDGET_KIND_FLEX:
  case CMN_WIDGET_KIND_GRID:
    break;
  case CMN_WIDGET_KIND_PANEL:
    p_widget = (GtkWidget *)((cmn_widget_header_t *)parent)->native_handle;
    break;
  default:
    return CMN_ERR_INVAL;
  }

  switch (child_kind) {
  case CMN_WIDGET_KIND_BUTTON:
    c_widget = ((cmn_button_t *)child)->button;
    break;
  case CMN_WIDGET_KIND_LABEL:
    c_widget = ((cmn_label_t *)child)->label;
    break;
  case CMN_WIDGET_KIND_TEXTBOX:
    c_widget = ((cmn_textbox_t *)child)->entry;
    break;
  case CMN_WIDGET_KIND_TEXTVIEW:
    c_widget = ((cmn_textview_t *)child)->scrolled_window;
    break;
  case CMN_WIDGET_KIND_VBOX:
    c_widget = ((cmn_vbox_t *)child)->box;
    break;
  case CMN_WIDGET_KIND_HBOX:
    c_widget = ((cmn_hbox_t *)child)->box;
    break;
  case CMN_WIDGET_KIND_FLEX:
  case CMN_WIDGET_KIND_GRID:
    break;
  default:
    if (child_kind == CMN_WIDGET_KIND_WINDOW ||
        child_kind == CMN_WIDGET_KIND_MENU ||
        child_kind == CMN_WIDGET_KIND_FILEPICKER ||
        child_kind == CMN_WIDGET_KIND_COLORPICKER) {
      return CMN_ERR_INVAL;
    }
    c_widget = (GtkWidget *)((cmn_widget_header_t *)child)->native_handle;
    break;
  }

  rc = cmn_linux_has_display(&has_disp);
  if (rc != CMN_SUCCESS) {
    return rc;
  }
  if (!has_disp || p_widget == NULL || c_widget == NULL) {
    return CMN_SUCCESS;
  }
#ifdef CMN_HAS_GTK3
  if (gtk_widget_get_parent(c_widget) != NULL) {
    g_object_ref(c_widget);
    gtk_container_remove(GTK_CONTAINER(gtk_widget_get_parent(c_widget)),
                         c_widget);
    if (GTK_IS_BOX(p_widget)) {
      gtk_box_pack_start(GTK_BOX(p_widget), c_widget, FALSE, FALSE, 0);
    } else if (GTK_IS_CONTAINER(p_widget)) {
      gtk_container_add(GTK_CONTAINER(p_widget), c_widget);
    }
    g_object_unref(c_widget);
  } else if (GTK_IS_BOX(p_widget)) {
    gtk_box_pack_start(GTK_BOX(p_widget), c_widget, FALSE, FALSE, 0);
  } else if (GTK_IS_CONTAINER(p_widget)) {
    gtk_container_add(GTK_CONTAINER(p_widget), c_widget);
  }
#endif
  return CMN_SUCCESS;
}

/**
 * @brief Captures a screenshot of a window and saves it to a file.
 * @param win The window to capture.
 * @param out_filepath The destination file path for the screenshot.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_automation_capture_screenshot(cmn_window_t *win,
                                              const char *out_filepath) {
  int has_disp = 0;
  cmn_error_e rc;

  if (win == NULL || out_filepath == NULL || out_filepath[0] == '\0') {
    return CMN_ERR_INVAL;
  }

  rc = cmn_linux_has_display(&has_disp);
  if (rc != CMN_SUCCESS) {
    return rc;
  }

#ifdef CMN_HAS_GTK3
  if (has_disp && win->window != (GtkWidget *)win) {
    GdkPixbuf *pixbuf = NULL;
    gboolean res;
    GtkWidget *offscreen;
    GtkWidget *vbox_frame;
    GtkWidget *hbar;
    GtkWidget *child;
    const gchar *title_str;
    int iter;

    title_str = gtk_window_get_title(GTK_WINDOW(win->window));
    child = gtk_bin_get_child(GTK_BIN(win->window));

    offscreen = gtk_offscreen_window_new();
    gtk_window_set_default_size(
        GTK_WINDOW(offscreen),
        (win->base.bounds.width > 0) ? win->base.bounds.width : 480,
        (win->base.bounds.height > 0) ? win->base.bounds.height : 360);

    vbox_frame = gtk_box_new(GTK_ORIENTATION_VERTICAL, 0);
    hbar = gtk_header_bar_new();
    gtk_header_bar_set_show_close_button(GTK_HEADER_BAR(hbar), TRUE);
    gtk_header_bar_set_title(GTK_HEADER_BAR(hbar), title_str ? title_str : "");
    gtk_box_pack_start(GTK_BOX(vbox_frame), hbar, FALSE, FALSE, 0);

    if (child != NULL) {
      g_object_ref(child);
      gtk_container_remove(GTK_CONTAINER(win->window), child);
      if (!GTK_IS_FIXED(child)) {
        gtk_widget_set_margin_start(child, 16);
        gtk_widget_set_margin_end(child, 16);
        gtk_widget_set_margin_top(child, 16);
        gtk_widget_set_margin_bottom(child, 16);
      }
      gtk_box_pack_start(GTK_BOX(vbox_frame), child, TRUE, TRUE, 0);
    }

    gtk_container_add(GTK_CONTAINER(offscreen), vbox_frame);
    gtk_widget_show_all(offscreen);
    gtk_window_set_focus(GTK_WINDOW(offscreen), NULL);
    if (child != NULL && GTK_IS_CONTAINER(child)) {
      GList *kids = gtk_container_get_children(GTK_CONTAINER(child));
      GList *it;
      for (it = kids; it != NULL; it = it->next) {
        if (GTK_IS_EDITABLE(it->data)) {
          gtk_editable_select_region(GTK_EDITABLE(it->data), 0, 0);
        }
      }
      g_list_free(kids);
    }

    for (iter = 0; iter < 200 && gtk_events_pending(); ++iter) {
      gtk_main_iteration_do(FALSE);
    }
    gtk_window_set_focus(GTK_WINDOW(offscreen), NULL);

    pixbuf = gtk_offscreen_window_get_pixbuf(GTK_OFFSCREEN_WINDOW(offscreen));

    if (child != NULL) {
      gtk_container_remove(GTK_CONTAINER(vbox_frame), child);
      gtk_container_add(GTK_CONTAINER(win->window), child);
      g_object_unref(child);
    }
    gtk_widget_destroy(offscreen);

    if (pixbuf) {
      res = gdk_pixbuf_save(pixbuf, out_filepath, "png", NULL, NULL);
      g_object_unref(pixbuf);
      return res ? CMN_SUCCESS : CMN_ERR_IO;
    }
  }
#endif

  return linux_write_headless_png(out_filepath);
}
