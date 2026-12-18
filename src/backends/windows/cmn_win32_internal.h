#ifndef CMN_WIN32_INTERNAL_H
#define CMN_WIN32_INTERNAL_H

/* clang-format off */
#ifndef _WIN32_WINNT
#if defined(_MSC_VER) && (_MSC_VER < 1500)
/** @brief Minimum Windows NT target version for legacy MSVC 2005 SDK headers. */
#define _WIN32_WINNT 0x0501
#else
/** @brief Minimum Windows NT target version exposing modern Win32 APIs. */
#define _WIN32_WINNT 0x0600
#endif
#endif
#ifndef _WIN32_IE
/** @brief Minimum Common Controls / Shell target version for Win32 headers. */
#define _WIN32_IE 0x0600
#endif
#include "cmn_internal.h"
#include "cmn/app.h"
#include "cmn/widget.h"
#include <winsock2.h>
/* clang-format on */

#ifdef __cplusplus
extern "C" {
#endif /* __cplusplus */

/**
 * @file cmn_win32_internal.h
 * @brief Internal Win32 widget and window structure definitions.
 */

/**
 * @brief Internal representation of a Win32 window.
 */
struct cmn_window_s {
  cmn_widget_header_t base; /**< Tagged polymorphic widget header. */
  HWND hwnd;                /**< Native Win32 window handle. */
  int child_count;          /**< Number of child widgets attached. */
};

/**
 * @brief Internal representation of a Win32 push button widget.
 */
struct cmn_button_s {
  cmn_widget_header_t base;     /**< Tagged polymorphic widget header. */
  HWND hwnd;                    /**< Native Win32 button handle. */
  cmn_button_click_fn on_click; /**< Click callback function. */
  void *userdata;               /**< User data passed to `on_click`. */
  int cmd_id;                   /**< Registered WM_COMMAND identifier. */
};

/**
 * @brief Internal representation of a Win32 static label widget.
 */
struct cmn_label_s {
  cmn_widget_header_t base; /**< Tagged polymorphic widget header. */
  HWND hwnd;                /**< Native Win32 static control handle. */
};

/**
 * @brief Internal representation of a Win32 single-line edit control.
 */
struct cmn_textbox_s {
  cmn_widget_header_t base; /**< Tagged polymorphic widget header. */
  HWND hwnd;                /**< Native Win32 edit control handle. */
  char text_cache[1024];    /**< UTF-8 text cache buffer. */
};

/**
 * @brief Internal representation of a Win32 multi-line edit control.
 */
struct cmn_textview_s {
  cmn_widget_header_t base; /**< Tagged polymorphic widget header. */
  HWND hwnd;                /**< Native Win32 multi-line edit handle. */
  char text_cache[4096];    /**< UTF-8 text cache buffer. */
};

/**
 * @brief Internal representation of a Win32 vertical box layout container.
 */
struct cmn_vbox_s {
  cmn_widget_header_t base; /**< Tagged polymorphic widget header. */
  HWND hwnd;                /**< Native Win32 container window handle. */
  int child_count;          /**< Number of child widgets attached. */
};

/**
 * @brief Internal representation of a Win32 horizontal box layout container.
 */
struct cmn_hbox_s {
  cmn_widget_header_t base; /**< Tagged polymorphic widget header. */
  HWND hwnd;                /**< Native Win32 container window handle. */
  int child_count;          /**< Number of child widgets attached. */
};

/**
 * @brief Callback entry for a Win32 menu item.
 */
struct win32_menu_item_cb {
  cmn_error_e (*on_click)(void *); /**< Menu item click callback. */
  void *userdata;                  /**< User data passed to callback. */
};

/** @brief Maximum number of items per Win32 menu. */
#define CMN_WIN32_MAX_MENU_ITEMS 64

/**
 * @brief Internal representation of a Win32 menu.
 */
struct cmn_menu_s {
  cmn_widget_header_t base; /**< Tagged polymorphic widget header. */
  HMENU hmenu;              /**< Native Win32 HMENU handle. */
  struct win32_menu_item_cb
      items[CMN_WIN32_MAX_MENU_ITEMS]; /**< Registered item callbacks. */
  int item_count;                      /**< Number of items in this menu. */
};

/**
 * @brief Internal representation of a Win32 file picker dialog.
 */
struct cmn_filepicker_s {
  cmn_widget_header_t base; /**< Tagged polymorphic widget header. */
  char path[MAX_PATH];      /**< Selected UTF-8 file path. */
};

/** @brief Win32 window class name. */
#define CMN_WND_CLASS L"CmnWindowClass"

/** @brief Maximum number of global Win32 menu item callbacks. */
#define CMN_WIN32_MAX_GLOBAL_MENU_ITEMS 512

/** @brief Maximum number of concurrent Win32 button command IDs. */
#define CMN_WIN32_MAX_BUTTONS 256

/** @brief Global table of Win32 menu item callbacks. */
extern struct win32_menu_item_cb
    g_cmn_win32_menu_item_map[CMN_WIN32_MAX_GLOBAL_MENU_ITEMS];

/** @brief Global table mapping Win32 command IDs to button handles. */
extern cmn_button_t *g_cmn_win32_button_map[CMN_WIN32_MAX_BUTTONS];

/** @brief Hidden owner window for initially unparented WS_CHILD controls. */
extern HWND g_cmn_win32_parking_hwnd;

/**
 * @brief Normalizes handle map status codes when the global handle map is
 * uninitialized.
 * @param rc Status code returned by handle map helper.
 * @return CMN_SUCCESS unless an unexpected internal failure occurred.
 */
CMN_NO_DISCARD cmn_error_e cmn_win32_check_map_rc(cmn_error_e rc);

/**
 * @brief Converts a UTF-8 C string to a UTF-16 wide character buffer.
 * @param utf8 Input UTF-8 string.
 * @param utf16 Output UTF-16 buffer.
 * @param utf16_size Capacity of `utf16` in `WCHAR` elements.
 * @return CMN_SUCCESS on success.
 */
CMN_NO_DISCARD cmn_error_e cmn_win32_utf8_to_utf16(const char *utf8,
                                                   WCHAR *utf16,
                                                   int utf16_size);

/**
 * @brief Registers the custom Win32 window class once per process.
 * @return CMN_SUCCESS on success.
 */
CMN_NO_DISCARD cmn_error_e cmn_win32_register_window_class(void);

#ifdef __cplusplus
}
#endif /* __cplusplus */

#endif /* CMN_WIN32_INTERNAL_H */
