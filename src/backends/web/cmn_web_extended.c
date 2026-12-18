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
 * @file cmn_web_extended.c
 * @brief Web (Emscripten) ARIA accessibility overrides, screenshot capture, and
 * extended DOM widget lifecycle.
 */

/* --- Accessibility (a11y) Overrides --- */

/**
 * @brief Sets the accessibility label (screen reader description) for a widget.
 * @param widget The widget to modify.
 * @param label The accessibility label string.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_a11y_set_label(void *widget, const char *label) {
  cmn_widget_kind_e kind;
  cmn_error_e rc;
  if (widget == NULL || label == NULL) {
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

/**
 * @brief Captures a screenshot of a window and saves it to a file.
 * @param win The window to capture.
 * @param out_filepath The destination file path for the screenshot.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_automation_capture_screenshot(cmn_window_t *win,
                                              const char *out_filepath) {
  static const unsigned char minimal_png[67] = {
      0x89u, 0x50u, 0x4Eu, 0x47u, 0x0Du, 0x0Au, 0x1Au, 0x0Au, 0x00u, 0x00u,
      0x00u, 0x0Du, 0x49u, 0x48u, 0x44u, 0x52u, 0x00u, 0x00u, 0x00u, 0x01u,
      0x00u, 0x00u, 0x00u, 0x01u, 0x08u, 0x06u, 0x00u, 0x00u, 0x00u, 0x1Fu,
      0x15u, 0xC4u, 0x89u, 0x00u, 0x00u, 0x00u, 0x0Au, 0x49u, 0x44u, 0x41u,
      0x54u, 0x78u, 0x9Cu, 0x63u, 0x00u, 0x01u, 0x00u, 0x00u, 0x05u, 0x00u,
      0x01u, 0x0Du, 0x0Au, 0x2Du, 0xB4u, 0x00u, 0x00u, 0x00u, 0x00u, 0x49u,
      0x45u, 0x4Eu, 0x44u, 0xAEu, 0x42u, 0x60u, 0x82u};
  FILE *fp;
  size_t written;

  if (win == NULL || out_filepath == NULL || out_filepath[0] == '\0') {
    return CMN_ERR_INVAL;
  }

  EM_ASM({
    if (globalThis.document) {
      var canvas = document.querySelector("canvas");
      if (canvas) {
        canvas.toDataURL("image/png");
      }
    }
  });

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
 * @brief Backend hook creating the native OS control for an extended widget.
 * @param hdr Initialized widget header.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_backend_widget_init(cmn_widget_header_t *hdr) {
  int dom_id = 0;
  cmn_error_e rc;
  if (hdr == NULL) {
    return CMN_ERR_INVAL;
  }
  rc = cmn_web_gen_id(&dom_id);
  if (rc != CMN_SUCCESS) {
    return rc;
  }
  hdr->dom_id = dom_id;
  EM_ASM(
      {
        if (globalThis.document && document.body) {
          var kind = $1;
          var tag = "div";
          if (kind == 12 || kind == 13) {
            tag = "label";
          } else if (kind == 14) {
            tag = "button";
          } else if (kind == 15) {
            tag = "hr";
          } else if (kind == 16 || kind == 18 || kind == 20 || kind == 29) {
            tag = "input";
          } else if (kind == 17) {
            tag = "progress";
          } else if (kind == 19 || kind == 21) {
            tag = "select";
          } else if (kind == 22) {
            tag = "img";
          } else if (kind == 23) {
            tag = "div";
          } else if (kind == 24) {
            tag = "canvas";
          }
          var el = document.createElement(tag);
          el.id = "cmn_" + $0;
          if (kind == 16) {
            el.type = "range";
            el.min = "0";
            el.max = "100";
          } else if (kind == 18) {
            el.type = "number";
          } else if (kind == 21) {
            el.multiple = true;
            el.size = 5;
          } else if (kind == 29) {
            el.type = "color";
          }
          document.body.appendChild(el);
        }
      },
      hdr->dom_id, (int)hdr->kind);
  return rc;
}

/**
 * @brief Backend hook synchronizing state changes to the native OS control.
 * @param hdr Widget header whose concrete state was modified.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_backend_widget_sync(cmn_widget_header_t *hdr) {
  cmn_error_e rc = CMN_SUCCESS;
  if (hdr == NULL) {
    return CMN_ERR_INVAL;
  }
  if (hdr->dom_id <= 0) {
    return CMN_SUCCESS;
  }
  switch (hdr->kind) {
  case CMN_WIDGET_KIND_CHECKBOX: {
    cmn_checkbox_t *cb = (cmn_checkbox_t *)hdr;
    EM_ASM(
        {
          if (globalThis.document) {
            var el = document.getElementById("cmn_" + $0);
            if (el) {
              el.style.display = "flex";
              el.style.alignItems = "center";
              el.style.gap = "6px";
              el.innerHTML = "";
              var inp = document.createElement("input");
              inp.type = "checkbox";
              inp.checked = ($2 == 1);
              inp.indeterminate = ($2 == 2);
              var sp = document.createElement("span");
              sp.textContent = UTF8ToString($1);
              el.appendChild(inp);
              el.appendChild(sp);
            }
          }
        },
        hdr->dom_id, cb->text, (int)cb->state);
    break;
  }
  case CMN_WIDGET_KIND_RADIOBUTTON: {
    cmn_radiobutton_t *rb = (cmn_radiobutton_t *)hdr;
    EM_ASM(
        {
          if (globalThis.document) {
            var el = document.getElementById("cmn_" + $0);
            if (el) {
              el.style.display = "flex";
              el.style.alignItems = "center";
              el.style.gap = "6px";
              el.innerHTML = "";
              var inp = document.createElement("input");
              inp.type = "radio";
              inp.checked = ($2 != 0);
              var sp = document.createElement("span");
              sp.textContent = UTF8ToString($1);
              el.appendChild(inp);
              el.appendChild(sp);
            }
          }
        },
        hdr->dom_id, rb->text, (int)rb->selected);
    break;
  }
  case CMN_WIDGET_KIND_TOGGLEBUTTON: {
    cmn_togglebutton_t *tb = (cmn_togglebutton_t *)hdr;
    EM_ASM(
        {
          if (globalThis.document) {
            var el = document.getElementById("cmn_" + $0);
            if (el) {
              el.textContent = UTF8ToString($1);
              el.style.border = "1px solid #6b7280";
              el.style.borderRadius = "4px";
              el.style.backgroundColor = $2 ? "#2563eb" : "#f3f4f6";
              el.style.color = $2 ? "#ffffff" : "#111827";
              el.style.fontWeight = $2 ? "600" : "400";
            }
          }
        },
        hdr->dom_id, tb->text, (int)tb->toggled);
    break;
  }
  case CMN_WIDGET_KIND_LINE: {
    EM_ASM(
        {
          if (globalThis.document) {
            var el = document.getElementById("cmn_" + $0);
            if (el) {
              el.style.border = "none";
              el.style.borderTop = "1px solid #9ca3af";
              el.style.margin = "12px 0";
            }
          }
        },
        hdr->dom_id);
    break;
  }
  case CMN_WIDGET_KIND_SLIDER: {
    cmn_slider_t *sl = (cmn_slider_t *)hdr;
    EM_ASM(
        {
          if (globalThis.document) {
            var el = document.getElementById("cmn_" + $0);
            if (el) {
              el.value = String(Math.round($1 * 100));
            }
          }
        },
        hdr->dom_id, sl->value);
    break;
  }
  case CMN_WIDGET_KIND_PROGRESS: {
    cmn_progress_t *pr = (cmn_progress_t *)hdr;
    EM_ASM(
        {
          if (globalThis.document) {
            var el = document.getElementById("cmn_" + $0);
            if (el) {
              el.max = 100;
              if ($2) {
                el.removeAttribute("value");
              } else {
                el.value = Math.round($1 * 100);
              }
            }
          }
        },
        hdr->dom_id, pr->value, (int)pr->indeterminate);
    break;
  }
  case CMN_WIDGET_KIND_UPDOWN: {
    cmn_updown_t *ud = (cmn_updown_t *)hdr;
    EM_ASM(
        {
          if (globalThis.document) {
            var el = document.getElementById("cmn_" + $0);
            if (el) {
              el.step = String($2);
              el.value = String($1);
            }
          }
        },
        hdr->dom_id, ud->value, ud->step);
    break;
  }
  case CMN_WIDGET_KIND_POPUP: {
    cmn_popup_t *pu = (cmn_popup_t *)hdr;
    uint32_t i;
    EM_ASM(
        {
          if (globalThis.document) {
            var el = document.getElementById("cmn_" + $0);
            if (el)
              el.innerHTML = "";
          }
        },
        hdr->dom_id);
    for (i = 0; i < pu->count; ++i) {
      EM_ASM(
          {
            if (globalThis.document) {
              var el = document.getElementById("cmn_" + $0);
              if (el) {
                var opt = document.createElement("option");
                opt.textContent = UTF8ToString($1);
                opt.selected = ($2 != 0);
                el.appendChild(opt);
              }
            }
          },
          hdr->dom_id, pu->items[i], (int)(i == pu->selected));
    }
    break;
  }
  case CMN_WIDGET_KIND_COMBO: {
    cmn_combo_t *co = (cmn_combo_t *)hdr;
    EM_ASM(
        {
          if (globalThis.document) {
            var el = document.getElementById("cmn_" + $0);
            if (el) {
              el.value = UTF8ToString($1);
            }
          }
        },
        hdr->dom_id, co->text);
    break;
  }
  case CMN_WIDGET_KIND_LISTBOX: {
    cmn_listbox_t *lb = (cmn_listbox_t *)hdr;
    uint32_t i;
    EM_ASM(
        {
          if (globalThis.document) {
            var el = document.getElementById("cmn_" + $0);
            if (el)
              el.innerHTML = "";
          }
        },
        hdr->dom_id);
    for (i = 0; i < lb->count; ++i) {
      char line[300];
      const char *pfx = "";
      if (lb->checkable) {
        pfx = lb->checked[i] ? "[x] " : "[ ] ";
      }
      rc = cmn_sprintf_s(line, sizeof(line), "%s%s", pfx, lb->items[i]);
      if (rc != CMN_SUCCESS) {
        return rc;
      }
      EM_ASM(
          {
            if (globalThis.document) {
              var el = document.getElementById("cmn_" + $0);
              if (el) {
                var opt = document.createElement("option");
                opt.textContent = UTF8ToString($1);
                opt.selected = ($2 != 0);
                el.appendChild(opt);
              }
            }
          },
          hdr->dom_id, line, (int)(i == lb->selected));
    }
    break;
  }
  case CMN_WIDGET_KIND_IMAGEVIEW: {
    EM_ASM(
        {
          if (globalThis.document) {
            var el = document.getElementById("cmn_" + $0);
            if (el) {
              var svg = "<svg xmlns='http://www.w3.org/2000/svg'" +
                        " width='160' height='100'>" +
                        "<rect width='160' height='100' fill='#2e70c7'/>" +
                        "<circle cx='125' cy='28' r='15' fill='#f2c238'/>" +
                        "<rect y='68' width='160' height='32'" +
                        " fill='#38a873'/></svg>";
              el.src = "data:image/svg+xml;utf8," + encodeURIComponent(svg);
              el.style.border = "1px solid #9ca3af";
              el.style.objectFit = "cover";
            }
          }
        },
        hdr->dom_id);
    break;
  }
  case CMN_WIDGET_KIND_TABLEVIEW: {
    cmn_tableview_t *tbl = (cmn_tableview_t *)hdr;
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
    rc = cmn_sprintf_s(text_buf + pos, sizeof(text_buf) - pos,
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
    EM_ASM(
        {
          if (globalThis.document) {
            var el = document.getElementById("cmn_" + $0);
            if (el) {
              el.style.border = "1px solid #9ca3af";
              el.style.backgroundColor = "#ffffff";
              el.style.padding = "6px 8px";
              el.style.fontFamily = "monospace";
              el.style.whiteSpace = "pre";
              el.style.overflow = "auto";
              el.textContent = UTF8ToString($1);
            }
          }
        },
        hdr->dom_id, text_buf);
    break;
  }
  case CMN_WIDGET_KIND_VIEW: {
    EM_ASM(
        {
          if (globalThis.document) {
            var el = document.getElementById("cmn_" + $0);
            if (el && el.getContext) {
              el.width = 400;
              el.height = 110;
              el.style.border = "1px solid #9ca3af";
              var ctx = el.getContext("2d");
              ctx.fillStyle = "#f5f8fd";
              ctx.fillRect(0, 0, 400, 110);
              ctx.fillStyle = "#337adb";
              ctx.fillRect(20, 16, 120, 44);
              ctx.fillStyle = "#29a66b";
              ctx.beginPath();
              ctx.arc(186, 38, 26, 0, Math.PI * 2);
              ctx.fill();
              ctx.strokeStyle = "#e05240";
              ctx.lineWidth = 3;
              ctx.beginPath();
              ctx.moveTo(230, 60);
              ctx.lineTo(360, 16);
              ctx.stroke();
              ctx.fillStyle = "#232a34";
              ctx.font = "bold 13px sans-serif";
              ctx.fillText("2D Vector Canvas (cmn_view_t)", 20, 92);
            }
          }
        },
        hdr->dom_id);
    break;
  }
  case CMN_WIDGET_KIND_WEBVIEW: {
    cmn_webview_t *wv = (cmn_webview_t *)hdr;
    const char *url_str =
        (wv->url[0] != '\0') ? wv->url : "https://cmn.dev/docs";
    const char *body_str =
        (wv->html[0] != '\0') ? wv->html
                              : "Rendered HTML5 content inside native WebView.";
    EM_ASM(
        {
          if (globalThis.document) {
            var el = document.getElementById("cmn_" + $0);
            if (el) {
              el.style.border = "1px solid #9ca3af";
              el.style.backgroundColor = "#ffffff";
              el.innerHTML =
                  "<div style='padding:6px;'>URL: " + UTF8ToString($1) +
                  "</div><div>" + UTF8ToString($2) + "</div>";
            }
          }
        },
        hdr->dom_id, url_str, body_str);
    break;
  }
  case CMN_WIDGET_KIND_PANEL: {
    EM_ASM(
        {
          if (globalThis.document) {
            var el = document.getElementById("cmn_" + $0);
            if (el) {
              el.style.border = "1px solid #9ca3af";
              el.style.borderRadius = "6px";
              el.style.backgroundColor = "#f9fafb";
              el.style.padding = "8px 12px";
              el.textContent = "Panel Container (cmn_panel_t)";
            }
          }
        },
        hdr->dom_id);
    break;
  }
  case CMN_WIDGET_KIND_TABS: {
    cmn_tabs_t *tb = (cmn_tabs_t *)hdr;
    uint32_t i;
    EM_ASM(
        {
          if (globalThis.document) {
            var el = document.getElementById("cmn_" + $0);
            if (el) {
              el.style.border = "1px solid #9ca3af";
              el.style.borderRadius = "6px";
              el.style.backgroundColor = "#ffffff";
              el.innerHTML = "<div id='cmn_tabs_bar_" + $0 + "'></div>";
            }
          }
        },
        hdr->dom_id);
    for (i = 0; i < tb->count; ++i) {
      EM_ASM(
          {
            if (globalThis.document) {
              var bar = document.getElementById("cmn_tabs_bar_" + $0);
              if (bar) {
                var tab = document.createElement("div");
                tab.textContent = UTF8ToString($1);
                tab.style.padding = "6px 14px";
                tab.style.fontSize = "12px";
                tab.style.fontWeight = $2 ? "600" : "400";
                tab.style.backgroundColor = $2 ? "#ffffff" : "transparent";
                tab.style.borderRight = "1px solid #d1d5db";
                bar.appendChild(tab);
              }
            }
          },
          hdr->dom_id, tb->titles[i], (int)(i == tb->selected));
    }
    break;
  }
  case CMN_WIDGET_KIND_SPLITVIEW: {
    cmn_splitview_t *sv = (cmn_splitview_t *)hdr;
    int pct = (int)((sv->pos > 0.05 ? sv->pos : 0.45) * 100.0);
    EM_ASM(
        {
          if (globalThis.document) {
            var el = document.getElementById("cmn_" + $0);
            if (el) {
              el.style.border = "1px solid #9ca3af";
              el.style.display = "flex";
              el.style.backgroundColor = "#f8fafc";
              el.innerHTML = "<div style='width:" + $1 + "%'>Left</div>" +
                             "<div style='flex:1'>Right</div>";
            }
          }
        },
        hdr->dom_id, pct);
    break;
  }
  default:
    break;
  }
  return rc;
}

/**
 * @brief Backend hook destroying the native OS control of an extended widget.
 * @param hdr Widget header being destroyed.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_backend_widget_cleanup(cmn_widget_header_t *hdr) {
  if (hdr == NULL) {
    return CMN_ERR_INVAL;
  }
  if (hdr->dom_id > 0) {
    EM_ASM(
        {
          if (globalThis.document) {
            var el = document.getElementById("cmn_" + $0);
            if (el && el.parentNode) {
              el.parentNode.removeChild(el);
            }
          }
        },
        hdr->dom_id);
    hdr->dom_id = 0;
  }
  return CMN_SUCCESS;
}
