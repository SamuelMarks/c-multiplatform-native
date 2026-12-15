/* clang-format off */
#include "app_state.h"
#include "login_view.h"
#include "welcome_view.h"
#include <cmn/app.h>
#include <cmn/error.h>
#include <cmn/router.h>
#include <cmn/widget.h>
#include <stdio.h>
/* clang-format on */

/**
 * @file main.c
 * @brief Entry point for simple password flow example.
 */

/**
 * @brief Main execution function for the simple password flow application.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
CMN_NO_DISCARD cmn_error_e app_main(void);

/**
 * @brief Final teardown stage destroying router, window, and application
 * handles.
 * @param router_ptr Address of router handle (may point to NULL).
 * @param win_ptr Address of window handle (may point to NULL).
 * @param app_ptr Address of app handle (may point to NULL).
 * @param prev_rc Accumulated status from earlier teardown stages.
 * @return First non-success teardown error, or `CMN_SUCCESS`.
 */
static CMN_NO_DISCARD cmn_error_e
app_handles_core_destroy(cmn_router_t **router_ptr, cmn_window_t **win_ptr,
                         cmn_app_t **app_ptr, cmn_error_e prev_rc) {
  cmn_error_e rtr_rc =
      (*router_ptr != NULL) ? cmn_router_destroy(router_ptr) : CMN_SUCCESS;
  cmn_error_e win_rc =
      (*win_ptr != NULL) ? cmn_window_destroy(win_ptr) : CMN_SUCCESS;
  cmn_error_e app_rc =
      (*app_ptr != NULL) ? cmn_app_destroy(app_ptr) : CMN_SUCCESS;
  return cmn_error_combine(
      prev_rc, cmn_error_combine(rtr_rc, cmn_error_combine(win_rc, app_rc)));
}

/**
 * @brief Intermediate teardown stage cleaning up welcome view state.
 * @param router_ptr Address of router handle (may point to NULL).
 * @param win_ptr Address of window handle (may point to NULL).
 * @param app_ptr Address of app handle (may point to NULL).
 * @param prev_rc Accumulated status from earlier teardown stages.
 * @return First non-success teardown error, or `CMN_SUCCESS`.
 */
static CMN_NO_DISCARD cmn_error_e
app_handles_welcome_destroy(cmn_router_t **router_ptr, cmn_window_t **win_ptr,
                            cmn_app_t **app_ptr, cmn_error_e prev_rc) {
  return app_handles_core_destroy(
      router_ptr, win_ptr, app_ptr,
      cmn_error_combine(prev_rc, welcome_view_cleanup(0)));
}

/**
 * @brief Tears down active views, router, window, and application handles.
 * @param router_ptr Address of router handle (may point to NULL).
 * @param win_ptr Address of window handle (may point to NULL).
 * @param app_ptr Address of app handle (may point to NULL).
 * @return First non-success teardown error, or `CMN_SUCCESS`.
 */
static CMN_NO_DISCARD cmn_error_e app_handles_destroy(cmn_router_t **router_ptr,
                                                      cmn_window_t **win_ptr,
                                                      cmn_app_t **app_ptr) {
  return app_handles_welcome_destroy(router_ptr, win_ptr, app_ptr,
                                     login_view_cleanup(0));
}

cmn_error_e app_main(void) {
  cmn_error_e rc;
  cmn_app_t *app = NULL;
  cmn_window_t *win = NULL;
  cmn_router_t *router = NULL;
  app_state_t state;

  rc = cmn_app_create(&app);
  if (rc != CMN_SUCCESS) {
    return rc;
  }

  rc = cmn_window_create(app, &win);
  if (rc != CMN_SUCCESS) {
    goto cleanup;
  }

  rc = cmn_window_set_title(win, "Simple Password Flow");
  if (rc != CMN_SUCCESS) {
    goto cleanup;
  }

  rc = cmn_router_create(win, &router);
  if (rc != CMN_SUCCESS) {
    goto cleanup;
  }

  rc = app_state_init(&state, router);
  if (rc != CMN_SUCCESS) {
    goto cleanup;
  }
  rc = cmn_router_register(router, "/login", login_view_factory, &state);
  if (rc != CMN_SUCCESS) {
    goto cleanup;
  }
  rc = cmn_router_register(router, "/welcome", welcome_view_factory, &state);
  if (rc != CMN_SUCCESS) {
    goto cleanup;
  }

  rc = cmn_router_navigate(router, "/login");
  if (rc != CMN_SUCCESS) {
    goto cleanup;
  }

  rc = cmn_window_show(win);
  if (rc != CMN_SUCCESS) {
    goto cleanup;
  }
  rc = cmn_app_run(app);
  if (rc != CMN_SUCCESS) {
    goto cleanup;
  }

cleanup: {
  return cmn_error_combine(rc, app_handles_destroy(&router, &win, &app));
}
}

#ifndef CMN_TESTING
/**
 * @brief Standard C main entry point.
 * @return Process exit code.
 */
int main(void) {
  cmn_error_e rc = app_main();
  if (rc != CMN_SUCCESS) {
    printf("Password flow app failed: " CMN_INT32_FMT "\n", (int)rc);
    return (int)rc;
  }
  return 0;
}
#endif
