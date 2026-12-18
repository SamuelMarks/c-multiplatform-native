/* clang-format off */
#include "cmn/app.h"
#include "cmn/memory.h"
#include "cmn_internal.h"
#include <stdlib.h>
#ifdef CMN_HAS_GTK3
#include <gtk/gtk.h>
#endif
/* clang-format on */

/**
 * @file cmn_linux_app.c
 * @brief Linux GTK3 implementation of the application lifecycle.
 */

/**
 * @brief Internal representation of a Linux GTK3 application instance.
 */
struct cmn_app_s {
  int is_running;  /**< Non-zero while GTK3 main loop is running. */
  int has_display; /**< Non-zero when a GTK3 display connection is active. */
};

/**
 * @brief Creates a new application instance.
 * @param out_app Pointer to store the created application handle.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_app_create(cmn_app_t **out_app) {
  cmn_error_e rc;
  cmn_app_t *app = NULL;
#ifdef CMN_HAS_GTK3
  int argc = 0;
  char **argv = NULL;
#endif

  if (out_app == NULL) {
    return CMN_ERR_INVAL;
  }

  rc = cmn_calloc(1, sizeof(cmn_app_t), (void **)&app);
  if (rc != CMN_SUCCESS) {
    return rc;
  }

#ifdef CMN_HAS_GTK3
  {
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
      app->has_display = gtk_init_check(&argc, &argv) ? 1 : 0;
    } else {
      app->has_display = 0;
    }
  }
#else
  app->has_display = 0;
#endif

  app->is_running = 0;
  *out_app = app;
  return CMN_SUCCESS;
}

/**
 * @brief Starts the main event loop of the application.
 * @param app The application instance.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
cmn_error_e cmn_app_run(cmn_app_t *app) {
  if (app == NULL) {
    return CMN_ERR_INVAL;
  }

  app->is_running = 1;
#ifndef CMN_TESTING
#ifdef CMN_HAS_GTK3
  if (app->has_display) {
    gtk_main();
  }
#endif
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

  if (app->is_running) {
    app->is_running = 0;
#ifndef CMN_TESTING
#ifdef CMN_HAS_GTK3
    if (app->has_display) {
      gtk_main_quit();
    }
#endif
#endif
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

  return cmn_free((void **)app);
}

#if !defined(CMN_TESTING) && defined(CMN_HAS_GTK3)
/**
 * @brief Heap-allocated task payload for GTK3 idle dispatch.
 */
struct task_data {
  cmn_error_e (*task)(void *); /**< Task callback function. */
  void *userdata;              /**< User data pointer. */
};

/**
 * @brief GTK3 idle callback adapter executing a posted cmn task.
 * @param user_data Pointer to `struct task_data`.
 * @return CMN_SUCCESS on success, error code otherwise.
 */
static cmn_error_e cmn_linux_idle_task(void *user_data) {
  struct task_data *td = (struct task_data *)user_data;
  if (td == NULL) {
    return CMN_SUCCESS;
  }
  if (td->task != NULL) {
    cmn_error_e (*task_fn)(void *) = td->task;
    void *ud = td->userdata;
    return cmn_error_combine(task_fn(ud), cmn_free((void **)&td));
  }
  return cmn_free((void **)&td);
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

#if !defined(CMN_TESTING) && defined(CMN_HAS_GTK3)
  if (app->has_display) {
    struct task_data *td = NULL;
    cmn_error_e rc = cmn_malloc(sizeof(struct task_data), (void **)&td);
    if (rc != CMN_SUCCESS) {
      return rc;
    }
    ud = *inout_userdata;
    *inout_userdata = NULL;
    td->task = task;
    td->userdata = ud;
    g_idle_add((GSourceFunc)cmn_linux_idle_task, td);
    return CMN_SUCCESS;
  }
#endif
  ud = *inout_userdata;
  *inout_userdata = NULL;
  return task(ud);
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

#if defined(CMN_TESTING) && defined(__APPLE__)
/**
 * @brief Stub delegate exercise hook when built with headless backend on macOS.
 * @param app The application instance.
 * @return CMN_SUCCESS on success, CMN_ERR_INVAL if app is NULL.
 */
cmn_error_e cmn_macos_test_exercise_delegate(cmn_app_t *app) {
  if (app == NULL) {
    return CMN_ERR_INVAL;
  }
  return CMN_SUCCESS;
}
#endif
