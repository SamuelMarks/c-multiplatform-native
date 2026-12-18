/* clang-format off */
#include "cmn_macos_internal.h"
#include "handle_map.h"
#include "cmn/automation.h"
#include "cmn/memory.h"
#include "cmn/string_safe.h"
#include <ApplicationServices/ApplicationServices.h>
#include <objc/runtime.h>
/* clang-format on */

/**
 * @file cmn_macos_window.m
 * @brief macOS AppKit windowing, flipped layout positioning, dialogs, and screenshot capture.
 */

/**
 * @brief Normalizes handle map status codes when the global handle map is
 * uninitialized.
 * @param rc Status code returned by handle map helper.
 * @return CMN_SUCCESS unless an unexpected internal failure occurred.
 */
cmn_error_e cmn_macos_check_map_rc(cmn_error_e rc) {
  return (rc == CMN_ERR_NOMEM || rc == CMN_ERR_IO) ? rc : CMN_SUCCESS;
}

/**
 * @brief Polymorphic destructor adapter for `cmn_window_t`.
 * @param ptr Address of the window pointer.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
static cmn_error_e destroy_window_adapter(void **ptr) {
  return cmn_window_destroy((cmn_window_t **)ptr);
}

/* --- Window --- */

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

  @autoreleasepool {
    NSRect frame = NSMakeRect(0, 0, 480, 340);
    NSUInteger styleMask = NSWindowStyleMaskTitled | NSWindowStyleMaskClosable |
                           NSWindowStyleMaskResizable |
                           NSWindowStyleMaskMiniaturizable;

    win->ns_window =
        [[NSWindow alloc] initWithContentRect:frame
                                    styleMask:styleMask
                                      backing:NSBackingStoreBuffered
                                        defer:NO];
    [win->ns_window setReleasedWhenClosed:NO];
    [win->ns_window center];
    win->app = app;
    rc = cmn_macos_check_map_rc(
        cmn_handle_map_add((__bridge void *)win->ns_window, win));
    if (rc != CMN_SUCCESS) {
      goto cleanup;
    }
  }

  *out_window = win;
  return CMN_SUCCESS;

cleanup: {
  @autoreleasepool {
    if (win->ns_window != nil) {
      [win->ns_window close];
      win->ns_window = nil;
    }
  }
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
  if (window == NULL || title == NULL) {
    return CMN_ERR_INVAL;
  }
  @autoreleasepool {
    [window->ns_window setTitle:[NSString stringWithUTF8String:title]];
  }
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
  @autoreleasepool {
    NSUInteger mask = NSWindowStyleMaskTitled | NSWindowStyleMaskClosable |
                      NSWindowStyleMaskResizable |
                      NSWindowStyleMaskMiniaturizable;

    if (style & CMN_WINDOW_STYLE_FRAMELESS) {
      mask = NSWindowStyleMaskBorderless | NSWindowStyleMaskResizable;
      [window->ns_window setMovableByWindowBackground:YES];
    }

    [window->ns_window setStyleMask:mask];

    if (style & CMN_WINDOW_STYLE_TRANSPARENT) {
      [window->ns_window setOpaque:NO];
      [window->ns_window setBackgroundColor:[NSColor clearColor]];
    } else {
      [window->ns_window setOpaque:YES];
      [window->ns_window setBackgroundColor:[NSColor windowBackgroundColor]];
    }
  }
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
  @autoreleasepool {
    BOOL is_currently_fs =
        ([window->ns_window styleMask] & NSWindowStyleMaskFullScreen) != 0;
    if ((is_fullscreen && !is_currently_fs) ||
        (!is_fullscreen && is_currently_fs)) {
      [window->ns_window toggleFullScreen:nil];
    }
  }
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
  @autoreleasepool {
    [window->ns_window zoom:nil];
  }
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
  @autoreleasepool {
    [window->ns_window miniaturize:nil];
  }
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
  @autoreleasepool {
    *out_count = (int)[[NSScreen screens] count];
  }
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
  if (window == NULL) {
    return CMN_ERR_INVAL;
  }
  @autoreleasepool {
    NSArray<NSScreen *> *screens = [NSScreen screens];
    if (display_index < 0 || display_index >= (int)[screens count]) {
      return CMN_ERR_INVAL;
    }
    [window->ns_window center];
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
  @autoreleasepool {
    *out_scale = (float)[window->ns_window backingScaleFactor];
  }
  return CMN_SUCCESS;
}

/**
 * @brief Resolves a widget handle to its underlying `NSView`.
 * @param node Widget pointer.
 * @param kind Widget kind discriminant.
 * @param out_view Output pointer receiving the resolved `NSView *` or `nil`.
 * @return CMN_SUCCESS on success.
 */
static cmn_error_e macos_resolve_widget_view(void *node, cmn_widget_kind_e kind,
                                             NSView **out_view) {
  switch (kind) {
  case CMN_WIDGET_KIND_BUTTON:
    *out_view = ((cmn_button_t *)node)->ns_button;
    return CMN_SUCCESS;
  case CMN_WIDGET_KIND_LABEL:
    *out_view = ((cmn_label_t *)node)->ns_label;
    return CMN_SUCCESS;
  case CMN_WIDGET_KIND_TEXTBOX:
    *out_view = ((cmn_textbox_t *)node)->ns_textbox;
    return CMN_SUCCESS;
  case CMN_WIDGET_KIND_TEXTVIEW:
    *out_view = ((cmn_textview_t *)node)->ns_scrollview;
    return CMN_SUCCESS;
  case CMN_WIDGET_KIND_VBOX:
    *out_view = ((cmn_vbox_t *)node)->ns_stack;
    return CMN_SUCCESS;
  case CMN_WIDGET_KIND_HBOX:
    *out_view = ((cmn_hbox_t *)node)->ns_stack;
    return CMN_SUCCESS;
  default:
    if (kind == CMN_WIDGET_KIND_WINDOW || kind == CMN_WIDGET_KIND_MENU ||
        kind == CMN_WIDGET_KIND_FILEPICKER ||
        kind == CMN_WIDGET_KIND_COLORPICKER || kind == CMN_WIDGET_KIND_FLEX ||
        kind == CMN_WIDGET_KIND_GRID) {
      *out_view = nil;
      return CMN_SUCCESS;
    }
    *out_view = (__bridge NSView *)((cmn_widget_header_t *)node)->native_handle;
    return CMN_SUCCESS;
  }
}

/**
 * @brief Recursively attaches and positions child `NSView` controls inside
 * `content_view` according to the computed Flexbox (`cmn_flex_t`) or Grid
 * (`cmn_grid_t`) layout hierarchy.
 * @param content_view The target parent `NSView`.
 * @param win_height Total content height used to flip top-left Y to AppKit Y.
 * @param node Current layout container or leaf widget pointer.
 * @param offset_x Cumulative horizontal offset from window origin.
 * @param offset_y Cumulative vertical offset from window top-left origin.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
static cmn_error_e macos_apply_layout_tree(NSView *content_view, int win_height,
                                           void *node, int offset_x,
                                           int offset_y) {
  cmn_widget_kind_e kind = CMN_WIDGET_KIND_NONE;
  size_t i;
  cmn_error_e rc;

  if (content_view == nil || node == NULL) {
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
      rc = macos_apply_layout_tree(content_view, win_height,
                                   flex->children[i].widget, offset_x + r.x,
                                   offset_y + r.y);
      if (rc != CMN_SUCCESS) {
        return rc;
      }
    }
    return CMN_SUCCESS;
  } else if (kind == CMN_WIDGET_KIND_GRID) {
    cmn_grid_t *grid = (cmn_grid_t *)node;
    for (i = 0; i < grid->child_count; ++i) {
      cmn_rect_t r = grid->children[i].computed_rect;
      rc = macos_apply_layout_tree(content_view, win_height,
                                   grid->children[i].widget, offset_x + r.x,
                                   offset_y + r.y);
      if (rc != CMN_SUCCESS) {
        return rc;
      }
    }
    return CMN_SUCCESS;
  } else {
    NSView *child_view = nil;
    cmn_rect_t r = ((cmn_widget_header_t *)node)->bounds;
    int w = (r.width > 0) ? r.width : 200;
    int h = (r.height > 0) ? r.height
                           : (kind == CMN_WIDGET_KIND_TEXTVIEW ? 140 : 28);
    int flipped_y = win_height - offset_y - h;

    rc = macos_resolve_widget_view(node, kind, &child_view);
    if (rc != CMN_SUCCESS) {
      return rc;
    }

    if (child_view != nil) {
      [child_view removeFromSuperview];
      [child_view setTranslatesAutoresizingMaskIntoConstraints:YES];
      [child_view setFrame:NSMakeRect((CGFloat)offset_x, (CGFloat)flipped_y,
                                      (CGFloat)w, (CGFloat)h)];
      [content_view addSubview:child_view];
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
  @autoreleasepool {
    if (window->base.layout_root != NULL) {
      NSView *cv;
      int win_w =
          (window->base.bounds.width > 0) ? window->base.bounds.width : 480;
      int win_h =
          (window->base.bounds.height > 0) ? window->base.bounds.height : 360;
      [window->ns_window
          setContentSize:NSMakeSize((CGFloat)win_w, (CGFloat)win_h)];
      cv = [window->ns_window contentView];
      rc = macos_apply_layout_tree(cv, win_h, window->base.layout_root, 0, 0);
      if (rc != CMN_SUCCESS) {
        return rc;
      }
    }
    [NSApp activateIgnoringOtherApps:YES];
    [window->ns_window makeKeyAndOrderFront:nil];
  }
  return CMN_SUCCESS;
}

/**
 * @brief Destroys a window and frees its memory.
 * @param window Pointer to the window pointer to destroy.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_window_destroy(cmn_window_t **window) {
  void *native_key;
  if (window == NULL || *window == NULL) {
    return CMN_ERR_INVAL;
  }
  native_key = (__bridge void *)(*window)->ns_window;
  @autoreleasepool {
    [(*window)->ns_window close];
    (*window)->ns_window = nil;
  }
  return cmn_error_combine(
      cmn_macos_check_map_rc(cmn_handle_map_remove(native_key)),
      cmn_free((void **)window));
}

/* --- Multiwindow & Dialogs --- */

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
  @autoreleasepool {
    [parent->ns_window beginSheet:modal->ns_window completionHandler:nil];
  }
  return CMN_SUCCESS;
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
  @autoreleasepool {
    NSAlert *alert = [[NSAlert alloc] init];
    [alert setMessageText:[NSString stringWithUTF8String:title]];
    [alert setInformativeText:[NSString stringWithUTF8String:msg]];
    [alert addButtonWithTitle:@"OK"];
#ifndef CMN_TESTING
    [alert runModal];
#endif
  }
  return CMN_SUCCESS;
}

/* --- Base Widget API --- */

/**
 * @brief Sets the parent container of a child widget using validated handles.
 * @param parent The parent container or window (`cmn_container_t *`,
 * `cmn_window_t *`, `cmn_vbox_t *`, or `cmn_hbox_t *`).
 * @param child The child widget (`cmn_widget_t *` or any concrete widget).
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_widget_set_parent(void *parent, void *child) {
  cmn_widget_kind_e parent_kind;
  cmn_widget_kind_e child_kind;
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

  @autoreleasepool {
    NSView *parent_view = nil;
    NSView *child_view = nil;
    BOOL is_stack_parent = NO;

    switch (parent_kind) {
    case CMN_WIDGET_KIND_WINDOW:
      parent_view = [((cmn_window_t *)parent)->ns_window contentView];
      break;
    case CMN_WIDGET_KIND_VBOX:
      parent_view = ((cmn_vbox_t *)parent)->ns_stack;
      is_stack_parent = YES;
      break;
    case CMN_WIDGET_KIND_HBOX:
      parent_view = ((cmn_hbox_t *)parent)->ns_stack;
      is_stack_parent = YES;
      break;
    case CMN_WIDGET_KIND_FLEX:
    case CMN_WIDGET_KIND_GRID:
      break;
    case CMN_WIDGET_KIND_PANEL:
      parent_view =
          (__bridge NSView *)((cmn_widget_header_t *)parent)->native_handle;
      break;
    default:
      return CMN_ERR_INVAL;
    }

    switch (child_kind) {
    case CMN_WIDGET_KIND_BUTTON:
      child_view = ((cmn_button_t *)child)->ns_button;
      break;
    case CMN_WIDGET_KIND_LABEL:
      child_view = ((cmn_label_t *)child)->ns_label;
      break;
    case CMN_WIDGET_KIND_TEXTBOX:
      child_view = ((cmn_textbox_t *)child)->ns_textbox;
      break;
    case CMN_WIDGET_KIND_TEXTVIEW:
      child_view = ((cmn_textview_t *)child)->ns_scrollview;
      break;
    case CMN_WIDGET_KIND_VBOX:
      child_view = ((cmn_vbox_t *)child)->ns_stack;
      break;
    case CMN_WIDGET_KIND_HBOX:
      child_view = ((cmn_hbox_t *)child)->ns_stack;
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
      child_view =
          (__bridge NSView *)((cmn_widget_header_t *)child)->native_handle;
      break;
    }

    if (parent_view == nil || child_view == nil) {
      return CMN_SUCCESS;
    }
    [child_view removeFromSuperview];
    if (is_stack_parent) {
      if (child_kind == CMN_WIDGET_KIND_TEXTBOX) {
        [child_view
            addConstraint:
                [NSLayoutConstraint
                    constraintWithItem:child_view
                             attribute:NSLayoutAttributeWidth
                             relatedBy:NSLayoutRelationGreaterThanOrEqual
                                toItem:nil
                             attribute:NSLayoutAttributeNotAnAttribute
                            multiplier:1.0
                              constant:280.0]];
      } else if (child_kind == CMN_WIDGET_KIND_TEXTVIEW) {
        [child_view
            addConstraint:
                [NSLayoutConstraint
                    constraintWithItem:child_view
                             attribute:NSLayoutAttributeWidth
                             relatedBy:NSLayoutRelationGreaterThanOrEqual
                                toItem:nil
                             attribute:NSLayoutAttributeNotAnAttribute
                            multiplier:1.0
                              constant:360.0]];
        [child_view
            addConstraint:
                [NSLayoutConstraint
                    constraintWithItem:child_view
                             attribute:NSLayoutAttributeHeight
                             relatedBy:NSLayoutRelationGreaterThanOrEqual
                                toItem:nil
                             attribute:NSLayoutAttributeNotAnAttribute
                            multiplier:1.0
                              constant:140.0]];
      }
      [(NSStackView *)parent_view addArrangedSubview:child_view];
    } else {
      [child_view setFrame:[parent_view bounds]];
      [child_view setAutoresizingMask:NSViewWidthSizable | NSViewHeightSizable];
      [parent_view addSubview:child_view];
    }
  }
  return CMN_SUCCESS;
}

/* --- Automation --- */

/**
 * @brief Captures a screenshot of a window and saves it to a file.
 * @param win The window to capture.
 * @param out_filepath The destination file path for the screenshot.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_automation_capture_screenshot(cmn_window_t *win,
                                              const char *out_filepath) {
  if (win == NULL || out_filepath == NULL || out_filepath[0] == '\0') {
    return CMN_ERR_INVAL;
  }

  @autoreleasepool {
    NSView *content_view = [win->ns_window contentView];
    NSView *capture_view = [content_view superview];
    NSRect bounds;
    NSBitmapImageRep *rep;
    NSData *pngData;
    NSString *path;
    BOOL written;

    if (capture_view == nil) {
      capture_view = content_view;
    }
    [win->ns_window makeFirstResponder:nil];
    [win->ns_window displayIfNeeded];
    [capture_view layoutSubtreeIfNeeded];
    [capture_view displayIfNeeded];

    bounds = [capture_view bounds];
    rep = [capture_view bitmapImageRepForCachingDisplayInRect:bounds];
    [capture_view cacheDisplayInRect:bounds toBitmapImageRep:rep];
    pngData = [rep representationUsingType:NSBitmapImageFileTypePNG
                                properties:@{}];
    path = [NSString stringWithUTF8String:out_filepath];
    written = [pngData writeToFile:path atomically:YES];
    if (!written) {
      return CMN_ERR_IO;
    }
  }
  return CMN_SUCCESS;
}
