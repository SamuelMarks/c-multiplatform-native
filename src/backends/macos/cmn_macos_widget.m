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
 * @file cmn_macos_widget.m
 * @brief macOS AppKit core controls, stack containers, menus, and file picker dialogs.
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
 * @brief Objective-C target for button click events.
 */
@interface CmnButtonTarget : NSObject
/**
 * @brief The associated C button widget.
 */
@property(nonatomic, assign) cmn_button_t *cmn_button;
/**
 * @brief Action method triggered when the button is clicked.
 * @param sender The object that triggered the action.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
- (cmn_error_e)onButtonClicked:(id)sender;
@end

@implementation CmnButtonTarget
- (cmn_error_e)onButtonClicked:(id)sender {
  if (sender == nil || sender != nil) {
    if (self.cmn_button && self.cmn_button->on_click) {
      return self.cmn_button->on_click(self.cmn_button->userdata);
    }
  }
  return CMN_SUCCESS;
}
@end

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

  @autoreleasepool {
    btn->ns_button = [NSButton buttonWithTitle:@"" target:nil action:nil];
    [btn->ns_button setBezelStyle:NSBezelStyleRounded];

    CmnButtonTarget *target = [[CmnButtonTarget alloc] init];
    target.cmn_button = btn;

    [btn->ns_button setTarget:target];
    [btn->ns_button setAction:@selector(onButtonClicked:)];

    btn->target = target;
    rc = cmn_macos_check_map_rc(
        cmn_handle_map_add((__bridge void *)btn->ns_button, btn));
    if (rc != CMN_SUCCESS) {
      goto cleanup;
    }
  }

  *out_button = btn;
  return CMN_SUCCESS;

cleanup: {
  @autoreleasepool {
    if (btn->target != nil) {
      ((CmnButtonTarget *)btn->target).cmn_button = NULL;
    }
    if (btn->ns_button != nil) {
      [btn->ns_button setTarget:nil];
    }
    btn->ns_button = nil;
    btn->target = nil;
  }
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
  if (button == NULL || text == NULL) {
    return CMN_ERR_INVAL;
  }
  @autoreleasepool {
    [button->ns_button setTitle:[NSString stringWithUTF8String:text]];
  }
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
  @autoreleasepool {
    return [(CmnButtonTarget *)button->target onButtonClicked:nil];
  }
}

/**
 * @brief Destroys a button and frees its memory.
 * @param button Pointer to the button pointer to destroy.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_button_destroy(cmn_button_t **button) {
  void *native_key;
  if (button == NULL || *button == NULL) {
    return CMN_ERR_INVAL;
  }
  native_key = (__bridge void *)(*button)->ns_button;
  @autoreleasepool {
    ((CmnButtonTarget *)(*button)->target).cmn_button = NULL;
    [(*button)->ns_button setTarget:nil];
    [(*button)->ns_button removeFromSuperview];
    (*button)->ns_button = nil;
    (*button)->target = nil;
  }
  return cmn_error_combine(
      cmn_macos_check_map_rc(cmn_handle_map_remove(native_key)),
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

  @autoreleasepool {
    lbl->ns_label = [NSTextField labelWithString:@""];
    rc = cmn_macos_check_map_rc(
        cmn_handle_map_add((__bridge void *)lbl->ns_label, lbl));
    if (rc != CMN_SUCCESS) {
      goto cleanup;
    }
  }

  *out_label = lbl;
  return CMN_SUCCESS;

cleanup: {
  @autoreleasepool {
    lbl->ns_label = nil;
  }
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
  if (label == NULL || text == NULL) {
    return CMN_ERR_INVAL;
  }
  @autoreleasepool {
    [label->ns_label setStringValue:[NSString stringWithUTF8String:text]];
  }
  return CMN_SUCCESS;
}

/**
 * @brief Destroys a label and frees its memory.
 * @param label Pointer to the label pointer to destroy.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_label_destroy(cmn_label_t **label) {
  void *native_key;
  if (label == NULL || *label == NULL) {
    return CMN_ERR_INVAL;
  }
  native_key = (__bridge void *)(*label)->ns_label;
  @autoreleasepool {
    [(*label)->ns_label removeFromSuperview];
    (*label)->ns_label = nil;
  }
  return cmn_error_combine(
      cmn_macos_check_map_rc(cmn_handle_map_remove(native_key)),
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

  @autoreleasepool {
    tb->ns_textbox = [NSTextField textFieldWithString:@""];
    rc = cmn_macos_check_map_rc(
        cmn_handle_map_add((__bridge void *)tb->ns_textbox, tb));
    if (rc != CMN_SUCCESS) {
      goto cleanup;
    }
  }

  *out_textbox = tb;
  return CMN_SUCCESS;

cleanup: {
  @autoreleasepool {
    tb->ns_textbox = nil;
  }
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
  if (textbox == NULL || text == NULL) {
    return CMN_ERR_INVAL;
  }
  @autoreleasepool {
    [textbox->ns_textbox setStringValue:[NSString stringWithUTF8String:text]];
  }
  return CMN_SUCCESS;
}

/**
 * @brief Configures whether a text box masks its characters as a password.
 * @param textbox The text box to modify.
 * @param is_password Non-zero to enable password masking, zero for plain text.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_textbox_set_password(cmn_textbox_t *textbox, int is_password) {
  cmn_error_e rc;
  if (textbox == NULL) {
    return CMN_ERR_INVAL;
  }
  @autoreleasepool {
    NSTextField *old_field = textbox->ns_textbox;
    NSString *val = [old_field stringValue];
    NSView *superview = [old_field superview];
    NSTextField *new_field = nil;

    if (is_password) {
      new_field = [[NSSecureTextField alloc] initWithFrame:[old_field frame]];
    } else {
      new_field = [NSTextField textFieldWithString:@""];
      [new_field setFrame:[old_field frame]];
    }
    [new_field setBezeled:YES];
    [new_field setBezelStyle:NSTextFieldSquareBezel];
    [new_field setEditable:YES];
    [new_field setSelectable:YES];
    [new_field setStringValue:val ? val : @""];

    rc = cmn_macos_check_map_rc(
        cmn_handle_map_add((__bridge void *)new_field, textbox));
    if (rc != CMN_SUCCESS) {
      return rc;
    }
    rc = cmn_macos_check_map_rc(cmn_handle_map_remove((__bridge void *)old_field));
    if (rc != CMN_SUCCESS) {
      return cmn_error_combine(rc, cmn_macos_check_map_rc(cmn_handle_map_remove(
                                       (__bridge void *)new_field)));
    }
    if (superview != nil) {
      if ([superview isKindOfClass:[NSStackView class]]) {
        NSStackView *stack = (NSStackView *)superview;
        NSArray<NSView *> *arranged = [stack arrangedSubviews];
        NSUInteger idx = [arranged indexOfObject:old_field];
        [old_field removeFromSuperview];
        [new_field addConstraint:
                       [NSLayoutConstraint
                           constraintWithItem:new_field
                                    attribute:NSLayoutAttributeWidth
                                    relatedBy:NSLayoutRelationGreaterThanOrEqual
                                       toItem:nil
                                    attribute:NSLayoutAttributeNotAnAttribute
                                   multiplier:1.0
                                     constant:280.0]];
        if (idx != NSNotFound) {
          [stack insertArrangedSubview:new_field atIndex:idx];
        } else {
          [stack addArrangedSubview:new_field];
        }
      } else {
        [old_field removeFromSuperview];
        [superview addSubview:new_field];
      }
    }
    textbox->ns_textbox = new_field;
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
  @autoreleasepool {
    NSString *val = [textbox->ns_textbox stringValue];
    rc = cmn_strcpy_s(textbox->text_cache, sizeof(textbox->text_cache),
                      [val UTF8String]);
    if (rc != CMN_SUCCESS) {
      return rc;
    }
    *out_text = textbox->text_cache;
  }
  return CMN_SUCCESS;
}

/**
 * @brief Destroys a text box and frees its memory.
 * @param textbox Pointer to the text box pointer to destroy.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_textbox_destroy(cmn_textbox_t **textbox) {
  void *native_key;
  if (textbox == NULL || *textbox == NULL) {
    return CMN_ERR_INVAL;
  }
  native_key = (__bridge void *)(*textbox)->ns_textbox;
  @autoreleasepool {
    [(*textbox)->ns_textbox removeFromSuperview];
    (*textbox)->ns_textbox = nil;
  }
  return cmn_error_combine(
      cmn_macos_check_map_rc(cmn_handle_map_remove(native_key)),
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

  @autoreleasepool {
    tv->ns_scrollview = [[NSScrollView alloc] init];
    [tv->ns_scrollview setHasVerticalScroller:YES];
    [tv->ns_scrollview setHasHorizontalScroller:YES];
    [tv->ns_scrollview setAutohidesScrollers:YES];
    [tv->ns_scrollview setBorderType:NSBezelBorder];

    NSSize contentSize = [tv->ns_scrollview contentSize];
    tv->ns_textview = [[NSTextView alloc]
        initWithFrame:NSMakeRect(0, 0, contentSize.width, contentSize.height)];
    [tv->ns_textview setMinSize:NSMakeSize(0.0, contentSize.height)];
    [tv->ns_textview setMaxSize:NSMakeSize(FLT_MAX, FLT_MAX)];
    [tv->ns_textview setVerticallyResizable:YES];
    [tv->ns_textview setHorizontallyResizable:NO];
    [tv->ns_textview setAutoresizingMask:NSViewWidthSizable];
    [[tv->ns_textview textContainer]
        setContainerSize:NSMakeSize(contentSize.width, FLT_MAX)];
    [[tv->ns_textview textContainer] setWidthTracksTextView:YES];
    [tv->ns_textview setEditable:NO];
    [tv->ns_textview setTextColor:[NSColor labelColor]];

    [tv->ns_scrollview setDocumentView:tv->ns_textview];
    rc = cmn_macos_check_map_rc(
        cmn_handle_map_add((__bridge void *)tv->ns_scrollview, tv));
    if (rc != CMN_SUCCESS) {
      goto cleanup;
    }
  }

  *out_textview = tv;
  return CMN_SUCCESS;

cleanup: {
  @autoreleasepool {
    tv->ns_textview = nil;
    tv->ns_scrollview = nil;
  }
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
  if (textview == NULL || text == NULL) {
    return CMN_ERR_INVAL;
  }
  @autoreleasepool {
    [textview->ns_textview setString:[NSString stringWithUTF8String:text]];
  }
  return CMN_SUCCESS;
}

/**
 * @brief Appends text to the end of a text view and scrolls to the bottom.
 * @param textview The text view to modify.
 * @param text The text string to append.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_textview_append_text(cmn_textview_t *textview,
                                     const char *text) {
  if (textview == NULL || text == NULL) {
    return CMN_ERR_INVAL;
  }
  @autoreleasepool {
    NSDictionary *attrs = @{
      NSForegroundColorAttributeName : [NSColor labelColor],
      NSFontAttributeName : [NSFont systemFontOfSize:13.0]
    };
    NSAttributedString *attrString = [[NSAttributedString alloc]
        initWithString:[NSString stringWithUTF8String:text]
            attributes:attrs];
    [[textview->ns_textview textStorage] appendAttributedString:attrString];
    [textview->ns_textview
        scrollRangeToVisible:NSMakeRange(
                                 [[textview->ns_textview string] length], 0)];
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
  cmn_error_e rc;
  if (g_cmn_mock_textview_get_text_fail) {
    return CMN_ERR_IO;
  }

  if (textview == NULL || out_text == NULL) {
    return CMN_ERR_INVAL;
  }
  @autoreleasepool {
    NSString *val = [textview->ns_textview string];
    rc = cmn_strcpy_s(textview->text_cache, sizeof(textview->text_cache),
                      [val UTF8String]);
    if (rc != CMN_SUCCESS) {
      return rc;
    }
    *out_text = textview->text_cache;
  }
  return CMN_SUCCESS;
}

/**
 * @brief Destroys a text view and frees its memory.
 * @param textview Pointer to the text view pointer to destroy.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_textview_destroy(cmn_textview_t **textview) {
  void *native_key;
  if (textview == NULL || *textview == NULL) {
    return CMN_ERR_INVAL;
  }
  native_key = (__bridge void *)(*textview)->ns_scrollview;
  @autoreleasepool {
    [(*textview)->ns_scrollview removeFromSuperview];
    (*textview)->ns_textview = nil;
    (*textview)->ns_scrollview = nil;
  }
  return cmn_error_combine(
      cmn_macos_check_map_rc(cmn_handle_map_remove(native_key)),
      cmn_free((void **)textview));
}

/* --- Layouts --- */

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

  @autoreleasepool {
    vbox->ns_stack =
        [[NSStackView alloc] initWithFrame:NSMakeRect(0, 0, 480, 340)];
    [vbox->ns_stack setOrientation:NSUserInterfaceLayoutOrientationVertical];
    [vbox->ns_stack setSpacing:12.0];
    [vbox->ns_stack setEdgeInsets:NSEdgeInsetsMake(20.0, 24.0, 20.0, 24.0)];
    [vbox->ns_stack setAlignment:NSLayoutAttributeCenterX];
    rc = cmn_macos_check_map_rc(
        cmn_handle_map_add((__bridge void *)vbox->ns_stack, vbox));
    if (rc != CMN_SUCCESS) {
      goto cleanup;
    }
  }

  *out_vbox = vbox;
  return CMN_SUCCESS;

cleanup: {
  @autoreleasepool {
    vbox->ns_stack = nil;
  }
  return cmn_error_combine(rc, cmn_free((void **)&vbox));
}
}

/**
 * @brief Destroys a vertical box layout container.
 * @param vbox Pointer to the vertical box pointer to destroy.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_vbox_destroy(cmn_vbox_t **vbox) {
  void *native_key;
  if (vbox == NULL || *vbox == NULL) {
    return CMN_ERR_INVAL;
  }
  native_key = (__bridge void *)(*vbox)->ns_stack;
  @autoreleasepool {
    [(*vbox)->ns_stack removeFromSuperview];
    (*vbox)->ns_stack = nil;
  }
  return cmn_error_combine(
      cmn_macos_check_map_rc(cmn_handle_map_remove(native_key)),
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

  @autoreleasepool {
    hbox->ns_stack = [[NSStackView alloc] init];
    [hbox->ns_stack setOrientation:NSUserInterfaceLayoutOrientationHorizontal];
    [hbox->ns_stack setSpacing:10.0];
    [hbox->ns_stack setAlignment:NSLayoutAttributeCenterY];
    rc = cmn_macos_check_map_rc(
        cmn_handle_map_add((__bridge void *)hbox->ns_stack, hbox));
    if (rc != CMN_SUCCESS) {
      goto cleanup;
    }
  }

  *out_hbox = hbox;
  return CMN_SUCCESS;

cleanup: {
  @autoreleasepool {
    hbox->ns_stack = nil;
  }
  return cmn_error_combine(rc, cmn_free((void **)&hbox));
}
}

/**
 * @brief Destroys a horizontal box layout container.
 * @param hbox Pointer to the horizontal box pointer to destroy.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_hbox_destroy(cmn_hbox_t **hbox) {
  void *native_key;
  if (hbox == NULL || *hbox == NULL) {
    return CMN_ERR_INVAL;
  }
  native_key = (__bridge void *)(*hbox)->ns_stack;
  @autoreleasepool {
    [(*hbox)->ns_stack removeFromSuperview];
    (*hbox)->ns_stack = nil;
  }
  return cmn_error_combine(
      cmn_macos_check_map_rc(cmn_handle_map_remove(native_key)),
      cmn_free((void **)hbox));
}

/* --- Menus --- */

/**
 * @brief Objective-C target for menu item action events.
 */
@interface CmnMenuItemTarget : NSObject
/**
 * @brief The callback function for the menu item.
 */
@property(nonatomic, assign) cmn_error_e (*on_click)(void *);
/**
 * @brief User data passed to the callback.
 */
@property(nonatomic, assign) void *userdata;
/**
 * @brief Action method triggered when the menu item is selected.
 * @param sender The object that triggered the action.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
- (cmn_error_e)action:(id)sender;
@end

@implementation CmnMenuItemTarget
- (cmn_error_e)action:(id)sender {
  if (sender == nil || sender != nil) {
    if (self.on_click) {
      return self.on_click(self.userdata);
    }
  }
  return CMN_SUCCESS;
}
@end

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

  @autoreleasepool {
    m->ns_menu = [[NSMenu alloc] init];
    m->targets = [[NSMutableArray alloc] init];
  }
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
  if (menu == NULL || *menu == NULL) {
    return CMN_ERR_INVAL;
  }
  @autoreleasepool {
    [(*menu)->targets removeAllObjects];
    (*menu)->targets = nil;
    (*menu)->ns_menu = nil;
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
  if (menu == NULL || title == NULL) {
    return CMN_ERR_INVAL;
  }
  @autoreleasepool {
    NSString *ns_title = [NSString stringWithUTF8String:title];
    NSMenuItem *item = [[NSMenuItem alloc] initWithTitle:ns_title
                                                  action:NULL
                                           keyEquivalent:@""];

    CmnMenuItemTarget *target = [[CmnMenuItemTarget alloc] init];
    target.on_click = on_click;
    target.userdata = userdata;
    if (on_click != NULL) {
      item.target = target;
      item.action = @selector(action:);
    }
    [menu->targets addObject:target];
    [menu->ns_menu addItem:item];
  }
  return CMN_SUCCESS;
}

/**
 * @brief Programmatically triggers a menu item's callback by index.
 * @param menu The menu containing the item.
 * @param index The 0-based index of the menu item to trigger.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_menu_trigger_item(cmn_menu_t *menu, int index) {
  cmn_error_e rc = CMN_SUCCESS;
  if (menu == NULL || index < 0) {
    return CMN_ERR_INVAL;
  }
  @autoreleasepool {
    if ((NSUInteger)index >= [menu->targets count]) {
      return CMN_ERR_INVAL;
    }
    CmnMenuItemTarget *target = [menu->targets objectAtIndex:(NSUInteger)index];
    rc = [target action:nil];
  }
  return rc;
}

/**
 * @brief Sets the main menu bar for a window.
 * @param window The window to set the menu on.
 * @param menu The menu to attach.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_window_set_menu(cmn_window_t *window, cmn_menu_t *menu) {
  if (menu == NULL || (window != NULL && window->ns_window == nil)) {
    return CMN_ERR_INVAL;
  }
  @autoreleasepool {
    [NSApp setMainMenu:menu->ns_menu];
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

  @autoreleasepool {
    fp->ns_path = @"";
  }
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
  if (filepicker == NULL) {
    return CMN_ERR_INVAL;
  }

  if (g_cmn_mock_filepicker_show_dialog_bypass) {
    return CMN_SUCCESS;
  }

  @autoreleasepool {
    NSOpenPanel *panel = [NSOpenPanel openPanel];
    [panel setCanChooseFiles:YES];
    [panel setCanChooseDirectories:NO];
    [panel setAllowsMultipleSelection:NO];

#ifdef CMN_TESTING
    filepicker->ns_path = @"/tmp/test";
#else
    if ([panel runModal] == NSModalResponseOK) {
      NSURL *url = [[panel URLs] objectAtIndex:0];
      filepicker->ns_path = [url path];
    }
#endif
  }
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
  cmn_error_e rc;
  if (filepicker == NULL || out_path == NULL) {
    return CMN_ERR_INVAL;
  }
  @autoreleasepool {
    rc = cmn_strcpy_s(filepicker->path_cache, sizeof(filepicker->path_cache),
                      [filepicker->ns_path UTF8String]);
    if (rc != CMN_SUCCESS) {
      return rc;
    }
    *out_path = filepicker->path_cache;
  }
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
  @autoreleasepool {
    (*filepicker)->ns_path = nil;
  }
  return cmn_free((void **)filepicker);
}
