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
 * @file cmn_web_window.c
 * @brief Web (Emscripten) DOM ID allocation, windowing, layout positioning, and
 * dialogs.
 */

/** @brief Monotonically increasing counter for unique DOM element IDs. */
static int g_element_id_counter = 1;

/**
 * @brief Allocates the next unique DOM element ID.
 * @param out_id Pointer to store the generated ID.
 * @return CMN_SUCCESS on success, CMN_ERR_INVAL if `out_id` is NULL.
 */
cmn_error_e cmn_web_gen_id(int *out_id) {
  if (out_id == NULL) {
    return CMN_ERR_INVAL;
  }
  *out_id = g_element_id_counter++;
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

/**
 * @brief Resolves a widget pointer to its DOM element ID after validating its
 * kind.
 * @param ptr Widget pointer.
 * @param is_container Non-zero if resolving a parent container.
 * @param out_dom_id Output pointer receiving the DOM element ID.
 * @return CMN_SUCCESS on success, CMN_ERR_INVAL if invalid.
 */
static cmn_error_e resolve_dom_id(const void *ptr, int is_container,
                                  int *out_dom_id) {
  cmn_widget_kind_e kind = CMN_WIDGET_KIND_NONE;
  cmn_error_e rc;
  if (out_dom_id == NULL) {
    return CMN_ERR_INVAL;
  }
  rc = cmn_widget_get_kind(ptr, &kind);
  if (rc != CMN_SUCCESS) {
    return rc;
  }

  switch (kind) {
  case CMN_WIDGET_KIND_WINDOW:
    if (!is_container) {
      return CMN_ERR_INVAL;
    }
    *out_dom_id = ((const cmn_window_t *)ptr)->dom_id;
    break;
  case CMN_WIDGET_KIND_VBOX:
    *out_dom_id = ((const cmn_vbox_t *)ptr)->dom_id;
    break;
  case CMN_WIDGET_KIND_HBOX:
    *out_dom_id = ((const cmn_hbox_t *)ptr)->dom_id;
    break;
  case CMN_WIDGET_KIND_FLEX:
  case CMN_WIDGET_KIND_GRID:
    *out_dom_id = 0;
    break;
  case CMN_WIDGET_KIND_BUTTON:
    if (is_container) {
      return CMN_ERR_INVAL;
    }
    *out_dom_id = ((const cmn_button_t *)ptr)->dom_id;
    break;
  case CMN_WIDGET_KIND_LABEL:
    if (is_container) {
      return CMN_ERR_INVAL;
    }
    *out_dom_id = ((const cmn_label_t *)ptr)->dom_id;
    break;
  case CMN_WIDGET_KIND_TEXTBOX:
    if (is_container) {
      return CMN_ERR_INVAL;
    }
    *out_dom_id = ((const cmn_textbox_t *)ptr)->dom_id;
    break;
  case CMN_WIDGET_KIND_TEXTVIEW:
    if (is_container) {
      return CMN_ERR_INVAL;
    }
    *out_dom_id = ((const cmn_textview_t *)ptr)->dom_id;
    break;
  case CMN_WIDGET_KIND_PANEL:
    *out_dom_id = ((const cmn_widget_header_t *)ptr)->dom_id;
    break;
  default:
    if (is_container || kind == CMN_WIDGET_KIND_MENU ||
        kind == CMN_WIDGET_KIND_FILEPICKER ||
        kind == CMN_WIDGET_KIND_COLORPICKER) {
      return CMN_ERR_INVAL;
    }
    *out_dom_id = ((const cmn_widget_header_t *)ptr)->dom_id;
    break;
  }
  return CMN_SUCCESS;
}

/**
 * @brief Creates a new window for the given application.
 * @param app The application instance.
 * @param out_window Pointer to store the created window.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_window_create(cmn_app_t *app, cmn_window_t **out_window) {
  cmn_error_e rc;
  cmn_window_t *win = NULL;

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
  rc = cmn_web_gen_id(&win->dom_id);
  if (rc != CMN_SUCCESS) {
    goto cleanup;
  }

  EM_ASM(
      {
        if (globalThis.document && document.body) {
          var win = document.createElement("div");
          win.id = "cmn_" + $0;
          win.style.width = "100%";
          win.style.height = "100%";
          win.style.position = "absolute";
          win.style.top = "0";
          win.style.left = "0";
          document.body.appendChild(win);
        }
      },
      win->dom_id);

  *out_window = win;
  return CMN_SUCCESS;

cleanup:;
  return cmn_error_combine(rc, cmn_free((void **)&win));
}

/**
 * @brief Sets the title of a window.
 * @param window The window to modify.
 * @param title The new title string (UTF-8).
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_window_set_title(cmn_window_t *window, const char *title) {
  if (window == NULL || title == NULL) {
    return CMN_ERR_INVAL;
  }

  EM_ASM(
      {
        if (globalThis.document) {
          document.title = UTF8ToString($0);
        }
      },
      title);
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
  if (window == NULL) {
    return CMN_ERR_INVAL;
  }
  EM_ASM(
      {
        if (globalThis.document) {
          var win = document.getElementById("cmn_" + $0);
          if (win) {
            if ($1 & 1) {
              win.style.border = "none";
            } else {
              win.style.border = "1px solid black";
            }
            if ($1 & 2) {
              win.style.backgroundColor = "transparent";
            } else {
              win.style.backgroundColor = "white";
            }
          }
        }
      },
      window->dom_id, (int)style);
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
  if (window == NULL) {
    return CMN_ERR_INVAL;
  }
  EM_ASM(
      {
        if (globalThis.document) {
          var win = document.getElementById("cmn_" + $0);
          if (win) {
            if ($1) {
              if (win.requestFullscreen) {
                win.requestFullscreen();
              }
            } else {
              if (document.exitFullscreen) {
                document.exitFullscreen();
              }
            }
          }
        }
      },
      window->dom_id, (int)is_fullscreen);
  return CMN_SUCCESS;
}

/**
 * @brief Maximizes a window.
 * @param window The window to maximize.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_window_maximize(cmn_window_t *window) {
  if (window == NULL) {
    return CMN_ERR_INVAL;
  }
  EM_ASM(
      {
        if (globalThis.document) {
          var win = document.getElementById("cmn_" + $0);
          if (win) {
            win.style.width = "100vw";
            win.style.height = "100vh";
            win.style.top = "0";
            win.style.left = "0";
          }
        }
      },
      window->dom_id);
  return CMN_SUCCESS;
}

/**
 * @brief Minimizes a window.
 * @param window The window to minimize.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_window_minimize(cmn_window_t *window) {
  if (window == NULL) {
    return CMN_ERR_INVAL;
  }
  EM_ASM(
      {
        if (globalThis.document) {
          var win = document.getElementById("cmn_" + $0);
          if (win) {
            win.style.display = "none";
          }
        }
      },
      window->dom_id);
  return CMN_SUCCESS;
}

/**
 * @brief Gets the number of available displays/monitors.
 * @param out_count Pointer to store the display count.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_display_get_count(int *out_count) {
  if (out_count == NULL) {
    return CMN_ERR_INVAL;
  }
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
  if (window == NULL || display_index != 0) {
    return CMN_ERR_INVAL;
  }
  return CMN_SUCCESS;
}

/**
 * @brief Gets the DPI scale factor for a window.
 * @param window The window to query.
 * @param out_scale Pointer to store the DPI scale factor (e.g., 1.0f, 2.0f).
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_window_get_dpi_scale(cmn_window_t *window, float *out_scale) {
  if (window == NULL || out_scale == NULL) {
    return CMN_ERR_INVAL;
  }
  *out_scale = (float)EM_ASM_DOUBLE({
    if (globalThis.window && window.devicePixelRatio) {
      return window.devicePixelRatio;
    }
    return 1.0;
  });
  return CMN_SUCCESS;
}

/**
 * @brief Recursively attaches and positions child DOM elements inside the
 * window DOM container according to the computed Flexbox or Grid layout tree.
 * @param win_dom_id Parent window DOM identifier.
 * @param node Current layout container or leaf widget pointer.
 * @param offset_x Cumulative horizontal offset in pixels.
 * @param offset_y Cumulative vertical offset in pixels.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
static cmn_error_e web_apply_layout_tree(int win_dom_id, void *node,
                                         int offset_x, int offset_y) {
  cmn_widget_kind_e kind = CMN_WIDGET_KIND_NONE;
  size_t i;
  cmn_error_e rc;

  if (node == NULL) {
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
      rc = web_apply_layout_tree(win_dom_id, flex->children[i].widget,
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
      rc = web_apply_layout_tree(win_dom_id, grid->children[i].widget,
                                 offset_x + r.x, offset_y + r.y);
      if (rc != CMN_SUCCESS) {
        return rc;
      }
    }
    return CMN_SUCCESS;
  } else {
    int child_dom_id = 0;
    cmn_rect_t r = ((cmn_widget_header_t *)node)->bounds;
    int w = (r.width > 0) ? r.width : 200;
    int h = (r.height > 0) ? r.height
                           : (kind == CMN_WIDGET_KIND_TEXTVIEW ? 140 : 28);
    rc = resolve_dom_id(node, 0, &child_dom_id);
    if (rc != CMN_SUCCESS) {
      return rc;
    }
    if (child_dom_id > 0) {
      if (kind >= CMN_WIDGET_KIND_CHECKBOX) {
        rc = cmn_backend_widget_sync((cmn_widget_header_t *)node);
        if (rc != CMN_SUCCESS) {
          return rc;
        }
      }
      EM_ASM(
          {
            if (globalThis.document) {
              var win = document.getElementById("cmn_" + $0);
              var el = document.getElementById("cmn_" + $1);
              if (win && el) {
                if (el.parentNode != win) {
                  win.appendChild(el);
                }
                el.style.position = "absolute";
                el.style.left = $2 + "px";
                el.style.top = $3 + "px";
                el.style.width = $4 + "px";
                el.style.height = $5 + "px";
                el.style.boxSizing = "border-box";
                el.style.fontFamily = "-apple-system, sans-serif";
                el.style.fontSize = "13px";
              }
            }
          },
          win_dom_id, child_dom_id, offset_x, offset_y, w, h);
    }
  }
  return CMN_SUCCESS;
}

/**
 * @brief Shows a window on the screen.
 * @param window The window to show.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_window_show(cmn_window_t *window) {
  cmn_error_e rc;
  if (window == NULL) {
    return CMN_ERR_INVAL;
  }

  if (window->base.layout_root != NULL) {
    rc = web_apply_layout_tree(window->dom_id, window->base.layout_root, 0, 0);
    if (rc != CMN_SUCCESS) {
      return rc;
    }
  }

  EM_ASM(
      {
        if (globalThis.document) {
          var win = document.getElementById("cmn_" + $0);
          if (win)
            win.style.display = "block";
        }
      },
      window->dom_id);

  return CMN_SUCCESS;
}

/**
 * @brief Destroys a window and frees its memory.
 * @param window Pointer to the window pointer to destroy.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_window_destroy(cmn_window_t **window) {
  if (window == NULL || *window == NULL) {
    return CMN_ERR_INVAL;
  }

  EM_ASM(
      {
        if (globalThis.document) {
          var win = document.getElementById("cmn_" + $0);
          if (win)
            win.remove();
        }
      },
      (*window)->dom_id);

  return cmn_free((void **)window);
}

/**
 * @brief Shows a modal dialog attached to a parent window.
 * @param parent The parent window.
 * @param modal The modal window to show.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_dialog_show_modal(cmn_window_t *parent, cmn_window_t *modal) {
  if (parent == NULL || modal == NULL) {
    return CMN_ERR_INVAL;
  }
  return cmn_window_show(modal);
}

/**
 * @brief Shows a native message box alert.
 * @param title The title of the message box.
 * @param msg The message body of the message box.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_message_box_show(const char *title, const char *msg) {
  if (title == NULL || msg == NULL) {
    return CMN_ERR_INVAL;
  }
  EM_ASM(
      {
        if (globalThis.alert) {
          alert(UTF8ToString($0) + ": " + UTF8ToString($1));
        }
      },
      title, msg);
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
  int parent_id = 0;
  int child_id = 0;
  cmn_error_e rc;
  if (parent == NULL || child == NULL) {
    return CMN_ERR_INVAL;
  }

  rc = resolve_dom_id(parent, 1, &parent_id);
  if (rc != CMN_SUCCESS) {
    return rc;
  }
  rc = resolve_dom_id(child, 0, &child_id);
  if (rc != CMN_SUCCESS) {
    return rc;
  }

  EM_ASM(
      {
        if (globalThis.document) {
          var p = document.getElementById("cmn_" + $0);
          var c = document.getElementById("cmn_" + $1);
          if (p && c) {
            p.appendChild(c);
          }
        }
      },
      parent_id, child_id);

  return CMN_SUCCESS;
}
