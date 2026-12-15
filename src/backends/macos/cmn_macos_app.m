/* clang-format off */
#include "cmn/app.h"
#include "cmn/memory.h"
#include "cmn_internal.h"
#include <Cocoa/Cocoa.h>
/* clang-format on */

/**
 * @file cmn_macos_app.m
 * @brief macOS AppKit implementation of the application lifecycle.
 */

/**
 * @brief Internal representation of the macOS application.
 */
struct cmn_app_s {
  NSApplication *ns_app; /**< Shared NSApplication instance. */
  id delegate;           /**< CmnAppDelegate instance. */
};

/**
 * @brief AppKit delegate managing application launch and window termination.
 */
@interface CmnAppDelegate : NSObject <NSApplicationDelegate>
@end

@implementation CmnAppDelegate
- (void)applicationDidFinishLaunching:(NSNotification *)notification {
  if (notification != nil) {
    [NSApp setActivationPolicy:NSApplicationActivationPolicyRegular];
    [NSApp activateIgnoringOtherApps:YES];
  }
}

- (BOOL)applicationShouldTerminateAfterLastWindowClosed:
    (NSApplication *)sender {
  return sender != nil ? YES : YES;
}
@end

/**
 * @brief Creates a new application instance.
 * @param out_app Pointer to store the created application handle.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_app_create(cmn_app_t **out_app) {
  cmn_error_e rc;
  cmn_app_t *app = NULL;

  if (out_app == NULL) {
    return CMN_ERR_INVAL;
  }

  rc = cmn_calloc(1, sizeof(cmn_app_t), (void **)&app);
  if (rc != CMN_SUCCESS) {
    return rc;
  }

  @autoreleasepool {
    app->ns_app = [NSApplication sharedApplication];
    app->delegate = [[CmnAppDelegate alloc] init];
    [app->ns_app setDelegate:app->delegate];
  }

  *out_app = app;
  return CMN_SUCCESS;
}

#ifdef CMN_TESTING
/**
 * @brief Invokes the macOS application delegate methods for unit test
 * verification.
 * @param app The application instance whose delegate should be exercised.
 * @return CMN_SUCCESS on success, CMN_ERR_INVAL if app is NULL.
 */
cmn_error_e cmn_macos_test_exercise_delegate(cmn_app_t *app) {
  if (app == NULL) {
    return CMN_ERR_INVAL;
  }
  @autoreleasepool {
    CmnAppDelegate *del = (CmnAppDelegate *)app->delegate;
    BOOL should_term;
    [del applicationDidFinishLaunching:[NSNotification
                                           notificationWithName:@"Test"
                                                         object:nil]];
    should_term =
        [del applicationShouldTerminateAfterLastWindowClosed:app->ns_app];
    if (!should_term) {
      return CMN_ERR_IO;
    }
  }
  return CMN_SUCCESS;
}
#endif

/**
 * @brief Starts the main event loop of the application.
 * @param app The application instance.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_app_run(cmn_app_t *app) {
  if (app == NULL) {
    return CMN_ERR_INVAL;
  }

#ifndef CMN_TESTING
  @autoreleasepool {
    [app->ns_app run];
  }
#endif

  return CMN_SUCCESS;
}

/**
 * @brief Signals the application's main event loop to quit.
 * @param app The application instance.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_app_quit(cmn_app_t *app) {
  if (app == NULL) {
    return CMN_ERR_INVAL;
  }

  @autoreleasepool {
    [app->ns_app stop:nil];
    NSEvent *event = [NSEvent otherEventWithType:NSEventTypeApplicationDefined
                                        location:NSMakePoint(0, 0)
                                   modifierFlags:0
                                       timestamp:0.0
                                    windowNumber:0
                                         context:nil
                                         subtype:0
                                           data1:0
                                           data2:0];
    [app->ns_app postEvent:event atStart:YES];
  }

  return CMN_SUCCESS;
}

/**
 * @brief Destroys an application instance and frees its resources.
 * @param app Pointer to the application handle to be destroyed.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_app_destroy(cmn_app_t **app) {
  if (app == NULL || *app == NULL) {
    return CMN_ERR_INVAL;
  }

  @autoreleasepool {
    [(*app)->ns_app setDelegate:nil];
#if !__has_feature(objc_arc)
    [(*app)->delegate release];
#endif
    (*app)->delegate = nil;
    (*app)->ns_app = nil;
  }

  return cmn_free((void **)app);
}

#ifndef CMN_TESTING
/**
 * @brief Executes a queued UI task on the macOS main queue and stops `NSApp`
 * on failure.
 * @param app Active macOS application instance.
 * @param task Callback to invoke.
 * @param ud Opaque payload passed to `task`.
 * @return Status code returned by `task`.
 */
static cmn_error_e macos_async_task_destroy(cmn_app_t *app,
                                            cmn_error_e (*task)(void *),
                                            void *ud) {
  cmn_error_e task_rc = task(ud);
  if (task_rc != CMN_SUCCESS) {
    [app->ns_app stop:nil];
    return task_rc;
  }
  return CMN_SUCCESS;
}
#endif

/**
 * @brief Posts a task to the native UI thread and clears `*inout_userdata` once
 * ownership has been transferred to synchronous execution or the native queue.
 * @param app Non-NULL application instance.
 * @param task Non-NULL task callback to execute on the UI thread.
 * @param inout_userdata Non-NULL pointer to opaque user payload pointer; set to
 * `NULL` once `task` runs or is enqueued, or left intact on enqueue failure.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_backend_post_task_owned(cmn_app_t *app,
                                        cmn_error_e (*task)(void *),
                                        void **inout_userdata) {
  void *ud;
  if (app == NULL || task == NULL || inout_userdata == NULL) {
    return CMN_ERR_INVAL;
  }
  ud = *inout_userdata;
  *inout_userdata = NULL;
#ifdef CMN_TESTING
  return task(ud);
#else
  dispatch_async(dispatch_get_main_queue(), ^{
    macos_async_task_destroy(app, task, ud);
  });
  return CMN_SUCCESS;
#endif
}

/**
 * @brief Posts a task to be executed on the main UI thread.
 * @param app The application instance.
 * @param task The function pointer to execute.
 * @param userdata User data passed to the task function.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_app_post_task(cmn_app_t *app, cmn_error_e (*task)(void *),
                              void *userdata) {
  void *ud = userdata;
  return cmn_backend_post_task_owned(app, task, &ud);
}
