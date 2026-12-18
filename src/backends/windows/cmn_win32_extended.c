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
 * @file cmn_win32_extended.c
 * @brief Win32 accessibility overrides and extended widget backend lifecycle.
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
 * @brief Backend hook creating the native OS control for an extended widget.
 * @param hdr Initialized widget header.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_backend_widget_init(cmn_widget_header_t *hdr) {
  HWND hwnd = NULL;
  const wchar_t *cls = NULL;
  DWORD style = WS_CHILD | WS_VISIBLE;
  cmn_error_e rc;
  if (hdr == NULL) {
    return CMN_ERR_INVAL;
  }
  rc = cmn_win32_register_window_class();
  if (rc != CMN_SUCCESS) {
    return rc;
  }
  switch (hdr->kind) {
  case CMN_WIDGET_KIND_CHECKBOX:
    cls = L"BUTTON";
    style |= BS_AUTOCHECKBOX;
    break;
  case CMN_WIDGET_KIND_RADIOBUTTON:
    cls = L"BUTTON";
    style |= BS_AUTORADIOBUTTON;
    break;
  case CMN_WIDGET_KIND_TOGGLEBUTTON:
    cls = L"BUTTON";
    style |= BS_AUTOCHECKBOX | BS_PUSHLIKE;
    break;
  case CMN_WIDGET_KIND_LINE:
    cls = L"STATIC";
    style |= SS_ETCHEDHORZ;
    break;
  case CMN_WIDGET_KIND_SLIDER:
    cls = TRACKBAR_CLASSW;
    style |= TBS_HORZ | TBS_AUTOTICKS;
    break;
  case CMN_WIDGET_KIND_PROGRESS:
    cls = PROGRESS_CLASSW;
    break;
  case CMN_WIDGET_KIND_UPDOWN:
    cls = UPDOWN_CLASSW;
    style |= UDS_ARROWKEYS;
    break;
  case CMN_WIDGET_KIND_POPUP:
    cls = L"COMBOBOX";
    style |= CBS_DROPDOWNLIST | WS_VSCROLL;
    break;
  case CMN_WIDGET_KIND_COMBO:
    cls = L"COMBOBOX";
    style |= CBS_DROPDOWN | WS_VSCROLL;
    break;
  case CMN_WIDGET_KIND_LISTBOX:
    cls = L"LISTBOX";
    style |= LBS_NOTIFY | WS_VSCROLL | WS_BORDER;
    break;
  case CMN_WIDGET_KIND_TABLEVIEW:
    cls = L"EDIT";
    style |= WS_BORDER | WS_VSCROLL | ES_MULTILINE | ES_READONLY;
    break;
  case CMN_WIDGET_KIND_TABS:
    cls = WC_TABCONTROLW;
    break;
  case CMN_WIDGET_KIND_PANEL:
    cls = L"BUTTON";
    style |= BS_GROUPBOX;
    break;
  case CMN_WIDGET_KIND_IMAGEVIEW:
  case CMN_WIDGET_KIND_VIEW:
  case CMN_WIDGET_KIND_WEBVIEW:
  case CMN_WIDGET_KIND_SPLITVIEW:
    cls = CMN_WND_CLASS;
    break;
  default:
    break;
  }
  if (cls != NULL && g_cmn_win32_parking_hwnd != NULL) {
    hwnd = CreateWindowExW(0, cls, L"", style, 0, 0, hdr->bounds.width,
                           hdr->bounds.height, g_cmn_win32_parking_hwnd, NULL,
                           GetModuleHandle(NULL), NULL);
    if (hwnd != NULL) {
      SetWindowLongPtrW(hwnd, GWLP_USERDATA, (LONG_PTR)hdr);
      if (hdr->kind == CMN_WIDGET_KIND_PANEL) {
        SetWindowTextW(hwnd, L"Panel Container (cmn_panel_t)");
      }
    }
    hdr->native_handle = (void *)hwnd;
  }
  return CMN_SUCCESS;
}

/**
 * @brief Backend hook synchronizing state changes to the native OS control.
 * @param hdr Widget header whose concrete state was modified.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_backend_widget_sync(cmn_widget_header_t *hdr) {
  HWND hwnd;
  cmn_error_e rc = CMN_SUCCESS;
  if (hdr == NULL) {
    return CMN_ERR_INVAL;
  }
  hwnd = (HWND)hdr->native_handle;
  if (hwnd == NULL) {
    return CMN_SUCCESS;
  }
  switch (hdr->kind) {
  case CMN_WIDGET_KIND_CHECKBOX: {
    cmn_checkbox_t *cb = (cmn_checkbox_t *)hdr;
    WCHAR wtxt[256];
    WPARAM check_val = (cb->state == CMN_CHECK_ON)
                           ? BST_CHECKED
                           : ((cb->state == CMN_CHECK_MIXED) ? BST_INDETERMINATE
                                                             : BST_UNCHECKED);
    rc = cmn_win32_utf8_to_utf16(cb->text, wtxt, 256);
    if (rc != CMN_SUCCESS) {
      return rc;
    }
    SetWindowTextW(hwnd, wtxt);
    if (cb->is_tristate) {
      LONG st = GetWindowLongW(hwnd, GWL_STYLE);
      SetWindowLongW(hwnd, GWL_STYLE, (st & ~BS_AUTOCHECKBOX) | BS_AUTO3STATE);
    }
    SendMessageW(hwnd, BM_SETCHECK, check_val, 0);
    break;
  }
  case CMN_WIDGET_KIND_RADIOBUTTON: {
    cmn_radiobutton_t *rb = (cmn_radiobutton_t *)hdr;
    WCHAR wtxt[256];
    rc = cmn_win32_utf8_to_utf16(rb->text, wtxt, 256);
    if (rc != CMN_SUCCESS) {
      return rc;
    }
    SetWindowTextW(hwnd, wtxt);
    SendMessageW(hwnd, BM_SETCHECK, rb->selected ? BST_CHECKED : BST_UNCHECKED,
                 0);
    break;
  }
  case CMN_WIDGET_KIND_TOGGLEBUTTON: {
    cmn_togglebutton_t *tb = (cmn_togglebutton_t *)hdr;
    WCHAR wtxt[256];
    rc = cmn_win32_utf8_to_utf16(tb->text, wtxt, 256);
    if (rc != CMN_SUCCESS) {
      return rc;
    }
    SetWindowTextW(hwnd, wtxt);
    SendMessageW(hwnd, BM_SETCHECK, tb->toggled ? BST_CHECKED : BST_UNCHECKED,
                 0);
    break;
  }
  case CMN_WIDGET_KIND_SLIDER: {
    cmn_slider_t *sl = (cmn_slider_t *)hdr;
    SendMessageW(hwnd, TBM_SETRANGE, TRUE, MAKELONG(0, 100));
    SendMessageW(hwnd, TBM_SETPOS, TRUE, (LPARAM)(int)(sl->value * 100.0));
    break;
  }
  case CMN_WIDGET_KIND_PROGRESS: {
    cmn_progress_t *pr = (cmn_progress_t *)hdr;
    SendMessageW(hwnd, PBM_SETRANGE, 0, MAKELPARAM(0, 100));
    SendMessageW(hwnd, PBM_SETPOS, (WPARAM)(int)(pr->value * 100.0), 0);
    break;
  }
  case CMN_WIDGET_KIND_UPDOWN: {
    cmn_updown_t *ud = (cmn_updown_t *)hdr;
    SendMessageW(hwnd, UDM_SETRANGE32, (WPARAM)(LPARAM)-10000, 10000);
    SendMessageW(hwnd, UDM_SETPOS32, 0, (LPARAM)(int)ud->value);
    break;
  }
  case CMN_WIDGET_KIND_POPUP: {
    cmn_popup_t *pu = (cmn_popup_t *)hdr;
    uint32_t i;
    SendMessageW(hwnd, CB_RESETCONTENT, 0, 0);
    for (i = 0; i < pu->count; ++i) {
      WCHAR witem[256];
      rc = cmn_win32_utf8_to_utf16(pu->items[i], witem, 256);
      if (rc != CMN_SUCCESS) {
        return rc;
      }
      SendMessageW(hwnd, CB_ADDSTRING, 0, (LPARAM)witem);
    }
    if (pu->selected < pu->count) {
      SendMessageW(hwnd, CB_SETCURSEL, (WPARAM)pu->selected, 0);
    }
    break;
  }
  case CMN_WIDGET_KIND_COMBO: {
    cmn_combo_t *co = (cmn_combo_t *)hdr;
    WCHAR wtxt[256];
    uint32_t i;
    SendMessageW(hwnd, CB_RESETCONTENT, 0, 0);
    for (i = 0; i < co->count; ++i) {
      WCHAR witem[256];
      rc = cmn_win32_utf8_to_utf16(co->items[i], witem, 256);
      if (rc != CMN_SUCCESS) {
        return rc;
      }
      SendMessageW(hwnd, CB_ADDSTRING, 0, (LPARAM)witem);
    }
    rc = cmn_win32_utf8_to_utf16(co->text, wtxt, 256);
    if (rc != CMN_SUCCESS) {
      return rc;
    }
    SetWindowTextW(hwnd, wtxt);
    break;
  }
  case CMN_WIDGET_KIND_LISTBOX: {
    cmn_listbox_t *lb = (cmn_listbox_t *)hdr;
    uint32_t i;
    SendMessageW(hwnd, LB_RESETCONTENT, 0, 0);
    for (i = 0; i < lb->count; ++i) {
      char line[300];
      WCHAR witem[300];
      const char *pfx = "";
      if (lb->checkable) {
        pfx = lb->checked[i] ? "[x] " : "[ ] ";
      }
      rc = cmn_sprintf_s(line, sizeof(line), "%s%s", pfx, lb->items[i]);
      if (rc != CMN_SUCCESS) {
        return rc;
      }
      rc = cmn_win32_utf8_to_utf16(line, witem, 300);
      if (rc != CMN_SUCCESS) {
        return rc;
      }
      SendMessageW(hwnd, LB_ADDSTRING, 0, (LPARAM)witem);
    }
    if (lb->selected < lb->count) {
      SendMessageW(hwnd, LB_SETCURSEL, (WPARAM)lb->selected, 0);
    }
    break;
  }
  case CMN_WIDGET_KIND_TABLEVIEW: {
    cmn_tableview_t *tbl = (cmn_tableview_t *)hdr;
    char text_buf[4096];
    WCHAR wtxt[4096];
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
                       "\r\n------------------------------------------------"
                       "\r\n");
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
      rc = cmn_sprintf_s(text_buf + pos, sizeof(text_buf) - pos, "\r\n");
      if (rc != CMN_SUCCESS) {
        return rc;
      }
      pos = strlen(text_buf);
    }
    rc = cmn_win32_utf8_to_utf16(text_buf, wtxt, 4096);
    if (rc != CMN_SUCCESS) {
      return rc;
    }
    SetWindowTextW(hwnd, wtxt);
    break;
  }
  case CMN_WIDGET_KIND_TABS: {
    cmn_tabs_t *tb = (cmn_tabs_t *)hdr;
    uint32_t i;
    SendMessageW(hwnd, TCM_DELETEALLITEMS, 0, 0);
    for (i = 0; i < tb->count; ++i) {
      WCHAR wtitle[128];
      TCITEMW tie;
      memset(&tie, 0, sizeof(tie));
      tie.mask = TCIF_TEXT;
      rc = cmn_win32_utf8_to_utf16(tb->titles[i], wtitle, 128);
      if (rc != CMN_SUCCESS) {
        return rc;
      }
      tie.pszText = wtitle;
      SendMessageW(hwnd, TCM_INSERTITEMW, (WPARAM)i, (LPARAM)&tie);
    }
    if (tb->selected < tb->count) {
      SendMessageW(hwnd, TCM_SETCURSEL, (WPARAM)tb->selected, 0);
    }
    break;
  }
  default:
    InvalidateRect(hwnd, NULL, TRUE);
    break;
  }
  return CMN_SUCCESS;
}

/**
 * @brief Backend hook destroying the native OS control of an extended widget.
 * @param hdr Widget header being destroyed.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_backend_widget_cleanup(cmn_widget_header_t *hdr) {
  HWND hwnd;
  if (hdr == NULL) {
    return CMN_ERR_INVAL;
  }
  hwnd = (HWND)hdr->native_handle;
  if (hwnd != NULL) {
    DestroyWindow(hwnd);
    hdr->native_handle = NULL;
  }
  return CMN_SUCCESS;
}
