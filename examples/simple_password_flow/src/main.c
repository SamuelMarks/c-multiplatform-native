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
 * @brief Preserves the first non-zero integer status code during teardown.
 * @param cur Previously accumulated status code.
 * @param next Newly observed status code.
 * @return `cur` if non-zero, otherwise `next`.
 */
static int calc_main_acc_err(int cur, int next) {
  return (cur != 0) ? cur : next;
}

/**
 * @brief Tears down active views, router, window, and application handles.
 * @param router_ptr Address of router handle (may point to NULL).
 * @param win_ptr Address of window handle (may point to NULL).
 * @param app_ptr Address of app handle (may point to NULL).
 * @return First non-success teardown error, or `CMN_SUCCESS`.
 */
static cmn_error_e app_handles_destroy(cmn_router_t **router_ptr,
                                       cmn_window_t **win_ptr,
                                       cmn_app_t **app_ptr) {
  int acc = 0;
  cmn_error_e c_rc;

  c_rc = login_view_cleanup(0);
  if (c_rc != CMN_SUCCESS) {
    return c_rc;
  }
  c_rc = welcome_view_cleanup(0);
  if (c_rc != CMN_SUCCESS) {
    return c_rc;
  }
  if (*router_ptr != NULL) {
    acc = calc_main_acc_err(acc, (int)cmn_router_destroy(router_ptr));
  }
  if (*win_ptr != NULL) {
    acc = calc_main_acc_err(acc, (int)cmn_window_destroy(win_ptr));
  }
  if (*app_ptr != NULL) {
    acc = calc_main_acc_err(acc, (int)cmn_app_destroy(app_ptr));
  }
  return (cmn_error_e)acc;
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

  return app_handles_destroy(&router, &win, &app);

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
